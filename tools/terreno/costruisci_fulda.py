"""Terreno del teatro di Fulda (1986) per il motore: quote.ter, suolo.ter e terreno.toml. Il riquadro di partenza resta al centro, identico, con otto uguali attorno.

Uso, dalla radice del progetto:  python3 -I tools/terreno/costruisci_fulda.py   dice che cosa farebbe; non scrive e non va in rete
  --controlla --scarica                          lo rifà e lo confronta: circa 6 minuti, e il servizio CORINE lo interroga anche coi grezzi già presi
  --scrivi terreno/fulda/quote.ter ... --scarica  scrive in data/ quei file;  --uscita CARTELLA --scarica   altrove

Passi (formato e scelte in tools/terreno/README.md):
1. scarica in data/grezzi/ i tasselli Copernicus GLO-90 e i poligoni CORINE Land Cover 1990 che mancano;
2. ricampiona il DEM sulla griglia locale da 90 m (bilineare) e scrive quote.ter;
3. rasterizza CLC1990 a 30 m, prende la classe più frequente in ogni cella da 90 m e la riporta alle 8 classi del gioco;
4. traccia i fiumi con priority-flood e D8 (come tools/stile/carta.py) su una griglia allargata; li rende 4-connessi e li
   scrive come acqua;
5. rimette al centro, identiche, le celle del riquadro di partenza (dal tag v0.16.0) e scrive suolo.ter e terreno.toml.
"""
import datetime
import json
import math
import os
import struct
import subprocess
import sys
import time
import urllib.parse
import urllib.request

import numpy as np
from PIL import Image, ImageDraw

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
sys.path.insert(0, QUI)
sys.path.insert(0, os.path.join(RADICE, "tools", "stile"))
sys.path.append(os.path.dirname(QUI))

import guardia                          # noqa: E402
import luoghi as L                      # noqa: E402
from carta import _riempi_conche        # noqa: E402  priority-flood delle tavole 5 e 7

GREZZI = os.path.join(RADICE, "data", "grezzi")

R = 6_371_000.0
K = R * math.pi / 180                   # metri per grado di latitudine
CELLA = 90.0
LAT_C = round((L.LAT_S + L.LAT_N) / 2, 9)
LON_C = round((L.LON_O + L.LON_E) / 2, 9)
COSLAT = math.cos(math.radians(LAT_C))
SCALA, OFFSET = 0.1, -100.0
SOTTO = 3                               # la copertura del suolo si rasterizza a 30 m (3 × 3 per cella)
SOGLIA_FIUME_KM2 = 50.0                 # bacino minimo perché un corso d'acqua compaia come acqua
AGGANCIO_M = 1000.0                     # il primo punto di un fiume principale si aggancia alla cella col bacino
                                        # più grande entro questa distanza
# margini della griglia idrografica, in metri. La Werra nasce ormai dentro; il Reno e il Meno entrano dai bordi, e ai bordi il bacino è sottostimato: lì contano i poligoni CORINE
MARGINI = dict(ovest=3_000, est=5_000, nord=5_000, sud=5_000)

DEM_URL = "https://copernicus-dem-90m.s3.amazonaws.com/{n}/{n}.tif"
DEM_TASSELLI = [(la, lo) for la in range(48, 53) for lo in range(7, 13)]
DEM_IDRO = DEM_TASSELLI
CENTRO_TAG = "v0.16.0"                  # dove sta il riquadro di partenza, da rimettere al centro
CLC_URL = "https://image.discomap.eea.europa.eu/arcgis/rest/services/Corine/CLC1990/MapServer/0/query"

CLASSI = ["campi", "prati e pascoli", "bosco di latifoglie", "bosco di conifere", "acqua (fiumi, laghi)", "abitato",
          "industria e cave", "roccia e terreno nudo"]
MISTO = 8                               # classe provvisoria del bosco misto (313), divisa poi fra 2 e 3
# CORINE (44 classi) → classi del gioco
CLC_GIOCO = {
    "111": 5, "112": 5, "121": 6, "122": 6, "123": 6, "124": 6, "131": 6, "132": 6, "133": 6, "141": 5, "142": 1,
    "211": 0, "212": 0, "213": 0, "221": 0, "222": 0, "223": 0, "231": 1, "241": 0, "242": 0, "243": 1, "244": 1,
    "311": 2, "312": 3, "313": MISTO, "321": 1, "322": 1, "323": 1, "324": 2,
    "331": 7, "332": 7, "333": 7, "334": 7, "335": 7,
    "411": 1, "412": 1, "421": 1, "422": 6, "423": 7,
    "511": 4, "512": 4, "521": 4, "522": 4, "523": 4,
}
VUOTO = 255


