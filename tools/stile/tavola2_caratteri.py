"""Tavola 2: le sei famiglie di caratteri (dossier 10 §7.2, §7.6 punto 2)."""
import palette as P
from caratteri import falso_cirillico as fc
from tela import Tela

FRASE = "Il Prizrak sorvola la Rhön: quota 120 m, 950 km/h. È già notte; c'è l'HAWK — № 3."


def disegna(f):
    pal = P.costruisci("giorno")
    t = Tela(sfondo=P.NERI + 1)
    chiaro, medio, scuro = P.NERI + 7, P.NERI + 5, P.NERI + 3
    b10, b10i, a14, b7, c5 = f["gost_b10"], f["gost_b10i"], f["gost_a14"], f["gost_b7"], f["gost_cifre5"]
    fos, mac, st16, st24 = f["fosforo_5x7"], f["macchina"], f["stampino16"], f["stampino24"]

    a14.disegna(t, 8, 6, "TAVOLA 2 — CARATTERI", chiaro)
    b7.disegna(t, 632, 10, "PRIZRAK · GUIDA DI STILE", medio, allinea="destra")

    # 1. GOST tecnico su pannello blu-grigio, scritte crema incise (dossier 10 §3.4)
    t.smusso(8, 28, 624, 128, P.SUKHOI + 4, P.SUKHOI + 1, fondo=P.SUKHOI + 2)
    for x, y in ((11, 31), (626, 31), (11, 150), (626, 150)):
        t.vite(x, y, P.SUKHOI + 5, P.SUKHOI, P.SUKHOI + 1)
    crema, ombra = P.NERI + 7, P.SUKHOI
    righe = [("GOST_B10", b10, FRASE), ("GOST_B10I", b10i, "fiume Fulda · Wasserkuppe 950 · Gießen · Meßstetten"),
             ("GOST_A14", a14, "PANNELLO ARMI · CARTA 1:200 000 · FOGLIO M-32-56"),
             ("GOST_B7", b7, "CARBURANTE · RISERVA · SGANCIO DI EMERGENZA · LUCI DI FORMAZIONE · ÀÈÉÌÒÙ àèéìòù")]
    y = 36
    for nome, car, testo in righe:
        b7.disegna(t, 18, y + 2, nome, P.SUKHOI + 6)
        car.disegna(t, 84, y, testo, crema, ombra=ombra)
        y += car.interlinea + (2 if car is not b7 else 4)
    b7.disegna(t, 18, y + 1, "CIFRE5", P.SUKHOI + 6)
    c5.disegna(t, 84, y, "0 1 2 3 4 5 6 7 8 9   100 200 300   1000   -5 +5   0.5", crema, ombra=ombra)
    b10.disegna(t, 84, y + 14, "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789 abcdefghijklmnopqrstuvwxyz", crema, ombra=ombra)

    # 2. fosforo a matrice: HUD verde, MFD ambra (dossier 10 §4.3, §4.4)
    y0 = 164
    t.riempi(8, y0, 306, 108, P.NERI)
    t.cornice(8, y0, 306, 108, scuro)
    b7.disegna(t, 14, y0 + 5, "FOSFORO 5×7 · HUD", P.HUD + 4)
    hud = ["V 0950  H 0120  M 0.78", "BERSAGLIO 12,4 KM  T 01:32", "ARMI: KAB-500L ×2  R-73 ×2",
           "àèéìòù ÀÈÉÌÒÙ «» № ° ± —"]
    for i, r in enumerate(hud):
        fos.disegna(t, 14, y0 + 18 + i * 10, r, P.HUD + 6)
    b7.disegna(t, 14, y0 + 62, "MFD AMBRA", P.AMBRA + 4)
    for i, r in enumerate(["ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 .,:;!?-+=/()[]<>"]):
        fos.disegna(t, 14, y0 + 74 + i * 10, r, P.AMBRA + 6)

    # 3. stampino e timbri su carta
    t.riempi(322, y0, 310, 108, P.CARTA_BIANCO)
    st24.disegna(t, 332, y0 + 8, fc("PRIZRAK"), P.NERI + 1)
    st16.disegna(t, 332, y0 + 42, "SQUADRIGLIA 2 · 0123456789", P.NERI + 2)
    # timbro rosso a doppia cornice, un po' storto come i timbri veri
    tx, ty = 470, y0 + 70
    testo = fc("SEGRETISSIMO")
    lt = st16.misura(testo)
    t.cornice(tx - 6, ty - 6, lt + 12, 28, P.TIMBRO)
    t.cornice(tx - 4, ty - 4, lt + 8, 24, P.TIMBRO)
    st16.disegna(t, tx, ty, testo, P.TIMBRO)
    a14.disegna(t, 332, y0 + 72, fc("ESEMPLARE") + " № 1", P.TIMBRO)

    # 4. macchina da scrivere: un ordine di volo
    y1 = 280
    t.riempi(8, y1, 400, 120, P.CARTA_BIANCO)
    inch = P.NERI + 1
    ordine = ["ORDINE DI VOLO № 14/86          Copia unica",
              "1. Obiettivo: batteria I-HAWK di Wildflecken.",
              "2. Decollo alle 02:40, rotta bassa sulla Rhön.",
              "3. Luna al 30%, nubi 4/8 a 1500 m.",
              "4. Emissioni radar vietate oltre il confine.",
              "Il comandante del reggimento: firma"]
    mac.paragrafo(t, 16, y1 + 8, ordine, inch)
    st16.disegna(t, 300, y1 + 92, fc("SEGRETO"), P.TIMBRO)

    # 5. falso cirillico: parole candidate da far leggere (dossier 10 §3.9)
    t.cornice(416, y1, 216, 120, scuro)
    b7.disegna(t, 424, y1 + 6, "FALSO CIRILLICO: DA FAR LEGGERE", medio)
    parole = [("PRIZRAK", False), ("ESEMPLARE", False), ("BOMBARDAMENTO", False), ("NOTTURNO", False),
              ("ATTACCO", True), ("MISSIONE", False)]
    for i, (p, tit) in enumerate(parole):
        a14.disegna(t, 424, y1 + 20 + i * 16, fc(p, tit), chiaro)
        b7.disegna(t, 626, y1 + 24 + i * 16, p.lower(), scuro, allinea="destra")

    # 6. topografico: gerarchia dei nomi su un ritaglio di carta
    y2 = 408
    t.riempi(8, y2, 624, 56, P.CARTA_BIANCO)
    t.retino(8, y2, 624, 56, P.CARTA_BIANCO, P.CARTA_VERDE, 0.35)
    t.linea(60, y2 + 54, 140, y2 + 30, P.CARTA_BLU)
    t.linea(140, y2 + 30, 200, y2 + 36, P.CARTA_BLU)
    a14.disegna(t, 260, y2 + 6, "R  H  Ö  N", P.CARTA_MARRONE)
    b10.disegna(t, 24, y2 + 6, "FULDA", P.NERI + 1)
    b10i.disegna(t, 120, y2 + 40, "Fulda", P.CARTA_BLU)
    b7.disegna(t, 420, y2 + 10, "Wasserkuppe", P.NERI + 2)
    c5.disegna(t, 420, y2 + 20, "950", P.CARTA_MARRONE)
    b10.disegna(t, 500, y2 + 32, "Gersfeld", P.NERI + 2)
    b7.disegna(t, 626, y2 + 46, "TOPOGRAFICO: CITTÀ · ACQUE · REGIONI · QUOTE", P.NERI + 3, allinea="destra")

    b7.disegna(t, 8, 471, "TUTTI I GLIFI SONO NOSTRI: DALLA NORMA GOST 2.304-81 VENGONO SOLO LE PROPORZIONI (TIPO Б, TRATTO 1 PX)",
               scuro)
    return t, pal
