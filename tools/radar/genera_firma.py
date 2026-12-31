"""Rifà data/aerei/prizrak/firma.toml dalla tabella RCS del dossier 01 §7.9 con il metodo del dossier 06 §4.4.
Le scelte sono scritte nei commenti del file generato; qui ci sono solo i numeri d'ingresso.

Uso, dalla radice del progetto:  python3 -I tools/radar/genera_firma.py   lo rifà e lo confronta; non scrive
  --scrivi aerei/prizrak/firma.toml   lo scrive in data/;  --uscita CARTELLA   altrove"""

import math
import os
import sys

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(os.path.dirname(QUI))
sys.path.insert(0, QUI)
sys.path.append(os.path.dirname(QUI))
import guardia  # noqa: E402
import modello  # noqa: E402

# Dossier 01 §7.9, m² [B]: intervalli per settore nelle bande VHF (~150 MHz), L (~1,3), S (~3), C (~5,5), X (~10),
# Ku (~15 GHz). Configurazione pulita, elevazione ±10°.
F_TABELLA = [0.15, 1.3, 3.0, 5.5, 10.0, 15.0]
TABELLA = {
    "frontale":   [(0.5, 2.0), (0.1, 0.3), (0.05, 0.1), (0.03, 0.06), (0.02, 0.05), (0.02, 0.04)],
    "picco_48":   [(3.0, 10.0), (2.0, 5.0), (1.0, 3.0), (1.0, 3.0), (1.0, 3.0), (1.0, 3.0)],
    "laterale":   [(3.0, 10.0), (1.0, 3.0), (0.5, 2.0), (0.3, 1.0), (0.3, 1.0), (0.3, 1.0)],
    "picco_90":   [(20.0, 50.0), (10.0, 30.0), (10.0, 30.0), (10.0, 20.0), (10.0, 20.0), (10.0, 20.0)],
    "picco_132":  [(3.0, 10.0), (1.0, 5.0), (1.0, 3.0), (1.0, 3.0), (1.0, 3.0), (1.0, 3.0)],
    "posteriore": [(2.0, 5.0), (0.5, 1.0), (0.3, 0.8), (0.2, 0.5), (0.2, 0.5), (0.2, 0.5)],
}
FATTORE_ELEVAZIONE = (3.0, 10.0)        # «dal basso / dall'alto (elevazione > 30°): ×3–10 rispetto al frontale»

# bande del file: quelle della tabella più 0,75 GHz (PAR dell'HAWK), interpolata
BANDE = [0.15, 0.75, 1.3, 3.0, 5.5, 10.0, 15.0]
AZ = [10.0 * i for i in range(19)]
EL = [-90.0, -60.0, -30.0, -20.0, -10.0, 0.0, 10.0, 20.0, 30.0, 60.0, 90.0]

# picchi: azimut, larghezza gaussiana in azimut, larghezza gaussiana in elevazione [B]
PICCHI = [("picco_48", 48.0, 1.7, 15.0, "bordi d'attacco"),
          ("picco_90", 90.0, 1.7, 10.0, "derive e fianchi"),
          ("picco_132", 132.0, 1.7, 15.0, "bordi d'uscita")]


def db(x):
    return 10.0 * math.log10(x)


def media_geo(intervallo):
    return math.sqrt(intervallo[0] * intervallo[1])


def valore_db(settore, f):
    """Media geometrica del settore, interpolata in dB e log10(f) tra le bande della tabella (§4.4 punti 1–2)."""
    valori = [db(media_geo(iv)) for iv in TABELLA[settore]]
    i, j, t = modello._interp_banda(F_TABELLA, f)
    return (1.0 - t) * valori[i] + t * valori[j]


def riga_el0(f):
    """Base a elevazione 0 su 0…180° (dB): settori costanti, raccordi lineari in dB tra 30–60° e 120–150°."""
    fr, la, po = valore_db("frontale", f), valore_db("laterale", f), valore_db("posteriore", f)
    riga = []
    for a in AZ:
        if a <= 30.0:
            riga.append(fr)
        elif a < 60.0:
            riga.append(fr + (la - fr) * (a - 30.0) / 30.0)
        elif a <= 120.0:
            riga.append(la)
        elif a < 150.0:
            riga.append(la + (po - la) * (a - 120.0) / 30.0)
        else:
            riga.append(po)
    return riga


