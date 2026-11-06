"""I generatori delle unità del teatro: una forma per famiglia, guidata dai dati di voci.json e di forme_*.json (SCHEMA.md).

Sono raffigurazioni a facce piatte: l'ingombro viene dalle fonti, le proporzioni sono stime di famiglia. Ogni pezzo è un solido convesso
chiuso, come chiede la verifica. Coordinate: x avanti, y a destra, z in alto, in metri; il centro lo mette Modello.dati().
"""
import math

from forme import MIMETICA, Modello

MATERIALI = {
    # i tre della mimetica NATO, come in catalogo.py
    "verde": ("verde", 8), "marrone": ("sabbia", 4), "nero": ("grigio scuro", 3),
    "oliva": ("verde", 7), "oliva_chiaro": ("verde", 10), "telone": ("verde", 6), "khaki": ("sabbia", 9), "deserto": ("sabbia", 12),
    "metallo": ("grigio scuro", 9), "gomma": ("grigio scuro", 2), "apertura": ("fisso", 32), "vetro": ("grigio-blu", 4),
    "antenna": ("grigio chiaro", 8), "missile": ("crema", 13),
    "grigio_aereo": ("grigio-blu", 10), "grigio_scuro_aereo": ("grigio-blu", 6), "grigio_chiaro": ("grigio chiaro", 11), "argento": ("grigio chiaro", 14),
    "bianco": ("crema", 15), "crema": ("crema", 12), "blu": ("grigio-blu", 3), "rosso": ("fisso", 46), "giallo": ("fisso", 209), "arancio": ("fisso", 213),
    "scafo_grigio": ("grigio-blu", 9), "scafo_scuro": ("grigio scuro", 5), "scafo_nero": ("grigio scuro", 3), "scafo_rosso": ("fisso", 45),
    "calcestruzzo": ("grigio chiaro", 10), "calcestruzzo_scuro": ("grigio chiaro", 7), "edificio": ("grigio chiaro", 8), "intonaco": ("crema", 11),
    "mattone": ("sabbia", 6), "tetto": ("fisso", 45), "tetto_scuro": ("grigio scuro", 6), "legno": ("sabbia", 4), "acciaio": ("grigio scuro", 9),
    "pista": ("grigio scuro", 9), "erba": ("prato", 7), "terra": ("roccia", 6), "roccia": ("roccia", 9), "acqua": ("acqua", 8),
}
M = MIMETICA


def _mat(nome):
    if nome in ("mimetica", M):
        return M
    if nome not in MATERIALI:
        raise ValueError(f"materiale sconosciuto: {nome}")
    return nome


def _lastra(m, pts, sp, mat, asse="z"):
    """Una lastra convessa di spessore sp attorno a un poligono, con l'asse di spessore dato."""
    d = {"x": (sp / 2, 0, 0), "y": (0, sp / 2, 0), "z": (0, 0, sp / 2)}[asse]
    m.solido([(p[0] + s * d[0], p[1] + s * d[1], p[2] + s * d[2]) for p in pts for s in (1, -1)], mat)


def _elica(m, x, y, z, d):
    """Mozzo e due pale in croce, in moto, come il rotore degli elicotteri: un disco pieno nasconde l'aereo."""
    c = max(0.1, d * 0.05)
    m.cilindro((x + 0.1, y, z), (x, y, z), c * 0.3, c * 0.9, "metallo", n=6)
    with m.parte(f"elica_{len(m.parti) + 1}", perno=(x, y, z), asse=(1, 0, 0), giri_min=1000.0):
        m.scatola(x, x + 0.03, y - d / 2, y + d / 2, z - c / 2, z + c / 2, "gomma")
        m.scatola(x + 0.031, x + 0.06, y - c / 2, y + c / 2, z - d / 2, z + d / 2, "gomma")


def composizione(m, voci):
    """Primitive libere, per ciò che una famiglia non sa fare. Vedi SCHEMA.md."""
    for q in voci or []:
        t, mat = q["p"], _mat(q.get("m", "metallo"))
        if t == "scatola":
            a, b = q["da"], q["a"]
            m.scatola(min(a[0], b[0]), max(a[0], b[0]), min(a[1], b[1]), max(a[1], b[1]), min(a[2], b[2]), max(a[2], b[2]), mat)
        elif t == "cilindro":
            m.cilindro(tuple(q["da"]), tuple(q["a"]), q["r0"], q.get("r1", q["r0"]), mat, n=int(q.get("n", 8)))
        elif t == "tetto":
            (x0, y0, z), (x1, y1, _) = q["da"], q["a"]
            h = q["h"]
            ym = (y0 + y1) / 2
            m.solido([(x, y, z) for x in (x0, x1) for y in (y0, y1)] + [(x, ym, z + h) for x in (x0, x1)], mat)
        elif t == "cupola":
            c, r = q["c"], q["r"]
            n = int(q.get("n", 10))
            anelli = [(0.0, r), (r * 0.5, r * 0.87), (r * 0.87, r * 0.5), (r, 0.0)]
            m.fuso(anelli, ((c[0], c[1], c[2]), (0, 0, 1)), mat, n=n)
        elif t == "asta":
            m.asta(tuple(q["da"]), tuple(q["a"]), q.get("s", 0.1), mat)
        elif t == "solido":
            m.solido([tuple(p) for p in q["punti"]], mat)
        elif t == "parte":
            with m.parte(q["nome"], perno=tuple(q["perno"]), asse=tuple(q.get("asse", (0, 0, 1))), giri_min=float(q.get("giri_min", 0.0))):
                composizione(m, q["pezzi"])
        else:
            raise ValueError(f"primitiva sconosciuta: {t}")


