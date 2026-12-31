"""I punti di riferimento del catalogo dei luoghi (tools/luoghi): torri, ciminiere, reattori, piste. Altezze dai dossier 19 §3.2 e §3.4 dove ci sono [M]; le forme e
il resto delle misure sono STIMA da foto d'epoca, proporzioni a occhio."""
from forme import Modello

MATERIALI = {
    "calcestruzzo": ("grigio chiaro", 10), "calcestruzzo_scuro": ("grigio chiaro", 7), "edificio": ("grigio chiaro", 8), "tetto": ("grigio scuro", 6),
    "acciaio": ("grigio scuro", 9), "pista": ("grigio scuro", 9), "riga": ("crema", 11), "vetro": ("grigio-blu", 4), "bianco": ("crema", 13), "fascia": ("grigio scuro", 3),
}
F_STIMA = "forma e proporzioni STIMA da foto d'epoca [B]"


def _modello(nome, categoria, fonti):
    return Modello(nome, categoria, list(fonti), MATERIALI)


def torre_iperbolica(altezza, fonte):
    def f():
        m = _modello(f"Torre iperbolica di {altezza} m", "struttura", [fonte, F_STIMA])
        r_base, r_gola, r_cima = altezza * 0.40, altezza * 0.24, altezza * 0.27
        quote = [(0.0, r_base), (0.25, r_base * 0.78), (0.55, r_gola * 1.08), (0.8, r_gola), (1.0, r_cima)]
        for (z0, r0), (z1, r1) in zip(quote, quote[1:]):
            m.cilindro((0, 0, z0 * altezza), (0, 0, z1 * altezza), r0, r1, "calcestruzzo", n=16)
        return m
    return f


def torre_ventilata(altezza, fonte):
    def f():
        m = _modello(f"Torre a ventilazione forzata di {altezza} m", "struttura", [fonte, F_STIMA])
        r = altezza * 0.42 if altezza > 60 else altezza * 0.6
        m.cilindro((0, 0, 0), (0, 0, altezza), r, r * 0.92, "calcestruzzo_scuro", n=14)
        return m
    return f


def ciminiera(altezza, fonte):
    def f():
        m = _modello(f"Ciminiera di {altezza} m", "struttura", [fonte, F_STIMA])
        m.cilindro((0, 0, 0), (0, 0, altezza * 0.9), altezza * 0.045, altezza * 0.025, "calcestruzzo", n=10)
        m.cilindro((0, 0, altezza * 0.9), (0, 0, altezza), altezza * 0.025, altezza * 0.025, "fascia", n=10)
        return m
    return f


def reattore():
    m = _modello("Edificio del reattore", "struttura", ["dossier 15 §10: cupola o sfera [M]", F_STIMA])
    m.cilindro((0, 0, 0), (0, 0, 35), 30, 30, "edificio", n=16)
    m.cilindro((0, 0, 35), (0, 0, 48), 30, 22, "bianco", n=16)
    m.cilindro((0, 0, 48), (0, 0, 56), 22, 10, "bianco", n=16)
    return m


def sala_macchine():
    m = _modello("Sala macchine", "struttura", [F_STIMA])
    m.scatola(-60, 60, -20, 20, 0, 30, "edificio")
    m.scatola(-60, 60, -20, 20, 30, 32, "tetto")
    return m


def pista_tratto():
    m = _modello("Tratto di pista, 300 × 45 m", "struttura", ["larghezza 45 m: dossier 15 §3.1 [M]", "lunghezza del tratto: STIMA, per seguire il terreno"])
    m.scatola(-150, 150, -22.5, 22.5, 0, 1, "pista")
    return m


def pista_riga():
    m = _modello("Riga di vernice sulla pista, 30 × 1,5 m", "struttura", ["STIMA: mezzeria e soglia, come sulle piste militari del dossier 15 §3.1"])
    # faccia per faccia, nell'ordine in cui il modello è nato (nodo 59): `scatola`, su un corpo così sottile, le girerebbe da un altro vertice
    x, y, z = 15, 0.75, 0.06
    v = [(-x, y, 0), (-x, -y, 0), (-x, -y, z), (-x, y, z), (x, -y, 0), (x, -y, z), (x, y, 0), (x, y, z)]
    for f in ((0, 1, 2, 3), (2, 1, 4, 5), (6, 4, 1, 0), (3, 2, 5, 7), (6, 0, 3, 7), (5, 4, 6, 7)):
        m.faccia([v[i] for i in f], "riga")
    return m


