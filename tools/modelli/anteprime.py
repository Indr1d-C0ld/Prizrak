"""Anteprime dei modelli e dei siti in tavole/modelli/, con la palette «12» e la luce delle tavole.

Si disegnano i file TOML, cioè quello che legge il motore: facce piatte, luce per faccia come nella tavola del Prizrak
(ambiente 8, diffusa 22, lampo speculare), ombre portate sul prato. Le facce rivolte altrove si scartano: una normale
girata farebbe un buco visibile. Sotto, due viste tecniche in stile cianografia con gli spigoli dove cambia faccia.

Uso, dalla radice del progetto:
  python3 -I tools/modelli/anteprime.py                     disegna solo quelle che mancano: chi c'è già resta com'è
  python3 -I tools/modelli/anteprime.py --rifai NOME ...    rifà quelle (prizrak, sito_batteria_ihawk …)
  python3 -I tools/modelli/anteprime.py --uscita CARTELLA   le disegna tutte in un'altra cartella
"""
import argparse
import math
import os
import sys
import tomllib

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "stile"))

import caratteri  # noqa: E402
import palette as P  # noqa: E402
import prizrak_modello as PM  # noqa: E402
import raster3d  # noqa: E402
from tela import BAYER4, Tela  # noqa: E402

AZ_SOLE, EL_SOLE = 205.0, 30.0
AMB, DIF = 8.0, 22.0


def sole():
    az, el = math.radians(AZ_SOLE), math.radians(EL_SOLE)
    return np.array([math.sin(az) * math.cos(el), math.cos(az) * math.cos(el), math.sin(el)])


def carica(percorso):
    with open(percorso, "rb") as fh:
        return tomllib.load(fh)


def _base(mat):
    rampa, g = mat
    return (int(g), True) if rampa == "fisso" else (P.indice(rampa, int(g)), False)


def posa(t, angoli=None):
    """Vertici col modello in posa: per ogni vertice prima le parti interne, poi quelle che le contengono."""
    V = np.array(t["geometria"]["vertici"], float)
    F = t["geometria"]["facce"]
    parti = sorted(enumerate(t.get("parti", [])), key=lambda kp: kp[1]["facce"][1] - kp[1]["facce"][0])
    angoli = angoli or {}
    for _, pt in parti:
        ang = math.radians(angoli.get(pt["nome"], 0.0))
        if not ang:
            continue
        a = np.array(pt["asse"], float)
        o = np.array(pt["perno"], float)
        idx = sorted({k for i in range(pt["facce"][0], pt["facce"][1] + 1) for k in F[i]})
        v = V[idx] - o
        c, s = math.cos(ang), math.sin(ang)
        V[idx] = o + v * c + np.cross(a, v) * s + np.outer(v @ a, a) * (1 - c)
    return V


def triangoli_mondo(t, pos=(0.0, 0.0, 0.0), prua=0.0, angoli=None):
    """Triangoli nel mondo (x est, y nord, z su), con base del colore, fisso sì o no e la normale uscente."""
    V = PM.ruota(posa(t, angoli), 0.0, 0.0, prua) + np.asarray(pos, float)
    mats = t["materiali"]
    tri, base, fisso, faccia = [], [], [], []
    for i, (f, m) in enumerate(zip(t["geometria"]["facce"], t["geometria"]["materiali_facce"])):
        b, fx = _base(mats[m])
        for k in range(1, len(f) - 1):
            tri.append((V[f[0]], V[f[k]], V[f[k + 1]]))
            base.append(b)
            fisso.append(fx)
            faccia.append(i)
    tri = np.array(tri)
    # la terna del modello è sinistrorsa: nel mondo la normale uscente è l'opposto del prodotto vettoriale
    n = -np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    return dict(tri=tri, base=np.array(base), fisso=np.array(fisso), n=n, faccia=np.array(faccia))


