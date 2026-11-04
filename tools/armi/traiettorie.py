# Controllo delle armi della vertical slice (data/armi/*.toml) e delle tabelle di vulnerabilità (data/danni/*.toml) sui
# numeri dei dossier 04, 06, 16 e 17. Punto materiale a 3 gradi di libertà con le stesse formule e lo stesso passo di
# engine/nucleo/src/armi.cpp (ISA, Cd per Mach, spinta a fasi, massa lineare, navigazione proporzionale con limite di g,
# spoletta di prossimità al primo ingresso nel raggio). Formule nel README.
# Uso: python3 -I tools/armi/traiettorie.py        (esce con 1 se una prova non passa)

import math
import os
import sys
import tomllib

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))

G0 = 9.80665
SOTTOPASSO = 1.0 / 240.0
KMH = 1.0 / 3.6


def leggi(percorso):
    with open(percorso, "rb") as f:
        return tomllib.load(f)


# --- atmosfera e tabelle (come engine/nucleo/src/volo.cpp) ---

def isa(quota):
    h = min(max(quota, -500.0), 20000.0)
    r = 287.053
    if h <= 11000.0:
        t = 288.15 - 0.0065 * h
        p = 101325.0 * (t / 288.15) ** 5.25588
    else:
        t = 216.65
        p = 22632.06 * math.exp(-G0 * (h - 11000.0) / (r * 216.65))
    return p / (r * t), math.sqrt(1.4 * r * t)   # densità, velocità del suono


def interp(xs, ys, v):
    if v <= xs[0]:
        return ys[0]
    if v >= xs[-1]:
        return ys[-1]
    for i in range(len(xs) - 1):
        if xs[i] <= v <= xs[i + 1]:
            return ys[i] + (ys[i + 1] - ys[i]) * (v - xs[i]) / (xs[i + 1] - xs[i])
    return ys[-1]


def dove_vale(xs, ys, p):
    """Prima distanza in cui una tabella decrescente scende a p (interpolazione lineare)."""
    for i in range(len(xs) - 1):
        if ys[i] >= p >= ys[i + 1] and ys[i] != ys[i + 1]:
            return xs[i] + (xs[i + 1] - xs[i]) * (ys[i] - p) / (ys[i] - ys[i + 1])
    return xs[-1] if ys[-1] >= p else xs[0]


# --- vettori ---

