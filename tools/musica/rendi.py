#!/usr/bin/env python3
"""Dagli spartiti di brani.py ai wav di data/musica: uno per scheda sonora, due sintesi scritte qui, nessun campione.
Uso, dalla radice del progetto:  python3 -I tools/musica/rendi.py   controlla gli spartiti; i wav non li rifà, costano tre minuti; non scrive
  --controlla   li rifà e li confronta (tornano uguali al byte);  --scrivi musica/mt32/tema.wav ...   scrive in data/ quelli;  --uscita CARTELLA   altrove
mt32: il gusto della sintesi LA del Roland MT-32: un attacco breve e brillante sopra un corpo sottrattivo, coro e riverbero, 32 kHz, 15 bit. È un'imitazione del carattere, non un'emulazione.
sb:   la FM a due operatori dell'OPL di una Sound Blaster: sinusoidi modulate, inviluppi secchi, batteria di rumore, niente riverbero. A 32 kHz anche questa, per caricarle allo stesso modo.
Nessuno ha ascoltato: lo strumento controlla note in scala, picco e giunta dell'anello; il gusto lo giudica chi ha le orecchie."""
import os, re, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, lfilter, sosfilt

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(R, "tools", "musica"))
sys.path.append(os.path.join(R, "tools"))
import brani as B  # noqa: E402
import guardia  # noqa: E402

FS = 32000
SEMI = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def midi(nome):
    m = re.fullmatch(r"([A-G])([#b]?)(-?\d)", nome)
    n = SEMI[m[1]] + (1 if m[2] == "#" else -1 if m[2] == "b" else 0)
    return 12 * (int(m[3]) + 1) + n


def hz(n):
    return 440.0 * 2.0 ** ((n - 69) / 12.0)


def saw(f, t):
    x = (f * t) % 1.0
    # sega con le discontinuità ammorbidite: meno alias
    d = np.minimum(f / FS, 0.5)
    y = 2.0 * x - 1.0
    a = x < d
    y[a] += (1 - x[a] / d) ** 2
    b = x > 1 - d
    y[b] -= (1 - (1 - x[b]) / d) ** 2
    return y


def inv(n, a, d, s, r, durata):
    """Attacco, decadimento, sostegno, rilascio, in secondi, per n campioni, con la nota che dura durata."""
    t = np.arange(n) / FS
    e = np.where(t < a, t / max(a, 1e-4), s + (1 - s) * np.exp(-(t - a) / max(d, 1e-4)))
    if durata < t[-1]:
        k = t > durata
        v = e[np.searchsorted(t, durata)]
        e[k] = v * np.exp(-(t[k] - durata) / max(r, 1e-4))
    return e


def rumore(n, seme):
    return np.random.default_rng(seme).normal(0, 0.5, n)


def passabasso(x, fc):
    fc = np.clip(fc, 40, FS * 0.45)
    y = np.zeros_like(x)
    z = 0.0
    a = 1.0 - np.exp(-2 * np.pi * fc / FS)
    a = a if np.ndim(a) else np.full(len(x), a)
    for i in range(len(x)):
        z += a[i] * (x[i] - z)
        y[i] = z
    return y