# --- ala fissa ---
TIPI_AEREO = {
    "caccia": dict(d=0.095, muso=0.3, coda=0.86, ala_x=0.42, corda=0.3, punta=0.3, freccia=38.0, pos="media", stab=0.42, der_c=0.17, mot="fus_coda", n=2),
    "attacco": dict(d=0.1, muso=0.28, coda=0.85, ala_x=0.4, corda=0.28, punta=0.45, freccia=24.0, pos="alta", stab=0.42, der_c=0.17, mot="fus_coda", n=2),
    "bombardiere": dict(d=0.085, muso=0.2, coda=0.85, ala_x=0.38, corda=0.2, punta=0.3, freccia=35.0, pos="bassa", stab=0.36, der_c=0.16, mot="ala", n=4),
    "linea": dict(d=0.11, muso=0.13, coda=0.74, ala_x=0.36, corda=0.17, punta=0.3, freccia=28.0, pos="bassa", stab=0.36, der_c=0.14, mot="ala", n=2),
    "trasporto": dict(d=0.13, muso=0.13, coda=0.72, ala_x=0.38, corda=0.17, punta=0.4, freccia=22.0, pos="alta", stab=0.38, der_c=0.16, mot="ala", n=4),
    "turboelica": dict(d=0.11, muso=0.15, coda=0.72, ala_x=0.36, corda=0.13, punta=0.5, freccia=3.0, pos="alta", stab=0.36, der_c=0.15, mot="elica_ala", n=2),
    "leggero": dict(d=0.13, muso=0.25, coda=0.72, ala_x=0.3, corda=0.16, punta=0.7, freccia=2.0, pos="alta", stab=0.36, der_c=0.14, mot="elica_muso", n=1),
}


def _ala(m, x_le, y0, y1, z, cr, ct, freccia, sp, mat, diedro=0.0):
    t = math.tan(math.radians(freccia)) * (abs(y1) - abs(y0))
    dz = math.tan(math.radians(diedro)) * (abs(y1) - abs(y0))
    pts = [(x_le, y0, z), (x_le - cr, y0, z), (x_le - t - ct, y1, z + dz), (x_le - t, y1, z + dz)]
    m.solido([(p[0], p[1], p[2] + s) for p, q in zip(pts, (sp, sp, sp * 0.4, sp * 0.4)) for s in (q / 2, -q / 2)], mat)


