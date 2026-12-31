"""Rifà data/luoghi/luoghi.toml dal catalogo, e controlla ogni posizione coi poligoni CORINE 1990 di data/grezzi.

Uso, dalla radice del progetto:
  python3 -I tools/luoghi/costruisci.py                                  lo rifà e lo confronta (mezzo minuto); non scrive
  python3 -I tools/luoghi/costruisci.py --scrivi luoghi/luoghi.toml      lo scrive in data/
  python3 -I tools/luoghi/costruisci.py --uscita CARTELLA                lo scrive altrove

Le città devono cadere vicino a un abitato (111, 112), gli aeroporti su un poligono 124, da cui si prende anche la direzione e la lunghezza della pista,
che è una stima: il lato lungo del poligono. Le centrali si cercano vicino a un'area industriale (121) e, se non c'è, lo dice: le coordinate restano quelle
del catalogo. Esce con codice 1 se una voce è fuori dal teatro o un nome si ripete.
"""
import glob
import json
import math
import os
import sys
import tomllib

import numpy as np

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
sys.path.insert(0, QUI)
sys.path.insert(0, os.path.join(RADICE, "tools", "terreno"))
sys.path.append(os.path.dirname(QUI))

import catalogo as C      # noqa: E402
import guardia            # noqa: E402
import luoghi as T        # noqa: E402

KM_LAT = 111.195


def poligoni():
    per_codice = {"124": [], "121": [], "111": [], "112": []}
    for f in sorted(glob.glob(os.path.join(RADICE, "data", "grezzi", "clc1990_teatro", "*.json"))):
        with open(f, encoding="utf-8") as h:
            d = json.load(h)
        for e in d.get("features", []):
            c = e["attributes"]["code_90"]
            if c in per_codice:
                a = np.asarray(e["geometry"]["rings"][0], float)
                per_codice[c].append(a[:, ::-1])    # lat, lon
    return per_codice


def distanza_km(lat, lon, lista):
    k = math.cos(math.radians(lat))
    meglio, chi = 1e9, None
    for p in lista:
        if abs(p[:, 0].mean() - lat) > 0.3:
            continue
        d = np.hypot((p[:, 0] - lat) * KM_LAT, (p[:, 1] - lon) * KM_LAT * k).min()
        la0, la1, lo0, lo1 = p[:, 0].min(), p[:, 0].max(), p[:, 1].min(), p[:, 1].max()
        if la0 <= lat <= la1 and lo0 <= lon <= lo1:
            d = 0.0
        if d < meglio:
            meglio, chi = d, p
    return meglio, chi


def asse_pista(p, lat):
    """Il lato lungo del poligono: gradi dal nord e lunghezza in metri, dalla massima estensione lungo l'asse principale."""
    k = math.cos(math.radians(lat))
    xy = np.column_stack(((p[:, 1] - p[:, 1].mean()) * KM_LAT * k * 1000, (p[:, 0] - p[:, 0].mean()) * KM_LAT * 1000))
    _, _, v = np.linalg.svd(xy, full_matrices=False)
    u = v[0]
    s = xy @ u
    return math.degrees(math.atan2(u[0], u[1])) % 180.0, float(s.max() - s.min())


def segno(v):
    """Il segno sulla carta (docs/ricerca/20_simbologia_della_carta.md), da tipo, nome e uso; le voci non dicono altro."""
    n, u = v["nome"].lower(), v.get("uso", "").lower()
    if v.get("segno"):
        return v["segno"]
    if v["tipo"] == "centrale":
        return "atomica" if v.get("combustibile") == "nucleare" else "centrale"
    if v["tipo"] == "radar":
        return "ascolto" if "ascolto" in u and "radar" not in u else "radar"
    if v["tipo"] == "sam":
        # FRR: Fla-Raketen-Regiment, il reggimento della RDT (dossier 32 §2.4)
        return "sam_comando" if "reggimento" in n or "brigata" in n or n.startswith("frr-") else "sam"
    if v["tipo"] != "base":
        return v["tipo"]
    if any(k in n for k in ("pershing", "glcm", "brigata missili")):
        return "missili"
    if "deposito" in n:
        return "deposito"
    if "poligono" in n:
        return "poligono"
    if "point alpha" in n:
        return "posto"
    for chiave, s in (("armata", "arm"), ("distretto", "arm"), ("corpo", "crp"), ("divisione", "div"), ("brigata", "brg"), ("reggimento", "rgt"),
                      ("battaglione", "btg"), ("squadrone", "btg")):
        if chiave in n:
            return s
    return "caserma"