def piazzale_tratto():
    m = _modello("Tratto di piazzale, 300 × 300 m", "struttura", ["STIMA: non si sono trovate le piante dei piazzali del 1986; ci stanno la fila delle piazzole e il raccordo"])
    m.scatola(-150, 150, -150, 150, -40, 1, "pista")   # sotto, il terrapieno: il cemento sta alla quota più alta del suo tratto
    m.interrato = 40.0
    return m


def raccordo_tratto():
    m = _modello("Tratto di raccordo, 300 × 25 m", "struttura", ["STIMA: larghezza da raccordo per aerei di linea"])
    m.scatola(-150, 150, -12.5, 12.5, -40, 1, "pista")
    m.interrato = 40.0
    return m


def torre_controllo():
    m = _modello("Torre di controllo", "struttura", ["dossier 15 §3.5 [M]", F_STIMA])
    m.scatola(-5, 5, -5, 5, 0, 18, "edificio")
    m.scatola(-6, 6, -6, 6, 18, 22, "vetro")
    return m


def hangar():
    m = _modello("Hangar", "struttura", [F_STIMA])
    m.scatola(-30, 30, -20, 20, 0, 10, "edificio")
    m.scatola(-30, 30, -20, 20, 10, 12, "tetto")
    return m


def radome():
    m = _modello("Radome", "struttura", ["dossier 15 §5: 15–20 m, STIMA [B]", F_STIMA])
    m.cilindro((0, 0, 0), (0, 0, 8), 8.5, 8.5, "bianco", n=14)
    m.cilindro((0, 0, 8), (0, 0, 13), 8.5, 6.5, "bianco", n=14)
    m.cilindro((0, 0, 13), (0, 0, 16), 6.5, 2.5, "bianco", n=14)
    return m


def blocco_caserma():
    m = _modello("Blocco di caserma", "struttura", ["dossier 15 §14: 3–4 piani [M]", F_STIMA])
    m.scatola(-30, 30, -7, 7, 0, 13, "edificio")
    m.scatola(-30, 30, -7, 7, 13, 15, "tetto")
    return m


def serbatoio():
    m = _modello("Serbatoio", "struttura", [F_STIMA])
    m.cilindro((0, 0, 0), (0, 0, 14), 15, 15, "edificio", n=12)
    return m


def trasformatore():
    m = _modello("Trasformatore", "struttura", ["dossier 15 §10: i trasformatori, il punto debole [M]", F_STIMA])
    m.scatola(-5, 5, -3, 3, 0, 5, "calcestruzzo_scuro")
    m.scatola(-3.5, 3.5, -1.5, 1.5, 5, 9, "acciaio")
    return m


def portale_at():
    m = _modello("Portale di sbarre", "struttura", ["dossier 15 §10: sezionatori e sbarre [M]", F_STIMA])
    m.scatola(-9, -8, -0.5, 0.5, 0, 16, "acciaio")
    m.scatola(8, 9, -0.5, 0.5, 0, 16, "acciaio")
    m.scatola(-9, 9, -0.5, 0.5, 15, 16, "acciaio")
    return m


def ponte_stradale():
    m = _modello("Ponte stradale", "struttura", ["l'incrocio fra strada e fiume viene dal tracciato OSM; dimensioni: STIMA [B]", F_STIMA])
    m.scatola(-45, 45, -6, 6, 3, 5, "calcestruzzo_scuro")
    m.scatola(-18, -14, -3, 3, 0, 3, "calcestruzzo_scuro")
    m.scatola(14, 18, -3, 3, 0, 3, "calcestruzzo_scuro")
    return m


def ricovero_gama():
    m = _modello("Ricovero GLCM", "struttura", ["dossier 15 §4.2: sei ricoveri rinforzati [M]", F_STIMA])
    m.scatola(-30, 30, -13, 13, 0, 8, "calcestruzzo_scuro")
    return m


