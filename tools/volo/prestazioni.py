"""Verifica le prestazioni del Prizrak con un modello a punto-massa e le confronta con le righe [[prestazioni]].

Uso: python3 -I tools/volo/prestazioni.py [aereo.toml]      (predefinito: data/aerei/prizrak/aereo.toml)

Legge solo aereo.toml (tomllib) e usa le formule del dossier 09: ISA della §1.5, polare della §2.4 (CL dalla tabella,
K a tratti, K supersonico di Raymer, resistenza d'onda), spinta della §4.2 (lapse × spinta al banco), consumo con la
forma di Mattingly della §4.2. Volo livellato o virata coordinata, senza transitori: è il controllo delle tabelle,
non del modello a 6 gradi di libertà del motore C++.
Stampa una tabella con valore atteso, calcolato, scarto ed ESITO; esce con codice 1 se una prova non passa.
"""
import math
import os
import re
import sys
import tomllib

QUI = os.path.dirname(os.path.abspath(__file__))
PREDEFINITO = os.path.join(QUI, "..", "..", "data", "aerei", "prizrak", "aereo.toml")

G0 = 9.80665
R_ARIA = 287.053
KGF = 9.80665

# Limiti d'esercizio (non fisici), gli stessi di comandi_volo.toml e del dossier 09
Q_MAX = 73800.0        # Pa, pressione dinamica massima (§7.1: 1250 km/h al suolo)
MACH_MAX = 1.70        # limite di progetto della presa e della vernice (§4.3, §7.1)
NZ_MAX = 7.0           # g, limitatore OPR (§3.2)
ALFA_MAX = 24.0        # gradi, limitatore OPR (§3.2)
PS_TANGENZA = 5.0      # m/s, definizione della tangenza pratica (§7.1)
# Velocità di crociera delle prove di consumo (§7.1), per quota in m
CROCIERA_MACH = {100: 0.69, 11000: 0.85}


def interp(x, xs, ys):
    """Interpolazione lineare bloccata agli estremi, come Tabella1D del motore C++."""
    if x <= xs[0]:
        return ys[0]
    if x >= xs[-1]:
        return ys[-1]
    for i in range(len(xs) - 1):
        if x <= xs[i + 1]:
            t = (x - xs[i]) / (xs[i + 1] - xs[i])
            return ys[i] + t * (ys[i + 1] - ys[i])
    return ys[-1]


def interp2(r, c, righe, colonne, valori):
    """Come Tabella2D: righe = primo ingresso, colonne = secondo, bloccata agli estremi."""
    per_riga = [interp(c, colonne, valori[i]) for i in range(len(righe))]
    return interp(r, righe, per_riga)


def isa(h):
    """(T, p, ρ, a) fino a 20 km, quota geopotenziale (dossier 09 §1.5)."""
    if h <= 11000.0:
        t = 288.15 - 0.0065 * h
        p = 101325.0 * (t / 288.15) ** 5.25588
    else:
        t = 216.65
        p = 22632.0 * math.exp(-G0 * (h - 11000.0) / (R_ARIA * t))
    rho = p / (R_ARIA * t)
    return t, p, rho, math.sqrt(1.4 * R_ARIA * t)