def aereo(m, L, W, H, f, mat):
    """f: tipo e, facoltativi, ciò che lo scarta dal tipo. Vedi SCHEMA.md."""
    q = {**TIPI_AEREO[f.get("tipo", "caccia")], **f}
    d = q.get("fus_d", q["d"] * L)
    r = d / 2
    z0 = 0.0
    naso = q.get("naso", 0.05)
    m.fuso([(L / 2, r * naso), (L / 2 - 0.02 * L, r * 0.28), (L / 2 - q["muso"] * L * 0.45, r * 0.8), (L / 2 - q["muso"] * L, r),
            (L / 2 - q["coda"] * L, r * 0.92), (-L / 2, r * q.get("coda_r", 0.26))], ((0, 0, z0), (1, 0, 0)), mat, n=int(q.get("n_fus", 8)))
    x_ala = L / 2 - q["ala_x"] * L
    cr = q.get("ala_corda", q["corda"] * L)
    ct = cr * q["punta"]
    z_ala = {"bassa": -r * 0.7, "media": 0.0, "alta": r * 0.8}[q["pos"]]
    sp = max(cr * 0.08, 0.06)
    for s in (1, -1):
        _ala(m, x_ala, s * r * 0.5, s * W / 2, z_ala, cr, ct, q["freccia"], sp, mat, q.get("diedro", 0.0))
    # coda
    coda = q.get("coda_tipo", "normale")
    der_c = q["der_c"] * L
    x_der = -L / 2 + der_c * 1.05
    der_h = max(H - d - q.get("gambe", 0.0) if H else L * 0.2, r)
    der_t = math.tan(math.radians(q.get("der_freccia", max(q["freccia"], 28.0)))) * der_h
    if coda != "senza":
        st = q.get("stab_ap", q["stab"] * W)
        z_st = (r + der_h * 0.95) if coda == "T" else 0.15 * r
        for s in (1, -1):
            _ala(m, x_der + (der_t if coda == "T" else 0.0), s * r * 0.2, s * st / 2, z_st, der_c * 0.8, der_c * 0.35, q["freccia"], max(der_c * 0.06, 0.04), mat)
    pos_der = [0.0] if q.get("derive", 1) == 1 else [-r * 0.85, r * 0.85]
    for yd in pos_der:
        inc = q.get("der_inclina", 0.0) * (1 if yd > 0 else -1)
        ps = [(x_der, yd, r * 0.6), (x_der - der_c, yd, r * 0.6), (x_der - der_c * 0.35 - der_t, yd + inc, r + der_h), (x_der - der_t + der_c * 0.15, yd + inc, r + der_h)]
        _lastra(m, ps, max(der_c * 0.05, 0.04), mat, "y")
    # motori
    n, pos = int(q["n"]), q["mot"]
    md = q.get("mot_d", d * (0.34 if pos in ("ala", "elica_ala") else 0.46))
    ml = q.get("mot_l", md * 2.8)
    if pos == "fus_coda":
        ys = [0.0] if n == 1 else [r * 0.52 * s for s in (1, -1)]
        for y in ys:
            m.cilindro((-L / 2 + 0.02, y, 0), (-L / 2 - 0.05 * L * 0.1, y, 0), md * 0.48, md * 0.42, "metallo", n=8)
    elif pos == "coda_lato":
        for s in (1, -1):
            m.cilindro((-L / 2 + der_c * 1.3 + ml, s * (r + md * 0.5), r * 0.5), (-L / 2 + der_c * 1.3, s * (r + md * 0.5), r * 0.5), md / 2, md * 0.42, "metallo", n=8)
    elif pos == "coda_centro":
        m.cilindro((x_der + ml * 0.3, 0, r + md * 0.5), (x_der - ml * 0.7, 0, r + md * 0.5), md / 2, md * 0.42, "metallo", n=8)
    elif pos in ("ala", "elica_ala"):
        coppie = max(n // 2, 1)
        for k in range(coppie):
            yf = (0.34 if coppie == 1 else 0.28 + 0.34 * k)
            ym = yf * W / 2 + r * 0.5
            t = math.tan(math.radians(q["freccia"])) * (ym - r * 0.5)
            for s in (1, -1):
                xm = x_ala - t + ml * 0.55
                zm = z_ala - md * 0.5 if q["pos"] != "alta" else z_ala
                m.cilindro((xm, s * ym, zm), (xm - ml, s * ym, zm), md * 0.42, md / 2, "metallo", n=8)
                if pos == "elica_ala":
                    ep = q.get("elica_d", md * 3.2)
                    _elica(m, xm + 0.02, s * ym, zm, ep)
    elif pos == "elica_muso":
        ep = q.get("elica_d", W * 0.2)
        _elica(m, L / 2 - 0.02, 0, 0, ep)
    if q.get("rotodome"):
        rd = q["rotodome"]
        with m.parte("rotodome", perno=(-L * 0.1, 0, r + rd * 0.32), asse=(0, 0, 1), giri_min=float(q.get("rotodome_giri", 6.0))):
            m.cilindro((-L * 0.1, 0, r + rd * 0.26), (-L * 0.1, 0, r + rd * 0.38), rd / 2, rd / 2, "bianco", n=12)
        m.scatola(-L * 0.1 - 0.3, -L * 0.1 + 0.3, -0.12, 0.12, r * 0.8, r + rd * 0.26, "metallo")
    # tettuccio
    if q.get("tettuccio", f.get("tipo", "caccia") in ("caccia", "attacco", "leggero", "bombardiere")):
        xc = L / 2 - q["muso"] * L * 0.62
        lc = L * 0.13
        rc = r * 0.55
        m.fuso([(lc * 0.5, rc * 0.3), (0.0, rc), (-lc * 0.5, rc * 0.3)], ((xc, 0, r * 0.82), (1, 0, 0)), "vetro", n=6)
    if q.get("prese"):
        for s in (1, -1):
            m.scatola(L * 0.05, L * 0.05 + L * 0.2, s * r * 0.7, s * (r + d * 0.18), -r * 0.7, r * 0.15, mat)
    composizione(m, q.get("extra"))
    _adatta(m, L, W)


def _adatta(m, L, W):
    """Riporta lunghezza e apertura alle misure della fonte: code e ugelli sporgono di poco. L'altezza resta: il modello non ha il carrello."""
    import numpy as np
    tutti = np.concatenate([p for p, _, _ in m.facce])
    k = np.array([L / max(tutti[:, 0].max() - tutti[:, 0].min(), 1e-6), W / max(tutti[:, 1].max() - tutti[:, 1].min(), 1e-6), 1.0])
    m.facce = [(p * k, mat, pila) for p, mat, pila in m.facce]
    for pt in m.parti:
        pt["perno"] = pt["perno"] * k


# --- elicotteri ---
def elicottero(m, L, W, H, f, mat):
    """L: la fusoliera con la coda, o totale coi rotori se fus_l manca; W: diametro del rotore."""
    dr = f.get("rotore_d", W)
    fl = f.get("fus_l", max(L - dr * 0.1, L * 0.7) if L > dr else L)
    fd = f.get("fus_a", H * 0.42)
    fw = f.get("fus_la", fd * (0.45 if f.get("tipo") == "attacco" else 0.72))
    lc = fl * f.get("corpo_f", 0.52)
    x0 = fl / 2
    m.solido([(x0, y, z) for y in (-fw * 0.2, fw * 0.2) for z in (fd * 0.35, fd * 0.75)] +
             [(x0 - lc * 0.2, y, z) for y in (-fw / 2, fw / 2) for z in (fd * 0.05, fd)] +
             [(x0 - lc, y, z) for y in (-fw / 2, fw / 2) for z in (fd * 0.12, fd)], mat)
    m.solido([(x0 - lc * 0.98, y, z) for y in (-fw * 0.28, fw * 0.28) for z in (fd * 0.45, fd * 0.95)] +
             [(-fl / 2, y, z) for y in (-0.08, 0.08) for z in (fd * 0.7, fd * 0.85)], mat)
    m.scatola(x0 - lc * 0.72, x0 - lc * 0.3, -fw * 0.3, fw * 0.3, fd, fd * 1.12, "metallo")
    # il vetro del muso
    m.solido([(x0 + 0.02, y, z) for y in (-fw * 0.2, fw * 0.2) for z in (fd * 0.45, fd * 0.72)] + [(x0 - lc * 0.2, y, fd * 0.98) for y in (-fw * 0.42, fw * 0.42)], "vetro")
    # rotore principale: due pale in croce, in moto
    xr = x0 - lc * 0.5
    zr = max(H - 0.05, fd * 1.2)
    m.cilindro((xr, 0, fd * 1.1), (xr, 0, zr), 0.09, 0.07, "metallo", n=6)
    with m.parte("rotore", perno=(xr, 0, zr), asse=(0, 0, 1), giri_min=float(f.get("giri", 250.0))):
        m.scatola(xr - dr / 2, xr + dr / 2, -0.17, 0.17, zr, zr + 0.05, "gomma")
        m.scatola(xr - 0.17, xr + 0.17, -dr / 2, dr / 2, zr + 0.051, zr + 0.1, "gomma")
    # coda: deriva e rotore di coda
    xc = -fl / 2
    if f.get("rotore_coda", True):
        dc = f.get("rotore_coda_d", dr * 0.18)
        _lastra(m, [(xc + 0.7, 0, fd * 0.75), (xc, 0, fd * 0.8), (xc - 0.05, 0, fd * 0.85 + dc * 0.55), (xc + 0.28, 0, fd * 0.85 + dc * 0.55)], 0.08, mat, "y")
        with m.parte("rotore_coda", perno=(xc, 0.12, fd * 0.85 + dc * 0.3), asse=(0, 1, 0), giri_min=float(f.get("giri", 250.0)) * 4.0):
            m.scatola(xc - dc / 2, xc + dc / 2, 0.1, 0.14, fd * 0.85 + dc * 0.3 - 0.06, fd * 0.85 + dc * 0.3 + 0.06, "gomma")
    if f.get("stub"):
        for s in (1, -1):
            _lastra(m, [(x0 - lc * 0.45, s * fw * 0.4, fd * 0.45), (x0 - lc * 0.72, s * fw * 0.4, fd * 0.45), (x0 - lc * 0.68, s * f["stub"] / 2, fd * 0.32), (x0 - lc * 0.5, s * f["stub"] / 2, fd * 0.32)], 0.06, mat)
    if f.get("carrello", "pattini") == "pattini":
        for s in (1, -1):
            m.scatola(x0 - lc * 0.9, x0 - lc * 0.15, s * fw * 0.5, s * (fw * 0.5 + 0.06), -0.05, 0.02, "metallo")
            for xa in (x0 - lc * 0.7, x0 - lc * 0.3):
                m.asta((xa, s * fw * 0.3, fd * 0.1), (xa, s * (fw * 0.5 + 0.03), 0.0), 0.05, "metallo")
    else:
        for xa, s in ((x0 - lc * 0.15, 1), (x0 - lc * 0.15, -1), (x0 - lc * 0.8, 1), (x0 - lc * 0.8, -1)):
            m.cilindro((xa, s * fw * 0.42, 0.22), (xa, s * (fw * 0.42 + 0.14), 0.22), 0.22, 0.22, "gomma", n=6)
    composizione(m, f.get("extra"))


# --- corazzati ---
def corazzato(m, L, W, H, f, mat):
    """L senza cannone. f: treno (cingoli o ruote, assi), scafo_h, torretta (carro, piccola, nessuna, casamatta), cannone_l."""
    hs = f.get("scafo_h", H * 0.62)
    x0, x1 = -L / 2, L / 2
    if f.get("treno", "cingoli") == "cingoli":
        lt = W * 0.2
        ht = hs * 0.62
        for s in (1, -1):
            yi, ye = s * (W / 2 - lt), s * W / 2
            m.solido([(x, y, z) for y in (yi, ye) for x, z in ((x1 - 0.25, ht), (x1, ht * 0.62), (x1 - ht * 0.75, 0.02), (x0 + ht * 0.55, 0.02), (x0, ht * 0.55), (x0 + 0.15, ht))], "gomma")
        zb = ht * 0.32
    else:
        n = int(f.get("assi", 4))
        rr = f.get("ruota_r", H * 0.21)
        for k in range(n):
            xa = x1 - L * 0.16 - k * (L * 0.68) / max(n - 1, 1)
            for s in (1, -1):
                m.ruota_veicolo(xa, s * (W / 2 - 0.16), rr, 0.32, mozzo="metallo")
        zb = rr * 0.7
    li = W * 0.34
    pian = L * f.get("pendenza", 0.2)
    m.solido([(x1, y, zb + (hs - zb) * 0.3) for y in (-li, li)] + [(x1 - pian, y, hs) for y in (-li, li)] +
             [(x0, y, zb + (hs - zb) * 0.2) for y in (-li, li)] + [(x0, y, hs * 0.96) for y in (-li, li)] +
             [(x1 - pian * 0.6, y, zb) for y in (-li, li)] + [(x0 + 0.2, y, zb) for y in (-li, li)], mat)
    m.scatola(x0 + 0.05, x1 - pian * 0.5, -W / 2, W / 2, hs * 0.62, hs * 0.72, mat)
    tor = f.get("torretta", "nessuna")
    xt = L * f.get("torre_x", 0.05)
    if tor == "carro":
        lt, wt = f.get("torre_l", L * 0.42), f.get("torre_la", W * 0.62)
        m.solido([(xt + lt * 0.5, y, z) for y, z in ((-wt * 0.3, hs), (wt * 0.3, hs), (-wt * 0.2, H * 0.9), (wt * 0.2, H * 0.9))] +
                 [(xt - lt * 0.5, y, z) for y in (-wt / 2, wt / 2) for z in (hs, H)], mat)
        cl = f.get("cannone_l", L * 0.55)
        m.cilindro((xt + lt * 0.4, 0, (hs + H) / 2), (xt + lt * 0.4 + cl, 0, (hs + H) / 2 + 0.02), f.get("cannone_r", 0.09), f.get("cannone_r", 0.09) * 0.75, "metallo", n=6)
    elif tor == "piccola":
        lt, wt = f.get("torre_l", L * 0.26), f.get("torre_la", W * 0.42)
        m.scatola(xt - lt / 2, xt + lt / 2, -wt / 2, wt / 2, hs, H, mat)
        cl = f.get("cannone_l", L * 0.3)
        if cl > 0:
            m.cilindro((xt + lt / 2, 0, (hs + H) / 2), (xt + lt / 2 + cl, 0, (hs + H) / 2), f.get("cannone_r", 0.04), f.get("cannone_r", 0.04), "metallo", n=5)
    elif tor == "casamatta":
        m.scatola(x0 + L * 0.08, x1 - L * f.get("casamatta_da", 0.28), -W * 0.38, W * 0.38, hs, H, mat)
    composizione(m, f.get("extra"))


# --- veicoli ---
def _ruote(m, L, W, r, assi, xf=0.3):
    n = max(int(assi), 2)
    for k in range(n):
        xa = L / 2 - L * 0.18 - k * (L * 0.68) / (n - 1) if n > 2 or xf == 0 else (L / 2 - L * 0.2 if k == 0 else -L / 2 + L * 0.22)
        for s in (1, -1):
            m.ruota_veicolo(xa, s * (W / 2 - 0.14), r, 0.28, mozzo="metallo", n=8)


def veicolo(m, L, W, H, f, mat):
    """f: tipo: camion_telone, camion_furgone, cisterna, pianale, autobus, auto, jeep, trattore, locomotiva, vagone, moto."""
    t = f.get("tipo", "camion_telone")
    r = f.get("ruota_r", max(H * 0.17, 0.25) if t not in ("auto", "jeep") else max(H * 0.2, 0.28))
    if t in ("locomotiva", "vagone"):
        for xa in (L * 0.32, -L * 0.32):
            m.scatola(xa - 1.3, xa + 1.3, -W * 0.36, W * 0.36, 0.2, 0.9, "gomma")
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, 0.95, H * 0.93, mat)
        m.solido([(x, y, H * 0.93) for x in (-L / 2, L / 2) for y in (-W / 2, W / 2)] + [(x, 0.0, H) for x in (-L / 2, L / 2)], f.get("tetto", mat))
    elif t == "autobus":
        _ruote(m, L, W, r, 2)
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, r * 0.7, H, mat)
        m.scatola(L / 2 - 0.5, L / 2 + 0.01, -W * 0.46, W * 0.46, H * 0.5, H * 0.92, "vetro")
        m.scatola(-L * 0.42, L * 0.38, -W / 2 - 0.01, W / 2 + 0.01, H * 0.58, H * 0.84, "vetro")
    elif t in ("auto", "jeep"):
        _ruote(m, L, W, r, 2)
        cof = H * 0.56 if t == "auto" else H * 0.62
        m.solido([(x, y, z) for y in (-W / 2, W / 2) for x, z in ((L / 2, r * 1.0), (L / 2 - 0.1, cof), (-L / 2, cof), (-L / 2, r * 1.0), (L / 2 * 0.86, r * 0.7), (-L / 2 * 0.9, r * 0.7))], mat)
        m.solido([(x, y, z) for y in (-W * 0.44, W * 0.44) for x, z in ((L * 0.2, cof), (L * 0.06, H), (-L * 0.32, H), (-L * 0.42, cof))], "vetro" if t == "auto" else f.get("capote", "telone"))
    else:
        _ruote(m, L, W, r, int(f.get("assi", 2 if L < 7.5 else 3)), 0.3)
        lc = f.get("cabina_l", min(L * 0.3, 2.6))
        zc = r * 0.95
        hc = H * f.get("cabina_f", 0.74)
        # il telaio, la cabina e il vetro
        m.scatola(-L / 2, L / 2 - 0.05, -W * 0.42, W * 0.42, zc * 0.7, zc * 1.1, "metallo")
        m.scatola(L / 2 - lc, L / 2, -W * 0.48, W * 0.48, zc, hc, mat)
        m.scatola(L / 2 - 0.06, L / 2 + 0.01, -W * 0.42, W * 0.42, hc * 0.62, hc * 0.93, "vetro")
        xc0, xc1 = -L / 2, L / 2 - lc - 0.12
        if t == "camion_telone":
            m.scatola(xc0, xc1, -W / 2, W / 2, zc * 1.1, H * 0.62, mat)
            m.solido([(x, y, H * 0.62) for x in (xc0, xc1) for y in (-W / 2, W / 2)] + [(x, y, H) for x in (xc0, xc1) for y in (-W * 0.32, W * 0.32)], f.get("cassone", "telone"))
        elif t == "camion_furgone":
            m.scatola(xc0, xc1, -W / 2, W / 2, zc * 1.1, H, f.get("cassone", mat))
        elif t == "cisterna":
            rc = min((H - zc * 1.1) / 2, W / 2)
            m.cilindro((xc1, 0, zc * 1.1 + rc), (xc0, 0, zc * 1.1 + rc), rc, rc, f.get("cassone", mat), n=10)
        elif t == "pianale":
            m.scatola(xc0, xc1, -W / 2, W / 2, zc * 1.1, zc * 1.3, f.get("cassone", mat))
    composizione(m, f.get("extra"))


