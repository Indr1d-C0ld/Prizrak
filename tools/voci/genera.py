#!/usr/bin/env python3
"""Genera data/voci: le parole e le frasi della radio, una voce per file, con Piper (tools/deps/piper_pkg, voci in tools/deps/piper_voci, fuori dal repository).
Uso, dalla radice del progetto:  python3 -I tools/voci/genera.py   dice che cosa farebbe e non scrive: rifatte, le voci non tornano uguali
  --scrivi voci/ru_denis.vox ...   rifà da capo in data/ quelle voci;  --uscita CARTELLA   altrove, tutte
  Dopo non serve più: il gioco legge solo i .vox, e Piper non si distribuisce.
  --scrivi voci/ru_denis.vox ... --solo-mancanti   Solo le chiavi che un .vox non ha ancora (per esempio i nomi inventati della 0.94):
     le voci già dette si ricopiano byte per byte dal .vox di prima, e non si rigenerano. Rifare tutto costa ~45 MB e non dà gli stessi byte.
Solo voci CC0, di pubblico dominio o CC-BY, da MODEL_CARD: vedi CREDITI.md. A 11 025 Hz: la radio passa da 300 a 3000 Hz."""
import concurrent.futures, os, struct, sys, tomllib
import numpy as np
from scipy.signal import resample_poly

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(R, "tools", "voci"))
sys.path.insert(0, os.path.join(R, "tools", "deps", "piper_pkg"))
sys.path.append(os.path.join(R, "tools"))
import frasario as F  # noqa: E402
import guardia  # noqa: E402

# id: (lingua, modello, voce dentro al modello, licenza, fonte)
VOCI = {
    "ru_denis": ("ru", "ru_RU-denis-medium", None, "CC0", "OHF-Voice voice-datasets"),
    "ru_dmitri": ("ru", "ru_RU-dmitri-medium", None, "CC0", "OHF-Voice voice-datasets"),
    "de_thorsten": ("de", "de_DE-thorsten-medium", None, "CC0", "Thorsten-Voice, Thorsten Müller"),
    "de_mls": ("de", "de_DE-mls-medium", 3, "CC-BY 4.0", "M-AILABS, openslr.org/94"),
    "en_joe": ("en", "en_US-joe-medium", None, "CC0", "OHF-Voice voice-datasets"),
    "en_norman": ("en", "en_US-norman-medium", None, "pubblico dominio", "LibriVox, Bryce Beattie"),
    "en_john": ("en", "en_US-john-medium", None, "pubblico dominio", "LibriVox, Bryce Beattie"),
    "en_vctk": ("en", "en_GB-vctk-medium", 11, "CC-BY 4.0", "VCTK, Università di Edimburgo"),
}
L = {"en": 0, "de": 1, "ru": 2}


def nomi():
    """Stazioni, compagnie, basi, punti, nominativi: quel che dice la radio e che sta nei dati."""
    n = set()
    a = tomllib.load(open(f"{R}/data/traffico_aereo/rete.toml", "rb"))
    m = tomllib.load(open(f"{R}/data/traffico_aereo/militari.toml", "rb"))
    r = tomllib.load(open(f"{R}/data/traffico_aereo/radio.toml", "rb"))
    for c in r["canale"]:
        n.add(c["stazione"])
    for s in a.get("servizio", []):
        if s.get("compagnia"):
            n.add(s["compagnia"])
    for x in a.get("aeroporto", []):
        n.add(x.get("nome", "").upper())
    for x in m.get("base", []):
        n.add(x.get("nome", "").upper())
    for x in m.get("missione", []):
        if not x.get("nominativo", "0")[0].isdigit():
            n.add(x["nominativo"])
    for k in a.get("punti", {}):
        n.add(k)
    # 0.94 (regola civili_094): le compagnie inventate, come le dice la striscia. Le vere restano: i nastri di prima le dicono ancora
    try:
        v = tomllib.load(open(f"{R}/data/traffico_aereo/nomi_inventati.toml", "rb"))
        for c in v.get("compagnia", []):
            n.add(c["nome"])
    except FileNotFoundError:
        pass
    return sorted(q for q in n if q)


def voci_da_dire(lingua):
    i = L[lingua]
    d = {}
    for f in F.FRASI:
        if f[i + 1]:
            d[f[0]] = f[i + 1]
    for k, v in F.CIFRE.items():
        d[k] = v[i]
    for l in F.LETTERE:
        d[l] = l.capitalize() if lingua != "ru" else F.in_cirillico(l)
    for q in nomi():
        d.setdefault(q, q.title() if lingua != "ru" else F.in_cirillico(q))
    return d