def unisci(scene):
    out = {k: np.concatenate([s[k] for s in scene]) for k in ("tri", "base", "fisso", "n")}
    off, facce = 0, []
    for s in scene:
        facce.append(s["faccia"] + off)
        off += s["faccia"].max() + 1
    out["faccia"] = np.concatenate(facce)
    return out


def _cielo(w, h, orizzonte):
    ys, xs = np.mgrid[0:h, 0:w]
    f = np.clip(ys / max(orizzonte, 1) * 15, 0, 15)
    k = np.minimum(f.astype(int), 14)
    return np.where(BAYER4[ys % 4, xs % 4] < (f - k) * 16, P.CIELO + k + 1, P.CIELO + k).astype(np.uint8)


def camera_verso(punto, az, el, dist, w, h, f):
    """Camera a distanza `dist` dal punto, guardando verso di esso da azimut `az` (da dove sta) ed elevazione `el`."""
    a, e = math.radians(az), math.radians(el)
    dirc = np.array([math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e)])
    pos = np.asarray(punto, float) + dist * dirc
    return raster3d.Camera(*pos, (az + 180) % 360, -el, w, h, f)


def rendi(cam, scena, luce, prato=None, ombre=True):
    """Immagine (h, w) a indici e numero della faccia per pixel (−1 = vuoto)."""
    s = sole()
    tri, n = scena["tri"], scena["n"]
    verso = cam.pos - tri.mean(1)
    vis = np.sum(n * verso, axis=1) > 0
    lv = AMB + DIF * np.clip(n @ s, 0, 1)
    h = s + verso / np.linalg.norm(verso, axis=1, keepdims=True)
    h /= np.linalg.norm(h, axis=1, keepdims=True)
    lv += 5 * (np.sum(n * h, axis=1) > 0.985)
    liv = np.clip(np.round(lv), 0, 31).astype(int)
    col = scena["base"] if luce is None else np.where(scena["fisso"], scena["base"], luce[liv, scena["base"]])
    T = [tri[vis]]
    C = [col[vis]]
    ID = [scena["faccia"][vis]]
    if prato is not None and ombre:
        # ombre portate appena sopra il prato, nello stesso z-buffer del modello
        z0 = 0.03
        ps = tri - s[None, None, :] * ((tri[:, :, 2:3] - z0) / s[2])
        ps[:, :, 2] = z0
        area = np.linalg.norm(np.cross(ps[:, 1] - ps[:, 0], ps[:, 2] - ps[:, 0]), axis=1)
        ok = area > 1e-6
        T.append(ps[ok])
        C.append(np.full(ok.sum(), luce[int(AMB) - 1, prato]))
        ID.append(np.full(ok.sum(), -2))
    T, C, ID = np.concatenate(T), np.concatenate(C), np.concatenate(ID)
    pts = T.reshape(-1, 3)
    sx, sy, fw = cam.proietta(pts)
    idx = np.arange(len(pts)).reshape(-1, 3)
    img = np.zeros((cam.a, cam.l), np.uint8)
    if prato is not None:
        # sfondo: il prato dove il raggio scende, il cielo dove sale (il prato è dietro a tutto)
        ys, xs = np.mgrid[0:cam.a, 0:cam.l]
        dz = cam.f * cam.avanti[2] + (xs + 0.5 - cam.cx) * cam.destra[2] - (ys + 0.5 - cam.cy) * cam.su[2]
        orizzonte = np.argmax(dz < 0, axis=0).min() if (dz < 0).any() else cam.a
        img[:] = np.where(dz < 0, luce[int(round(AMB + DIF * s[2])), prato], _cielo(cam.l, cam.a, orizzonte))
    fid = np.full(cam.a * cam.l, -1)
    pix, trs, _ = raster3d.frammenti(cam, sx, sy, fw, idx, {}, vicino=0.3)
    img.ravel()[pix] = C[trs]
    fid[pix] = ID[trs]
    return img, fid.reshape(cam.a, cam.l)