def somma(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def diff(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def per(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def punto(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def croce(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norma(a):
    return math.sqrt(punto(a, a))


# --- arma ---

class Arma:
    def __init__(self, d):
        self.d = d
        self.nome = d["nome"]
        self.massa = d["massa_kg"]
        self.massa_vuota = d.get("massa_vuota_kg", self.massa)
        self.area = math.pi * d["diametro_m"] ** 2 / 4.0
        self.fasi = [(f["durata_s"], f["spinta_n"]) for f in d.get("fasi", [])]
        self.t_motore = sum(f[0] for f in self.fasi)
        g = d.get("guida", {})
        self.guida = g.get("tipo", "nessuna")
        self.n = g.get("navigazione", 4.0)
        self.g_max = g.get("g_max", 20.0)
        self.finezza = g.get("finezza_max", 0.0)
        self.cono = g.get("cercatore_cono_deg", 45.0)
        self.ritardo = g.get("ritardo_guida_s", 0.5)
        self.tempo_max = g.get("tempo_volo_max_s", 80.0)
        w = d.get("testata", {})
        self.spoletta = w.get("spoletta", "impatto")
        self.raggio_spoletta = w.get("raggio_spoletta_m", 0.0)

    def spinta(self, t):
        inizio = 0.0
        for durata, f in self.fasi:
            if t < inizio + durata:
                return f
            inizio += durata
        return 0.0

    def cd(self, mach):
        return interp(self.d["cd_mach"], self.d["cd"], mach)

    def impulso(self):
        return sum(durata * f for durata, f in self.fasi)


def simula(arma, pos, vel, rif=None, bersaglio=None, guida=True):
    """Integra come Balistica::avanza fino all'impatto col suolo piatto (z = 0), allo scoppio di prossimità o al tempo
    massimo. rif(t) → (pos, vel) o None: il punto che il cercatore insegue. bersaglio(t) → (pos, vel) per la spoletta."""
    h = SOTTOPASSO
    t = 0.0
    apice = pos[2]
    mach_max = 0.0
    d_min = 1e18
    while True:
        v = max(norma(vel), 1.0)
        rho, a_suono = isa(pos[2])
        mach_max = max(mach_max, v / a_suono)
        massa = (arma.massa - (arma.massa - arma.massa_vuota) * min(t / arma.t_motore, 1.0)
                 if arma.t_motore > 0.0 else arma.massa)
        q = 0.5 * rho * v * v
        res = q * arma.area * arma.cd(v / a_suono)
        f = arma.spinta(t)
        acc = per(vel, (f - res) / v / massa)
        acc = (acc[0], acc[1], acc[2] - G0)
        r_guida = rif(t) if (guida and rif and arma.guida != "nessuna" and t >= arma.ritardo) else None
        if r_guida:
            r = diff(r_guida[0], pos)
            rn = max(norma(r), 1.0)
            if punto(r, vel) / (rn * v) >= math.cos(math.radians(arma.cono)):
                w = diff(r_guida[1], vel)
                vc = -punto(r, w) / rn
                om = per(croce(r, w), 1.0 / (rn * rn))
                u = per(r, 1.0 / rn)
                g = per(croce(om, u), arma.n * vc)
                g = (g[0], g[1], g[2] + G0)
                g = diff(g, per(vel, punto(g, vel) / (v * v)))
                gm, lim = norma(g), arma.g_max * G0
                portanza = min(gm, lim)
                if gm > lim:
                    g = per(g, lim / gm)
                acc = somma(acc, g)
                if arma.finezza > 0.0:
                    cl = portanza * massa / max(q * arma.area, 1.0)
                    indotta = cl * cl / (4.0 * arma.cd(v / a_suono) * arma.finezza ** 2) * q * arma.area / massa
                    acc = somma(acc, per(vel, -indotta / v))
        p_prima = pos
        vel = somma(vel, per(acc, h))
        pos = somma(pos, per(vel, h))
        t += h
        apice = max(apice, pos[2])
        if bersaglio and arma.spoletta == "prossimita" and t > arma.ritardo:
            bp, bv = bersaglio(t)
            s = diff(p_prima, diff(bp, per(bv, h)))
            dd = diff(diff(pos, bp), s)
            ddd = punto(dd, dd)
            tt = min(max(-punto(s, dd) / ddd, 0.0), 1.0) if ddd > 0 else 1.0
            dist = norma(somma(s, per(dd, tt)))
            d_min = min(d_min, dist)
            if dist <= arma.raggio_spoletta:
                return esito("prossimita", t, pos, vel, apice, mach_max, dist)
        if pos[2] <= 0.0:
            return esito("impatto", t, pos, vel, apice, mach_max, d_min)
        if t > arma.tempo_max:
            return esito("perso", t, pos, vel, apice, mach_max, d_min)


def esito(come, t, pos, vel, apice, mach_max, dist):
    v = norma(vel)
    return {"esito": come, "t": t, "pos": pos, "v": v, "apice": apice, "mach_max": mach_max, "dist": dist,
            "angolo": math.degrees(math.asin(max(-1.0, min(1.0, -vel[2] / v))))}


# --- KAB-500L: richiamata dell'aereo e sgancio (dossier 17 §8.5) ---

def richiamata(v, h0, carico_g, gamma_deg):
    """Aereo a velocità costante che tira carico_g fino alla salita gamma_deg: (tempo, x, z) allo sgancio."""
    dt = 0.001
    t = x = 0.0
    z = h0
    gamma = 0.0
    while gamma < math.radians(gamma_deg):
        gamma += G0 * (carico_g - math.cos(gamma)) / v * dt
        x += v * math.cos(gamma) * dt
        z += v * math.sin(gamma) * dt
        t += dt
    return t, x, z


def sgancio(kab, v, x, z, gamma_deg, rif=None):
    g = math.radians(gamma_deg)
    return simula(kab, (x, 0.0, z), (v * math.cos(g), 0.0, v * math.sin(g)), rif=rif)


def laser_su(punto_bersaglio, t_accensione):
    return lambda t: (punto_bersaglio, (0.0, 0.0, 0.0)) if t >= t_accensione else None


# --- MIM-23B: lancio contro un bersaglio in volo rettilineo ---

ELEVAZIONE_MIN = 10.0     # STIMA [B]: il lanciatore M192 non spara sotto i 10° (il motore lo deciderà in difesa.cpp)
V_USCITA = 30.0           # m/s all'uscita dalla rotaia, STIMA [B]


def lancio(hawk, d_suolo, quota, v_bersaglio, verso=-1.0):
    """Bersaglio a d_suolo (m) sull'asse x, quota costante, velocità v_bersaglio lungo x (verso −1: in avvicinamento).
    Il lanciatore punta al punto d'incontro stimato a 700 m/s medi, alzato di 5° (STIMA)."""
    p0 = (d_suolo, 0.0, quota)
    vb = (verso * v_bersaglio, 0.0, 0.0)

    def bers(t):
        return somma(p0, per(vb, t)), vb
    t_stima = math.hypot(d_suolo, quota) / 700.0
    for _ in range(3):
        mira = somma(p0, per(vb, t_stima))
        t_stima = norma(mira) / 700.0
    el = max(math.degrees(math.atan2(mira[2], math.hypot(mira[0], mira[1]))) + 5.0, ELEVAZIONE_MIN)
    az = math.atan2(mira[1], mira[0])
    e = math.radians(el)
    v0 = (V_USCITA * math.cos(e) * math.cos(az), V_USCITA * math.cos(e) * math.sin(az), V_USCITA * math.sin(e))
    r = simula(hawk, (0.0, 0.0, 3.0), v0, rif=bers, bersaglio=bers)
    r["distanza_incontro"] = norma(r["pos"])
    return r


def lancio_a_distanza(hawk, distanza, quota, v_bersaglio):
    """Cerca la distanza di lancio per cui l'incontro avviene a `distanza` (m, obliqua dal lanciatore)."""
    lo, hi = distanza, distanza + v_bersaglio * 120.0
    r = None
    for _ in range(18):
        mezzo = 0.5 * (lo + hi)
        d_suolo = math.sqrt(max(mezzo * mezzo - quota * quota, 1.0))
        r = lancio(hawk, d_suolo, quota, v_bersaglio)
        if r["esito"] != "prossimita" or r["distanza_incontro"] > distanza:
            hi = mezzo
        else:
            lo = mezzo
    return r


# --- Kingery-Bulmash, pressione incidente al suolo (dossier 16 §2.4) ---

KB_PRESSIONE = [
    (0.2, 2.9, [7.2106, -2.1069, -0.3229, 0.1117, 0.0685]),
    (2.9, 23.8, [7.5938, -3.0523, 0.40977, 0.0261, -0.01267]),
    (23.8, 198.5, [6.0536, -1.4066]),
]


def kingery(w_kg, r_m):
    z = r_m / w_kg ** (1.0 / 3.0)
    for lo, hi, c in KB_PRESSIONE:
        if z <= hi or hi == KB_PRESSIONE[-1][1]:
            lz = math.log(min(max(z, lo), hi))
            return math.exp(sum(ci * lz ** i for i, ci in enumerate(c)))
    return 0.0


def raggio_kpa(w_kg, kpa):
    lo, hi = 0.5, 2000.0
    for _ in range(60):
        mezzo = 0.5 * (lo + hi)
        lo, hi = (mezzo, hi) if kingery(w_kg, mezzo) > kpa else (lo, mezzo)
    return lo


# --- tabella dei risultati ---

righe = []


def prova(nome, atteso, calcolato, ok, fonte=""):
    righe.append((nome, atteso, calcolato, "info" if ok is None else ("sì" if ok else "NO"), fonte))


def entro(x, centro, tol):
    return abs(x - centro) <= tol


def km(x):
    return f"{x / 1000:.2f} km".replace(".", ",")


def num(x, cifre=1, unita=""):
    s = f"{x:.{cifre}f}".replace(".", ",")
    return s + (" " + unita if unita else "")


def main():
    kab = Arma(leggi(os.path.join(RADICE, "data", "armi", "kab500l.toml")))
    hawk = Arma(leggi(os.path.join(RADICE, "data", "armi", "mim23b.toml")))
    v950 = 950.0 * KMH

    # 1. KAB-500L, balistica: casi del dossier 17 §8.5 (la guida corregge solo alla fine)
    r = simula(kab, (0.0, 0.0, 120.0), (v950, 0.0, 0.0))
    prova("KAB livellato 120 m: caduta", "5,0 s ±5%", num(r["t"], 2, "s"), entro(r["t"], 5.0, 0.25), "17 §8.5 c.1")
    prova("KAB livellato 120 m: avanzamento", "1277 m ±5%", num(r["pos"][0], 0, "m"),
          entro(r["pos"][0], 1277, 64), "17 §8.5 c.1")
    prova("KAB livellato 120 m: impatto", "11° ±2°, 252 m/s ±5%",
          f"{num(r['angolo'], 1)}°, {num(r['v'], 0)} m/s", entro(r["angolo"], 11, 2) and entro(r["v"], 252, 12.6),
          "17 §8.5 c.1")
    q_min = kab.d["guida"]["quota_min_m"]
    prova("KAB livellato 120 m: sgancio negato", f"quota < quota_min {num(q_min, 0)} m", "120 m", 120.0 < q_min,
          "17 §8.5 c.1")

    t_r, x_r, z_r = richiamata(v950, 120.0, 4.0, 20.0)
    prova("Cabrata 4 g a 20°: richiamata", "3,1 s; 804 m; sgancio a 261 m",
          f"{num(t_r, 2)} s; {num(x_r, 0)} m; {num(z_r, 0)} m",
          entro(t_r, 3.1, 0.15) and entro(x_r, 804, 40) and entro(z_r, 261, 13), "17 §8.5 c.2")
    if z_r < q_min:
        prova("Cabrata 4 g a 20°: sgancio permesso", f"quota ≥ {num(q_min, 0)} m", num(z_r, 0, "m"), False)
    r2 = sgancio(kab, v950, 0.0, z_r, 20.0)
    prova("Cabrata 20°: caduta", "20,5 s ±5%", num(r2["t"], 2, "s"), entro(r2["t"], 20.5, 1.0), "17 §8.5 c.2; 02 §5")
    prova("Cabrata 20°: distanza dallo sgancio", "4,57 km ±5%", km(r2["pos"][0]), entro(r2["pos"][0], 4570, 230),
          "17 §8.5 c.2; 02 §5 (4,6 km)")
    prova("Cabrata 20°: apice", "649 m ±5%", num(r2["apice"], 0, "m"), entro(r2["apice"], 649, 33), "17 §8.5 c.2")
    prova("Cabrata 20°: impatto", "28° ±2°, 230 m/s ±5%", f"{num(r2['angolo'], 1)}°, {num(r2['v'], 0)} m/s",
          entro(r2["angolo"], 28, 2) and entro(r2["v"], 230, 11.5), "17 §8.5 c.2")

    t3, x3, z3 = richiamata(v950, 120.0, 4.0, 30.0)
    r3 = sgancio(kab, v950, 0.0, z3, 30.0)
    prova("Cabrata 30°: sgancio, distanza, caduta", "430 m; 5,80 km; 28,9 s ±5%",
          f"{num(z3, 0)} m; {km(r3['pos'][0])}; {num(r3['t'], 1)} s",
          entro(z3, 430, 22) and entro(r3["pos"][0], 5800, 290) and entro(r3["t"], 28.9, 1.45), "17 §8.5 c.3")
    for gam, dist, tempo in ((15.0, 3770, 16.1), (45.0, 6480, 40.2)):
        _, _, zg = richiamata(v950, 120.0, 4.0, gam)
        rg = sgancio(kab, v950, 0.0, zg, gam)
        prova(f"Cabrata {num(gam, 0)}°: distanza, caduta", f"{km(dist)}; {num(tempo, 1)} s ±5%",
              f"{km(rg['pos'][0])}; {num(rg['t'], 1)} s",
              entro(rg["pos"][0], dist, 0.05 * dist) and entro(rg["t"], tempo, 0.05 * tempo), "17 §8.5 c.3b")
    for quota, dist, tempo in ((500, 2550, 10.3), (1000, 3550, 14.7), (3000, 5960, 26.0), (5000, 7570, 34.2)):
        rq = simula(kab, (0.0, 0.0, float(quota)), (v950, 0.0, 0.0))
        prova(f"KAB livellato {quota} m", f"{km(dist)} in {num(tempo, 1)} s ±5%",
              f"{km(rq['pos'][0])} in {num(rq['t'], 1)} s",
              entro(rq["pos"][0], dist, 0.05 * dist) and entro(rq["t"], tempo, 0.05 * tempo), "17 §8.5 c.4")
    prova("KAB: portata massima", "≥ 7,57 km (livellato da 5 km)", km(kab.d["guida"]["portata_max_m"]),
          kab.d["guida"]["portata_max_m"] >= 7570, "17 §8.5 c.4")

    # 2. KAB-500L guidata: laser negli ultimi 12 s (concept 02 §5), bersaglio a 4,6 km dallo sgancio
    t_laser = r2["t"] - 12.0
    for scarto in (0.0, -200.0, 200.0):
        b = (4600.0 + scarto, 0.0, 0.0)
        rg = sgancio(kab, v950, 0.0, z_r, 20.0, rif=laser_su(b, t_laser))
        errore = math.hypot(rg["pos"][0] - b[0], rg["pos"][1] - b[1])
        nome = "KAB guidata, bersaglio a 4,6 km" if scarto == 0 else f"KAB guidata, sgancio sbagliato di {num(scarto, 0)} m"
        prova(nome, "errore ≤ 7 m (CEP); 20,5 s ±1,5", f"{num(errore, 1)} m; {num(rg['t'], 1)} s",
              errore <= 7.0 and entro(rg["t"], 20.5, 1.5), "03 §2.8; 02 §5")

    # 3. MIM-23B
    isp = hawk.impulso() / ((hawk.massa - hawk.massa_vuota) * G0)
    prova("MIM-23B: impulso specifico", "220–250 s (propellente composito)", num(isp, 0, "s"), 220 <= isp <= 250,
          "STIMA [B]")
    # «1,5–40 km in quota» (04 §2.3): il caso di riferimento ha il bersaglio a 10 km, STIMA [B]
    r40 = lancio_a_distanza(hawk, 40000.0, 10000.0, 250.0)
    prova("MIM-23B: incontro a 40 km (bersaglio a 10 km, 250 m/s)", "~55 s ±10%",
          f"{num(r40['t'], 1)} s a {km(r40['distanza_incontro'])}",
          r40["esito"] == "prossimita" and entro(r40["t"], 55.0, 5.5), "04 §2.13")
    r6 = lancio_a_distanza(hawk, 40000.0, 6000.0, 250.0)
    prova("MIM-23B: incontro a 40 km (bersaglio a 6 km)", "info: aria più densa, più lento",
          f"{num(r6['t'], 1)} s, {num(r6['v'], 0)} m/s all'incontro", None, "04 §2.13")
    prova("MIM-23B: velocità media sui 40 km", "~700 m/s ±10%", num(r40["distanza_incontro"] / r40["t"], 0, "m/s"),
          entro(r40["distanza_incontro"] / r40["t"], 700, 70), "04 §2.13")
    prova("MIM-23B: Mach massimo", "2,5 ±0,2", num(r40["mach_max"], 2), entro(r40["mach_max"], 2.5, 0.2), "04 §2.3")
    prova("MIM-23B: velocità all'incontro a 40 km", "≥ 350 m/s (manovra ancora)", num(r40["v"], 0, "m/s"),
          r40["v"] >= 350, "STIMA [B]")
    ra = lancio(hawk, 15000.0, 17700.0, 250.0)
    prova("MIM-23B: bersaglio a 17,7 km di quota", "scoppio di prossimità entro tempo_volo_max",
          f"{ra['esito']} a {num(ra['t'], 1)} s, {km(ra['pos'][2])} di quota",
          ra["esito"] == "prossimita", "04 §2.3")
    rb = lancio_a_distanza(hawk, 20000.0, 100.0, 250.0)
    prova("MIM-23B: bassa quota (100 m), incontro a 20 km", "scoppio di prossimità",
          f"{rb['esito']} a {num(rb['t'], 1)} s, {km(rb['distanza_incontro'])}", rb["esito"] == "prossimita",
          "04 §2.3")
    rc = lancio(hawk, 1500.0, 300.0, 250.0)
    prova("MIM-23B: portata minima, 1,5 km", "scoppio di prossimità", f"{rc['esito']} a {num(rc['t'], 1)} s",
          rc["esito"] == "prossimita", "04 §2.3")

    # 4. Vulnerabilità del Prizrak
    pz = leggi(os.path.join(RADICE, "data", "danni", "prizrak.toml"))
    tab = next(c for c in pz["contro"] if c["testata"] == "frammentazione")
    xs, pd, pdan = tab["distanza_m"], tab["p_distruzione"], tab["p_danno"]
    r50 = dove_vale(xs, pd, 0.5)
    prova("Prizrak: r_50 contro l'HAWK", "10–15 m", num(r50, 1, "m"), 10.0 <= r50 <= 15.0, "06 §7.5")
    prova("Prizrak: tabelle decrescenti, danno ≥ distruzione", "sì", "",
          all(pd[i] >= pd[i + 1] and pdan[i] >= pdan[i + 1] for i in range(len(xs) - 1))
          and all(a >= b for a, b in zip(pdan, pd)), "FORMATO")
    scoppio = r40["dist"]
    pk = interp(xs, pd, scoppio)
    prova("MIM-23B a 40 km: distanza di scoppio della spoletta", "≤ raggio_spoletta", num(scoppio, 1, "m"), None,
          "motore: primo ingresso nel raggio")
    prova("Pk di un missile / di «Ripple Two»", "0,7–0,9 dichiarate (06 §7.5)",
          f"{num(pk, 2)} / {num(1 - (1 - pk) ** 2, 2)}", None, "06 §7.5")

    # 5. Vulnerabilità del sito: Kingery-Bulmash e scenario del dossier 16 §9.4
    w = leggi(os.path.join(RADICE, "data", "armi", "kab500l.toml"))["testata"]["massa_esplosivo_kg"]
    p20 = kingery(w, 20.0)
    prova(f"Kingery-Bulmash, {num(w, 0)} kg a 20 m", "76 kPa ±2%", num(p20, 1, "kPa"), entro(p20, 76.0, 1.5),
          "16 §9.5 c.4")
    sito = leggi(os.path.join(RADICE, "data", "danni", "sito_ihawk.toml"))
    soglie = {   # ruolo: (danno grave/fuori uso in kPa, danno leggero in kPa), dossier 16 §2.6
        "par": (70.0, 35.0, 20.0), "cwar": (70.0, 35.0, 20.0), "hpi": (70.0, 35.0, 20.0),
        "bcc": (140.0, 70.0, 35.0), "generatore": (200.0, 100.0, 70.0), "camion": (200.0, 100.0, 70.0),
        "lanciatore": (200.0, 100.0, 70.0),
    }
    for ruolo, (alta, bassa, lieve) in soglie.items():
        t = next(c for c in sito["ruoli"][ruolo]["contro"] if c["testata"] == "scoppio")
        r_d = dove_vale(t["distanza_m"], t["p_distruzione"], 0.5)
        r_l = dove_vale(t["distanza_m"], t["p_danno"], 0.5)
        lo, hi = raggio_kpa(w, alta), raggio_kpa(w, bassa)
        if ruolo in ("generatore", "lanciatore"):   # gasolio o motori dei missili presi dalle schegge (16 §3.2)
            hi *= 1.5
        ok = lo - 2.0 <= r_d <= hi + 2.0 and r_l >= raggio_kpa(w, lieve) and all(
            a >= b for a, b in zip(t["p_danno"], t["p_distruzione"]))
        prova(f"Sito, {ruolo}: 50% fuori uso / 50% danno",
              f"{num(lo, 0)}–{num(hi, 0)} m / ≥ {num(raggio_kpa(w, lieve), 0)} m",
              f"{num(r_d, 0)} m / {num(r_l, 0)} m", ok, "16 §2.4, §2.6")

    el = [e for e in leggi(os.path.join(RADICE, "data", "siti", "batteria_ihawk.toml"))["elementi"]
          if e["ruolo"] != "terrapieno"]
    hpi_a = next(e for e in el if e["nome"] == "HPI della sezione A")

    def p_su(e, quale, centro=hpi_a, cep=7.0):
        d = math.hypot(e["x"] - centro["x"], e["y"] - centro["y"])
        d = cep if e is centro else math.hypot(d, cep)
        t = next(c for c in sito["ruoli"][e["ruolo"]]["contro"] if c["testata"] == "scoppio")
        return interp(t["distanza_m"], t[quale], d)
    par = next(e for e in el if e["ruolo"] == "par")
    hpi_b = next(e for e in el if e["nome"] == "HPI della sezione B")
    gen_a = next(e for e in el if e["nome"] == "generatore della sezione A")
    lanc = [e for e in el if e["ruolo"] == "lanciatore"]
    prova("KAB sull'HPI A, a 7 m: HPI A fuori uso", "≥ 0,9", num(p_su(hpi_a, "p_distruzione"), 2),
          p_su(hpi_a, "p_distruzione") >= 0.9, "16 §9.4")
    prova("Stesso colpo: PAR a 53 m danneggiato", "buona probabilità (0,4–0,95)", num(p_su(par, "p_danno"), 2),
          0.4 <= p_su(par, "p_danno") <= 0.95, "16 §9.4")
    n_l = sum(p_su(e, "p_danno") for e in lanc)
    prova("Stesso colpo: lanciatori danneggiati (attesi)", "«qualcuno»: 0,5–2", num(n_l, 2), 0.5 <= n_l <= 2.0,
          "16 §9.4")
    prova("Stesso colpo: HPI B (120 m) fuori uso", "≤ 0,05: la sezione B resta", num(p_su(hpi_b, "p_distruzione"), 2),
          p_su(hpi_b, "p_distruzione") <= 0.05, "16 §9.4; 04 §2.3")
    prova("Stesso colpo: generatore A (23 m) fuori uso o in fiamme", "info", num(p_su(gen_a, "p_distruzione"), 2),
          None, "16 §9.4 punto 4")
    n_d = sum(p_su(e, "p_distruzione", par) for e in el)
    n_g = sum(p_su(e, "p_danno", par) for e in el)
    prova("KAB sul PAR (concept 02 §5): elementi fuori uso / danneggiati (attesi)", "info",
          f"{num(n_d, 1)} / {num(n_g, 1)} su {len(el)}", None, "02 §5")

    # stampa
    larghezze = [max(len(r[i]) for r in righe + [("Prova", "Atteso", "Calcolato", "Esito", "Fonte")]) for i in range(5)]
    intest = ("Prova", "Atteso", "Calcolato", "Esito", "Fonte")
    print("  ".join(s.ljust(larghezze[i]) for i, s in enumerate(intest)))
    print("  ".join("-" * n for n in larghezze))
    for r in righe:
        print("  ".join(s.ljust(larghezze[i]) for i, s in enumerate(r)))
    falliti = sum(1 for r in righe if r[3] == "NO")
    print(f"\n{len(righe) - falliti}/{len(righe)} righe senza errori" + (f", {falliti} NON PASSANO" if falliti else ""))
    return 1 if falliti else 0


if __name__ == "__main__":
    sys.exit(main())