def ponti_sulle_colonne():
    """Dove la strada di una colonna passa un grande fiume c'è un ponte: lo dice il tracciato, non un elenco di ponti del 1986 [B]."""
    pc = os.path.join(RADICE, "data", "scenari", "colonne_fulda.toml")
    pr = os.path.join(RADICE, "data", "carta", "rete.toml")
    if not (os.path.exists(pc) and os.path.exists(pr)):
        return []
    with open(pc, "rb") as f:
        colonne = tomllib.load(f)["colonna"]
    with open(pr, "rb") as f:
        fiumi = [l["punti"] for l in tomllib.load(f)["linea"] if l["genere"] == "fiumi"]
    k = math.cos(math.radians(50.6))
    def taglia(a, b, c, d):
        rx, ry, sx, sy = (b[1] - a[1]) * k, b[0] - a[0], (d[1] - c[1]) * k, d[0] - c[0]
        den = rx * sy - ry * sx
        if abs(den) < 1e-12:
            return None
        qx, qy = (c[1] - a[1]) * k, c[0] - a[0]
        t, u = (qx * sy - qy * sx) / den, (qx * ry - qy * rx) / den
        return (a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])) if 0 <= t <= 1 and 0 <= u <= 1 else None
    tratti = []
    for fi in fiumi:
        pts = [(fi[i], fi[i + 1]) for i in range(0, len(fi) - 1, 2)]
        tratti += list(zip(pts, pts[1:]))
    with open(os.path.join(RADICE, "data", "luoghi", "luoghi.toml"), "rb") as f:
        citta = [(v["nome"], v["lat"], v["lon"], v["fazione"]) for v in tomllib.load(f)["luogo"] if v["tipo"] == "citta"]
    trovati = []
    for c in colonne:
        p = c["punti"]
        pts = [(p[i], p[i + 1]) for i in range(0, len(p) - 1, 2)]
        for a, b in zip(pts, pts[1:]):
            for fa, fb in tratti:
                if max(fa[0], fb[0]) < min(a[0], b[0]) or min(fa[0], fb[0]) > max(a[0], b[0]) or max(fa[1], fb[1]) < min(a[1], b[1]) or min(fa[1], fb[1]) > max(a[1], b[1]):
                    continue
                q = taglia(a, b, fa, fb)
                if q and all(math.hypot((q[0] - r[0]) * 111.2, (q[1] - r[1]) * 111.2 * k) > 1.5 for r, _ in trovati):
                    trovati.append((q, math.degrees(math.atan2((b[1] - a[1]) * k, b[0] - a[0])) % 360.0))
    voci, usati = [], {}
    for (la, lo), prua in trovati:
        ci = min(citta, key=lambda v: (v[1] - la) ** 2 + ((v[2] - lo) * k) ** 2)
        usati[ci[0]] = usati.get(ci[0], 0) + 1
        nome = f"Ponte presso {ci[0]}" + (f" {usati[ci[0]]}" if usati[ci[0]] > 1 else "")
        voci.append(dict(nome=nome, tipo="base", lat=round(la, 5), lon=round(lo, 5), rango=3, fazione="nato" if ci[3].endswith("rft") else "patto", uso="ponte sulla strada delle colonne",
                         conf="B", fonte="incrocio strada-fiume, tracciato OSM", pianta="ponte", segno="ponte", prua=round(prua, 1)))
    return voci


class Cifre(str):
    """Un numero scritto com'è nel catalogo, cifra per cifra (50.810 e non 50.81): nel file va senza virgolette."""


def stringa(s):
    return '"' + s.replace('"', "'") + '"'


def valore(x):
    if isinstance(x, Cifre):
        return str(x)
    return stringa(x) if isinstance(x, str) else x