class Prizrak:
    def __init__(self, dati):
        rif, ms, aero, mot = dati["riferimenti"], dati["masse"], dati["aero"], dati["motore"]
        self.s = rif["superficie_m2"]
        self.massa = ms.get("massa_prova_kg",
                            ms["vuoto_kg"] + ms["pilota_kg"] + ms["carico_kg"] + ms["carburante_massimo_kg"] / 2)
        por, res = aero["portanza"], aero["resistenza"]
        self.alfa, self.cl = por["alfa_deg"], por["cl"]
        self.cl_mach, self.cl_fattore = por["mach"], por["fattore_mach"]
        self.cd0 = res["cd0"]
        self.onda_mach, self.onda = res["mach"], res["dcd_onda"]
        self.k_sub, self.cl_rottura, self.k_alto = res["k_subsonico"], res["cl_rottura"], res["k_alto"]
        self.cl_k_alto = max(self.cl)          # K vale k_alto al CL massimo della tabella (§2.3: 1,05)
        self.ar, self.freccia = res["allungamento"], math.radians(res["freccia_bordo_attacco_deg"])
        self.n_mot = mot["numero"]
        self.f_secco = mot["spinta_secco_kgf"] * KGF
        self.f_pb = mot["spinta_postbruciatore_kgf"] * KGF
        self.quote_km, self.lapse_mach = mot["quote_km"], mot["lapse_mach"]
        self.lapse_secco, self.lapse_pb = mot["lapse_secco"], mot["lapse_postbruciatore"]
        self.tsfc_secco, self.tsfc_pb = mot["consumo_secco"], mot["consumo_postbruciatore"]
        self.peso = self.massa * G0

    # --- aerodinamica (§2.4) ---
    def cl_max(self, mach):
        return interp(ALFA_MAX, self.alfa, self.cl) * interp(mach, self.cl_mach, self.cl_fattore)

    def k_raymer(self, mach):
        b = math.sqrt(mach * mach - 1.0)
        return self.ar * (mach * mach - 1.0) * math.cos(self.freccia) / (4.0 * self.ar * b - 2.0)

    def k_subsonico(self, cl):
        cl = abs(cl)
        if cl <= self.cl_rottura:
            return self.k_sub
        t = min(1.0, (cl - self.cl_rottura) / (self.cl_k_alto - self.cl_rottura))
        return self.k_sub + t * (self.k_alto - self.k_sub)

    def k(self, cl, mach):
        """K subsonico a tratti fino a M 0,95; Raymer da M 1,05; fra i due lineare in Mach verso Raymer(M 1,05).
        È il raccordo di engine/nucleo/src/volo.cpp (la formula di Raymer vale 0 a M 1 e non è definita appena sopra)."""
        if mach <= 0.95:
            return self.k_subsonico(cl)
        k_sup = self.k_raymer(max(mach, 1.05))
        t = min(1.0, (mach - 0.95) / 0.10)
        return self.k_subsonico(cl) + (k_sup - self.k_subsonico(cl)) * t

    def cd(self, cl, mach):
        return self.cd0 + interp(mach, self.onda_mach, self.onda) + self.k(cl, mach) * cl * cl

    # --- motore (§4.2) ---
    def spinta(self, h, mach, pb):
        if pb:
            return self.n_mot * self.f_pb * interp2(h / 1000.0, mach, self.quote_km, self.lapse_mach, self.lapse_pb)
        return self.n_mot * self.f_secco * interp2(h / 1000.0, mach, self.quote_km, self.lapse_mach, self.lapse_secco)

    def consumo_specifico(self, h, mach, x, pb):
        """TSFC in kg/(kgf·h), forma di Mattingly riscalata sull'AL-31F; x = spinta / spinta di massimale."""
        t = isa(h)[0]
        rad_theta = math.sqrt(t / 288.15 * (1.0 + 0.2 * mach * mach))
        if pb:
            return (1.6 + 0.27 * mach) * rad_theta * self.tsfc_pb / 1.6
        if x > 0.7:
            f = 0.893 + 1.19 * (x - 0.7) ** 2
        else:
            f = 0.893 + 0.8 * (0.7 - x) ** 2
        return (0.9 + 0.30 * mach) * rad_theta * self.tsfc_secco / 0.9 * f

    # --- punto-massa ---
    def stato(self, h, mach, n=1.0):
        """(V, q, CL, D) in volo livellato o in virata al fattore di carico n."""
        _, _, rho, a = isa(h)
        v = mach * a
        q = 0.5 * rho * v * v
        cl = n * self.peso / (q * self.s)
        return v, q, cl, q * self.s * self.cd(cl, mach)

    def eccesso(self, h, mach, pb):
        v, q, cl, d = self.stato(h, mach)
        if cl > self.cl_max(mach):
            return -1.0
        return self.spinta(h, mach, pb) - d

    def mach_spinta(self, h, pb):
        """Primo Mach sopra la zona di volo dove la spinta non basta più (accelerando in volo livellato)."""
        m = 0.3
        while m < 2.6 and self.eccesso(h, m, pb) < 0.0:
            m += 0.01
        if m >= 2.6:
            return None
        while m < 2.6 and self.eccesso(h, m, pb) >= 0.0:
            m += 0.01
        lo, hi = m - 0.01, m
        for _ in range(40):
            mid = 0.5 * (lo + hi)
            if self.eccesso(h, mid, pb) >= 0.0:
                lo = mid
            else:
                hi = mid
        return lo

    def velocita_massima(self, h, pb, limiti=True):
        """(Mach, km/h, che cosa limita)."""
        a, rho = isa(h)[3], isa(h)[2]
        m_sp = self.mach_spinta(h, pb)
        candidati = [(m_sp, "spinta")]
        if limiti:
            candidati.append((math.sqrt(2.0 * Q_MAX / rho) / a, "q"))
            candidati.append((MACH_MAX, "Mach di progetto"))
        m, limite = min(candidati)
        return m, m * a * 3.6, limite

    def ps(self, h, mach, pb):
        v, _, cl, d = self.stato(h, mach)
        if cl > self.cl_max(mach):
            return None
        return (self.spinta(h, mach, pb) - d) * v / self.peso

    def rateo_salita(self, h, pb=True):
        """Energia specifica massima Ps al variare del Mach, fino al Mach di progetto: (m/s, Mach)."""
        migliore = (-1e9, 0.0)
        m = 0.2
        while m <= MACH_MAX:
            p = self.ps(h, m, pb)
            if p is not None and p > migliore[0]:
                migliore = (p, m)
            m += 0.005
        return migliore

    def tangenza(self, pb):
        lo, hi = 8000.0, 20000.0
        for _ in range(40):
            mid = 0.5 * (lo + hi)
            if self.rateo_salita(mid, pb)[0] >= PS_TANGENZA:
                lo = mid
            else:
                hi = mid
        return lo

    def virata_sostenuta(self, h, pb=True):
        """Rateo di virata sostenuta migliore: (°/s, Mach, n)."""
        _, _, rho, a = isa(h)
        migliore = (0.0, 0.0, 1.0)
        m = 0.25
        while m <= 1.3:
            v = m * a
            q = 0.5 * rho * v * v
            cd_disp = self.spinta(h, m, pb) / (q * self.s)
            # CL che spende tutta la spinta: CD(CL) cresce con CL, bisezione
            lo, hi = 0.0, self.cl_max(m)
            if self.cd(hi, m) <= cd_disp:
                cl = hi
            else:
                for _ in range(50):
                    mid = 0.5 * (lo + hi)
                    if self.cd(mid, m) <= cd_disp:
                        lo = mid
                    else:
                        hi = mid
                cl = lo
            n = min(cl * q * self.s / self.peso, NZ_MAX)
            if n > 1.0:
                w = math.degrees(G0 * math.sqrt(n * n - 1.0) / v)
                if w > migliore[0]:
                    migliore = (w, m, n)
            m += 0.005
        return migliore

    def consumo_crociera(self, h, mach):
        """kg/km in volo livellato; (kg/km, L/D, regime x)."""
        v, _, cl, d = self.stato(h, mach)
        mil = self.spinta(h, mach, False)
        pb = d > mil
        x = d / mil
        tsfc = self.consumo_specifico(h, mach, x, pb)
        portata = tsfc * d / KGF               # kg/h
        return portata / (v * 3.6), self.peso / d, x