def leggi_vox(percorso):
    """Le voci di un .vox già fatto, chiave per chiave, coi campioni com'erano (int16)."""
    uscita = {}
    with open(percorso, "rb") as f:
        testa = f.read(4)
        hz, n = struct.unpack("<II", f.read(8))
        if testa != b"VOX1" or hz != 11025:
            raise ValueError(f"{percorso}: non è un VOX1 a 11 025 Hz")
        for _ in range(n):
            (lk,) = struct.unpack("<H", f.read(2))
            k = f.read(lk).decode("utf-8")
            (ls,) = struct.unpack("<I", f.read(4))
            uscita[k] = np.frombuffer(f.read(ls * 2), dtype="<i2").astype(np.int16)
    return uscita


def genera(id_voce, cartella, solo_mancanti=False):
    from piper import PiperVoice, SynthesisConfig
    lingua, modello, speaker, _, _ = VOCI[id_voce]
    v = PiperVoice.load(f"{R}/tools/deps/piper_voci/{modello}.onnx")
    conf = SynthesisConfig(speaker_id=speaker, length_scale=0.92) if speaker is not None else SynthesisConfig(length_scale=0.92)
    voci = voci_da_dire(lingua)
    uscita = {}
    vecchio = f"{R}/data/voci/{id_voce}.vox"
    if solo_mancanti and os.path.exists(vecchio):
        uscita = leggi_vox(vecchio)
        voci = {k: t for k, t in voci.items() if k not in uscita}
        print(id_voce, "nuove:", ", ".join(sorted(voci)) or "nessuna", flush=True)
    for chiave, testo in voci.items():
        pezzi = [c.audio_int16_array for c in v.synthesize(testo, syn_config=conf)]
        if not pezzi:
            print("VUOTA", id_voce, chiave)
            continue
        x = np.concatenate(pezzi).astype(np.float32) / 32768.0
        # via il silenzio ai capi, tenendo un soffio
        soglia = max(np.abs(x).max() * 0.03, 1e-3)
        dove = np.where(np.abs(x) > soglia)[0]
        if len(dove) == 0:
            continue
        x = x[max(dove[0] - 220, 0):min(dove[-1] + 660, len(x))]
        x = resample_poly(x, 1, 2)
        x = x / max(np.abs(x).max(), 1e-3) * 0.85
        uscita[chiave] = (x * 32767.0).astype(np.int16)
    nuovo = f"{cartella}/voci/{id_voce}.vox"
    with open(nuovo, "wb") as f:
        f.write(b"VOX1" + struct.pack("<II", 11025, len(uscita)))
        for k, x in sorted(uscita.items()):
            b = k.encode("utf-8")
            f.write(struct.pack("<H", len(b)) + b + struct.pack("<I", len(x)) + x.tobytes())
    return id_voce, len(uscita), os.path.getsize(nuovo) / 1e6


def fai(cartella, nomi, o):
    os.makedirs(f"{cartella}/voci", exist_ok=True)
    voci = [v for v in VOCI if f"voci/{v}.vox" in nomi]
    if voci:
        with concurrent.futures.ProcessPoolExecutor(4) as e:
            for r in e.map(genera, voci, [cartella] * len(voci), [o.solo_mancanti] * len(voci)):
                print(*r, flush=True)
    with open(f"{cartella}/voci/CREDITI.md", "w") as f:
        f.write("# Le voci della radio\n\nGenerate da `tools/voci/genera.py` con Piper (piper-tts 1.8.0, GPL-3.0, solo per generarle: non si distribuisce col gioco). Frasario: `tools/voci/frasario.py`.\n\n| File | Lingua | Modello | Licenza del modello | Dati di partenza |\n|---|---|---|---|---|\n")
        for k, (l, m, s, lic, fonte) in VOCI.items():
            f.write(f"| {k}.vox | {l} | {m}{' voce ' + str(s) if s is not None else ''} | {lic} | {fonte} |\n")


if __name__ == "__main__":
    vox = {f"voci/{v}.vox": "Piper non ridà gli stessi byte" for v in VOCI}
    sys.exit(guardia.esegui(__doc__, [*vox, "voci/CREDITI.md"], fai, irripetibili=vox,
                            aggiungi=lambda p: p.add_argument("--solo-mancanti", action="store_true", help="tiene le voci già dette e aggiunge le chiavi che mancano")))