def spigoli(fid):
    """Pixel dove cambia faccia (verso destra o verso il basso), per le viste tecniche."""
    e = np.zeros(fid.shape, bool)
    e[:, :-1] |= fid[:, :-1] != fid[:, 1:]
    e[:-1, :] |= fid[:-1, :] != fid[1:, :]
    return e & ((fid >= 0) | np.roll(fid >= 0, -1, 1) | np.roll(fid >= 0, -1, 0))


def vista_tecnica(t, scena, x0, y0, w, h, az, el, scala, T):
    """Vista quasi ortografica (camera lontana) col riempimento a tre toni e gli spigoli."""
    c = scena["tri"].reshape(-1, 3)
    centro = (c.min(0) + c.max(0)) / 2
    cam = camera_verso(centro, az, el, 3000.0, w, h, scala * 3000.0)
    tri, n = scena["tri"], scena["n"]
    vis = np.sum(n * (cam.pos - tri.mean(1)), axis=1) > 0
    lum = np.abs(n @ np.array([-0.4, 0.3, 0.86]))
    toni = np.array([int(T[5, 6]), int(T[5, 7]), int(T[5, 8])])
    sotto = dict(tri=tri[vis], base=toni[np.clip((lum[vis] * 3).astype(int), 0, 2)], fisso=np.ones(vis.sum(), bool),
                 n=n[vis], faccia=scena["faccia"][vis])
    img, fid = rendi(cam, sotto, None, prato=None)
    return img, fid, cam


SOSTITUTI = {"~": "circa ", "½": " 1/2", "·": "-", "§": "par. ", "×": "x", "°": " gradi", "²": "2"}


def pulisci(car, testo):
    """Sostituisce i segni che il carattere non ha."""
    return "".join(c if c in car.glifi or c == " " else SOSTITUTI.get(c, "?") for c in testo)


def scrivi(car, tela, x, y, testo, colore, **kw):
    car.disegna(tela, x, y, pulisci(car, testo), colore, **kw)


def _testo_lungo(car, testo, larghezza):
    righe, riga = [], ""
    for p in pulisci(car, testo).split():
        prova = (riga + " " + p).strip()
        if car.misura(prova) > larghezza and riga:
            righe.append(riga)
            riga = p
        else:
            riga = prova
    return righe + [riga] if riga else righe


POSE = {"an_mpq50_par": {"antenna": 35}, "an_mpq55_cwar": {"antenna": 35}, "an_mpq57_hpi": {"brandeggio": 25},
        "m192_lanciatore": {"brandeggio": 20, "elevazione": 30}, "an_tps43e": {"antenna": 30},
        "prizrak": {"porta_baia_sx_esterna": 90, "porta_baia_sx_interna": 90, "porta_baia_dx_interna": 90,
                    "porta_baia_dx_esterna": 90, "torretta": 90, "elevone_sx": 10, "elevone_dx": -10}}
# chi vola si disegna sollevato dal prato (metri) e visto da sotto (azimut ed elevazione della camera)
SOLLEVA = {"prizrak": 9.0, "kab500l": 2.0, "mim23b": 2.0}
CAMERE = {"prizrak": (145.0, -9.0)}
DIDASCALIE = {"velivolo": "BAIE APERTE - TORRETTA FUORI - VERNICI DELLE TAVOLE - PALETTE «12»",
              "arma": "VERNICI DELLE TAVOLE - PALETTE «12»"}