# ---- MT-32: corpo sottrattivo, un graffio all'attacco
def mt32(strumento, n_midi, durata, seme):
    f = hz(n_midi) if n_midi else 0
    code = {"archi": 0.5, "tappeto": 1.2, "campana": 2.2, "basso_pizz": .25, "timpano": .7}.get(strumento, 0.15)
    n = int((durata + code + 0.05) * FS)
    t = np.arange(n) / FS
    if strumento in ("ottoni", "ottoni_bassi", "stacco"):
        e = inv(n, .03, .25, .75, .12, durata)
        x = saw(f, t) + 0.5 * saw(f * 1.004, t + .003)
        fc = f * 2.0 + 3200.0 * np.exp(-t / .22) * (0.5 + .5 * (strumento != "ottoni_bassi")) + 900 * e
        x = passabasso(x, fc) * e * 0.75
        v = np.sin(2 * np.pi * 5.2 * t) * np.minimum(t / .6, 1.0) * 0.004
        return x * (1 + v * 30)
    if strumento in ("archi", "tappeto"):
        a = .22 if strumento == "archi" else .8
        e = inv(n, a, .6, .85, code, durata)
        x = sum(saw(f * d, t + i * .0013) for i, d in enumerate((1.0, 1.0031, .9972, 2.0009)))
        return passabasso(x, np.full(n, min(f * 5 + 1100, 5000) * (1.0 if strumento == "archi" else .55))) * e * 0.3
    if strumento == "legno":
        e = inv(n, .05, .3, .7, .1, durata)
        x = np.sign(np.sin(2 * np.pi * f * t + 2.2 * np.sin(2 * np.pi * 4.7 * t) * .02))
        return passabasso(x, np.full(n, f * 3.5 + 500)) * e * 0.45
    if strumento == "basso":
        e = inv(n, .004, .18, .55, .05, durata)
        x = saw(f, t) * .7 + np.sin(2 * np.pi * f * t) * .5
        return passabasso(x, f * 2 + 1400 * np.exp(-t / .09)) * e * 0.9
    if strumento == "basso_pizz":
        e = np.exp(-t / .22)
        return passabasso(saw(f, t), f * 3 + 500 * np.exp(-t / .05)) * e * 0.9
    if strumento == "campana":
        e = np.exp(-t / .9)
        x = np.sin(2 * np.pi * f * t) + .5 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-t / .25) + .25 * np.sin(2 * np.pi * f * 5.4 * t) * np.exp(-t / .09)
        return x * e * 0.45
    if strumento == "timpano":
        ff = f * (1 + .06 * np.exp(-t / .03))
        x = np.sin(2 * np.pi * np.cumsum(ff) / FS) + .3 * passabasso(rumore(n, seme), np.full(n, 900.0)) * np.exp(-t / .03)
        return x * np.exp(-t / .38) * 0.9
    if strumento == "rullante":
        x = passabasso(rumore(n, seme), np.full(n, 6500.0)) * 1.3 * np.exp(-t / .09) + np.sin(2 * np.pi * 190 * t) * np.exp(-t / .05) * .6
        return x * .7
    if strumento == "cassa":
        ph = 2 * np.pi * np.cumsum(52 + 95 * np.exp(-t / .03)) / FS
        return np.sin(ph) * np.exp(-t / .13) * 1.1
    if strumento == "piatto_chiuso":
        x = rumore(n, seme)
        x = x - passabasso(x, np.full(n, 5500.0))
        return x * np.exp(-t / .025) * .7
    raise SystemExit("strumento? " + strumento)


# ---- OPL: due operatori, i registri di allora (rapporti e indici interi o quasi)
def opl(strumento, n_midi, durata, seme):
    f = hz(n_midi) if n_midi else 0
    code = {"archi": .25, "tappeto": .5, "campana": 1.6, "timpano": .5}.get(strumento, .08)
    n = int((durata + code + .03) * FS)
    t = np.arange(n) / FS

    def fm(rm, idx, e_m, e_p, onda=None):
        m = np.sin(2 * np.pi * f * rm * t) * idx * e_m
        p = np.sin(2 * np.pi * f * t + m)
        if onda == "mezza":
            p = np.maximum(p, 0.0) * 2 - .6
        return p * e_p

    if strumento in ("ottoni", "ottoni_bassi", "stacco"):
        return fm(1.0, 3.1, inv(n, .02, .2, .55, .08, durata), inv(n, .025, .4, .8, .08, durata)) * .6
    if strumento == "archi":
        return fm(1.0, 1.5, inv(n, .15, .5, .8, .2, durata), inv(n, .14, .5, .85, code, durata)) * .28
    if strumento == "tappeto":
        return fm(2.0, 1.0, inv(n, .6, .5, .7, .3, durata), inv(n, .5, .5, .85, code, durata)) * .3
    if strumento == "legno":
        return fm(3.0, 1.1, inv(n, .04, .2, .6, .08, durata), inv(n, .05, .3, .75, .08, durata)) * .5
    if strumento == "basso":
        return fm(1.0, 2.5, np.exp(-t / .1), inv(n, .003, .2, .55, .04, durata), "mezza") * .85
    if strumento == "basso_pizz":
        return fm(1.0, 2.0, np.exp(-t / .08), np.exp(-t / .2)) * .85
    if strumento == "campana":
        return fm(3.5, 2.4, np.exp(-t / .4), np.exp(-t / .8)) * .4
    if strumento == "timpano":
        return fm(1.0, 1.0, np.exp(-t / .03), np.exp(-t / .3)) * .85
    if strumento == "rullante":
        return (rumore(n, seme) * np.exp(-t / .07) * .9 + np.sin(2 * np.pi * 200 * t) * np.exp(-t / .05) * .5) * .6
    if strumento == "cassa":
        return np.sin(2 * np.pi * np.cumsum(50 + 70 * np.exp(-t / .025)) / FS) * np.exp(-t / .11)
    if strumento == "piatto_chiuso":
        x = np.sign(rumore(n, seme))
        return x * np.exp(-t / .02) * .25
    raise SystemExit("strumento? " + strumento)


