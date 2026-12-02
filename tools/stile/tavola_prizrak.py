"""Il Prizrak T-6S nello stile del motore: in volo sulla Rhön, i dettagli, e la tavola tecnica a tre viste.

Rasterizzatore a triangoli delle tavole, facce piatte (le sfaccettature si devono vedere), palette con le rampe di
vernici (disposizione «12», proposta del dossier 14). Dati dai dossier 01 §7 e 09 §5.
"""
import math

import numpy as np

import palette as P
import prizrak_modello as PM
import raster3d
import tavola5_terreno as T5
from tela import BAYER4, Tela

MATERIALI = {  # vernice e gradino (0–15), oppure un indice fisso senza luce
    "pelle": ("grigio scuro", 14), "ventre": ("grigio-blu", 6), "vetro": ("grigio-blu", 3),
    "ugello": ("grigio chiaro", 6), "porta": ("grigio scuro", 14), "vano": ("grigio scuro", 2),
    "bomba": ("verde", 10), "missile": ("crema", 12), "torretta": ("grigio scuro", 8),
    "finestra": ("grigio-blu", 1), "presa": None, "scarico": None, "stella": None,
}
FISSI = {"presa": P.NERI, "scarico": P.NERI + 1, "stella": P.ROSSI + 2}


def _base(mat):
    if mat in FISSI:
        return FISSI[mat]
    nome, g = MATERIALI[mat]
    if P.LAYOUT == "12":
        return P.indice(nome, g)
    prestiti = {"grigio scuro": (7, -5), "grigio chiaro": (7, 4), "grigio-blu": (7, 0), "verde": (0, 0), "crema": (4, 2)}
    r, d = prestiti[nome]
    return int(P.tab()[r, int(np.clip(g + d, 0, 15))])


def disegna_aereo(out, cam, vw, tri, mats, luce, sole, amb=8.0, dif=22.0):
    """Disegna il modello (vertici già nel mondo) sopra l'immagine out, con facce piatte."""
    sx, sy, fw = cam.proietta(vw)
    a, b, c = vw[tri[:, 0]], vw[tri[:, 1]], vw[tri[:, 2]]
    n = np.cross(b - a, c - a)
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    verso = (cam.pos - (a + b + c) / 3)
    n *= np.sign(np.sum(n * verso, axis=1, keepdims=True) + 1e-12)       # luce sulla faccia che si vede
    lv = amb + dif * np.clip(n @ sole, 0, 1)
    h = sole + verso / np.linalg.norm(verso, axis=1, keepdims=True)
    h /= np.linalg.norm(h, axis=1, keepdims=True)
    lv += 5 * (np.sum(n * h, axis=1) > 0.985)                            # lampo speculare sulle facce allineate
    pix, trs, _ = raster3d.frammenti(cam, sx, sy, fw, tri, {}, vicino=0.5)
    basi = np.array([_base(m) for m in mats])
    fissi = np.array([m in FISSI for m in mats])
    liv = np.clip(np.round(lv), 0, 31).astype(int)
    idx = np.where(fissi[trs], basi[trs], luce[liv[trs], basi[trs]])
    out.ravel()[pix] = idx
    return pix


def _cielo(w, h, orizzonte):
    ys, xs = np.mgrid[0:h, 0:w]
    f = np.clip(ys / max(orizzonte, 1) * 15, 0, 15)
    k = np.minimum(f.astype(int), 14)
    return np.where(BAYER4[ys % 4, xs % 4] < (f - k) * 16, P.CIELO + k + 1, P.CIELO + k).astype(np.uint8)


def _camera_verso(punto, prua, beccheggio, dist, w, h, f):
    p, b = math.radians(prua), math.radians(beccheggio)
    avanti = np.array([math.sin(p) * math.cos(b), math.cos(p) * math.cos(b), math.sin(b)])
    pos = np.asarray(punto) - dist * avanti
    return raster3d.Camera(*pos, prua, beccheggio, w, h, f)


