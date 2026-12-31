#!/usr/bin/env python3
"""Prepara data/suoni (nodo 62): dai file scaricati ai wav del gioco, a 44,1 kHz, con livelli uniformi e anelli senza stacco.
Uso, dalla radice del progetto:  python3 -I tools/suoni/prepara.py   rifà i suoni sintetici e li confronta; non scrive
  --controlla                         anche quelli dagli originali (tornano uguali al byte)
  --scrivi suoni/fruscio.wav ...      scrive in data/ quelli, e solo quelli: CREDITI.md va nominato a parte;  --uscita CARTELLA   altrove, tutti
  --da CARTELLA                       gli originali, di serie pre_assets/suoni_originali: 30, 163 MB, stanno nel progetto ma non nel repository
Solo CC0: quando si scrive, la licenza si rilegge ogni volta dalla pagina di Freesound (--senza-rete la salta). Quelli senza sorgente li sintetizza qui: sono nostri.
Tiene una riga per suono in CREDITI.md. Non si ascolta: controlla picco, volume e il salto al giro; il giudizio resta a chi ha le orecchie."""
import glob, json, os, re, subprocess, sys, tempfile, urllib.request
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.append(os.path.join(R, "tools"))
import guardia  # noqa: E402

FS = 44100
# id del gioco: (id di Freesound, anello?, secondi massimi, volume voluto in dB RMS). L'anello prende il tratto più uniforme
SUONI = {
    "motore_cabina": (437922, True, 12, -20), "motore_fuori": (437919, True, 12, -20), "postbruciatore": (104883, True, 8, -18),
    "vento": (162417, True, 6, -22), "respiro": (788056, True, 12, -24), "respiro_forte": (818481, True, 10, -22),
    "pioggia": (669484, True, 10, -26), "rotore": (438592, True, 8, -22), "cingoli": (438119, True, 8, -24), "sirena": (382611, True, 12, -24), "jet_lontano": (437914, True, 10, -24),
    "click_leva": (842460, False, 1, -20), "click_tasto": (740251, False, 1, -20), "click_rotativo": (877301, False, 1, -22), "klunk": (556633, False, 1.5, -18),
    "carrello": (763119, False, 9, -22), "flap": (425274, False, 4, -24), "aerofreno": (683808, False, 5, -24), "cicalino": (425272, False, 3, -22), "pompa": (750486, False, 4, -26),
    "avvio": (491407, False, 24, -22), "tettuccio": (479492, False, 6, -22), "colpo_metallo": (777956, False, 1, -14), "squelch": (522164, False, 1, -22),
    "esplosione": (674890, False, 6, -14), "esplosione_grande": (592000, False, 10, -12), "eiezione": (162368, False, 3, -14), "lancio": (162379, False, 8, -16), "tuono": (158691, False, 10, -22), "boom": (182050, False, 6, -12),
}


def carica(cartella, ident):
    for f in glob.glob(f"{cartella}/{ident}__*") + glob.glob(f"{cartella}/*_{ident}/*") + glob.glob(f"{cartella}/{ident}/*"):
        if os.path.splitext(f)[1].lower() in (".mp3", ".wav", ".flac", ".ogg", ".aif", ".aiff"):
            with tempfile.TemporaryDirectory() as t:
                u = f"{t}/u.wav"
                subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", f, "-ar", str(FS), "-c:a", "pcm_f32le", u], check=True)   # a virgola: gli originali hanno 24 bit
                _, x = wavfile.read(u)
            x = x.astype(np.float64) / (32768.0 if x.dtype == np.int16 else 1.0)
            return (x if x.ndim == 2 else x[:, None]), os.path.basename(f)
    raise SystemExit(f"manca {ident} in {cartella}")


def rms_db(x):
    return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-9)


