# Modello radar del gioco, dossier 06 §1.9 (docs/ricerca/06_modelli_radar_e_guerra_elettronica.md).
# Lo usano verifica.py e genera_firma.py. Il motore C++ deve riprodurre queste formule una per una: sono scritte
# anche in tools/radar/README.md.

import math
import tomllib

KA_M = 4.0 / 3.0 * 6371.0e3      # raggio terrestre efficace, terra di raggio 4/3 (§2.1) [A]


def leggi(percorso):
    with open(percorso, "rb") as f:
        return tomllib.load(f)


# --- Pd per una scansione, forme chiuse del §1.4 [A] ---------------------------------------------------------------

def pd_sw1(snr, pfa):
    return pfa ** (1.0 / (1.0 + snr))


def pd_sw3(snr, pfa):
    t = -math.log(pfa)
    a = 1.0 + snr / 2.0
    return math.exp(-t / a) * (1.0 + (snr / 2.0) * t / (a * a))


def pd_sw0(snr, pfa):
    return 0.5 * math.erfc(math.sqrt(math.log(1.0 / pfa)) - math.sqrt(snr + 0.5))


def pd(snr, pfa, swerling):
    if snr <= 0.0:
        return 0.0   # nessun segnale (notch, sotto l'orizzonte): i falsi allarmi non fanno tracce (§1.6)
    return {0: pd_sw0, 1: pd_sw1, 3: pd_sw3}[swerling](snr, pfa)


def snr_richiesto(pd_voluta, pfa, swerling):
    """S/N (lineare) che dà pd_voluta. SW1 in forma chiusa, gli altri per bisezione in dB."""
    if swerling == 1:
        return math.log(pfa) / math.log(pd_voluta) - 1.0
    lo, hi = -20.0, 60.0
    for _ in range(100):
        mezzo = 0.5 * (lo + hi)
        if pd(10.0 ** (mezzo / 10.0), pfa, swerling) < pd_voluta:
            lo = mezzo
        else:
            hi = mezzo
    return 10.0 ** (0.5 * (lo + hi) / 10.0)


# --- equazione radar calibrata (§1.9) ------------------------------------------------------------------------------

def k_r(radar):
    """K_r [m²] tale che SNR = K_r·σ/R⁴, calibrata su (r_rif_km, sigma_rif_m2, pd_rif, pfa, swerling_rif)."""
    s = snr_richiesto(radar["pd_rif"], radar["pfa"], radar["swerling_rif"])
    return s * (radar["r_rif_km"] * 1e3) ** 4 / radar["sigma_rif_m2"]


def snr(kr, sigma_m2, r_m):
    return kr * sigma_m2 / r_m ** 4


def portata_libera_km(radar, sigma_m2, pd_voluta=0.5, swerling=1):
    """Distanza in spazio libero alla quale la Pd per scansione vale pd_voluta."""
    s = snr_richiesto(pd_voluta, radar["pfa"], swerling)
    return (k_r(radar) * sigma_m2 / s) ** 0.25 / 1e3


# --- conferme: M su N e cumulativa (§1.6) [A] -----------------------------------------------------------------------

def almeno_m(pds, m):
    """Probabilità di almeno m rivelazioni su len(pds) scansioni indipendenti con Pd diverse (binomiale di Poisson)."""
    dist = [1.0]
    for p in pds:
        nuova = [0.0] * (len(dist) + 1)
        for k, q in enumerate(dist):
            nuova[k] += q * (1.0 - p)
            nuova[k + 1] += q * p
        dist = nuova
    return sum(dist[m:])


# --- propagazione: orizzonte 4/3 e geometria (§2.1) [A] ------------------------------------------------------------

def orizzonte_km(h1_m, h2_m):
    return (math.sqrt(2.0 * KA_M * h1_m + h1_m ** 2) + math.sqrt(2.0 * KA_M * h2_m + h2_m ** 2)) / 1e3


def geometria(d_km, h_radar_m, h_bersaglio_m):
    """Radar e bersaglio su una terra liscia di raggio 4/3, a distanza al suolo d_km.

    Restituisce (R in m, elevazione del bersaglio vista dal radar in gradi, elevazione del radar vista dal bersaglio
    in gradi, positiva verso l'alto, visibile sopra l'orizzonte)."""
    phi = d_km * 1e3 / KA_M
    ra, rb = KA_M + h_radar_m, KA_M + h_bersaglio_m
    ax, ay = 0.0, ra
    bx, by = rb * math.sin(phi), rb * math.cos(phi)
    dx, dy = bx - ax, by - ay
    r = math.hypot(dx, dy)
    # elevazione rispetto all'orizzontale locale (perpendicolare al raggio terrestre in quel punto)
    el_radar = math.degrees(math.asin((dx * ax + dy * ay) / (r * ra)))
    el_bersaglio = math.degrees(math.asin((-dx * bx - dy * by) / (r * rb)))
    visibile = d_km <= orizzonte_km(h_radar_m, h_bersaglio_m)
    return r, el_radar, el_bersaglio, visibile


# --- Doppler (§3.2, §3.4) --------------------------------------------------------------------------------------------