def tavola_modello(nome, t, f):
    pal = P.costruisci("giorno")
    luce = P.colormap_luce(pal)
    T = P.tab()
    tela = Tela(sfondo=P.NERI + 1)
    b7, fos = f["gost_b7"], f["fosforo_5x7"]
    prato = P.indice("prato", 7)
    W, H = 640, 300
    scena = triangoli_mondo(t, pos=(0.0, 0.0, SOLLEVA.get(nome, 2.0 if t["categoria"] == "arma" else 0.0)), prua=120.0, angoli=POSE.get(nome))
    pts = scena["tri"].reshape(-1, 3)
    centro = (pts.min(0) + pts.max(0)) / 2
    raggio = np.linalg.norm(pts.max(0) - pts.min(0)) / 2
    az_el = CAMERE.get(nome, (160.0, 12.0))
    cam = camera_verso(centro, *az_el, raggio * 3.0, W, H, 540.0)
    # torri e camini: più alti del quadro alla distanza solita, allora si arretra finché ci stanno
    meta_quadro = np.abs((pts - centro) @ cam.su).max()
    if meta_quadro * 540.0 / (raggio * 3.0) > H / 2 - 14:
        cam = camera_verso(centro, *az_el, meta_quadro * 540.0 / (H / 2 - 14), W, H, 540.0)
    img, _ = rendi(cam, scena, luce, prato=prato)
    tela.pix[0:H, :] = img
    scrivi(fos, tela, 8, 8, t["nome"].upper(), P.HUD + 6)
    scrivi(fos, tela, 632, 8, f"{len(t['geometria']['facce'])} FACCE", P.HUD + 6, allinea="destra")
    scrivi(fos, tela, 8, H - 14, DIDASCALIE.get(t["categoria"], "VERDE NATO A TRE COLORI - ANTENNE GRIGIE - PALETTE «12»"),
           P.HUD + 6)

    FONDO, LINEA, TENUE = int(T[5, 3]), int(T[5, 15]), int(T[5, 10])
    tela.riempi(0, H, 640, 480 - H, FONDO)
    dim = t["dimensioni_m"]
    scena0 = triangoli_mondo(t, prua=0.0)
    # i mezzi lunghi e stretti in volo hanno la pianta col muso a destra, come il fianco
    az_pianta = 90.0 if t["categoria"] in ("velivolo", "arma") else 180.0
    for k, (titolo, az, el, x0) in enumerate((("FIANCO", 90.0, 0.0, 6), ("PIANTA", az_pianta, 89.9, 216))):
        w, h = 204, 150
        larg = dim[0] if k == 0 else max(dim[0], 0.1)
        alt = dim[2] if k == 0 else dim[1]
        scala = min((w - 12) / larg, (h - 14) / alt)
        img, fid, _ = vista_tecnica(t, scena0, x0, H + 22, w, h, az, el, scala, T)
        reg = tela.pix[H + 22:H + 22 + h, x0:x0 + w]
        pieno = fid >= 0
        reg[pieno] = img[pieno]
        reg[spigoli(fid)] = LINEA
        tela.cornice(x0 - 1, H + 21, w + 2, h + 2, TENUE)
        scrivi(b7, tela, x0, H + 8, f"{titolo} · 1 M = {scala:.0f} PX", LINEA)
    x = 428
    righe = [t["nome"].upper(), f"CATEGORIA {t['categoria'].upper()}",
             f"{len(t['geometria']['facce'])} FACCE · {len(t['geometria']['vertici'])} VERTICI",
             f"{dim[0]:.2f} × {dim[1]:.2f} × {dim[2]:.2f} M"]
    for pt in t.get("parti", []):
        g = pt["giri_min"]
        righe.append(f"PARTE {pt['nome'].upper()}: " + (f"{g:g} GIRI/MIN" if g else "COMANDATA"))
    y = H + 8
    for i, r in enumerate(righe):
        scrivi(b7, tela, x, y, r, LINEA if i == 0 else TENUE)
        y += 11
    y += 4
    for fonte in t["fonti"][:4]:
        for r in _testo_lungo(b7, fonte, 636 - x):
            if y > 470:
                break
            scrivi(b7, tela, x, y, r, TENUE)
            y += 10
    return tela, pal


