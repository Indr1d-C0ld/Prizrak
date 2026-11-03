"""Esporta per il motore i dati della guida di stile: palette e colormap (palette.salva_dati) e i caratteri.

Uso, dalla radice del progetto:  python3 -I tools/stile/esporta_motore.py .

Caratteri in data/stile/caratteri/<nome>.fnt, formato FNT2 (little endian):
  "FNT2", u8 altezza, u8 interlinea, u8 spazio, u8 spaziatura, u8 monospazio (0 = proporzionale), u16 glifi;
  per glifo: u32 codepoint, u8 larghezza, u8 altezza, i8 riga (dalla sommità delle maiuscole; negativa per gli
  accenti sopra),
  poi le righe del bitmap, ceil(larghezza / 8) byte per riga, bit 7 = colonna 0.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import caratteri  # noqa: E402
import palette  # noqa: E402


def scrivi_fnt(car, percorso):
    glifi = sorted(car.glifi.items(), key=lambda kv: ord(kv[0]))
    out = bytearray(b"FNT2")
    out += struct.pack("<BBBBBH", car.altezza, car.interlinea, car.spazio, car.spaziatura, car.monospazio or 0,
                       len(glifi))
    for c, (bmp, riga, _) in glifi:
        h, w = bmp.shape
        out += struct.pack("<IBBb", ord(c), w, h, riga)
        per_riga = (w + 7) // 8
        for y in range(h):
            b = bytearray(per_riga)
            for x in range(w):
                if bmp[y, x]:
                    b[x // 8] |= 0x80 >> (x % 8)
            out += b
    with open(percorso, "wb") as f:
        f.write(out)


def main(radice):
    stile = os.path.join(radice, "data", "stile")
    palette.salva_dati(stile)
    cartella = os.path.join(stile, "caratteri")
    os.makedirs(cartella, exist_ok=True)
    for nome, car in caratteri.tutti().items():
        scrivi_fnt(car, os.path.join(cartella, f"{nome}.fnt"))
        print(f"{nome}: {len(car.glifi)} glifi")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
