# Verifica dei dati radar (data/radar/*.toml, data/aerei/prizrak/firma.toml, data/sensori/spo15.toml) sui casi di
# prova del dossier 06 §9.2 e sui controlli del §9.6. Modello del §1.9, formule in tools/radar/modello.py e README.
# Uso: python3 -I tools/radar/verifica.py        (esce con 1 se una prova non passa)
#
# Il multipath (dossier 06 §2.3) NON è modellato: il motore per ora non lo fa. Le righe «terreno» e «mare» del caso di
# prova 1 non sono quindi verificate; solo lo spazio libero (con l'orizzonte 4/3, senza terreno).

import math
import os
import sys

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
sys.path.insert(0, QUI)
import modello as m  # noqa: E402

V_PRIZRAK = 250.0        # m/s, dossier 06 §9.2
AZ_FRONTALE, AZ_LATERALE, AZ_TRAVERSO = 0.0, 75.0, 90.0   # laterale = centro del settore 60–120° fuori dai picchi


def carica():
    radar = {}
    for nome in ("an_tps43e", "an_mpq50_par", "an_mpq55_cwar", "an_mpq57_hpi"):
        radar[nome] = m.leggi(os.path.join(RADICE, "data", "radar", nome + ".toml"))
        radar[nome]["_kr"] = m.k_r(radar[nome])
    firma = m.Firma(m.leggi(os.path.join(RADICE, "data", "aerei", "prizrak", "firma.toml")))
    spo = m.leggi(os.path.join(RADICE, "data", "sensori", "spo15.toml"))
    return radar, firma, spo


def valuta(r, firma, d_km, h_t, az, configurazioni=(), doppler=True, orizzonte=True):
    """Pd per una scansione: radar a terra, Prizrak in volo livellato a h_t, a distanza al suolo d_km, con la linea di
    vista verso il radar a az gradi dal muso. Restituisce (pd, sigma)."""
    rr, el_r, el_t, vis = m.geometria(d_km, r["h_antenna_m"], h_t)
    if orizzonte and not vis:
        return 0.0, 0.0
    if not (r["el_min_deg"] <= el_r <= r["el_max_deg"]):
        return 0.0, 0.0
    v_r = V_PRIZRAK * math.cos(math.radians(az)) * math.cos(math.radians(el_t))
    if doppler and m.nel_notch(r, v_r):
        return 0.0, 0.0
    sigma = firma.sigma(r["f_ghz"], az, el_t, configurazioni)
    return m.pd(m.snr(r["_kr"], sigma, rr), r["pfa"], firma.d["swerling"]), sigma


def primo_da_lontano(cond, d_max, passo=0.25):
    """Prima distanza, venendo da d_max verso il radar, in cui cond(d) è vera (bisezione sul passo)."""
    d = d_max
    while d > 0.0:
        if cond(d):
            lo, hi = d, min(d + passo, d_max)
            if hi == lo:
                return d
            for _ in range(40):
                mezzo = 0.5 * (lo + hi)
                lo, hi = (mezzo, hi) if cond(mezzo) else (lo, mezzo)
            return lo
        d -= passo
    return 0.0


def d_max(r, h_t, orizzonte=True):
    return m.orizzonte_km(r["h_antenna_m"], h_t) if orizzonte else 1500.0


def portata(r, firma, h_t, az, pd_voluta=0.5, **kw):
    return primo_da_lontano(lambda d: valuta(r, firma, d, h_t, az, **kw)[0] >= pd_voluta,
                            d_max(r, h_t, kw.get("orizzonte", True)))


def passo_scansione_km(r):
    return V_PRIZRAK * 60.0 / r["giri_min"] / 1e3


def traccia(r, firma, h_t, az, p_voluta=0.9, **kw):
    """Distanza a cui la logica M su N, sulle ultime N scansioni dell'avvicinamento, apre la traccia con p_voluta."""
    mm, nn = r["m_di_n"]
    dd = passo_scansione_km(r)

    def cond(d):
        return m.almeno_m([valuta(r, firma, d + k * dd, h_t, az, **kw)[0] for k in range(nn)], mm) >= p_voluta
    return primo_da_lontano(cond, d_max(r, h_t) - (nn - 1) * dd)