def quota(testo):
    return 0.0 if testo == "suolo" else float(testo[:-1])


def calcola(aereo, prova):
    """Valore calcolato e nota per il nome della prova; None se il nome non è riconosciuto."""
    m = re.fullmatch(r"velocita_(massima|spinta)(_secco)?_(suolo|\d+m)_(kmh|mach)", prova)
    if m:
        h = quota(m.group(3))
        mach, kmh, limite = aereo.velocita_massima(h, m.group(2) is None, m.group(1) == "massima")
        nota = f"M {mach:.3f} = {kmh:.0f} km/h, limite: {limite}"
        if limite != "spinta":
            m_sp = aereo.mach_spinta(h, m.group(2) is None)
            nota += f"; la spinta da sola darebbe M {m_sp:.3f}" if m_sp else "; spinta oltre M 2,6"
        return (kmh if m.group(4) == "kmh" else mach), nota
    m = re.fullmatch(r"rateo_salita(_secco)?_(suolo|\d+m)_ms", prova)
    if m:
        p, mach = aereo.rateo_salita(quota(m.group(2)), m.group(1) is None)
        return p, f"a M {mach:.2f}"
    m = re.fullmatch(r"virata_sostenuta(_secco)?_(suolo|\d+m)_gradi_s", prova)
    if m:
        w, mach, n = aereo.virata_sostenuta(quota(m.group(2)), m.group(1) is None)
        return w, f"a M {mach:.2f}, {n:.2f} g"
    m = re.fullmatch(r"tangenza_(secco|postbruciatore)_m", prova)
    if m:
        return aereo.tangenza(m.group(1) == "postbruciatore"), f"Ps = {PS_TANGENZA:.0f} m/s"
    m = re.fullmatch(r"consumo_crociera_(\d+m)_kg_km", prova)
    if m:
        h = quota(m.group(1))
        mach = CROCIERA_MACH.get(int(h))
        if mach is None:
            return None
        kg_km, ld, x = aereo.consumo_crociera(h, mach)
        return kg_km, f"M {mach:.2f}, L/D {ld:.2f}, {x * 100:.0f}% del massimale"
    return None