def disegna(f, cartella):
    pal = P.costruisci("giorno")
    luce = P.colormap_luce(pal)
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio = P.NERI + 7, P.NERI + 5
    b7, fos = f["gost_b7"], f["fosforo_5x7"]
    az, el = math.radians(205), math.radians(30)
    sole = np.array([math.sin(az) * math.cos(el), math.cos(az) * math.cos(el), math.sin(el)])

    # 1. in volo sulla Rhön: il terreno vero dietro, il Prizrak in virata verso la camera
    fondo, cam, _ = T5.render(cartella, "giorno", 640, 330, "texture", pal)
    m = PM.costruisci()
    v, tri, mats = m.triangoli()
    centro = cam.pos + 30 * cam.avanti - 3.5 * cam.su + 2.5 * cam.destra
    prua_cam = math.degrees(math.atan2(cam.avanti[0], cam.avanti[1]))
    vw = PM.ruota(v, beccheggio=4, rollio=-28, prua=prua_cam + 152) + centro
    disegna_aereo(fondo, cam, vw, tri, mats, luce, sole)
    t.pix[0:330, :] = fondo
    fos.disegna(t, 8, 8, "VISTA ESTERNA - INSEGUIMENTO", P.HUD + 6)
    fos.disegna(t, 632, 8, "T-6S «PRIZRAK» - RHÖN 1986", P.HUD + 6, allinea="destra")
    fos.disegna(t, 8, 316, "950 KM/H - 300 M - BAIE CHIUSE - TORRETTA DENTRO", P.HUD + 6)

    # 2. tre dettagli
    dettagli = [
        ("DA SOTTO: BAIE APERTE, TORRETTA FUORI",
         PM.costruisci(baie_aperte=True, torretta_fuori=True), dict(prua=200, beccheggio=62, dist=19)),
        ("DA DIETRO: UGELLI TONDI, CODA A CASTORO",
         PM.costruisci(), dict(prua=168, beccheggio=-14, dist=22)),
        ("DI FRONTE: 0,02–0,05 M² IN BANDA X",
         PM.costruisci(), dict(prua=0, beccheggio=-6, dist=24)),
    ]
    for i, (testo, mod, vista) in enumerate(dettagli):
        x0, y0, w, h = 4 + i * 212, 336, 208, 122
        img = _cielo(w, h, h * 0.75 if vista["beccheggio"] < 0 else h * 1.6)
        v2, tri2, mats2 = mod.triangoli()
        # il velivolo punta a nord; la camera gira attorno
        prua_v = 0.0
        vw2 = PM.ruota(v2, 0, 0, prua_v)
        dirc = vista["prua"]
        cam2 = _camera_verso((0, 0, 0), (dirc + 180) % 360 if dirc != 0 else 180, vista["beccheggio"], vista["dist"],
                             w, h, 210)
        disegna_aereo(img, cam2, vw2, tri2, mats2, luce, sole)
        t.pix[y0:y0 + h, x0:x0 + w] = img
        t.cornice(x0 - 1, y0 - 1, w + 2, h + 2, P.NERI + 3)
        b7.disegna(t, x0, y0 + h + 3, testo[:46], medio)
    b7.disegna(t, 632, 471, "MODELLO DI 300 FACCE · FACCE PIATTE · PALETTE A RAMPE DI VERNICI", P.NERI + 4, allinea="destra")
    return t, pal


