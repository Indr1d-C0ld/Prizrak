#!/usr/bin/env python3
"""Confronta due cartelle di schermate (disegna.sh) byte per byte e dice quali punti cambiano.

    confronta.py <prima> <dopo> [--centrata]

Senza differenze esce con 0. --centrata: la seconda cartella ha una tela più grande (la controprova del nodo 111); delle schermate a terra si guarda
il riquadro 640 x 480 dov'è composta la schermata, a multipli di quattro punti.
"""
import os
import re
import struct
import sys

A_TERRA = re.compile(
    r"^(ordini|rapida|opzioni|addestramento|editor\.|briefing\.)"
    r"|__\d+_(\w+_)?(sommario|pagina|evento|tempo|rullo|rapido|sviluppo|tavolo|lente|strumento|menu|marca|striscia|linguetta|elint|velina|schema|valore|verbale|fascicolo_clic|dal_comando|briefing|rientro|opzioni)"
)


def leggi(f):
    b = open(f, "rb").read()
    dati = struct.unpack_from("<I", b, 10)[0]
    w, h = struct.unpack_from("<ii", b, 18)
    passo = (w + 3) & ~3
    return w, h, b[54:dati], [b[dati + (h - 1 - y) * passo :][:w] for y in range(h)]


def main():
    centrata = "--centrata" in sys.argv
    prima, dopo = [a for a in sys.argv[1:] if not a.startswith("--")]
    a, b = set(os.listdir(prima)), set(os.listdir(dopo))
    solo = sorted(a ^ b)
    diverse = uguali = saltate = 0
    for f in sorted(a & b):
        if centrata and not A_TERRA.search(f):
            saltate += 1
            continue
        if open(f"{prima}/{f}", "rb").read() == open(f"{dopo}/{f}", "rb").read():
            uguali += 1
            continue
        wa, ha, pa, ra = leggi(f"{prima}/{f}")
        wb, hb, pb, rb = leggi(f"{dopo}/{f}")
        if centrata:
            dx, dy = (wb - wa) // 2 // 4 * 4, (hb - ha) // 2 // 4 * 4
            rb = [r[dx : dx + wa] for r in rb[dy : dy + ha]]
        elif (wb, hb) != (wa, ha):
            print(f"{f}: misure diverse, {wa} x {ha} e {wb} x {hb}")
            diverse += 1
            continue
        punti = [(x, y) for y in range(ha) if ra[y] != rb[y] for x in range(wa) if ra[y][x] != rb[y][x]]
        if not punti and pa == pb:
            uguali += 1
            continue
        diverse += 1
        if punti:
            xs, ys = [p[0] for p in punti], [p[1] for p in punti]
            print(f"{f}: {len(punti)} punti, x {min(xs)}-{max(xs)}, y {min(ys)}-{max(ys)}" + ("" if pa == pb else ", palette diversa"))
        else:
            print(f"{f}: palette diversa")
    for f in solo:
        print(f"{f}: solo in {prima if f in a else dopo}")
    print(f"{uguali} uguali, {diverse} diverse, {len(solo)} senza compagna" + (f", {saltate} non a terra" if centrata else ""))
    return 1 if diverse or solo else 0


if __name__ == "__main__":
    sys.exit(main())