# ---------------------------------------------------------------- griglia

def griglia():
    """Colonne, righe e centro della cella nord-ovest: celle da 90 m centrate sul riquadro che lo coprono tutto."""
    xo, xe = (L.LON_O - LON_C) * COSLAT * K, (L.LON_E - LON_C) * COSLAT * K
    ys, yn = (L.LAT_S - LAT_C) * K, (L.LAT_N - LAT_C) * K
    colonne = math.ceil((xe - xo) / CELLA - 1e-9)
    righe = math.ceil((yn - ys) / CELLA - 1e-9)
    return colonne, righe, -(colonne - 1) / 2 * CELLA, (righe - 1) / 2 * CELLA


def centro_v0(percorso):
    """Il file del riquadro di partenza com'è nel tag."""
    return subprocess.run(["git", "-C", RADICE, "show", f"{CENTRO_TAG}:data/terreno/fulda/{percorso}"], check=True, capture_output=True).stdout


def rimetti_centro(griglia_nuova, x0, y0, nome, testa, tipo, c0_colonne, c0_righe, cx0, cy0):
    """Copia le celle del centro dal tag, e dice quante differivano. Il passo e l'origine devono cadere su celle intere."""
    dc, dr = (cx0 - x0) / CELLA, (y0 - cy0) / CELLA
    assert dc == int(dc) and dr == int(dr), (dc, dr)
    dc, dr = int(dc), int(dr)
    vecchio = np.frombuffer(centro_v0(nome), dtype=tipo, offset=testa).reshape(c0_righe, c0_colonne)
    vista = griglia_nuova[dr:dr + c0_righe, dc:dc + c0_colonne]
    assert vista.shape == vecchio.shape
    diverse = int((vista != vecchio).sum())
    vista[:] = vecchio
    return diverse, dc, dr


def latlon(x, y):
    return LAT_C + y / K, LON_C + x / (K * COSLAT)


def metri(lat, lon):
    return (lon - LON_C) * COSLAT * K, (lat - LAT_C) * K


# ---------------------------------------------------------------- download

def _scarica(url, percorso, tentativi=4):
    for t in range(tentativi):
        try:
            with urllib.request.urlopen(url, timeout=120) as r:
                dati = r.read()
            with open(percorso + ".parziale", "wb") as f:
                f.write(dati)
            os.replace(percorso + ".parziale", percorso)
            return dati
        except OSError as e:
            if t == tentativi - 1:
                raise
            print(f"  tentativo {t + 1} fallito ({e}), riprovo")
            time.sleep(5 * (t + 1))


def nome_tassello(lat, lon):
    return f"Copernicus_DSM_COG_30_N{lat:02d}_00_E{lon:03d}_00_DEM"


def scarica_dem(tasselli):
    cartella = os.path.join(GREZZI, "dem_glo90")
    os.makedirs(cartella, exist_ok=True)
    for lat, lon in tasselli:
        n = nome_tassello(lat, lon)
        p = os.path.join(cartella, n + ".tif")
        if not os.path.exists(p):
            print(f"scarico {n}")
            _scarica(DEM_URL.format(n=n), p)
    return cartella


