#!/usr/bin/env python3
# Il piano delle zone del cockpit (nodo 112): un'immagine 960 x 540 a riquadri per ogni vista, da data/cockpit/prizrak.toml.
#   zone_cockpit.py <cartella di uscita>
import sys
import tomllib
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

RADICE = Path(__file__).resolve().parents[2]
W, H = 960, 540
COLORI = {"mondo": (52, 92, 132), "hud": (70, 160, 90), "palpebra": (60, 60, 66), "striscia": (60, 60, 66), "carta": (128, 118, 84), "immagine": (120, 84, 40)}
PANNELLI = [(58, 92, 98), (76, 82, 110), (98, 74, 92), (92, 92, 60), (66, 100, 76), (110, 80, 62)]


def main():
    uscita = Path(sys.argv[1])
    uscita.mkdir(parents=True, exist_ok=True)
    dati = tomllib.loads((RADICE / "data/cockpit/prizrak.toml").read_text(encoding="utf-8"))
    f = ImageFont.load_default(12)
    for v in dati["vista"]:
        im = Image.new("RGB", (W, H), (24, 24, 28))
        d = ImageDraw.Draw(im)
        q = v.get("riquadro")
        if q:
            d.rectangle([q[0] - 1, q[1] - 1, q[0] + q[2], q[1] + q[3]], outline=(220, 180, 60))
            d.text((8, 8), f"{v['id']} ({v['tasto']}): in cornice, riquadro {q}", fill=(220, 180, 60), font=f)
        n = 0
        fuori = []
        for z in v["zone"]:
            nome, x, y, w, h = z[:5]
            colore = COLORI.get(nome)
            if colore is None:
                colore = PANNELLI[n % len(PANNELLI)]
                n += 1
            d.rectangle([x, y, x + w - 1, y + h - 1], fill=colore, outline=(230, 230, 230))
            testo = f"{nome} {x},{y} {w}x{h}"
            if d.textlength(testo, font=f) < w - 4 and h >= 14:
                d.text((x + 4, y + (h - 14) // 2 if h < 30 else y + 4), testo, fill=(255, 255, 255), font=f)
            elif h >= 30:
                d.text((x + 4, y + 4), f"{nome}\n{x},{y}\n{w}x{h}", fill=(255, 255, 255), font=f)
            else:
                fuori.append(testo)
        for i, testo in enumerate(fuori):
            d.text((8, 44 + 14 * i), testo, fill=(230, 230, 230), font=f)
        if not q:
            d.text((8, 26), f"{v['id']} ({v['tasto']})", fill=(255, 230, 120), font=f)
        im.save(uscita / f"zone_{v['id']}.png")
        print(v["id"], len(v["zone"]), "zone", "in cornice" if q else "")


main()