def cumulativa(r, firma, h_t, az, p_voluta=0.9, **kw):
    """Distanza a cui la Pd cumulativa dell'avvicinamento raggiunge p_voluta; prima scansione all'orizzonte."""
    dd = passo_scansione_km(r)
    d, mancata = d_max(r, h_t), 1.0
    while d > 0.0:
        mancata *= 1.0 - valuta(r, firma, d, h_t, az, **kw)[0]
        if 1.0 - mancata >= p_voluta:
            return d
        d -= dd
    return 0.0


def db(x):
    return 10.0 * math.log10(x)


# --- tabella ---------------------------------------------------------------------------------------------------------

RIGHE = []


def prova(nome, atteso, calcolato, toll, modo="rel", unita=""):
    """modo: rel (toll frazione), abs (toll nelle unità), in (atteso = (min, max)), si_no (booleani)."""
    if modo == "rel":
        scarto = (calcolato - atteso) / atteso if atteso else float("inf")
        ok = abs(scarto) <= toll
        s_scarto, s_toll = f"{100 * scarto:+.1f}%", f"±{100 * toll:.0f}%"
    elif modo == "abs":
        scarto = calcolato - atteso
        ok = abs(scarto) <= toll + 1e-12
        s_scarto, s_toll = f"{scarto:+.3g}", f"±{toll:g}"
    elif modo == "in":
        ok = atteso[0] <= calcolato <= atteso[1]
        s_scarto, s_toll = "", "intervallo"
    else:
        ok = bool(atteso) == bool(calcolato)
        s_scarto, s_toll = "", ""
    if modo == "si_no":
        s_att, s_calc = ("sì" if atteso else "no"), ("sì" if calcolato else "no")
    elif modo == "in":
        s_att, s_calc = f"{atteso[0]:g}–{atteso[1]:g}{unita}", f"{calcolato:.3g}{unita}"
    else:
        s_att, s_calc = f"{atteso:.4g}{unita}", f"{calcolato:.4g}{unita}"
    RIGHE.append((nome, s_att, s_calc, s_scarto, s_toll, "OK" if ok else "NO"))


def gruppo(titolo):
    RIGHE.append((titolo,))


def stampa():
    larg = [max(len(r[i]) for r in RIGHE if len(r) > 1) for i in range(6)]
    larg = [max(w, len(h)) for w, h in zip(larg, ("Prova", "Atteso", "Calcolato", "Scarto", "Toll.", "Esito"))]
    intest = ("Prova", "Atteso", "Calcolato", "Scarto", "Toll.", "Esito")
    linea = "  ".join(h.ljust(larg[0]) if i == 0 else h.rjust(larg[i]) for i, h in enumerate(intest))
    print(linea)
    print("-" * len(linea))
    for r in RIGHE:
        if len(r) == 1:
            print(f"\n[{r[0]}]")
        else:
            print("  ".join(c.ljust(larg[0]) if i == 0 else c.rjust(larg[i]) for i, c in enumerate(r)))


# --- prove -----------------------------------------------------------------------------------------------------------