def riverbero(st, secondi=1.4, misto=.16):
    """Quello che l'MT-32 aggiunge a tutto: quattro pettini e due passa-tutto. A coda: l'anello lo gestisce chi chiama."""
    fuori = np.zeros_like(st)
    for c in range(2):
        x = st[:, c]
        y = np.zeros_like(x)
        for ms in ((29.7, 37.1, 41.1, 43.7) if c == 0 else (31.3, 35.9, 40.1, 45.3)):
            d = int(ms * FS / 1000)
            g = 10 ** (-3 * ms / 1000 / secondi)
            a = np.zeros(d + 1)
            a[0], a[d] = 1, -g
            y += lfilter([1.0], a, x)
        for ms, g in ((5.0, .7), (1.7, .7)):
            d = int(ms * FS / 1000)
            b = np.zeros(d + 1)
            a = np.zeros(d + 1)
            b[0], b[d], a[0], a[d] = -g, 1.0, 1.0, -g
            y = lfilter(b, a, y)
        fuori[:, c] = y
    return st + fuori * misto * .35


def note_del_brano(b):
    """(strumento, inizio in battiti, durata in battiti, midi o 0, velocità, pan). La batteria ha midi 0."""
    ev = []
    lunghezza = 0.0
    for voce in b["voci"]:
        t = 0.0
        if "accordi" in voce:
            for i, a in enumerate(voce["accordi"]):
                dur = voce.get("ultimo", 4) if i == len(voce["accordi"]) - 1 else 4
                for n in a.split():
                    ev.append((voce["strumento"], t, dur - .05, midi(n), voce["vel"], voce["pan"]))
                t += dur
        else:
            for battuta in voce["battute"]:
                for pezzo in battuta.split():
                    nome, dur = pezzo.split(":")
                    dur = float(dur)
                    if nome in ("S", "K", "H"):
                        ev.append((voce["strumento"], t, dur, 0, voce["vel"], voce["pan"]))
                    elif nome != "R":
                        ev.append((voce["strumento"], t, dur * .92, midi(nome), voce["vel"], voce["pan"]))
                    t += dur
        lunghezza = max(lunghezza, t)
    return ev, lunghezza


