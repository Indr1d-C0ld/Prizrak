#!/usr/bin/env python3
"""Genera data/voci: le parole e le frasi della radio, una voce per file, con Piper (tools/deps/piper_pkg, voci in tools/deps/piper_voci, fuori dal repository).
Uso: python3 -I tools/voci/genera.py   Dopo non serve più: il gioco legge solo i .vox, e Piper non si distribuisce.
Solo voci CC0, di pubblico dominio o CC-BY, da MODEL_CARD: vedi CREDITI.md. A 11 025 Hz: la radio passa da 300 a 3000 Hz."""
import concurrent.futures, os, struct, sys, tomllib
import numpy as np
from scipy.signal import resample_poly

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(R, "tools", "voci"))
sys.path.insert(0, os.path.join(R, "tools", "deps", "piper_pkg"))
import frasario as F  # noqa: E402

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


def genera(id_voce):
    from piper import PiperVoice, SynthesisConfig
    lingua, modello, speaker, _, _ = VOCI[id_voce]
    v = PiperVoice.load(f"{R}/tools/deps/piper_voci/{modello}.onnx")
    conf = SynthesisConfig(speaker_id=speaker, length_scale=0.92) if speaker is not None else SynthesisConfig(length_scale=0.92)
    voci = voci_da_dire(lingua)
    uscita = {}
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
    os.makedirs(f"{R}/data/voci", exist_ok=True)
    with open(f"{R}/data/voci/{id_voce}.vox", "wb") as f:
        f.write(b"VOX1" + struct.pack("<II", 11025, len(uscita)))
        for k, x in sorted(uscita.items()):
            b = k.encode("utf-8")
            f.write(struct.pack("<H", len(b)) + b + struct.pack("<I", len(x)) + x.tobytes())
    return id_voce, len(uscita), os.path.getsize(f"{R}/data/voci/{id_voce}.vox") / 1e6


def main():
    with concurrent.futures.ProcessPoolExecutor(4) as e:
        for r in e.map(genera, VOCI):
            print(*r, flush=True)
    with open(f"{R}/data/voci/CREDITI.md", "w") as f:
        f.write("# Le voci della radio\n\nGenerate da `tools/voci/genera.py` con Piper (piper-tts 1.8.0, GPL-3.0, solo per generarle: non si distribuisce col gioco). Frasario: `tools/voci/frasario.py`.\n\n| File | Lingua | Modello | Licenza del modello | Dati di partenza |\n|---|---|---|---|---|\n")
        for k, (l, m, s, lic, fonte) in VOCI.items():
            f.write(f"| {k}.vox | {l} | {m}{' voce ' + str(s) if s is not None else ''} | {lic} | {fonte} |\n")


if __name__ == "__main__":
    main()