SIGLE = {"par": "PAR", "cwar": "CW", "hpi": "HPI", "lanciatore": "L", "bcc": "BCC", "generatore": "G", "camion": "M35",
         "tps43e": "TPS-43E"}


def tavola_sito(nome, s, modelli, f, dist, elev, focale, scala_pianta):
    pal = P.costruisci("giorno")
    luce = P.colormap_luce(pal)
    T = P.tab()
    tela = Tela(sfondo=P.NERI + 1)
    b7, fos = f["gost_b7"], f["fosforo_5x7"]
    W, H = 640, 300
    scene, nfacce = [], 0
    for e in s["elementi"]:
        t = modelli[e["modello"]]
        ang = {"m192_lanciatore": {"elevazione": 25}}.get(e["modello"], {})
        if e["modello"] in ("an_mpq50_par", "an_mpq55_cwar"):
            ang = {"antenna": 70}
        scene.append(triangoli_mondo(t, (e["x"], e["y"], 0.0), e["prua"], ang))
        nfacce += len(t["geometria"]["facce"])
    scena = unisci(scene)
    pos = np.array([(e["x"], e["y"]) for e in s["elementi"]], float)
    mira = ((pos.min(0) + pos.max(0)) / 2).tolist() + [0.0]
    cam = camera_verso(mira, s["prua_minaccia"] + 180.0, elev, dist, W, H, focale)
    img, _ = rendi(cam, scena, luce, prato=P.indice("prato", 7))
    tela.pix[0:H, :] = img
    scrivi(fos, tela, 8, 8, s["nome"].upper(), P.HUD + 6)
    scrivi(fos, tela, 632, 20, f"{len(s['elementi'])} ELEMENTI - {nfacce} FACCE", P.HUD + 6, allinea="destra")
    scrivi(fos, tela, 8, H - 14, "PIANTA STIMA - VISTA DA DIETRO, LUNGO L'ASSE DELLA MINACCIA", P.HUD + 6)

    FONDO, RET, LINEA, TENUE = int(T[5, 3]), int(T[5, 5]), int(T[5, 15]), int(T[5, 10])
    EVID = P.spia(P.GIALLO, P.ACCESO)
    tela.riempi(0, H, 640, 480 - H, FONDO)
    cx, cy = 200, H + 92
    mezzo = s["dimensioni_m"][0] / 2 * scala_pianta
    for k in range(-3, 4):
        q = k * 50 * scala_pianta
        if abs(q) <= mezzo:
            tela.tratteggio(cx + q, cy - mezzo, cx + q, cy + mezzo, RET, 1, 3)
            tela.tratteggio(cx - mezzo, cy + q, cx + mezzo, cy + q, RET, 1, 3)
    tela.cornice(int(cx - mezzo), int(cy - mezzo), int(2 * mezzo) + 1, int(2 * mezzo) + 1, TENUE)
    for e in s["elementi"]:
        t = modelli[e["modello"]]
        l, w = t["dimensioni_m"][0], t["dimensioni_m"][1]
        p = math.radians(e["prua"])
        av, de = np.array([math.sin(p), math.cos(p)]), np.array([math.cos(p), -math.sin(p)])
        c = np.array([e["x"], e["y"]])
        ang = [c + sa * l / 2 * av + sb * w / 2 * de for sa, sb in ((1, 1), (1, -1), (-1, -1), (-1, 1))]
        pts = [(cx + q[0] * scala_pianta, cy - q[1] * scala_pianta) for q in ang]
        col = TENUE if e["ruolo"] == "terrapieno" else LINEA
        tela.spezzata(pts + [pts[0]], col)
        if e["ruolo"] in SIGLE and e["ruolo"] != "camion":
            sig = SIGLE[e["ruolo"]]
            if e["ruolo"] in ("lanciatore", "hpi"):
                sig = e["nome"].split()[-1] if e["ruolo"] == "lanciatore" else "HPI " + e["nome"].split()[-1]
            scrivi(b7, tela, int(cx + c[0] * scala_pianta) + 4, int(cy - c[1] * scala_pianta) - 3, sig,
                       EVID if e["ruolo"] in ("hpi", "par", "cwar") else LINEA)
    a = math.radians(s["prua_minaccia"])
    p0 = (cx + math.sin(a) * mezzo * 0.55, cy - math.cos(a) * mezzo * 0.55)
    p1 = (cx + math.sin(a) * mezzo * 0.95, cy - math.cos(a) * mezzo * 0.95)
    tela.linea(*p0, *p1, EVID)
    scrivi(b7, tela, int(p1[0]) + 4, int(p1[1]) - 8, "MINACCIA", EVID)
    tela.linea(cx - mezzo, cy + mezzo + 8, cx - mezzo + 50 * scala_pianta, cy + mezzo + 8, LINEA)
    scrivi(b7, tela, int(cx - mezzo + 50 * scala_pianta) + 4, int(cy + mezzo) + 4, "50 M · NORD IN ALTO", LINEA)
    x, y = 420, H + 8
    scrivi(b7, tela, x, y, "PIANTA DEL SITO (STIMA)", LINEA)
    y += 14
    conta = {}
    for e in s["elementi"]:
        conta[e["ruolo"]] = conta.get(e["ruolo"], 0) + 1
    for r, n in conta.items():
        scrivi(b7, tela, x, y, f"{n} × {r.upper()}", TENUE)
        y += 10
    y += 4
    for fonte in s["fonti"][:5]:
        for r in _testo_lungo(b7, fonte, 636 - x):
            if y > 470:
                break
            scrivi(b7, tela, x, y, r, TENUE)
            y += 10
    return tela, pal