def rendi(nome, b, scheda, cartella):
    ev, battiti = note_del_brano(b)
    s_per_b = 60.0 / b["bpm"]
    durata = battiti * s_per_b
    coda = 4.0
    fuori = np.zeros((int((durata + coda) * FS) + 1, 2))
    gen = mt32 if scheda == "mt32" else opl
    cache = {}
    for i, (st, inizio, dur, n, vel, pan) in enumerate(ev):
        dur_s = dur * s_per_b
        chiave = (st, n, round(dur_s, 3), 0 if n else i % 5)
        if chiave not in cache:
            cache[chiave] = gen(st, n, dur_s, 1986 + hash(st) % 1000 * 0 + (i % 5) * 7 + sum(map(ord, st)))
        x = cache[chiave] * vel
        a = int(inizio * s_per_b * FS)
        x = x[:len(fuori) - a]
        # pan a potenza costante
        l, r = np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4)
        fuori[a:a + len(x), 0] += x * l
        fuori[a:a + len(x), 1] += x * r
    if scheda == "mt32":
        fuori = riverbero(fuori)
    if b["anello"]:
        # la coda rientra in testa: l'anello non ha stacco
        n = int(durata * FS)
        c = fuori[n:]
        fuori = fuori[:n].copy()
        fuori[:len(c)] += c
    else:
        fuori = fuori[:int((durata + 3.0) * FS)]
        s = int(1.5 * FS)
        fuori[-s:] *= np.linspace(1, 0, s)[:, None]
    sos = butter(2, 30.0, "hp", fs=FS, output="sos")
    fuori = sosfilt(sos, fuori, axis=0)
    if scheda == "sb":
        # il filtro in uscita della scheda
        sos = butter(2, 11000.0, "lp", fs=FS, output="sos")
        fuori = sosfilt(sos, fuori, axis=0)
    picco = np.abs(fuori).max()
    fuori = fuori / picco * 0.8
    rms = np.sqrt((fuori ** 2).mean())
    p = os.path.join(cartella, "musica", scheda, nome + ".wav")
    os.makedirs(os.path.dirname(p), exist_ok=True)
    livello = 32767 if scheda == "sb" else 32766
    y = (fuori * livello).astype(np.int16)
    if scheda == "mt32":
        y = y & ~1   # 15 bit, come il suo convertitore
    wavfile.write(p, FS, y)
    print(f"{scheda:5s} {nome:10s} {len(fuori) / FS:6.1f} s  {len(ev):5d} note  {20 * np.log10(rms):6.1f} dB  salto all'anello {np.abs(fuori[0] - fuori[-1]).max():.3f}", flush=True)


# In scala: ogni nota del brano sta nella sua tonalità (minore naturale, armonica o melodica), più le note d'accordo scritte apposta
SCALE = {"tema": (9, {0, 2, 3, 5, 7, 8, 10, 11}), "briefing": (7, {0, 2, 3, 5, 7, 8, 10, 11}), "furtivo": (2, {0, 2, 3, 5, 7, 8, 10, 11}), "azione": (4, {0, 2, 3, 5, 7, 8, 10, 11}), "intro": (9, {0, 2, 3, 5, 7, 8, 10, 11}), "vittoria": (9, {0, 2, 3, 4, 5, 7, 8, 10, 11}), "sconfitta": (2, {0, 2, 3, 5, 7, 8, 10, 11})}


def controlla():
    for nome, b in B.BRANI.items():
        ev, batt = note_del_brano(b)
        fuori = [(n) for (_, _, _, n, _, _) in ev if n and (n - SCALE[nome][0]) % 12 not in SCALE[nome][1]]
        if fuori:
            raise SystemExit(f"{nome}: note fuori scala {sorted(set(fuori))}")
        for v in b["voci"]:
            if "battute" in v:
                for i, bt in enumerate(v["battute"]):
                    somma = sum(float(p.split(":")[1]) for p in bt.split())
                    if abs(somma - 4.0) > 1e-6 and i != len(v["battute"]) - 1:
                        raise SystemExit(f"{nome}/{v['strumento']}: la battuta {i + 1} dura {somma}")
        print(f"{nome:10s} {batt / 4:.0f} battute, {batt * 60 / b['bpm']:.1f} s")


def fai(cartella, nomi, _):
    controlla()
    for scheda in ("mt32", "sb"):
        for nome, b in B.BRANI.items():
            if f"musica/{scheda}/{nome}.wav" in nomi:
                rendi(nome, b, scheda, cartella)
    os.makedirs(os.path.join(cartella, "musica"), exist_ok=True)
    with open(os.path.join(cartella, "musica", "CREDITI.md"), "w") as f:
        f.write("# La musica\n\nScritta per Prizrak (`tools/musica/brani.py`) e sintetizzata da `tools/musica/rendi.py`: nessun campione, nessuna citazione. È del gioco, con la sua licenza. I due suoni imitano il carattere di un Roland MT-32 e di una Sound Blaster: non vengono da quelle macchine.\n")


if __name__ == "__main__":
    WAV = [f"musica/{s}/{n}.wav" for s in ("mt32", "sb") for n in B.BRANI]
    sys.exit(guardia.esegui(__doc__, WAV + ["musica/CREDITI.md"], fai, lenti=dict.fromkeys(WAV, "una dozzina di secondi l'uno")))