def tabella_banda(f):
    r0 = riga_el0(f)
    alto = valore_db("frontale", f) + db(media_geo(FATTORE_ELEVAZIONE))   # uniforme oltre ±30°
    righe = []
    for e in EL:
        ae = abs(e)
        if ae <= 10.0:
            righe.append(r0)
        elif ae >= 30.0:
            righe.append([alto] * len(AZ))
        else:                                                              # lineare in dB tra 10° e 30°
            t = (ae - 10.0) / 20.0
            righe.append([(1.0 - t) * v + t * alto for v in r0])
    return righe


def ampiezza_picco(settore, az_k, f, firma_base, b):
    """σ_k tale che base + picco = media geometrica della tabella al centro del picco, a elevazione 0."""
    totale = 10.0 ** (valore_db(settore, f) / 10.0)
    base = 10.0 ** (firma_base.base_db(b, az_k, 0.0) / 10.0)
    # i due picchi vicini contribuiscono meno di 10⁻⁶ al centro dell'altro: trascurati
    assert totale > base, (settore, f)
    return db(totale - base)


def fmt(xs, cifre=2):
    return "[" + ", ".join(f"{x:.{cifre}f}" for x in xs) + "]"


def genera(uscita):
    base = [tabella_banda(f) for f in BANDE]
    firma_base = modello.Firma({"bande_ghz": BANDE, "az_deg": AZ, "el_deg": EL, "base_dbsm": base})
    picchi = [(nome, az, w, we, desc, [ampiezza_picco(nome, az, f, firma_base, b) for b, f in enumerate(BANDE)])
              for nome, az, w, we, desc in PICCHI]
    n = len(BANDE)

    L = []
    w = L.append
    w("# Firma radar del Prizrak (T-6S): RCS per banda, azimut ed elevazione. Formato: data/radar/FORMATO.md.")
    w("# GENERATO da tools/radar/genera_firma.py: non correggere a mano, cambiare lo script e rigenerare.")
    w("# Fonti: dossier 01 §7.9 (tabella per settore e banda, configurazioni) e dossier 06 §4.4 (metodo di")
    w("# interpolazione); concept 02 §2 e §8 (torretta fuori). Tutti i valori sono PROPOSTA DI GIOCO [B]: nessuna")
    w("# misura reale. Il metodo (media geometrica, dB, log f) è [B] come scelta; le formule sono in tools/radar/README.md.")
    w("#")
    w("# Come si legge (lo stesso calcolo è in tools/radar/modello.py, Firma.sigma):")
    w("# - az: angolo tra il muso e la linea di vista verso il radar, nel riferimento dell'aereo; 0 = di fronte, 180 =")
    w("#   di coda. Simmetria destra-sinistra: si usa |az| piegato in [0, 180].")
    w("# - el: elevazione della linea di vista nel riferimento dell'aereo; positiva = il radar vede l'aereo da sopra.")
    w("# - σ_base: Catmull-Rom periodica in azimut (passo 10°, specchiata oltre 0 e 180) e lineare in elevazione,")
    w("#   tutto in dBsm; poi in m².")
    w("# - picchi: σ += 10^(dbsm/10) · exp(−½((|az| − az_k)/larghezza)²) · exp(−½(el/el_larghezza)²), in potenza.")
    w("# - configurazioni: σ_totale (base + picchi) × 10^(db/10) per ogni configurazione attiva; tra le righe con lo")
    w("#   stesso nome vale la PRIMA che contiene (|az|, el), estremi inclusi. Le righe di una configurazione non si")
    w("#   sovrappongono (solo i bordi): applicarle tutte dà lo stesso risultato. Più configurazioni si moltiplicano.")
    w("# - frequenza: σ_totale (base + picchi, × configurazioni) si calcola nelle due bande vicine e si interpola in dB")
    w("#   e log10(f) (dossier 06 §4.4 punto 2); fuori da 0,15–15 GHz si tiene la banda estrema.")
    w("")
    w("# bande: la tabella del dossier 01 (VHF 0,15; L 1,3; S 3,0; C 5,5; X 10; Ku 15 GHz) più 0,75 GHz (PAR")
    w("# dell'I-HAWK), che è interpolata. TPS-43E = 3,0; CWAR e HPI = 10; E-3 (3,1) e Patriot (5,5) si interpolano.")
    w("bande_ghz = " + fmt(BANDE))
    w("az_deg = " + "[" + ", ".join(f"{a:.1f}" for a in AZ) + "]")
    w("el_deg = " + "[" + ", ".join(f"{e:.1f}" for e in EL) + "]")
    w("")
    w("# Come è costruita la base [B]:")
    w("# 1. valore di settore = media geometrica dell'intervallo del dossier 01 (es. 0,02–0,05 → 0,032 m²); la")
    w("#    dispersione entra nella fluttuazione (Swerling), non nel valore medio (dossier 06 §4.4 punto 1).")
    w("# 2. 0,75 GHz: interpolato in dB e log10(f) tra VHF e L. Dà frontale 0,27, laterale 2,3, traverso 20 m², come")
    w("#    la tabella del dossier 06 §4.4 punto 2.")
    w("# 3. azimut a elevazione 0: frontale 0–30°, laterale 60–120°, posteriore 150–180°; tra 30 e 60° e tra 120 e")
    w("#    150° raccordo lineare in dB sulla griglia (la tabella non dà questi settori). La spline sposta i raccordi")
    w("#    di meno di 0,3 dB.")
    w("# 4. elevazione: la tabella vale per ±10°. Oltre ±30° σ = frontale × 5,5 (media geometrica di «×3–10")
    w("#    rispetto al frontale» del dossier 01), uguale in tutti gli azimut (sopra e sotto l'aereo l'azimut non ha")
    w("#    più senso); tra 10° e 30° lineare in dB (dossier 06 §4.4 punto 3). Sopra e sotto sono simmetrici: il")
    w("#    dossier non li distingue. Per un radar al traverso il picco dei fianchi sparisce in virata e resta il")
    w("#    ventre; per un radar davanti il ventre vale 5,5 volte il frontale: è il «picco in virata».")
    w("#")
    w("# base_dbsm[banda][el][az], dBsm.")
    w("base_dbsm = [")
    for b, f in enumerate(BANDE):
        w(f"  [  # {f:g} GHz")
        for e, riga in zip(EL, base[b]):
            w(f"    {fmt(riga)},  # el {e:+.0f}")
        w("  ],")
    w("]")
    w("")
    w("# Swerling 1 in tutti i settori (dossier 06 §1.5) [B]. Il dossier propone SW3 vicino ai picchi: il formato ha")
    w("# un solo valore e la verifica dei casi di prova usa SW1 ovunque, come il dossier 06 §9.2.")
    w("swerling = 1")
    w("")
    w("# Picchi dei bordi allineati (dossier 01 §7.8–7.9), uno per lato grazie alla simmetria [B].")
    w("# - dbsm: scelto perché base + picco = media geometrica della tabella al centro del picco, a el 0 (es. 0,75")
    w("#   GHz al traverso: 2,3 + 17,9 = 20 m²).")
    w("# - larghezza 1,7°: gaussiana a −3 dB a ±2°, la «larghezza ±2°» della tabella. Il lobo fisico è più stretto")
    w("#   (λ/L), ma va mediato sulla risoluzione del modello (dossier 06 §4.4 punto 3).")
    w("# - el_larghezza: 10° per i fianchi (a ±10° vale −2,2 dB, il limite di validità della tabella); 15° per i bordi")
    w("#   d'attacco e d'uscita, perché il riflesso di un bordo rettilineo è un ventaglio largo in elevazione. STIMA [B].")
    for nome, az, wd, we, desc, amp in picchi:
        w("")
        w(f"[[picchi]]  # {desc}, ±{az:g}°")
        w(f"az_deg = {az:.1f}")
        w(f"larghezza_deg = {wd:.1f}")
        w(f"el_larghezza_deg = {we:.1f}")
        w(f"dbsm = {fmt(amp)}")
    w("")
    w("# Configurazioni [B]. Settori (|az|, el): frontale = 0–30° e −10…+10°; laterale = 30–180° e −10…+10° (comprende")
    w("# la coda); inferiore = tutti gli azimut, −90…−10°. Fattori uguali in tutte le bande (le fonti non danno la")
    w("# dipendenza dalla frequenza). Ai bordi dei settori il fattore salta: il motore può raccordarlo di qualche grado.")
    cfg = [
        ("baie_aperte", "Baie principali aperte (dossier 01 §7.9): ×30–100 nei settori inferiori e laterali → ×55 (+17,4 dB);"
         " ×10 frontale. Da sopra (el > 10°) le baie, ventrali, non si vedono: nessun fattore.",
         [((0.0, 30.0), (-10.0, 10.0), db(10.0)), ((30.0, 180.0), (-90.0, 10.0), db(media_geo((30.0, 100.0)))),
          ((0.0, 30.0), (-90.0, -10.0), db(media_geo((30.0, 100.0))))]),
        ("torretta_fuori", "Torretta ottica estratta (concept 02 §2 e §8, rcs_fuori_moltiplicatore): inferiore ×5,"
         " frontale ×1,3, laterale ×1,5. Il dossier 01 dava +0,2–0,5 m² frontale-inferiore: vale il concept, più recente.",
         [((0.0, 30.0), (-10.0, 10.0), db(1.3)), ((30.0, 180.0), (-10.0, 10.0), db(1.5)),
          ((0.0, 180.0), (-90.0, -10.0), db(5.0))]),
        ("carrello", "Carrello estratto (dossier 01 §7.7 e §7.9): ×30–100 frontale e inferiore → ×55 (+17,4 dB).",
         [((0.0, 30.0), (-10.0, 10.0), db(media_geo((30.0, 100.0)))),
          ((0.0, 180.0), (-90.0, -10.0), db(media_geo((30.0, 100.0))))]),
        *[(f"aerofreno_{g}", f"Aerofreno aperto, gradino {g} di 3: da 5°, 20°, 35° (nodo 56; dossier 25 §P1, CALCOLO a 50°; i gradini STIMA, un terzo dei dB alla volta). Da davanti e da sopra, niente da sotto.",
            [((0.0, 40.0), (-10.0, 10.0), [v * g / 3 for v in [3.0, 5.0, 7.0, 9.0, 10.0, 10.0, 10.0]]), ((0.0, 60.0), (10.0, 90.0), [v * g / 3 for v in [6.0, 9.0, 12.0, 15.0, 15.0, 15.0, 15.0]]),
             ((40.0, 120.0), (-10.0, 10.0), [v * g / 3 for v in [1.0, 2.0, 3.0, 3.0, 3.0, 3.0, 3.0]]), ((120.0, 180.0), (-10.0, 50.0), [v * g / 3 for v in [1.0, 2.0, 3.0, 4.0, 5.0, 5.0, 5.0]])])
          for g in (1, 2, 3)],
        ("flap", "Flaperoni giù oltre 5° (nodo 56; dossier 25 §P9, STIMA): le fessure e il bordo d'uscita, da sotto e di fronte.",
         [((0.0, 60.0), (-90.0, 10.0), 4.0), ((120.0, 180.0), (-90.0, 10.0), 3.0)]),
        ("sportello_cannone", "Sportello del cannone aperto: sulla spalla sinistra, sopra la presa. Si vede di fronte e da sopra; da sotto lo copre la fusoliera e da dietro non si vede. Il dossier 01 §7.9 dà +0,1–0,5 m² frontali, ma il formato ha solo fattori: ×4 (+6 dB) porta 0,03 m² a circa 0,12, in fondo a quell'intervallo. STIMA [B].",
         [((0.0, 60.0), (-10.0, 90.0), db(4.0))]),
        # nodo 81: era stata aggiunta a mano al file generato; dal nodo 90 la scrive il generatore, uguale byte per byte
        ("porta_laterale", "Porta d'una baia laterale aperta, col trapezio a rotaia e il missile nel flusso (nodo 81; il trapezio è FINZIONE dichiarata). Il dossier 01 §7.9\n"
         "dà ×5–10 sul solo lato interessato: qui ×7 (+8,45 dB) di lato e da sotto. Il formato è simmetrico destra-sinistra, quindi vale per tutti e due i\n"
         "lati anche se la porta aperta è una sola (STIMA [B], prudente). Di fronte ×2 (+3 dB), STIMA: la porta è piccola e il missile è sottile.",
         [((0.0, 30.0), (-10.0, 10.0), db(2.0)), ((30.0, 180.0), (-90.0, 10.0), db(7.0)), ((0.0, 30.0), (-90.0, -10.0), db(7.0))]),
        # nodo 90 (docs/11 §5.2): in fondo, così gli indici delle configurazioni di prima non cambiano
        ("sonda_fuori", "Sonda del rifornimento in volo fuori, o il suo sportello aperto (nodo 90; docs/11 §5.2): sul muso a sinistra, davanti al parabrezza.\n"
         "Il dossier 01 §7.9 dà +0,1–0,3 m² frontali [B], senza fonte: si prende +0,2 m² e lo si traduce in un fattore per banda sulla base\n"
         "frontale di quella banda, 1 + 0,2 / σ_frontale (CALCOLO): in banda X circa ×7 (+8,6 dB), in VHF ×1,2 (+0,8 dB). Di fronte e da sopra, come\n"
         "lo sportello del cannone; da sotto la copre il muso (STIMA).",
         [((0.0, 60.0), (-10.0, 90.0), [db(1.0 + 0.2 / 10.0 ** (valore_db("frontale", f) / 10.0)) for f in BANDE])]),
        # nodo 91 (docs/11 §6.5, R7-A): in fondo anche lei, sopra la sonda fuori
        ("cestello_sonda", "Il cestello strappato rimasto sulla sonda (nodo 91; docs/11 §6.5): un traliccio di metallo sul muso, fino a terra. Si somma alla\n"
         "sonda fuori: il suo +0,2 m² frontale ×1,5 (STIMA), cioè +0,3 m² in tutto; il fattore in più per banda è (1 + 0,3 / σ) / (1 + 0,2 / σ) sulla\n"
         "base frontale di quella banda (CALCOLO). Di fronte e da sopra, come la sonda (STIMA).",
         [((0.0, 60.0), (-10.0, 90.0), [db((1.0 + 0.3 / 10.0 ** (valore_db("frontale", f) / 10.0)) / (1.0 + 0.2 / 10.0 ** (valore_db("frontale", f) / 10.0))) for f in BANDE])]),
        # nodo 106 (1.2.0; docs/05 §2.2, regola rakurs_106): in fondo, così gli indici delle configurazioni di prima non cambiano
        ("finestrelle", "Le tre finestrelle del contenitore «Rakurs» aperte, nei portelli della baia che resta chiusa (nodo 106; docs/05 §2.2, FINZIONE\n"
         "dichiarata): «2–3 volte» la RCS inferiore → ×2,5 (+3,98 dB), da sotto e a tutti gli azimut. La panoramica e l'IR guardano in giù; la finestrella\n"
         "dell'obliqua è di lato e piccola, e il formato non ha il lato: sta nel settore inferiore (STIMA [B]). Le porte della baia aperte fanno ×30–100.",
         [((0.0, 180.0), (-90.0, -10.0), db(2.5))]),
    ]
    for nome, desc, righe in cfg:
        w("")
        for riga in desc.split("\n"):
            w(f"# {riga}")
        for az, el, d in righe:
            w("[[configurazioni]]")
            w(f'nome = "{nome}"')
            w(f"az_deg = [{az[0]:.1f}, {az[1]:.1f}]")
            w(f"el_deg = [{el[0]:.1f}, {el[1]:.1f}]")
            w(f"db = {fmt(d if isinstance(d, list) else [d] * n, 3)}")
    w("")
    w("# Non modellati (dossier 01 §7.9), lacune del formato o dei dati:")
    w("# - piloni esterni: addendi in m², il formato ha solo fattori (la sonda e lo sportello del cannone sì: fattori per banda, sopra);")
    w("# - vernice danneggiata per zona (−5/−10 dB di RAM): dipende dal modello dei danni.")
    with open(uscita, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")


def fai(cartella, nomi, _):
    uscita = os.path.join(cartella, "aerei", "prizrak", "firma.toml")
    os.makedirs(os.path.dirname(uscita), exist_ok=True)
    genera(uscita)


if __name__ == "__main__":
    sys.exit(guardia.esegui(__doc__, ["aerei/prizrak/firma.toml"], fai))