def genera(radice, out, rifai=()):
    """Le anteprime che in `out` mancano, più quelle nominate in `rifai`. Ritorna il codice d'uscita."""
    cm, cs = os.path.join(radice, "data", "modelli"), os.path.join(radice, "data", "siti")
    modelli = {n[:-5]: carica(os.path.join(cm, n)) for n in sorted(os.listdir(cm)) if n.endswith(".toml")}
    f = caratteri.tutti()
    sito = lambda n, **kw: lambda: tavola_sito(n, carica(os.path.join(cs, n + ".toml")), modelli, f, **kw)
    tavole = {n: (lambda n=n, t=t: tavola_modello(n, t, f)) for n, t in modelli.items()}
    tavole["sito_batteria_ihawk"] = sito("batteria_ihawk", dist=175.0, elev=16.0, focale=470.0, scala_pianta=0.55)
    tavole["sito_radar_tps43e"] = sito("radar_tps43e", dist=80.0, elev=22.0, focale=600.0, scala_pianta=1.35)
    no = [n for n in rifai if n not in tavole]
    if no:
        print("nome sconosciuto: " + ", ".join(no) + ". Niente disegnato")
        return 2
    da_fare = rifai or [n for n in tavole if not os.path.exists(os.path.join(out, n + ".png"))]
    os.makedirs(os.path.join(out, "anteprime_2x"), exist_ok=True)
    for n in da_fare:
        tela, pal = tavole[n]()
        tela.salva(os.path.join(out, n + ".png"), pal, os.path.join(out, "anteprime_2x", n + ".png"))
        print("scritta " + os.path.join(out, n + ".png"))
    print(f"disegnate {len(da_fare)} anteprime; {len(tavole) - len(da_fare)} lasciate com'erano")
    return 0


if __name__ == "__main__":
    RADICE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--rifai", nargs="+", default=[], metavar="NOME")
    p.add_argument("--uscita", metavar="CARTELLA", default=os.path.join(RADICE, "tavole", "modelli"))
    o = p.parse_args()
    sys.exit(genera(RADICE, o.uscita, o.rifai))