def fai(cartella, nomi, _):
    pg = poligoni()
    usciti, voci, avvisi = [], [], []
    dentro = lambda la, lo: T.LAT_S <= la <= T.LAT_N and T.LON_O <= lo <= T.LON_E
    for testo, stato, fazione in ((C.CITTA_RFT, "RFT", "civile_rft"), (C.CITTA_RDT, "RDT", "civile_rdt")):
        for riga in testo.strip().splitlines():
            *nome, la, lo, r = riga.split()
            nome, la, lo, r = " ".join(nome), float(la), float(lo), int(r)
            d, _ = distanza_km(la, lo, pg["111"] + pg["112"])
            if d > 2.0:
                avvisi.append(f"città {nome}: abitato a {d:.1f} km")
            voci.append(dict(nome=nome, tipo="citta", lat=la, lon=lo, rango=r, stato=stato, fazione=fazione, conf="M", fonte=C.F_CITTA))
    for nome, la, lo, faz, uso, r, pista, conf, fonte in C.AEROPORTI:
        d, p = distanza_km(la, lo, pg["124"])
        v = dict(nome=nome, tipo="aeroporto", lat=la, lon=lo, rango=r, fazione=faz, uso=uso, conf=conf, fonte=fonte)
        if d > 1.5:
            avvisi.append(f"aeroporto {nome}: poligono 124 a {d:.1f} km")
        if pista:
            prua, lung = asse_pista(p, la)
            v["pista_prua"], v["pista_m"] = round(prua, 1), round(min(max(lung * 0.85, 800.0), 4000.0), -1)
            if nome in C.PISTE_NOTE:
                v["pista_prua"], v["pista_m"] = C.PISTE_NOTE[nome]
        voci.append(v)
    # 0.88.1 (D63): la Sosna, che dal nodo 57 stava solo nel file scritto a mano. Il segno prima della pista, com'era nel file
    for nome, la, lo, faz, uso, r, conf, fonte, prua, lung in C.BASI_DEL_PROGETTO:
        voci.append(dict(nome=nome, tipo="aeroporto", lat=Cifre(la), lon=Cifre(lo), rango=r, fazione=faz, uso=uso, conf=conf, fonte=fonte, segno="aeroporto",
                         pista_prua=prua, pista_m=lung))
    for nome, la, lo, faz, uso, r, _, conf, fonte in C.AEROPORTI_SENZA_POLIGONO:
        voci.append(dict(nome=nome, tipo="aeroporto", lat=la, lon=lo, rango=r, fazione=faz, uso=uso, conf=conf, fonte=fonte))
    lontane = 0
    for nome, la, lo, tipo, faz, mw, da, a, r, conf, fonte, pianta in C.CENTRALI:
        d, _ = distanza_km(la, lo, pg["121"])
        if d > 2.5:
            lontane += 1
            avvisi.append(f"centrale {nome}: area industriale a {d:.1f} km")
        v = dict(nome=nome, tipo="centrale", lat=la, lon=lo, rango=r, fazione=faz, combustibile=tipo, conf=conf, fonte=fonte, pianta=pianta)
        if mw:
            v["mw"] = mw
        if da:
            v["in_rete"] = da
        if a:
            v["chiusa"] = a
        voci.append(v)
    # la rete a 220 e 380 kV (tools/carta/rete_elettrica.py): ogni sottostazione è un luogo, con la sua pianta
    pr = os.path.join(RADICE, "data", "carta", "rete_elettrica.toml")
    if os.path.exists(pr):
        with open(pr, "rb") as f:
            for n in tomllib.load(f).get("nodo", []):
                voci.append(dict(nome=n["nome"], tipo="centrale", lat=n["lat"], lon=n["lon"], rango=3, fazione="nato" if n["lato"].endswith("rft") else "patto",
                                 uso=f"sottostazione {n['kv']} kV", conf="M", fonte="OpenStreetMap, di oggi; 1986 approssimato", pianta="sottostazione", segno="sottostazione"))
    voci.extend(ponti_sulle_colonne())
    for tipo, lista in (("base", C.BASI), ("radar", C.RADAR), ("sam", C.SAM)):
        for nome, la, lo, faz, uso, r, conf, fonte, pianta in lista:
            v = dict(nome=nome, tipo=tipo, lat=la, lon=lo, rango=r, fazione=faz, uso=uso, conf=conf, fonte=fonte)
            if pianta:
                v["pianta"] = pianta
            voci.append(v)
    for v in voci:
        v["segno"] = segno(v)
    nomi = {}
    errori = []
    for v in voci:
        if not dentro(float(v["lat"]), float(v["lon"])):
            errori.append(f"fuori dal teatro: {v['nome']} {v['lat']} {v['lon']}")
        k = (v["tipo"], v["nome"])
        if k in nomi:
            errori.append(f"ripetuto: {k}")
        nomi[k] = True
    r = ["# generato da tools/luoghi/costruisci.py dal catalogo: non modificare a mano. Fonti e confidenza voce per voce; formato in tools/luoghi/README.md", ""]
    for nome, el in sorted(C.PIANTE.items()):
        r += [f"[piante.{nome}]", "elementi = [" + ", ".join(f'{{ modello = "{m}", x = {x}, y = {y} }}' for m, x, y in el) + "]", ""]
    for v in voci:
        r.append("[[luogo]]")
        for k, x in v.items():
            r.append(f"{k} = {valore(x)}")
        r.append("")
    for nome, la, lo, genere, rango in C.TOPONIMI:
        if not dentro(la, lo):
            errori.append(f"fuori dal teatro: {nome}")
        r += ["[[toponimo]]", f"nome = {stringa(nome)}", f"lat = {la}", f"lon = {lo}", f'genere = "{genere}"', f"rango = {rango}", f"fonte = {stringa(C.F_GEO)}", ""]
    os.makedirs(os.path.join(cartella, "luoghi"), exist_ok=True)
    with open(os.path.join(cartella, "luoghi", "luoghi.toml"), "w", encoding="utf-8") as f:
        f.write("\n".join(r))
    conti = {t: sum(v["tipo"] == t for v in voci) for t in ("citta", "aeroporto", "centrale", "base", "radar", "sam")}
    print(f"{len(voci)} voci: {conti}; piste: {sum('pista_m' in v for v in voci)}")
    print("confidenza:", {c: sum(v['conf'] == c for v in voci) for c in "AMB"})
    for a in avvisi:
        print("  da controllare:", a)
    for e in errori:
        print("  ERRORE:", e)
    if errori:
        sys.exit("il catalogo ha errori: niente scritto in data/")


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["luoghi/luoghi.toml"], fai, grezzi=["grezzi/clc1990_teatro"]))