def main():
    radar, firma, spo = carica()
    par, cwar, hpi, tps = radar["an_mpq50_par"], radar["an_mpq55_cwar"], radar["an_mpq57_hpi"], radar["an_tps43e"]

    gruppo("Formule (dossier 06 §1.4, §1.6, §2.1, §9.6)")
    prova("S/N richiesto SW1, Pd 0,5, Pfa 1e-6 (esatto)", 12.8, db(m.snr_richiesto(0.5, 1e-6, 1)), 0.1, "abs", " dB")
    prova("S/N richiesto SW1, Pd 0,9, Pfa 1e-6 (esatto)", 21.1, db(m.snr_richiesto(0.9, 1e-6, 1)), 0.1, "abs", " dB")
    prova("S/N richiesto SW0, Pd 0,5 (North; Albersheim 11,2)", 11.2, db(m.snr_richiesto(0.5, 1e-6, 0)), 0.3, "abs", " dB")
    prova("S/N richiesto SW3, Pd 0,9 (Shnidman 17,2)", 17.2, db(m.snr_richiesto(0.9, 1e-6, 3)), 0.3, "abs", " dB")
    for p, att23, att35 in ((0.5, 0.50, 0.50), (0.7, 0.78, 0.84), (0.3, 0.22, 0.16)):
        prova(f"M su N: Pd {p:g}, 2 su 3", att23, m.almeno_m([p] * 3, 2), 0.005, "abs")
        prova(f"M su N: Pd {p:g}, 3 su 5", att35, m.almeno_m([p] * 5, 3), 0.005, "abs")
    prova("Orizzonte 4/3: antenna 4 m, bersaglio 100 m", 49.5, m.orizzonte_km(4, 100), 0.01, unita=" km")
    prova("Orizzonte 4/3: antenna 4 m, bersaglio 3000 m", 234.0, m.orizzonte_km(4, 3000), 0.01, unita=" km")
    prova("Orizzonte 4/3: 9000 m, bersaglio 100 m", 432.0, m.orizzonte_km(9000, 100), 0.01, unita=" km")
    for s, att in ((3.0, 96.0), (2.4, 91.0), (1.0, 73.0)):
        prova(f"PAR calibrato: portata su {s:g} m² (Jane's)", att, m.portata_libera_km(par, s), 1.0, "abs", " km")
    for nome, r in radar.items():
        prova(f"K_r di {r['nome']}: Pd a {r['r_rif_km']:g} km su {r['sigma_rif_m2']:g} m²", r["pd_rif"],
              m.pd(m.snr(r["_kr"], r["sigma_rif_m2"], r["r_rif_km"] * 1e3), r["pfa"], r["swerling_rif"]), 0.001, "abs")

    gruppo("Firma del Prizrak (dossier 06 §4.4, dossier 01 §7.9)")
    for f, att in ((0.75, (0.27, 2.3, 20.0)), (3.1, (0.07, 1.0, 17.0)), (5.5, (0.042, 0.55, 14.0))):
        for nome_s, az, a in zip(("frontale", "laterale", "traverso"), (AZ_FRONTALE, AZ_LATERALE, AZ_TRAVERSO), att):
            prova(f"RCS a {f:g} GHz, {nome_s} (az {az:g}°, el 0)", a, firma.sigma(f, az, 0.0), 0.05, unita=" m²")
    for f in (0.15, 3.0, 10.0):
        prova(f"{f:g} GHz: da sotto (el −60°) / frontale, «×3–10»", (3.0, 10.0),
              firma.sigma(f, 0.0, -60.0) / firma.sigma(f, 0.0, 0.0), 0, "in")
    for nome_c, az, el, att in (("baie_aperte", 0.0, 0.0, (10.0, 10.0)), ("baie_aperte", 75.0, 0.0, (30.0, 100.0)),
                                ("baie_aperte", 0.0, -45.0, (30.0, 100.0)), ("carrello", 0.0, 0.0, (30.0, 100.0)),
                                ("torretta_fuori", 0.0, -45.0, (5.0, 5.0)), ("torretta_fuori", 75.0, 0.0, (1.5, 1.5))):
        rap = firma.sigma(3.0, az, el, (nome_c,)) / firma.sigma(3.0, az, el)
        prova(f"S: {nome_c}, az {az:g}° el {el:g}°: fattore", (0.99 * att[0], 1.01 * att[1]), rap, 0, "in")

    gruppo("Caso di prova 1: PAR contro il Prizrak, spazio libero (dossier 06 §9.2)")
    for nome_s, az, att in (("frontale", AZ_FRONTALE, 52.6), ("laterale", AZ_LATERALE, 90.0),
                            ("traverso", AZ_TRAVERSO, 155.0)):
        prova(f"PAR: portata {nome_s}, Pd 0,5", att, m.portata_libera_km(par, firma.sigma(par["f_ghz"], az, 0.0)),
              0.05, unita=" km")
    tab100 = {"frontale": (AZ_FRONTALE, [1.00, 0.98, 0.96, 0.93, 0.87, 0.79, 0.68], [15, 20, 25, 30, 35, 40, 45])}
    tab3000 = {"frontale": (AZ_FRONTALE, [0.79, 0.32, 0.05, 0.00, 0.00, 0.00]),
               "laterale": (AZ_LATERALE, [0.97, 0.87, 0.64, 0.36, 0.14, 0.02]),
               "traverso": (AZ_TRAVERSO, [1.00, 0.98, 0.95, 0.88, 0.77, 0.54])}
    for nome_s, (az, pds, dist) in tab100.items():
        for d, att in zip(dist, pds):
            prova(f"PAR: Pd per scansione, 100 m, {nome_s}, {d} km", att, valuta(par, firma, d, 100.0, az)[0],
                  0.03, "abs")
    for nome_s, (az, pds) in tab3000.items():
        # al traverso esatto l'MTI del PAR toglierebbe il bersaglio (|v_r| = 0): il dossier non lo applica
        dop = nome_s != "traverso"
        for d, att in zip([40, 60, 80, 100, 120, 150], pds):
            prova(f"PAR: Pd per scansione, 3000 m, {nome_s}, {d} km" + ("" if dop else " (senza MTI)"), att,
                  valuta(par, firma, d, 3000.0, az, doppler=dop)[0], 0.03, "abs")
    prova("PAR: traccia 2 su 3 al 90%, frontale, 100 m", 38.0, traccia(par, firma, 100.0, AZ_FRONTALE), 0.05,
          unita=" km")
    prova("PAR: traccia 2 su 3 al 90%, frontale, 3000 m", 38.0, traccia(par, firma, 3000.0, AZ_FRONTALE), 0.05,
          unita=" km")
    prova("PAR: Pd cumulativa 0,9, frontale, 100 m (orizzonte)", 48.0, cumulativa(par, firma, 100.0, AZ_FRONTALE),
          0.05, unita=" km")
    prova("PAR: Pd cumulativa 0,9, frontale, 3000 m", 68.0, cumulativa(par, firma, 3000.0, AZ_FRONTALE), 0.05,
          unita=" km")

    gruppo("CWAR contro il Prizrak (dossier 06 §9.2, §3.4)")
    prova("CWAR: portata frontale, Pd 0,5, spazio libero", 22.0,
          m.portata_libera_km(cwar, firma.sigma(cwar["f_ghz"], AZ_FRONTALE, 0.0)), 0.05, unita=" km")
    prova("CWAR: portata laterale, Pd 0,5, spazio libero", 45.0,
          m.portata_libera_km(cwar, firma.sigma(cwar["f_ghz"], AZ_LATERALE, 0.0)), 0.05, unita=" km")
    prova("CWAR: portata frontale a 100 m (orizzonte 48 km)", 22.0, portata(cwar, firma, 100.0, AZ_FRONTALE), 0.05,
          unita=" km")
    prova("CWAR: portata laterale a 100 m (orizzonte 48 km)", 45.0, portata(cwar, firma, 100.0, AZ_LATERALE), 0.05,
          unita=" km")
    prova("CWAR: semiampiezza del notch a 250 m/s (v_n 15)", 3.4,
          math.degrees(math.asin(cwar["v_min_ms"] / V_PRIZRAK)), 0.05, "abs", "°")
    for az in (90.0, 93.0):
        prova(f"CWAR: portata in beaming (az {az:g}°, 100 m)", 0.0, portata(cwar, firma, 100.0, az), 0.0, "abs",
              " km")
    prova("CWAR: Pd a 10 km in beaming esatto (σ = 14 m²)", 0.0, valuta(cwar, firma, 10.0, 100.0, 90.0)[0], 0.0,
          "abs")

    gruppo("TPS-43E contro il Prizrak, senza terreno (dossier 04 §1.5, dossier 06 §2.1, §9.3)")
    prova("TPS-43E: portata frontale, spazio libero", 137.0,
          m.portata_libera_km(tps, firma.sigma(tps["f_ghz"], AZ_FRONTALE, 0.0)), 0.05, unita=" km")
    prova("TPS-43E: portata laterale, spazio libero", 265.0,
          m.portata_libera_km(tps, firma.sigma(tps["f_ghz"], AZ_LATERALE, 0.0)), 0.05, unita=" km")
    o100, o3000 = m.orizzonte_km(tps["h_antenna_m"], 100.0), m.orizzonte_km(tps["h_antenna_m"], 3000.0)
    prova("TPS-43E: frontale, 100 m (limita l'orizzonte da 8 m)", 52.9, portata(tps, firma, 100.0, AZ_FRONTALE),
          0.02, unita=" km")
    prova("TPS-43E: laterale, 100 m (orizzonte)", 52.9, portata(tps, firma, 100.0, AZ_LATERALE), 0.02, unita=" km")
    prova("TPS-43E: frontale, 3000 m (§1.5: ~140)", 140.0, portata(tps, firma, 3000.0, AZ_FRONTALE), 0.05,
          unita=" km")
    prova("TPS-43E: laterale, 3000 m (265 > orizzonte 237)", 237.0, portata(tps, firma, 3000.0, AZ_LATERALE), 0.02,
          unita=" km")
    prova("TPS-43E: portata al traverso esatto (MTI, |v_r| = 0)", 0.0, portata(tps, firma, 3000.0, AZ_TRAVERSO), 0.0,
          "abs", " km")

    gruppo("HPI e configurazioni")
    prova("HPI: portata frontale (dossier 04 §1.5: ~33 km)", 33.0,
          m.portata_libera_km(hpi, firma.sigma(hpi["f_ghz"], AZ_FRONTALE, 0.0)), 0.10, unita=" km")
    for nome_c, az, att in (("baie_aperte", AZ_FRONTALE, 52.6 * 10 ** 0.25), ("carrello", AZ_FRONTALE,
                            52.6 * 54.77 ** 0.25), ("torretta_fuori", AZ_LATERALE, 90.0 * 1.5 ** 0.25)):
        prova(f"PAR: portata con {nome_c}, az {az:g}° (R ∝ σ^¼)", att,
              m.portata_libera_km(par, firma.sigma(par["f_ghz"], az, 0.0, (nome_c,))), 0.05, unita=" km")

    gruppo("Beryoza: quali radar della slice vede (dossier 04 §6.3, dossier 02 §4.1)")
    f_lo, f_hi = spo["banda_ghz"]
    for voce in spo["radar_slice"]:
        r = m.leggi(os.path.join(RADICE, voce["file"]))
        prova(f"Beryoza vede {r['nome']} ({r['f_ghz']:g} GHz)", voce["vede"], f_lo <= r["f_ghz"] <= f_hi, 0, "si_no")

    stampa()
    falliti = sum(1 for r in RIGHE if len(r) > 1 and r[5] != "OK")
    totali = sum(1 for r in RIGHE if len(r) > 1)

    print("\n[Informazioni, senza esito]")
    for r in radar.values():
        print(f"  {r['nome']:<16} K_r = {db(r['_kr']):6.1f} dB(m²)   scansione ogni {60.0 / r['giri_min']:.0f} s, "
              f"un passo di {passo_scansione_km(r) * 1e3:.0f} m a 250 m/s")
    for r in (par, tps, cwar, hpi):
        print(f"  {r['nome']:<16} cieco a 250 m/s entro ±{math.degrees(math.asin(r['v_min_ms'] / V_PRIZRAK)):.1f}° dal "
              f"traverso ({r['elaborazione']}, v_min {r['v_min_ms']:g} m/s)")
    for az in (94.0, 95.0, 100.0):
        print(f"  CWAR a {az:g}° (fuori dal notch): σ = {firma.sigma(10.0, az, 0.0):.2f} m², portata "
              f"{portata(cwar, firma, 100.0, az):.1f} km a 100 m")
    print("  Beryoza, portata d'intercettazione (una via, senza orizzonte; G_t di guadagno_dbi, CHIAVE NUOVA):")
    for voce in spo["radar_slice"]:
        r = m.leggi(os.path.join(RADICE, voce["file"]))
        if not voce["vede"]:
            print(f"    {r['nome']:<16} fuori banda")
            continue
        s_min = spo["sensibilita_cw_dbm"] if r["elaborazione"] == "cw" else spo["sensibilita_dbm"]
        args = (r["f_ghz"], s_min, spo["guadagno_dbi"], spo["perdite_db"])
        lp = m.portata_intercettazione_km(r["potenza_picco_kw"] * 1e3, r["guadagno_dbi"], *args)
        ll = m.portata_intercettazione_km(r["potenza_picco_kw"] * 1e3, r["guadagno_dbi"] + r["lobi_laterali_db"], *args)
        print(f"    {r['nome']:<16} lobo principale {lp:6.1f} km, lobi laterali {ll:5.1f} km (S_min {s_min:g} dBm); "
              f"lui vede il Prizrak di fronte a {m.portata_libera_km(r, firma.sigma(r['f_ghz'], 0.0, 0.0)):.1f} km")
    print("  Multipath (dossier 06 §2.3) non modellato: righe «terreno» e «mare» del caso 1 non verificate.")

    print(f"\n{totali - falliti} prove su {totali} OK")
    return 1 if falliti else 0


if __name__ == "__main__":
    sys.exit(main())