def torre_guardia():
    m = _modello("Torre di guardia", "struttura", ["dossier 15 §4.3 [M]", F_STIMA])
    m.scatola(-1.5, 1.5, -1.5, 1.5, 0, 10, "acciaio")
    m.scatola(-2.5, 2.5, -2.5, 2.5, 10, 13, "edificio")
    return m


def rampa_s75():
    # missile V-750: circa 10,6 m, puntato a 30° (conoscenza consolidata [B]); la rampa è STIMA
    m = _modello("Rampa S-75", "struttura", ["conoscenza consolidata: missile di circa 10,6 m [B]", F_STIMA])
    m.scatola(-2, 2, -2, 2, 0, 1.2, "acciaio")
    m.asta((0, 0, 1.2), (-2.5, 0, 3.5), 0.5, "acciaio")
    m.cilindro((-4.5, 0, 2.4), (4.5, 0, 7.6), 0.35, 0.3, "acciaio", n=6)
    return m


def cabina_fan_song():
    # il radar di tiro SNR-75: cabina su rimorchio e due antenne a fetta; dimensioni STIMA
    m = _modello("Radar di tiro SNR-75", "struttura", ["conoscenza consolidata: SNR-75 «Fan Song» [B]", F_STIMA])
    m.scatola(-4, 4, -1.3, 1.3, 0, 3.2, "calcestruzzo_scuro")
    m.scatola(-0.4, 0.4, -3.5, 3.5, 3.2, 4.4, "acciaio")
    m.scatola(-0.4, 0.4, -0.6, 0.6, 3.2, 7.5, "acciaio")
    return m


def bunker_mcc():
    # il bunker «Gustav»: dossier 04 §4.1 [M]; dentro non si sa, fuori un tumulo con l'ingresso. Forma e misure STIMA
    m = _modello("Bunker del centro di controllo", "struttura", ["dossier 04 §4.1, dossier 15 §7: CRC in bunker, antenne esposte [M]", F_STIMA])
    m.scatola(-25, 25, -15, 15, 0, 5, "calcestruzzo_scuro")
    m.scatola(25, 30, -3, 3, 0, 3, "edificio")
    return m


def antenna_ponte():
    # ponte radio: traliccio e parabola. Dossier 15 §7: le antenne sono la parte tenera. Misure STIMA
    m = _modello("Antenna del ponte radio", "struttura", ["dossier 15 §7: campo d'antenne e ponti radio esposti [M]", F_STIMA])
    m.scatola(-0.6, 0.6, -0.6, 0.6, 0, 18, "acciaio")
    m.cilindro((0.6, 0, 16), (1.6, 0, 16), 1.8, 1.2, "acciaio", n=8)
    return m


F_19 = "dossier 19 §3.4 [M]"
MODELLI = {
    "torre_iperbolica_143": torre_iperbolica(143, F_19),
    "torre_iperbolica_128": torre_iperbolica(128, "dossier 19 §3.2 [M]"),
    "torre_ventilata_80": torre_ventilata(80, F_19),
    "torre_ventilata_49": torre_ventilata(49, F_19),
    "torre_secca_180": torre_iperbolica(180, "THTR-300: altezza STIMA [B]"),
    "ciminiera_250": ciminiera(250, "dossier 19 §3.2 [M]"),
    "ciminiera_200": ciminiera(200, "dossier 15 §10: 150–300 m [M]; 200 m è una STIMA [B]"),
    "ciminiera_100": ciminiera(100, "dossier 19 §3.4: 100–101 m a Biblis [M]"),
    "reattore": reattore,
    "sala_macchine": sala_macchine,
    "pista_tratto": pista_tratto,
    "pista_riga": pista_riga,
    "piazzale_tratto": piazzale_tratto,
    "raccordo_tratto": raccordo_tratto,
    "torre_controllo": torre_controllo,
    "hangar": hangar,
    "radome": radome,
    "blocco_caserma": blocco_caserma,
    "serbatoio": serbatoio,
    "ricovero_gama": ricovero_gama,
    "trasformatore": trasformatore,
    "portale_at": portale_at,
    "ponte_stradale": ponte_stradale,
    "torre_guardia": torre_guardia,
    "rampa_s75": rampa_s75,
    "bunker_mcc": bunker_mcc,
    "antenna_ponte": antenna_ponte,
    "cabina_fan_song": cabina_fan_song,
}