# --- difesa aerea: un corazzato, un veicolo, un rimorchio o niente, con sopra l'apparato ---
def difesa(m, L, W, H, f, mat):
    base = f.get("base", "nessuna")
    hb = f.get("base_h", H * 0.45)
    if base == "cingoli":
        corazzato(m, L, W, hb, {"torretta": "nessuna", "scafo_h": hb * 0.9, "pendenza": 0.15}, mat)
    elif base == "ruote":
        veicolo(m, L, W, hb, {"tipo": "pianale", "assi": f.get("assi", 3)}, mat)
    elif base == "rimorchio":
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, hb * 0.55, hb * 0.75, mat)
        for s in (1, -1):
            m.ruota_veicolo(-L * 0.1, s * (W / 2 + 0.1), hb * 0.35, 0.2, n=8)
    elif base == "fissa":
        m.cilindro((0, 0, 0), (0, 0, hb), f.get("base_r", min(L, W) * 0.22), f.get("base_r", min(L, W) * 0.22) * 0.8, mat, n=8)
    z = hb
    for a in f.get("apparati", []):
        t = a["tipo"]
        q = a.get("x", 0.0)
        cm = _mat(a.get("m", mat))
        if t == "cabina":
            la, wa, ha = a["l"], a["la"], a["h"]
            m.scatola(q - la / 2, q + la / 2, -wa / 2, wa / 2, z, z + ha, cm)
            z += ha   # chi viene dopo sta sopra
        elif t in ("radar_lastra", "radar_piatto"):
            w, h = a["la"], a["h"]
            za = z + a.get("z", 0.3) + h / 2
            with m.parte(a.get("nome", "antenna"), perno=(q, 0, za), asse=(0, 0, 1), giri_min=float(a.get("giri", 6.0))):
                if t == "radar_lastra":
                    m.scatola(q - 0.1, q + 0.1, -w / 2, w / 2, za - h / 2, za + h / 2, "antenna")
                else:
                    m.cilindro((q, 0, za), (q + 0.25, 0, za), w / 2, w * 0.12, "antenna", n=10)
            m.cilindro((q, 0, z), (q, 0, za), 0.12, 0.1, "metallo", n=6)
        elif t == "missili":
            n, lm, rm = int(a.get("n", 2)), a["l"], a.get("r", 0.12)
            el = math.radians(a.get("elev", 30.0))
            m.scatola(q - 0.25, q + 0.25, -0.25, 0.25, z, z + a.get("z", 0.25), "metallo")
            for k in range(n):
                y = (k - (n - 1) / 2) * a.get("passo", rm * 3.0)
                zb = z + a.get("z", 0.25)
                m.cilindro((q - lm * 0.4 * math.cos(el), y, zb), (q + lm * 0.6 * math.cos(el), y, zb + lm * math.sin(el)), rm, rm * 0.5, "missile", n=6)
        elif t == "cannoni":
            n, lc = int(a.get("n", 2)), a["l"]
            el = math.radians(a.get("elev", 25.0))
            ht = a.get("h", 0.8)
            wt = a.get("la", W * 0.5)
            m.scatola(q - lc * 0.22, q + lc * 0.22, -wt / 2, wt / 2, z, z + ht, cm)
            for k in range(n):
                y = (k - (n - 1) / 2) * (wt / max(n, 1))
                m.cilindro((q, y, z + ht * 0.7), (q + lc * math.cos(el), y, z + ht * 0.7 + lc * math.sin(el)), 0.05, 0.04, "metallo", n=5)
    composizione(m, f.get("extra"))