def nel_notch(radar, v_radiale_ms):
    """MTI, PD e CW: un bersaglio con |v_r| (rispetto al terreno) sotto v_min sparisce (dossier 04 §6.2, 06 §3.4)."""
    return radar["elaborazione"] != "nessuna" and abs(v_radiale_ms) < radar["v_min_ms"]


# --- RCS del bersaglio (§4.4) [B] ----------------------------------------------------------------------------------

def _catmull_rom(p0, p1, p2, p3, t):
    return 0.5 * (2.0 * p1 + (-p0 + p2) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t * t
                  + (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t * t * t)


def piega_az(az_deg):
    """Azimut nel riferimento dell'aereo piegato in [0, 180] (simmetria destra-sinistra)."""
    return abs((az_deg + 180.0) % 360.0 - 180.0)


def _interp_banda(bande, f_ghz):
    """(i, j, t) per interpolare in log10(f) tra le bande i e j; fuori dalla tabella si tiene la banda estrema."""
    if f_ghz <= bande[0]:
        return 0, 0, 0.0
    if f_ghz >= bande[-1]:
        n = len(bande) - 1
        return n, n, 0.0
    for i in range(len(bande) - 1):
        if bande[i] <= f_ghz <= bande[i + 1]:
            t = math.log10(f_ghz / bande[i]) / math.log10(bande[i + 1] / bande[i])
            return i, i + 1, t
    raise ValueError(f_ghz)


class Firma:
    def __init__(self, dati):
        self.d = dati
        self.bande = dati["bande_ghz"]
        self.az = dati["az_deg"]
        self.el = dati["el_deg"]
        self.passo = self.az[1] - self.az[0]
        assert all(abs(a - i * self.passo) < 1e-9 for i, a in enumerate(self.az)) and self.az[-1] == 180.0

    def _riga_az(self, riga, az):
        n = len(self.az) - 1                       # 18 intervalli tra 0 e 180

        def v(i):                                  # periodica su 360° e speculare: v(−1) = v(1), v(19) = v(17)
            i %= 2 * n
            return riga[2 * n - i] if i > n else riga[i]
        k = min(int(az // self.passo), n - 1)
        t = az / self.passo - k
        return _catmull_rom(v(k - 1), v(k), v(k + 1), v(k + 2), t)

    def base_db(self, b, az, el):
        """σ_base in dBsm per la banda di indice b: Catmull-Rom in azimut, lineare in elevazione."""
        tab = self.d["base_dbsm"][b]
        el = max(self.el[0], min(self.el[-1], el))
        for i in range(len(self.el) - 1):
            if self.el[i] <= el <= self.el[i + 1]:
                t = (el - self.el[i]) / (self.el[i + 1] - self.el[i])
                return (1.0 - t) * self._riga_az(tab[i], az) + t * self._riga_az(tab[i + 1], az)
        raise ValueError(el)

    def sigma_banda(self, b, az, el, configurazioni=()):
        """RCS in m² nella banda di indice b: base + picchi, × configurazioni. az già piegato in [0, 180]."""
        sigma = 10.0 ** (self.base_db(b, az, el) / 10.0)
        for p in self.d.get("picchi", []):
            sigma += (10.0 ** (p["dbsm"][b] / 10.0) * math.exp(-0.5 * ((az - p["az_deg"]) / p["larghezza_deg"]) ** 2)
                      * math.exp(-0.5 * (el / p["el_larghezza_deg"]) ** 2))
        for nome in configurazioni:
            righe = [c for c in self.d.get("configurazioni", []) if c["nome"] == nome]
            if not righe:
                raise KeyError(f"configurazione sconosciuta: {nome}")
            for c in righe:                        # vale la prima riga che contiene la direzione
                if c["az_deg"][0] <= az <= c["az_deg"][1] and c["el_deg"][0] <= el <= c["el_deg"][1]:
                    sigma *= 10.0 ** (c["db"][b] / 10.0)
                    break
        return sigma

    def sigma(self, f_ghz, az_deg, el_deg, configurazioni=()):
        """RCS in m² alla frequenza f, azimut (0 = di fronte) ed elevazione (positiva = visto da sopra): σ delle due
        bande vicine, interpolata in dB e log10(f)."""
        az = piega_az(az_deg)
        el = max(-90.0, min(90.0, el_deg))
        i, j, t = _interp_banda(self.bande, f_ghz)
        a = 10.0 * math.log10(self.sigma_banda(i, az, el, configurazioni))
        if j == i:
            return 10.0 ** (a / 10.0)
        b = 10.0 * math.log10(self.sigma_banda(j, az, el, configurazioni))
        return 10.0 ** (((1.0 - t) * a + t * b) / 10.0)


# --- ricevitore a una via (§6.1) [A] --------------------------------------------------------------------------------

def portata_intercettazione_km(p_t_w, g_t_db, f_ghz, s_min_dbm, g_i_db, l_i_db):
    lam = 0.299792458 / f_ghz
    s_min_w = 10.0 ** ((s_min_dbm - 30.0) / 10.0)
    num = p_t_w * 10.0 ** (g_t_db / 10.0) * 10.0 ** (g_i_db / 10.0) * lam ** 2
    return math.sqrt(num / ((4.0 * math.pi) ** 2 * s_min_w * 10.0 ** (l_i_db / 10.0))) / 1e3
