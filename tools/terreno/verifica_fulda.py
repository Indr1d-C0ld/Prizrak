"""Rilegge quote.ter, suolo.ter e terreno.toml di Fulda, confronta quote note e fiumi, e rifà anteprima.png.

Uso, dalla radice del progetto:  python3 -I tools/terreno/verifica_fulda.py   controlla, e confronta l'anteprima; non scrive
  --scrivi terreno/fulda/anteprima.png   la scrive in data/;  --uscita CARTELLA   altrove

Il lettore segue solo il formato scritto in tools/terreno/README.md, senza importare lo script di costruzione.
Esce con codice 1 se un controllo fallisce.
"""
import math
import os
import struct
import subprocess
import sys
import tomllib

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
sys.path.insert(0, QUI)
sys.path.append(os.path.dirname(QUI))

import guardia         # noqa: E402
import luoghi as L      # noqa: E402

CARTELLA = os.path.join(RADICE, "data", "terreno", "fulda")
R = 6_371_000.0
TOLLERANZA_QUOTE = 25.0
COLORI = np.array([
    (206, 190, 128),    # 0 campi
    (148, 186, 98),     # 1 prati e pascoli
    (74, 132, 62),      # 2 bosco di latifoglie
    (34, 88, 60),       # 3 bosco di conifere
    (40, 92, 210),      # 4 acqua
    (204, 72, 60),      # 5 abitato
    (168, 110, 196),    # 6 industria e cave
    (176, 176, 176),    # 7 roccia e terreno nudo
], dtype=np.float64)


class Terreno:
    def __init__(self, cartella):
        with open(os.path.join(cartella, "quote.ter"), "rb") as f:
            b = f.read()
        (magia, self.colonne, self.righe, self.cella, self.lat_c, self.lon_c, self.x0, self.y0, scala,
         offset) = struct.unpack_from("<4sHHfddffff", b, 0)
        assert magia == b"TER1", magia
        n = self.colonne * self.righe
        assert len(b) == 44 + 2 * n, (len(b), n)
        v = np.frombuffer(b, "<u2", count=n, offset=44).reshape(self.righe, self.colonne)
        self.z = v.astype(np.float64) * scala + offset
        self.scala, self.offset = scala, offset
        with open(os.path.join(cartella, "suolo.ter"), "rb") as f:
            b = f.read()
        magia, colonne, righe = struct.unpack_from("<4sHH", b, 0)
        assert magia == b"SUO1" and (colonne, righe) == (self.colonne, self.righe), (magia, colonne, righe)
        assert len(b) == 8 + n, len(b)
        self.suolo = np.frombuffer(b, np.uint8, count=n, offset=8).reshape(righe, colonne)
        self.coslat = math.cos(math.radians(self.lat_c))

    def cella_di(self, lat, lon):
        """Riga e colonna (frazionarie) del punto."""
        x = math.radians(lon - self.lon_c) * self.coslat * R
        y = math.radians(lat - self.lat_c) * R
        return (self.y0 - y) / self.cella, (x - self.x0) / self.cella

    def quota(self, lat, lon):
        r, c = self.cella_di(lat, lon)
        r0, c0 = int(r), int(c)
        tr, tc = r - r0, c - c0
        z = self.z
        return ((z[r0, c0] * (1 - tc) + z[r0, c0 + 1] * tc) * (1 - tr)
                + (z[r0 + 1, c0] * (1 - tc) + z[r0 + 1, c0 + 1] * tc) * tr)