# --- navi ---
def nave(m, L, W, H, f, mat):
    """z = 0 il mare; H l'altezza massima sopra il mare. f: tipo e sovrastrutture. Vedi SCHEMA.md."""
    t = f.get("tipo", "fregata")
    if t == "sottomarino":
        r = W / 2
        m.fuso([(L / 2, r * 0.2), (L / 2 - L * 0.08, r), (-L * 0.25, r), (-L / 2, r * 0.15)], ((0, 0, r * 0.25), (1, 0, 0)), mat, n=8)
        lv = f.get("falsatorre_l", L * 0.13)
        m.scatola(L * 0.08 - lv / 2, L * 0.08 + lv / 2, -W * 0.13, W * 0.13, r, H, mat)
        composizione(m, f.get("extra"))
        return
    fb = f.get("bordo", H * 0.28 if t in ("fregata", "motovedetta", "dragamine") else H * 0.4)
    prua = L * f.get("prua_f", 0.22)
    m.solido([(L / 2, 0, -0.02), (L / 2, 0, fb * 1.15)] + [(L / 2 - prua, s * W / 2, z) for s in (1, -1) for z in (0.0, fb)] +
             [(-L / 2, s * W * 0.42, z) for s in (1, -1) for z in (0.0, fb * 0.95)], mat)
    sov = f.get("sovrastrutture")
    if sov is None:
        sov = {"fregata": [(0.1, 0.22, 0.34, 0.62), (-0.12, 0.2, 0.38, 0.48)], "motovedetta": [(0.05, 0.22, 0.42, 0.7)], "dragamine": [(0.08, 0.26, 0.42, 0.7)],
               "mercantile": [(-0.36, 0.18, 0.8, 0.9)], "petroliera": [(-0.42, 0.11, 0.8, 0.95)], "traghetto": [(0.0, 0.8, 0.95, 0.95)], "sbarco": [(-0.36, 0.2, 0.72, 0.85)]}.get(t, [])
    for xf, lf, wf, hf in sov:
        cx = xf * L
        lung = lf * L
        m.scatola(cx - lung / 2, cx + lung / 2, -W * wf / 2, W * wf / 2, fb * 0.95, fb + (H - fb) * hf, f.get("sov_m", "scafo_grigio" if mat in ("scafo_grigio", "scafo_scuro") else "bianco"))
    if f.get("albero", t in ("fregata", "motovedetta", "dragamine")):
        xm = L * f.get("albero_x", 0.08)
        m.cilindro((xm, 0, fb), (xm, 0, H), 0.3 if L > 40 else 0.12, 0.08, "metallo", n=6)
    if f.get("cannone") or t == "fregata":
        xg = L * 0.32
        m.cilindro((xg, 0, fb), (xg, 0, fb + 0.7), 0.9 if L > 60 else 0.45, 0.7 if L > 60 else 0.35, _mat("scafo_grigio"), n=8)
        m.cilindro((xg + 0.5, 0, fb + 0.45), (xg + 3.5 if L > 60 else xg + 1.9, 0, fb + 0.65), 0.07, 0.06, "metallo", n=5)
    if t == "mercantile" or f.get("stive"):
        for k in range(int(f.get("stive", 4))):
            x = L * (0.3 - k * 0.16)
            m.scatola(x - L * 0.06, x + L * 0.06, -W * 0.35, W * 0.35, fb * 0.95, fb * 1.12, "metallo")
    if f.get("fumaiolo", t in ("mercantile", "petroliera", "traghetto", "fregata")):
        xf = L * f.get("fumaiolo_x", -0.38 if t in ("mercantile", "petroliera") else -0.05)
        m.cilindro((xf, 0, fb), (xf, 0, min(H, fb + (H - fb) * 0.95)), W * 0.07, W * 0.06, "nero", n=6)
    composizione(m, f.get("extra"))