def tecnica(f):
    """Tavola tecnica a tre viste, in stile cianografia, con i dati del dossier 01 §7 e 09 §5."""
    pal = P.costruisci("giorno")
    T = P.tab()
    FONDO, RETICOLO, LINEA, TENUE = int(T[5, 3]), int(T[5, 5]), int(T[5, 15]), int(T[5, 10])
    EVID = P.spia(P.GIALLO, P.ACCESO)
    t = Tela(sfondo=FONDO)
    for x in range(0, 640, 16):
        t.tratteggio(x, 28, x, 479, RETICOLO, 1, 3)
    for y in range(32, 480, 16):
        t.tratteggio(0, y, 639, y, RETICOLO, 1, 3)
    t.cornice(4, 4, 632, 472, LINEA)
    a14, b7 = f["gost_a14"], f["gost_b7"]
    a14.disegna(t, 14, 10, "T-6S «PRIZRAK» — TRE VISTE", LINEA)
    b7.disegna(t, 626, 14, "IZDELIYE T-6S · NATO «FATHOM» · DOSSIER 01 E 09", TENUE, allinea="destra")
    t.linea(6, 28, 633, 28, TENUE)

    def vista(mod, x0, y0, w, h, prua, beccheggio, scala):
        v, tri, mats = mod.triangoli()
        v = PM.ruota(v, 0, 0, 0)          # muso a nord
        cam = _camera_verso((0, 0, 0), prua, beccheggio, 3000.0, w, h, scala * 3000.0)
        sx, sy, fw = cam.proietta(v)
        a, b, c = v[tri[:, 0]], v[tri[:, 1]], v[tri[:, 2]]
        n = np.cross(b - a, c - a)
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        lum = np.abs(n @ np.array([-0.4, 0.3, 0.86]))
        pix, trs, _ = raster3d.frammenti(cam, sx, sy, fw, tri, {}, vicino=1.0)
        img = t.pix[y0:y0 + h, x0:x0 + w].copy()
        img.ravel()[pix] = np.array([int(T[5, 6]), int(T[5, 7]), int(T[5, 8])])[np.clip((lum[trs] * 3).astype(int), 0, 2)]
        t.pix[y0:y0 + h, x0:x0 + w] = img
        for idx, mat in mod.facce:
            pts = [(x0 + sx[i], y0 + sy[i]) for i in idx]
            col = LINEA if mat not in ("stella",) else EVID
            t.spezzata(pts + [pts[0]], col)
        return cam

    mod = PM.costruisci()
    # pianta: muso in alto
    vista(mod, 20, 40, 280, 330, 0, -89.9, 12.5)
    t.linea(20 + 140 - 7.0 * 12.5, 378, 20 + 140 + 7.0 * 12.5, 378, EVID)
    b7.disegna(t, 160, 382, "14,0 M · ALA 62 M² · FRECCIA 48°", EVID, allinea="centro")
    # profilo: muso a destra, con le baie aperte e la torretta fuori
    vista(PM.costruisci(baie_aperte=True, torretta_fuori=True, carico=True, sonda_fuori=True), 320, 40, 310, 110, 270, 0.0, 13.0)
    # (camera da est verso ovest: il muso, a nord, sta a destra)
    t.linea(320 + 155 - 10.75 * 13, 152, 320 + 155 + 10.75 * 13, 152, EVID)
    b7.disegna(t, 475, 155, "21,5 M · BAIE APERTE · TORRETTA E SONDA FUORI", EVID, allinea="centro")
    # fronte
    vista(mod, 320, 172, 310, 104, 180, 0.0, 13.0)   # camera da nord verso sud: il muso di fronte
    b7.disegna(t, 475, 278, "ALTEZZA 4,6 M COL CARRELLO · DERIVE A 30°", EVID, allinea="centro")

    dati = [
        "MOTORI   2 × «IZDELIYE 99S» (DA AL-31F), 12 500 KGF CON PC",
        "MASSE    15,3 T A VUOTO · 9,3 T CARBURANTE · 26,1 T DECOLLO",
        "VELOCITÀ M 1,7 IN QUOTA · 1250 KM/H AL SUOLO · +7 G",
        "RAGGIO   600–700 KM BASSO · 1100–1250 KM ALTO-BASSO-ALTO",
        "BAIE     2 × 5,0 × 1,6 M (1600 KG) · 2 LATERALI PER R-73",
        "ARMI     KAB-500L/1500L · KH-29 · KH-58 · R-27 · R-73 · GSH-301",
        "SENSORI  TORRETTA TV, BL, TERMICO E LASER · IRST · RADAR X",
        "RCS      0,02–0,05 M² DI FRONTE IN BANDA X (STIMA)",
        "EQUIP.   MONOPOSTO, SEGGIOLINO K-36DM",
    ]
    for i, r in enumerate(dati):
        b7.disegna(t, 324, 292 + i * 11, r, LINEA)
    b7.disegna(t, 20, 400, "FUSOLIERA ROMBOIDALE A FACCE LARGHE, PRESE SOTTO I BORDI", TENUE)
    b7.disegna(t, 20, 411, "D'ATTACCO CON CONDOTTI A S, UGELLI TONDI SOTTO LA CODA", TENUE)
    b7.disegna(t, 20, 422, "A CASTORO, VERNICE A FERRITI 2–4 MM, TETTUCCIO SENZA", TENUE)
    b7.disegna(t, 20, 433, "MONTANTI. AEREO FITTIZIO: VALORI DI PROGETTO [B].", TENUE)
    return t, pal