def anteprima(t, percorso):
    """Rilievo ombreggiato (luce da nord-ovest, 45°) per il colore della classe; acqua senza ombra."""
    gy, gx = np.gradient(t.z, t.cella)
    gy = -gy                                    # le righe crescono verso sud
    nz = 1 / np.sqrt(1 + gx ** 2 + gy ** 2)
    az, el = math.radians(315), math.radians(45)
    lx, ly, lz = math.sin(az) * math.cos(el), math.cos(az) * math.cos(el), math.sin(el)
    luce = np.clip((-gx * lx - gy * ly + lz) * nz, 0, 1)
    ombra = 0.35 + 0.9 * luce
    rgb = COLORI[t.suolo] * ombra[..., None]
    acqua = t.suolo == 4
    rgb[acqua] = COLORI[4]
    img = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(img)
    for nome, lat, lon, _ in L.QUOTE_NOTE:
        r, c = t.cella_di(lat, lon)
        d.line([(c - 4, r), (c + 4, r)], fill=(255, 255, 255))
        d.line([(c, r - 4), (c, r + 4)], fill=(255, 255, 255))
        d.text((c + 6, r - 6), nome, fill=(255, 255, 255))
    # a un terzo: tutto il teatro a 270 m per pixel, perché il file resti leggero
    img = img.resize((img.width // 3, img.height // 3), Image.LANCZOS)
    img.save(percorso, optimize=True)


def fai(cartella, nomi, _):
    t = Terreno(CARTELLA)
    with open(os.path.join(CARTELLA, "terreno.toml"), "rb") as f:
        meta = tomllib.load(f)
    errori = []

    def controlla(ok, messaggio):
        print(("  ok   " if ok else "  NO   ") + messaggio)
        if not ok:
            errori.append(messaggio)

    print(f"griglia {t.colonne} × {t.righe}, cella {t.cella} m, centro ({t.lat_c}, {t.lon_c})")
    g = meta["griglia"]
    controlla((g["colonne"], g["righe"], g["cella_m"]) == (t.colonne, t.righe, t.cella), "griglia uguale al toml")
    controlla((g["x_colonna0_m"], g["y_riga0_m"]) == (t.x0, t.y0), "origine uguale al toml")
    controlla((t.scala, t.offset) == (np.float32(0.1), -100.0), f"scala {t.scala:.7g} e offset {t.offset}")
    # il riquadro deve stare dentro la griglia (bordi delle celle)
    for lat in (L.LAT_S, L.LAT_N):
        for lon in (L.LON_O, L.LON_E):
            r, c = t.cella_di(lat, lon)
            controlla(-0.5 <= r <= t.righe - 0.5 and -0.5 <= c <= t.colonne - 0.5,
                      f"angolo {lat}, {lon} dentro la griglia (riga {r:.2f}, colonna {c:.2f})")
    zmin, zmax = t.z.min(), t.z.max()
    controlla(abs(zmin - meta["quote"]["minima_m"]) < 0.05 and abs(zmax - meta["quote"]["massima_m"]) < 0.05,
              f"quota minima e massima {zmin:.1f} e {zmax:.1f} m uguali al toml")
    # il riquadro di partenza: le sue celle sono identiche a quelle del tag, e dentro ci sono le quote attese
    def dal_tag(nome):
        return subprocess.run(["git", "-C", RADICE, "show", f"v0.16.0:data/terreno/fulda/{nome}"], check=True, capture_output=True).stdout
    vq, vs = dal_tag("quote.ter"), dal_tag("suolo.ter")
    _, c0, r0, _, _, _, x00, y00, _, _ = struct.unpack("<4sHHfddffff", vq[:44])
    dc, dr = round((x00 - t.x0) / t.cella), round((t.y0 - y00) / t.cella)
    with open(os.path.join(CARTELLA, "quote.ter"), "rb") as f:
        nq = np.frombuffer(f.read(), dtype="<u2", offset=44).reshape(t.righe, t.colonne)
    with open(os.path.join(CARTELLA, "suolo.ter"), "rb") as f:
        ns = np.frombuffer(f.read(), dtype="u1", offset=8).reshape(t.righe, t.colonne)
    cq = np.frombuffer(vq, dtype="<u2", offset=44).reshape(r0, c0)
    cs = np.frombuffer(vs, dtype="u1", offset=8).reshape(r0, c0)
    controlla(np.array_equal(nq[dr:dr + r0, dc:dc + c0], cq), f"quote del riquadro di partenza identiche al tag v0.16.0 ({c0} × {r0}, da colonna {dc}, riga {dr})")
    controlla(np.array_equal(ns[dr:dr + r0, dc:dc + c0], cs), "suolo del riquadro di partenza identico al tag v0.16.0")
    centro = t.z[dr:dr + r0, dc:dc + c0]
    controlla(95 <= centro.min() <= 115 and 975 <= centro.max() <= 995, "quote del riquadro di partenza nell'intervallo atteso, circa 105–986 m")

    print("quote note (bilineare sul file, attese dal dossier 08 §4.2)")
    for nome, lat, lon, attesa in L.QUOTE_NOTE:
        q = t.quota(lat, lon)
        controlla(abs(q - attesa) <= TOLLERANZA_QUOTE, f"{nome:12s} {q:6.1f} m, attesa {attesa} m")

    print("suolo")
    controlla(int(t.suolo.max()) <= 7, "classi tra 0 e 7")
    for k, c in enumerate(meta["suolo"]["classi"]):
        print(f"       {k} {c['nome']:22s} {100.0 * (t.suolo == k).mean():5.1f} %")

    print("fiumi: i punti di controllo di ogni fiume toccano la stessa componente 4-connessa d'acqua")
    etichette, _ = ndimage.label(t.suolo == 4)
    raggio = L.TOLLERANZA_FIUMI / t.cella
    rr, cc = np.mgrid[0:t.righe, 0:t.colonne]
    for fiume, punti in L.FIUMI.items():
        comuni = None
        for nome, lat, lon in punti:
            r, c = t.cella_di(lat, lon)
            r0, r1 = max(int(r - raggio), 0), min(int(r + raggio) + 2, t.righe)
            c0, c1 = max(int(c - raggio), 0), min(int(c + raggio) + 2, t.colonne)
            vicino = np.hypot(rr[r0:r1, c0:c1] - r, cc[r0:r1, c0:c1] - c) <= raggio
            e = set(np.unique(etichette[r0:r1, c0:c1][vicino]).tolist()) - {0}
            comuni = e if comuni is None else comuni & e
        controlla(bool(comuni), f"{fiume}: {', '.join(p[0] for p in punti)}")

    percorso = os.path.join(cartella, "terreno", "fulda", "anteprima.png")
    os.makedirs(os.path.dirname(percorso), exist_ok=True)
    anteprima(t, percorso)
    if errori:
        print(f"{len(errori)} controlli falliti")
        sys.exit(1)
    print("tutti i controlli passati")


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["terreno/fulda/anteprima.png"], fai))