def scarica_clc():
    """Poligoni CLC1990 che toccano il riquadro (più 2 km), a pagine da 1000, in coordinate WGS84. Il servizio non regge le pagine con
    poligoni enormi (errore 500): quelle si chiedono a metà, poi a metà ancora."""
    cartella = os.path.join(GREZZI, "clc1990_teatro")
    os.makedirs(cartella, exist_ok=True)
    m = 0.03
    base = dict(where="1=1", geometry=f"{L.LON_O - m},{L.LAT_S - m},{L.LON_E + m},{L.LAT_N + m}",
                geometryType="esriGeometryEnvelope", inSR=4326, spatialRel="esriSpatialRelIntersects", f="json")
    with urllib.request.urlopen(CLC_URL + "?" + urllib.parse.urlencode(dict(base, returnCountOnly="true")), timeout=120) as r:
        totale = json.load(r)["count"]

    def pagina(offset, quanti):
        nome = f"clc1990_pagina{offset // 1000:03d}.json" if quanti == 1000 else f"clc1990_da{offset:06d}_{quanti:04d}.json"
        p = os.path.join(cartella, nome)
        if not os.path.exists(p):
            q = dict(base, outFields="OBJECTID,code_90", outSR=4326, returnGeometry="true", orderByFields="OBJECTID",
                     resultOffset=offset, resultRecordCount=quanti)
            print(f"scarico CLC1990, da {offset}, {quanti}", flush=True)
            _scarica(CLC_URL + "?" + urllib.parse.urlencode(q), p)
        with open(p, encoding="utf-8") as f:
            d = json.load(f)
        if "features" in d:
            return d["features"]
        os.remove(p)
        if quanti <= 10:
            raise RuntimeError(f"risposta CLC inattesa: {str(d)[:300]}")
        print(f"  da {offset}, {quanti}: {str(d)[:80]}; chiedo a metà", flush=True)
        return pagina(offset, quanti // 2) + pagina(offset + quanti // 2, quanti - quanti // 2)

    elementi = []
    for offset in range(0, totale, 1000):
        elementi += pagina(offset, 1000)
    # le pagine sono ordinate per OBJECTID, ma il conto del servizio e le pagine possono differire di poco: un poligono ripetuto si tiene una volta sola
    unici = {f["attributes"]["OBJECTID"]: f for f in elementi}
    print(f"CLC1990: {len(elementi)} poligoni nelle pagine, {len(unici)} diversi, {totale} secondo il servizio", flush=True)
    assert abs(len(unici) - totale) <= 5, (len(unici), totale)
    return cartella, list(unici.values())


# ---------------------------------------------------------------- rilievo

def carica_dem(cartella, tasselli):
    """Mosaico dei tasselli 1° × 1°. Restituisce (quote, lat della riga 0, lon della colonna 0, passo lat, passo lon),
    con lat e lon dei centri dei pixel (i tasselli Copernicus sono PixelIsPoint: il primo pixel cade sul grado intero)."""
    blocchi, passi = {}, set()
    for lat, lon in tasselli:
        im = Image.open(os.path.join(cartella, nome_tassello(lat, lon) + ".tif"))
        a = np.array(im, dtype=np.float32)
        sx, sy = im.tag_v2[33550][:2]
        tie = im.tag_v2[33922]
        geo = im.tag_v2[34735]
        chiavi = {geo[i]: geo[i + 3] for i in range(4, len(geo), 4)}
        mezzo = 0.0 if chiavi.get(1025) == 2 else 0.5          # 1025 = GTRasterTypeGeoKey, 2 = PixelIsPoint
        lat0, lon0 = tie[4] - mezzo * sy, tie[3] + mezzo * sx
        assert abs(lat0 - (lat + 1)) < 1e-6 and abs(lon0 - lon) < 1e-6, (lat, lon, lat0, lon0)
        assert a.shape == (round(1 / sy), round(1 / sx)) and a.min() > -1000, (lat, lon, a.shape, a.min())
        # sotto i 50° N il passo in longitudine è 3″ invece di 4,5″: si riporta a 4,5″ per fare un mosaico solo. Il riquadro di partenza sta tutto sopra i 50°
        if a.shape[1] == 1200:
            i = np.arange(800) * 1.5
            i0 = np.minimum(i.astype(int), 1198)
            t = (i - i0).astype(np.float32)
            a = a[:, i0] * (1 - t) + a[:, i0 + 1] * t
            sx = 1.0 / 800
        blocchi[(lat, lon)] = a
        passi.add((sy, round(sx, 12), a.shape))
    assert len(passi) == 1, "tasselli con passi diversi"
    sy, sx, _ = passi.pop()
    lats = sorted({t[0] for t in tasselli}, reverse=True)
    lons = sorted({t[1] for t in tasselli})
    q = np.vstack([np.hstack([blocchi[(la, lo)] for lo in lons]) for la in lats])
    return q, lats[0] + 1.0, float(lons[0]), sy, sx


def campiona(dem, lat, lon):
    """Bilineare sui centri dei pixel. lat: vettore delle righe, lon: vettore delle colonne."""
    q, lat0, lon0, dlat, dlon = dem
    fr = (lat0 - lat) / dlat
    fc = (lon - lon0) / dlon
    assert fr.min() >= 0 and fr.max() <= q.shape[0] - 1 and fc.min() >= 0 and fc.max() <= q.shape[1] - 1, \
        "griglia fuori dai tasselli"
    r0 = np.minimum(np.floor(fr).astype(int), q.shape[0] - 2)
    c0 = np.minimum(np.floor(fc).astype(int), q.shape[1] - 2)
    tr, tc = (fr - r0)[:, None], (fc - c0)[None, :]
    return ((q[np.ix_(r0, c0)] * (1 - tc) + q[np.ix_(r0, c0 + 1)] * tc) * (1 - tr)
            + (q[np.ix_(r0 + 1, c0)] * (1 - tc) + q[np.ix_(r0 + 1, c0 + 1)] * tc) * tr)


# ---------------------------------------------------------------- idrografia

VICINI = [(-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1)]


def d8(z):
    """Direzione D8 (indice piatto della cella a valle, -1 se scarica fuori) e accumulo in celle. z già riempito."""
    a, l = z.shape
    zp = np.pad(z, 1, mode="edge")
    pend = np.stack([(z - zp[1 + dy:1 + dy + a, 1 + dx:1 + dx + l]) / math.hypot(dy, dx) for dy, dx in VICINI])
    meglio = pend.argmax(0)
    ys, xs = np.mgrid[0:a, 0:l]
    yy = ys + np.array([v[0] for v in VICINI])[meglio]
    xx = xs + np.array([v[1] for v in VICINI])[meglio]
    ok = (pend.max(0) > 0) & (yy >= 0) & (yy < a) & (xx >= 0) & (xx < l)
    dest = np.where(ok, yy * l + xx, -1).ravel()
    acc = [1] * z.size
    dl = dest.tolist()
    for i in np.argsort(-z.ravel(), kind="stable").tolist():   # dalle più alte: ogni cella prima di quella a valle
        d = dl[i]
        if d >= 0:
            acc[d] += acc[i]
    return dest, np.array(acc, dtype=np.int64).reshape(a, l)


def quattro_connessi(maschera, dest, z):
    """Dove un fiume scende in diagonale aggiunge la più bassa delle due celle di lato: niente varchi a scacchiera."""
    a, l = maschera.shape
    i = np.flatnonzero(maschera.ravel() & (dest >= 0))
    d = dest[i]
    r, c, rd, cd = i // l, i % l, d // l, d % l
    diag = (r != rd) & (c != cd)
    r, c, rd, cd = r[diag], c[diag], rd[diag], cd[diag]
    zf = z.ravel()
    scegli_a = zf[r * l + cd] <= zf[rd * l + c]
    out = maschera.copy()
    out[np.where(scegli_a, r, rd), np.where(scegli_a, cd, c)] = True
    return out


def idrografia(dem, colonne, righe, x0, y0):
    """Fiumi sulla griglia del gioco, calcolati su una griglia allargata con le stesse celle."""
    mo, me = round(MARGINI["ovest"] / CELLA), round(MARGINI["est"] / CELLA)
    mn, ms = round(MARGINI["nord"] / CELLA), round(MARGINI["sud"] / CELLA)
    xs = x0 + (np.arange(-mo, colonne + me)) * CELLA
    ys = y0 - (np.arange(-mn, righe + ms)) * CELLA
    lat, _ = latlon(0, ys)
    _, lon = latlon(xs, 0)
    z = campiona(dem, lat, lon).astype(np.float64)
    # una passata di media 3 × 3: le chiome del DSM fanno meno rumore nella direzione del deflusso
    zp = np.pad(z, 1, mode="edge")
    z = sum(zp[1 + dy:zp.shape[0] - 1 + dy, 1 + dx:zp.shape[1] - 1 + dx] for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9
    t = time.time()
    zf = _riempi_conche(z)
    dest, acc = d8(zf)
    print(f"  priority-flood e D8 su {z.shape[1]} × {z.shape[0]} celle in {time.time() - t:.0f} s")
    km2 = acc * CELLA * CELLA / 1e6
    fiume = km2 >= SOGLIA_FIUME_KM2
    # i fiumi principali: dal primo punto di controllo a valle, anche dove il bacino è ancora sotto la soglia
    controlli = {}
    a, l = z.shape
    for nome, punti in L.FIUMI.items():
        px, py = metri(punti[0][1], punti[0][2])
        cc, rr = (px - x0) / CELLA + mo, (y0 - py) / CELLA + mn
        raggio = AGGANCIO_M / CELLA
        r0, r1 = int(rr - raggio), int(rr + raggio) + 1
        c0, c1 = int(cc - raggio), int(cc + raggio) + 1
        ry, rx = np.mgrid[r0:r1, c0:c1]
        dentro = np.hypot(ry - rr, rx - cc) <= raggio
        finestra = np.where(dentro, acc[r0:r1, c0:c1], -1)
        k = np.unravel_index(finestra.argmax(), finestra.shape)
        i = (r0 + k[0]) * l + (c0 + k[1])
        corso = []
        while i >= 0:
            corso.append(i)
            i = dest[i]
        corso = np.array(corso)
        fiume.ravel()[corso] = True
        cx = x0 + (corso % l - mo) * CELLA
        cy = y0 - (corso // l - mn) * CELLA
        distanze = []
        for p in punti:
            qx, qy = metri(p[1], p[2])
            distanze.append((p[0], float(np.hypot(cx - qx, cy - qy).min())))
        controlli[nome] = dict(bacino_km2=float(km2.ravel()[corso[0]]), distanze=distanze,
                               bacino_finale_km2=float(km2.ravel()[corso[-1]]))
        lontani = [f"{n} a {d:.0f} m" for n, d in distanze if d > L.TOLLERANZA_FIUMI]
        stato = "ok" if not lontani else "LONTANO: " + ", ".join(lontani)
        print(f"  {nome}: bacino {controlli[nome]['bacino_km2']:.0f} km² al primo punto; {stato}")
    fiume = quattro_connessi(fiume, dest, zf)
    return fiume[mn:mn + righe, mo:mo + colonne], controlli


# ---------------------------------------------------------------- copertura del suolo

def rasterizza_clc(elementi, colonne, righe, x0, y0):
    """Codici CLC a 30 m. I poligoni si disegnano dal più grande al più piccolo: le isole nei buchi vengono dopo."""
    passo = CELLA / SOTTO
    xs0, ys0 = x0 - (SOTTO // 2) * passo, y0 + (SOTTO // 2) * passo   # centro del pixel fine (0, 0)
    codici = sorted(CLC_GIOCO)
    anelli = []
    for f in elementi:
        codice = f["attributes"]["code_90"]
        if codice not in CLC_GIOCO:
            raise ValueError(f"codice CLC sconosciuto: {codice!r}")
        for anello in f["geometry"]["rings"]:
            a = np.asarray(anello, dtype=np.float64)
            x, y = metri(a[:, 1], a[:, 0])
            u, v = (x - xs0) / passo, (ys0 - y) / passo
            area = 0.5 * np.sum(x[:-1] * y[1:] - x[1:] * y[:-1])
            if area < 0:                                    # orario = anello esterno (convenzione Esri)
                anelli.append((-area, codici.index(codice), list(zip(u.tolist(), v.tolist()))))
    anelli.sort(key=lambda t: -t[0])
    img = Image.new("L", (colonne * SOTTO, righe * SOTTO), VUOTO)
    dis = ImageDraw.Draw(img)
    for _, k, punti in anelli:
        dis.polygon(punti, fill=k)
    fine = np.array(img)
    return fine, codici


def classi_da_clc(fine, codici, colonne, righe):
    tab = np.full(256, VUOTO, dtype=np.uint8)
    for k, c in enumerate(codici):
        tab[k] = CLC_GIOCO[c]
    g = tab[fine].reshape(righe, SOTTO, colonne, SOTTO).transpose(0, 2, 1, 3).reshape(righe, colonne, SOTTO * SOTTO)
    conti = np.stack([(g == k).sum(2) for k in range(MISTO + 1)])
    classe = conti.argmax(0).astype(np.uint8)
    vuote = conti.sum(0) == 0
    classe[vuote] = VUOTO
    # celle senza poligono (fessure fra poligoni vicini): la classe della vicina
    giri = 0
    while (classe == VUOTO).any():
        giri += 1
        assert giri < 20, "troppe celle senza copertura"
        for dy, dx in VICINI[1::2]:
            vic = np.roll(np.roll(classe, dy, 0), dx, 1)
            m = (classe == VUOTO) & (vic != VUOTO)
            classe[m] = vic[m]
    # bosco misto: macchie di 3 × 3 celle (270 m) a latifoglie o a conifere, metà e metà
    rr, cc = np.mgrid[0:righe, 0:colonne]
    h = ((rr // 3) * 73856093) ^ ((cc // 3) * 19349663)
    h = ((h ^ (h >> 13)) * 1274126177) & 0x7fffffff
    misto = classe == MISTO
    classe[misto] = np.where((h[misto] >> 7) % 2 == 0, 2, 3)
    return classe, int(vuote.sum())


# ---------------------------------------------------------------- scrittura

def scrivi_quote(percorso, z, colonne, righe, x0, y0):
    v = np.clip(np.round((z - OFFSET) / SCALA), 0, 65535).astype("<u2")
    with open(percorso, "wb") as f:
        f.write(struct.pack("<4sHHfddffff", b"TER1", colonne, righe, CELLA, LAT_C, LON_C, x0, y0, SCALA, OFFSET))
        f.write(v.tobytes())
    return v.astype(np.float64) * np.float32(SCALA) + OFFSET


def scrivi_suolo(percorso, classe, colonne, righe):
    with open(percorso, "wb") as f:
        f.write(struct.pack("<4sHH", b"SUO1", colonne, righe))
        f.write(classe.astype(np.uint8).tobytes())


def _data_file(p):
    return datetime.date.fromtimestamp(os.path.getmtime(p)).isoformat()


def scrivi_toml(percorso, colonne, righe, x0, y0, zq, classe, controlli, n_poligoni, vuote, clc_dir, dem_dir):
    n = classe.size
    perc = [100.0 * (classe == k).sum() / n for k in range(len(CLASSI))]
    dem_date = sorted({_data_file(os.path.join(dem_dir, nome_tassello(*t) + ".tif")) for t in DEM_IDRO})
    clc_date = sorted({_data_file(os.path.join(clc_dir, f)) for f in os.listdir(clc_dir) if f.endswith(".json")})
    s = []
    w = s.append
    w("# Terreno del teatro di Fulda (1986). Generato da tools/terreno/costruisci_fulda.py:")
    w("# non modificare a mano. Formato dei file binari in tools/terreno/README.md.")
    w("")
    w('nome = "Fulda 1986"')
    w(f'generato = "{datetime.date.today().isoformat()}"')
    w("")
    w("[riquadro]")
    w(f"lat_sud = {L.LAT_S}\nlat_nord = {L.LAT_N}\nlon_ovest = {L.LON_O}\nlon_est = {L.LON_E}")
    w("")
    w("[riquadro_di_partenza]")
    w(f'lat_sud = {L.CENTRO_LAT_S}\nlat_nord = {L.CENTRO_LAT_N}\nlon_ovest = {L.CENTRO_LON_O}\nlon_est = {L.CENTRO_LON_E}')
    w(f'nota = "le sue celle sono quelle del tag {CENTRO_TAG}, identiche"')
    w("")
    w("[proiezione]")
    w('tipo = "equirettangolare locale attorno al centro del riquadro"')
    w('x = "(lon - lon_c) · cos(lat_c) · R, con gli angoli in radianti; verso est"')
    w('y = "(lat - lat_c) · R, con gli angoli in radianti; verso nord"')
    w(f"lat_c = {LAT_C}\nlon_c = {LON_C}\nraggio_m = {R}")
    w('datum = "WGS84 (lat e lon); le quote sono sul geoide EGM2008"')
    w("")
    w("[griglia]")
    w(f"colonne = {colonne}\nrighe = {righe}\ncella_m = {CELLA}")
    w(f"x_colonna0_m = {x0}\ny_riga0_m = {y0}")
    w(f"larghezza_m = {colonne * CELLA}\naltezza_m = {righe * CELLA}")
    w('ordine = "riga 0 = nord, colonna 0 = ovest; le righe una dopo l\'altra, ogni riga da ovest a est"')
    w('nota = "x e y sono i centri delle celle; la cella (r, c) ha centro x = x_colonna0_m + c · cella_m, '
      'y = y_riga0_m - r · cella_m"')
    w("")
    w("[quote]")
    w('file = "quote.ter"')
    w('codifica = "u16 little endian; quota_m = valore · scala + offset"')
    w(f"scala = {SCALA}\noffset = {OFFSET}")
    w('ricampionamento = "bilineare sui centri dei pixel del GLO-90"')
    w('superficie = "modello di superficie (DSM): le quote comprendono chiome ed edifici del 2011–2015"')
    w(f"minima_m = {zq.min():.1f}\nmassima_m = {zq.max():.1f}")
    w(f"mediana_m = {np.median(zq):.1f}\nmedia_m = {zq.mean():.1f}")
    w(f"percentile_5_m = {np.percentile(zq, 5):.1f}\npercentile_95_m = {np.percentile(zq, 95):.1f}")
    w('attese_m = "nel riquadro di partenza circa 105–986 (dossier 08 §4.2, stessa fonte)"')
    w("")
    w("[suolo]")
    w('file = "suolo.ter"')
    w('codifica = "u8, una classe per cella, sulla stessa griglia delle quote"')
    w('metodo = "poligoni CLC1990 rasterizzati a 30 m; in ogni cella la classe più frequente dei 9 punti; '
      'bosco misto (313) a macchie di 270 m metà latifoglie e metà conifere; fiumi da priority-flood e D8"')
    w(f"poligoni_clc = {n_poligoni}\ncelle_senza_poligono = {vuote}")
    for k, nome in enumerate(CLASSI):
        clc = sorted(c for c, g in CLC_GIOCO.items() if g == k or (g == MISTO and k in (2, 3)))
        w("")
        w("[[suolo.classi]]")
        w(f'codice = {k}\nnome = "{nome}"')
        w("clc1990 = [" + ", ".join(f'"{c}"' for c in clc) + "]")
        w(f"percentuale = {perc[k]:.2f}")
    w("")
    w("[fiumi]")
    w('metodo = "priority-flood (tools/stile/carta.py) e D8 sul DEM mediato 3 × 3, su una griglia allargata '
      f'({MARGINI["ovest"] // 1000} km a ovest, {MARGINI["est"] // 1000} km a est, {MARGINI["nord"] // 1000} km a nord e '
      f'a sud); percorsi diagonali resi 4-connessi"')
    w(f"soglia_bacino_km2 = {SOGLIA_FIUME_KM2}")
    w(f"tolleranza_controllo_m = {L.TOLLERANZA_FIUMI}")
    w(f"aggancio_primo_punto_m = {AGGANCIO_M}")
    w('nota = "una cella d\'acqua è larga 90 m: i fiumi del riquadro sono larghi 20–60 m"')
    for nome, c in controlli.items():
        w("")
        w("[[fiumi.principali]]")
        w(f'nome = "{nome}"')
        w(f"bacino_al_primo_punto_km2 = {c['bacino_km2']:.0f}")
        w("distanze_m = { " + ", ".join(f'"{p}" = {d:.0f}' for p, d in c["distanze"]) + " }")
    w("")
    w("[[fonti]]")
    w('nome = "Copernicus DEM GLO-90 (DGED, release 2021)"')
    w('url = "https://registry.opendata.aws/copernicus-dem/"')
    w('scaricamento = "https://copernicus-dem-90m.s3.amazonaws.com/"')
    w("tasselli = [" + ", ".join(f'"{nome_tassello(*t)}"' for t in DEM_TASSELLI) + "]")
    w("tasselli_solo_idrografia = [" + ", ".join(f'"{nome_tassello(*t)}"' for t in DEM_IDRO if t not in DEM_TASSELLI)
      + "]")
    w('licenza = "licenza Copernicus DEM: uso libero, anche commerciale, con attribuzione"')
    w('licenza_url = "https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/'
      'collections-description/COP-DEM"')
    w('attribuzione = "© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS '
      'by the European Union and ESA; all rights reserved"')
    w('epoca = "2011–2015 (TanDEM-X)"')
    w("scaricato = [" + ", ".join(f'"{d}"' for d in dem_date) + "]")
    w("")
    w("[[fonti]]")
    w('nome = "CORINE Land Cover 1990 (CLC1990), vettoriale"')
    w('url = "https://land.copernicus.eu/en/products/corine-land-cover/clc-1990"')
    w(f'scaricamento = "{CLC_URL} (servizio pubblico EEA, coordinate richieste in WGS84)"')
    w('licenza = "politica dei dati Copernicus: accesso pieno, libero e aperto, con attribuzione '
      '(regolamento delegato UE 1159/2013)"')
    w('licenza_url = "https://land.copernicus.eu/en/data-policy"')
    w('attribuzione = "© European Union, Copernicus Land Monitoring Service 1990, European Environment Agency (EEA)"')
    w('epoca = "immagini Landsat 1986–1998; per la Germania intorno al 1990"')
    w('unita_minima = "25 ha; elementi lineari larghi almeno 100 m"')
    w("scaricato = [" + ", ".join(f'"{d}"' for d in clc_date) + "]")
    w("")
    with open(percorso, "w", encoding="utf-8") as f:
        f.write("\n".join(s))


# ---------------------------------------------------------------- principale

def fai(cartella, nomi, o):
    if not o.scarica:
        print("serve la rete: quanti sono i poligoni lo dice il servizio CORINE. Con --scarica ci va; niente scritto")
        sys.exit(2)
    uscita = os.path.join(cartella, "terreno", "fulda")
    os.makedirs(uscita, exist_ok=True)
    colonne, righe, x0, y0 = griglia()
    print(f"griglia {colonne} × {righe} celle da {CELLA:.0f} m, centro nord-ovest ({x0}, {y0}) m")
    dem_dir = scarica_dem(DEM_IDRO)
    clc_dir, elementi = scarica_clc()
    print(f"CLC1990: {len(elementi)} poligoni")

    lat, _ = latlon(0, y0 - np.arange(righe) * CELLA)
    _, lon = latlon(x0 + np.arange(colonne) * CELLA, 0)
    dem = carica_dem(dem_dir, DEM_TASSELLI)
    z = campiona(dem, lat, lon)
    # il riquadro di partenza, com'era: la testa dei vecchi file dà griglia e origine
    testa = struct.unpack("<4sHHfddffff", centro_v0("quote.ter")[:44])
    c0_colonne, c0_righe, cx0, cy0 = testa[1], testa[2], testa[6], testa[7]
    zu = np.clip(np.round((z - OFFSET) / SCALA), 0, 65535).astype("<u2")
    diverse, dc, dr = rimetti_centro(zu, x0, y0, "quote.ter", 44, "<u2", c0_colonne, c0_righe, cx0, cy0)
    print(f"centro a colonna {dc}, riga {dr}: {diverse} quote su {c0_colonne * c0_righe} differivano prima di rimetterle")
    zq = scrivi_quote(os.path.join(uscita, "quote.ter"), (zu.astype(np.float64) * SCALA + OFFSET), colonne, righe, x0, y0)
    print(f"quote: {zq.min():.1f}–{zq.max():.1f} m")

    fine, codici = rasterizza_clc(elementi, colonne, righe, x0, y0)
    classe, vuote = classi_da_clc(fine, codici, colonne, righe)
    del fine
    print(f"copertura: {vuote} celle senza poligono, riempite dalle vicine")

    print("idrografia")
    fiume, controlli = idrografia(dem, colonne, righe, x0, y0)
    classe[fiume] = 4
    diverse, _, _ = rimetti_centro(classe, x0, y0, "suolo.ter", 8, "u1", c0_colonne, c0_righe, cx0, cy0)
    print(f"suolo: {diverse} celle su {c0_colonne * c0_righe} differivano prima di rimetterle")
    scrivi_suolo(os.path.join(uscita, "suolo.ter"), classe, colonne, righe)
    for k, nome in enumerate(CLASSI):
        print(f"  {k} {nome:22s} {100.0 * (classe == k).mean():5.1f} %")
    scrivi_toml(os.path.join(uscita, "terreno.toml"), colonne, righe, x0, y0, zq, classe, controlli, len(elementi),
                vuote, clc_dir, dem_dir)


if __name__ == "__main__":
    ter = [f"terreno/fulda/{n}" for n in ("quote.ter", "suolo.ter", "terreno.toml")]
    sys.exit(guardia.esegui(__doc__, ter, fai, lenti=dict.fromkeys(ter, "circa 6 minuti, e serve la rete (--scarica)"),
                            irripetibili={ter[2]: "porta la data in cui si fa"}, rete=True))