def main():
    percorso = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else PREDEFINITO)
    with open(percorso, "rb") as f:
        dati = tomllib.load(f)
    aereo = Prizrak(dati)
    print(f"{dati.get('nome', percorso)} — massa di prova {aereo.massa:.0f} kg, ISA")
    print(f"limiti d'esercizio: q ≤ {Q_MAX / 1000:.1f} kPa, M ≤ {MACH_MAX:.2f}, n ≤ {NZ_MAX:.0f} g, α ≤ {ALFA_MAX:.0f}°")
    print()
    intestazione = f"{'prova':40} {'atteso':>9} {'calcolato':>10} {'scarto':>8} {'toll.':>6}  ESITO  nota"
    print(intestazione)
    print("-" * (len(intestazione) + 40))
    falliti = 0
    for riga in dati.get("prestazioni", []):
        prova, atteso, toll = riga["prova"], riga["valore"], riga["tolleranza"]
        risultato = calcola(aereo, prova)
        if risultato is None:
            print(f"{prova:40} {atteso:9.3f} {'—':>10} {'—':>8} {toll * 100:5.0f}%  NOTA?  nome di prova non riconosciuto")
            falliti += 1
            continue
        valore, nota = risultato
        scarto = (valore - atteso) / atteso
        esito = "OK" if abs(scarto) <= toll else "FUORI"
        falliti += esito != "OK"
        print(f"{prova:40} {atteso:9.3f} {valore:10.3f} {scarto * 100:+7.1f}% {toll * 100:5.0f}%  {esito:5}  {nota}")
    print()
    print("tutte le prove passano" if falliti == 0 else f"{falliti} prove fuori tolleranza")
    return 1 if falliti else 0


if __name__ == "__main__":
    sys.exit(main())