# --- strutture ---
def struttura(m, L, W, H, f, mat):
    """Famiglie comuni: casa, capannone, blocco, torre, ciminiera, traliccio, serbatoio, hangar, ponte. Il resto con extra."""
    t = f.get("tipo", "blocco")
    if t == "casa":
        hm = H * f.get("muro_f", 0.62)
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, 0, hm, mat)
        m.solido([(x, y, hm) for x in (-L / 2 - 0.3, L / 2 + 0.3) for y in (-W / 2 - 0.3, W / 2 + 0.3)] + [(x, 0.0, H) for x in (-L / 2 - 0.3, L / 2 + 0.3)], f.get("tetto", "tetto"))
    elif t == "capannone":
        hm = H * f.get("muro_f", 0.75)
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, 0, hm, mat)
        m.solido([(x, y, hm) for x in (-L / 2, L / 2) for y in (-W / 2, W / 2)] + [(x, 0.0, H) for x in (-L / 2, L / 2)], f.get("tetto", "tetto_scuro"))
    elif t == "blocco":
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, 0, H, mat)
    elif t == "hangar":
        n = 8
        m.solido([(x, W / 2 * math.cos(a), H * math.sin(a)) for x in (-L / 2, L / 2) for a in (math.pi * k / n for k in range(n + 1))], mat)
    elif t == "torre":
        r = min(L, W) / 2
        m.cilindro((0, 0, 0), (0, 0, H * 0.85), r, r * f.get("rastrema", 0.6), mat, n=int(f.get("n", 10)))
        m.cilindro((0, 0, H * 0.85), (0, 0, H), r * 0.5, 0.15, f.get("punta", "metallo"), n=6)
    elif t == "ciminiera":
        r = min(L, W) / 2
        m.cilindro((0, 0, 0), (0, 0, H), r, r * 0.55, mat, n=10)
    elif t == "serbatoio":
        r = min(L, W) / 2
        m.cilindro((0, 0, 0), (0, 0, H), r, r, mat, n=14)
    elif t == "traliccio":
        la, lb = L / 2, 0.3
        for sx in (1, -1):
            for sy in (1, -1):
                m.asta((sx * la, sy * W / 2, 0), (sx * lb, sy * lb, H), max(H * 0.008, 0.08), mat)
        k = int(f.get("piani", 5))
        for i in range(1, k + 1):
            f_ = i / (k + 1)
            xa, ya, z = la + (lb - la) * f_, W / 2 + (lb - W / 2) * f_, H * f_
            m.asta((-xa, -ya, z), (xa, -ya, z), max(H * 0.004, 0.05), mat)
            m.asta((-xa, ya, z), (xa, ya, z), max(H * 0.004, 0.05), mat)
            m.asta((xa, -ya, z), (xa, ya, z), max(H * 0.004, 0.05), mat)
            m.asta((-xa, -ya, z), (-xa, ya, z), max(H * 0.004, 0.05), mat)
    elif t == "ponte":
        m.scatola(-L / 2, L / 2, -W / 2, W / 2, H * 0.84, H, mat)
        n = int(f.get("piloni", max(int(L // 60), 1)))
        for k in range(n + 1):
            x = -L / 2 + L * k / max(n, 1)
            m.scatola(x - 0.8, x + 0.8, -W * 0.42, W * 0.42, 0, H * 0.84, mat)
    elif t == "vuoto":
        pass
    else:
        raise ValueError(f"tipo di struttura sconosciuto: {t}")
    composizione(m, f.get("extra"))


FAMIGLIE = {"aereo": ("velivolo", aereo), "elicottero": ("velivolo", elicottero), "corazzato": ("veicolo", corazzato), "veicolo": ("veicolo", veicolo),
            "difesa": ("lanciatore", difesa), "nave": ("nave", nave), "struttura": ("struttura", struttura)}


def costruisci(voce, dati):
    """Un Modello dalla voce del censimento e dal suo record di forme_*.json."""
    fam = dati["famiglia"]
    cat, gen = FAMIGLIE[fam]
    if dati.get("categoria"):
        cat = dati["categoria"]
    conf = dati.get("conf", "B")
    fonte = dati.get("fonte", "")
    fonti = [f"misure: {fonte} [{conf}]" if fonte else f"misure: STIMA [B], {dati.get('stima', 'senza fonte')}",
             "censimento del 6/11/2026: " + voce["dossier"] + " [M]",
             "forma: generatore di famiglia, proporzioni STIMA [B]"]
    if dati.get("rappresenta"):
        fonti.append("rappresenta anche: " + dati["rappresenta"] + " [B]")
    m = Modello(dati.get("nome", voce["nome"]), cat, fonti, MATERIALI, seme=voce["id"])
    gen(m, float(dati["L"]), float(dati["La"]), float(dati["H"]), dati.get("forma", {}), _mat(dati.get("vernice", "metallo")))
    return m