def tratto_uniforme(x, secondi):
    n = min(int(secondi * FS), len(x))
    if n >= len(x):
        return x
    passo = FS // 4
    meglio, inizio = 1e9, 0
    finestre = np.array([rms_db(x[i : i + FS // 2]) for i in range(0, len(x) - FS // 2, passo)])
    for k in range(0, max(len(finestre) - n // passo, 1)):
        q = finestre[k : k + n // passo]
        # uniforme e non nel silenzio
        v = np.std(q) - 0.05 * np.mean(q)
        if v < meglio:
            meglio, inizio = v, k * passo
    return x[inizio : inizio + n]


def anello(x, incrocio=0.4):
    n = int(incrocio * FS)
    n = min(n, len(x) // 3)
    r = np.linspace(0, 1, n)[:, None]
    y = x[:-n].copy()
    y[:n] = x[-n:] * (1 - r) ** 0.5 + x[:n] * r ** 0.5
    return y


def colpo(x, secondi):
    # dal primo suono, fino a dove si spegne, con una coda dolce
    e = np.abs(x).max(axis=1)
    soglia = e.max() * 0.02
    primo = int(np.argmax(e > soglia))
    x = x[max(primo - 100, 0) :]
    x = x[: int(secondi * FS)]
    e = np.abs(x).max(axis=1)
    sopra = np.nonzero(e > e.max() * 0.005)[0]
    x = x[: (sopra[-1] + 1 if len(sopra) else len(x))]
    c = min(int(0.03 * FS), len(x) // 3)
    if c > 0:
        x = x.copy()
        x[-c:] *= np.linspace(1, 0, c)[:, None]
    return x


def sintetici():
    rng = np.random.default_rng(1986)
    t = lambda s: np.arange(int(s * FS)) / FS
    out = {}
    # il rotolamento: rumore scuro, col battito dei giunti del cemento. Anello
    n = rng.standard_normal(int(6 * FS))
    basso = sosfilt(butter(2, 180 / (FS / 2), "low", output="sos"), n)
    medio = sosfilt(butter(2, [200 / (FS / 2), 900 / (FS / 2)], "band", output="sos"), n) * 0.2
    out["rotolamento"] = (anello((basso + medio)[:, None]), "sintetico: rumore filtrato", -24)
    # il contatto delle gomme: uno strappo che scende
    tt = t(0.35)
    chirp = sosfilt(butter(2, [300 / (FS / 2), 2200 / (FS / 2)], "band", output="sos"), rng.standard_normal(len(tt))) * np.exp(-tt * 9)
    out["gomme"] = (chirp[:, None], "sintetico: rumore filtrato", -16)
    # la vela che si apre: un soffio che sale
    tt = t(1.4)
    soffio = sosfilt(butter(2, 900 / (FS / 2), "low", output="sos"), rng.standard_normal(len(tt))) * np.minimum(tt / 0.7, 1) * np.exp(-np.maximum(tt - 0.7, 0) * 5)
    out["vela"] = (soffio[:, None], "sintetico: rumore filtrato", -18)
    # I marker: quelli veri. Esterno 400 Hz a linee, interno 1300 Hz a punti e linee (ICAO; per il Patto i toni non si sono trovati: dossier 25 §E7)
    tt = t(2.0)
    env = ((tt % 0.5) < 0.375).astype(float)
    out["marker_esterno"] = ((np.sin(2 * np.pi * 400 * tt) * env)[:, None], "sintetico: tono a 400 Hz", -24)
    tt = t(1.0)
    fase = tt % 0.5
    env = ((fase < 0.08) | ((fase > 0.17) & (fase < 0.4))).astype(float)
    out["marker_interno"] = ((np.sin(2 * np.pi * 1300 * tt) * env)[:, None], "sintetico: tono a 1300 Hz", -24)
    # L'SPO-15 in cuffia (0.72.4): i toni veri non si sono trovati, PROPOSTA DI GIOCO. Scoperta: due note brevi che salgono. Aggancio: un trillo di mezzo secondo
    tt = t(0.24)
    nota = np.where(tt < 0.1, 900, 1200) * ((tt < 0.09) | ((tt > 0.12) & (tt < 0.22)))
    fase = 2 * np.pi * np.cumsum(nota) / FS
    out["spo_scoperta"] = ((np.sin(fase) * (nota > 0))[:, None], "sintetico: due note, 900 e 1200 Hz", -22)
    tt = t(0.5)
    nota = np.where((tt % 0.05) < 0.025, 1500, 1800) * (tt < 0.42)
    fase = 2 * np.pi * np.cumsum(nota) / FS
    out["spo_aggancio"] = ((np.sign(np.sin(fase)) * 0.5 * (nota > 0))[:, None], "sintetico: trillo 1500/1800 Hz", -22)
    # la carta (1.14.0): una pagina del quaderno che si volta. Lo sfregamento di molte fibre, coi suoi scricchiolii, e il colpetto quando si posa
    tt = t(0.42)
    sfrega = sosfilt(butter(2, [1400 / (FS / 2), 7500 / (FS / 2)], "band", output="sos"), rng.standard_normal(len(tt)))
    passo = np.repeat(rng.uniform(0.25, 1.0, len(tt) // 220 + 1), 220)[:len(tt)]                 # la grana: ogni 5 ms prende di più o di meno
    passo = sosfilt(butter(1, 160 / (FS / 2), "low", output="sos"), passo)
    corpo = np.minimum(tt / 0.05, 1) * np.exp(-np.maximum(tt - 0.16, 0) * 13)
    posa = sosfilt(butter(2, [250 / (FS / 2), 1500 / (FS / 2)], "band", output="sos"), rng.standard_normal(len(tt))) * np.where(tt > 0.27, np.exp(-(tt - 0.27) * 45), 0) * 0.9
    out["fruscio"] = (((sfrega * passo * corpo + posa) * np.minimum((0.42 - tt) / 0.03, 1))[:, None], "sintetico: rumore filtrato", -26)
    return out


def licenza(ident):
    q = urllib.request.Request(f"https://freesound.org/s/{ident}/", headers={"User-Agent": "Mozilla/5.0 (Prizrak; controllo licenze)"})
    with urllib.request.urlopen(q, timeout=30) as r:
        html = r.read().decode("utf-8", "replace")
    titolo = re.search(r"<title>(.*?)</title>", html, re.S)
    autore = re.search(r'/people/([^/"]+)/sounds/', r.geturl() if False else html)
    cc0 = "zero/1.0" in html or "Creative Commons 0" in html or "Creative Commons Zero" in html
    return cc0, (titolo.group(1).strip() if titolo else ""), (autore.group(1) if autore else "")


def scrivi(path, x, db):
    x = x * 10 ** ((db - rms_db(x)) / 20)
    picco = np.abs(x).max()
    if picco > 0.95:
        x = x * 0.95 / picco
    # 2 canali solo se è stereo davvero
    if x.shape[1] == 2 and np.mean(np.abs(x[:, 0] - x[:, 1])) < 0.05 * np.mean(np.abs(x)):
        x = x.mean(axis=1, keepdims=True)
    wavfile.write(path, FS, (x * 32767).astype(np.int16) if x.shape[1] > 1 else (x[:, 0] * 32767).astype(np.int16))
    return x


def fai(cartella, nomi, o):
    da, a = o.da, f"{cartella}/suoni"
    os.makedirs(a, exist_ok=True)
    rete = bool(o.scrivi or o.uscita) and not o.senza_rete
    crediti = "suoni/CREDITI.md" in nomi   # la tabella li vuole tutti
    righe, misure = [], []
    for nome, (ident, e_anello, secondi, db) in SUONI.items():
        if not crediti and f"suoni/{nome}.wav" not in nomi:
            continue
        x, sorgente = carica(da, ident)
        titolo, autore = sorgente, ""
        if rete:
            cc0, titolo, autore = licenza(ident)
            if not cc0:
                raise SystemExit(f"{nome}: {ident} non risulta CC0")
        x = anello(tratto_uniforme(x, secondi)) if e_anello else colpo(x, secondi)
        x = scrivi(f"{a}/{nome}.wav", x, db)
        salto = float(np.abs(x[0] - x[-1]).max()) if e_anello else 0.0
        misure.append((nome, len(x) / FS, x.shape[1], float(np.abs(x).max()), rms_db(x), salto))
        righe.append(f"| {nome}.wav | {titolo[:60].replace('|', '/')} | {autore} | CC0 | https://freesound.org/s/{ident}/ |")
    for nome, (x, come, db) in sintetici().items():
        x = scrivi(f"{a}/{nome}.wav", x, db)
        misure.append((nome, len(x) / FS, x.shape[1], float(np.abs(x).max()), rms_db(x), 0.0))
        righe.append(f"| {nome}.wav | {come} | Prizrak | nostro, come il gioco | tools/suoni/prepara.py |")
    with open(f"{a}/CREDITI.md", "w") as f:
        f.write("# I suoni del gioco\n\nGenerato da `tools/suoni/prepara.py`. Sorgenti: gli originali di Freesound, scaricati dall'account dell'utente. 44,1 kHz, 16 bit, livelli uniformi. Licenza riletta dalla pagina al momento di prepararli.\n\n")
        f.write("| File | Titolo | Autore | Licenza | Pagina |\n|---|---|---|---|---|\n" + "\n".join(righe) + "\n")
    for m in misure:
        print("%-20s %5.1f s  %d can  picco %.2f  %6.1f dB  salto %.3f" % m)
    print("totale MB:", sum(os.path.getsize(f) for f in glob.glob(f"{a}/*.wav")) / 1e6)


def opzioni(p):
    p.add_argument("--da", default=os.path.join(R, "pre_assets", "suoni_originali"), metavar="CARTELLA", help="gli originali di Freesound")
    p.add_argument("--senza-rete", action="store_true", help="non rilegge le licenze")


if __name__ == "__main__":
    originali = {f"suoni/{n}.wav": "viene dagli originali (--da) con ffmpeg: qualche secondo in tutto" for n in SUONI}
    sys.exit(guardia.esegui(__doc__, [*originali, *(f"suoni/{n}.wav" for n in sintetici()), "suoni/CREDITI.md"], fai, lenti=originali,
                            irripetibili={"suoni/CREDITI.md": "titoli e autori vengono dalle pagine di Freesound"}, aggiungi=opzioni))
