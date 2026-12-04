"""Piante dei siti della slice: la batteria I-HAWK PIP II e il radar AN/TPS-43E (data/siti/<nome>.toml).

Le piante reali sono una lacuna dichiarata (dossier 15 §30, punto 5): qui sono STIMA, costruite con le regole della
pianta tipica del dossier 15 §6.1 e con un vincolo dei cavi: fino alla fase III i mezzi della batteria erano legati da
cavi pesanti che limitavano la dispersione a circa 110 m (360 piedi); la fase III li sostituisce con filo da campo e
porta la dispersione fino a 2 km (Wikipedia, MIM-23 Hawk [M]).

La batteria si disegna in una terna locale, u lungo l'asse della minaccia e v alla sua destra, e si ruota nella terna
del sito (x est, y nord). Ogni elemento ha x e y in metri dal centro e la prua in gradi dal nord in senso orario (l'asse x del
modello punta lì), come li legge engine/app/difesa.cpp.
"""
import math

ASSE_MINACCIA = 45.0   # gradi: dalla posizione di Reiterswiesen il confine interno tedesco è a nord-est (STIMA)

F_PIANTA = "dossier 15 §6.1: radar al centro, HPI a 50–100 m dai lanciatori, lanciatori a ventaglio a 100–200 m " \
           "dal centro in terrapieni a ferro di cavallo, BCC e generatori dietro i radar [B]"
F_CAVI = "Wikipedia, MIM-23 Hawk: fino alla fase III cavi pesanti, dispersione dei mezzi di circa 110 m (360 piedi) " \
         "[M]; qui ogni lanciatore è a 75 m dal suo HPI"
F_LACUNA = "dossier 15 §30 punto 5: pianta reale da un FM della serie 44 non trovata; tutte le posizioni sono STIMA"


def _ruota(u, v, asse=ASSE_MINACCIA):
    a = math.radians(asse)
    avanti = (math.sin(a), math.cos(a))
    destra = (math.cos(a), -math.sin(a))
    return (round(u * avanti[0] + v * destra[0], 1), round(u * avanti[1] + v * destra[1], 1))


def _el(ruolo, modello, nome, u, v, prua_rel=0.0, asse=ASSE_MINACCIA):
    x, y = _ruota(u, v, asse)
    return dict(ruolo=ruolo, modello=modello, nome=nome, x=x, y=y, prua=round((asse + prua_rel) % 360.0, 1))


def batteria_ihawk():
    el = [
        _el("par", "an_mpq50_par", "PAR", -15, -20, 180),
        _el("cwar", "an_mpq55_cwar", "CWAR", -15, 20, 180),
        _el("bcc", "an_tsw8_bcc", "BCC con l'ICC", -55, 0, 180),
        _el("generatore", "generatore", "generatore del BCC", -75, -15, 90),
        _el("generatore", "generatore", "generatore dei radar di scoperta", -75, 15, 90),
    ]
    for sez, s in (("A", -1), ("B", 1)):
        hpi = (20.0, s * 60.0)
        el.append(_el("hpi", "an_mpq57_hpi", f"HPI della sezione {sez}", hpi[0], hpi[1]))
        el.append(_el("generatore", "generatore", f"generatore della sezione {sez}", 5, s * 78, 90))
        # lanciatori in arco davanti all'HPI, a 75 m, a −60°, −15° e +30° (verso l'esterno della batteria)
        for k, ang in enumerate((-60.0, -15.0, 30.0)):
            a = math.radians(ang)
            u, v = hpi[0] + 75 * math.cos(a), hpi[1] - s * 75 * math.sin(a)
            el.append(_el("lanciatore", "m192_lanciatore", f"lanciatore {sez}{k + 1}", u, v))
            el.append(_el("terrapieno", "terrapieno_lanciatore", f"terrapieno {sez}{k + 1}", u, v))
    for k, v in enumerate((-30, -10, 10, 30)):
        el.append(_el("camion", "m35_camion", f"M35 {k + 1} (rifornimento missili e servizi)", -105, v, 180))
    return dict(
        nome="Batteria I-HAWK PIP II degli Stati Uniti, posizione permanente (Fulda 1986)",
        fonti=["dossier 08 §4.8: batteria I-HAWK americana vicino a Reiterswiesen, ~50,18; 10,10, circa 300 × 300 m (STIMA) "
               "[B]; nel 1986 in Assia nessun HAWK della Luftwaffe (dossier 04 §4.2 e dossier 30 §1.2 n. 7: "
               "Reiterswiesen è un sito USA, 1-1 ADA) [M]", "dossier 04 §2.3: due sezioni di tiro, ognuna con un HPI e 3 lanciatori da 3 missili; PAR, "
               "CWAR, BCC e ICC comuni [M]", F_PIANTA, F_CAVI, F_LACUNA,
               "ROR AN/MPQ-51 non modellato: nella slice serve solo sotto disturbo (dossier 04 §6.4) [M]"],
        dimensioni_m=[300.0, 300.0], centro_latlon=[50.18, 10.10], prua_minaccia=ASSE_MINACCIA, elementi=el,
        note="Tutte le posizioni sono STIMA. Il centro è il rilievo dei radar di scoperta; il motore poggia ogni "
             "elemento sul terreno. Recinto e strada d'accesso non modellati.")


def radar_tps43e():
    asse = 90.0   # dalla Wasserkuppe il confine è a est (STIMA)
    el = [
        _el("tps43e", "an_tps43e", "AN/TPS-43E (antenna e shelter dell'operatore)", 0, 0, 0, asse),
        _el("generatore", "generatore", "generatore 1", -30, -18, 90, asse),
        _el("generatore", "generatore", "generatore 2", -30, -8, 90, asse),
        _el("camion", "m35_camion", "M35 1", -45, 10, 180, asse),
        _el("camion", "m35_camion", "M35 2", -45, 20, 180, asse),
    ]
    return dict(
        nome="Radar di scoperta AN/TPS-43E della USAF (Fulda 1986)",
        fonti=["dossier 04 §6.4: un TPS-43E mobile della USAF nella slice, antenna a 8 m (STIMA) [A]",
               "Wikipedia, AN/TPS-43: il sistema si smonta e viaggia su due M35 [M]",
               "disposizione di generatori e camion e posizione del sito: STIMA [B]"],
        dimensioni_m=[120.0, 120.0], prua_minaccia=asse, elementi=el,
        note="Il centro lo dà lo scenario (data/scenari/slice_fulda.toml: la Wasserkuppe). Tutte le posizioni "
             "sono STIMA.")


def centro_mcc():
    asse = 90.0
    el = [
        _el("mcc_bunker", "bunker_mcc", "bunker del centro", 0, 0, 0, asse),
        _el("mcc_antenne", "antenna_ponte", "antenna ponte 1", -30, 35, 90, asse),
        _el("mcc_antenne", "antenna_ponte", "antenna ponte 2", -5, 50, 90, asse),
        _el("mcc_antenne", "antenna_ponte", "antenna ponte 3", 20, 35, 90, asse),
        _el("generatore", "generatore", "generatore del centro", -35, -25, 90, asse),
    ]
    return dict(
        nome="Centro di controllo missili di Lauda, bunker «Gustav» (1986)",
        fonti=["dossier 04 §4.1: a Lauda un MCC per l'HAWK con l'allocatore dei bersagli, bunker «Gustav» [M]",
               "dossier 15 §7: il campo d'antenne e i ponti radio sono la parte tenera: tolgono il collegamento senza toccare il bunker, PROPOSTA [B]",
               "posizione: la città (dossier 04 §1.2); la pianta è STIMA [B]"],
        dimensioni_m=[100.0, 100.0], prua_minaccia=asse, elementi=el,
        note="Il centro lo dà lo scenario. Tutte le posizioni sono STIMA, compresa quella del sito: il bunker vero non si sa dov'è.")


SITI = {"batteria_ihawk": batteria_ihawk, "radar_tps43e": radar_tps43e, "centro_mcc": centro_mcc}


def toml(s):
    from forme import num
    r = ["# generato da tools/modelli/costruisci.py: non modificare a mano",
         "# pianta del sito, letta da engine/app/difesa.cpp: x e y in metri dal centro (x est, y nord), prua in gradi",
         "# dal nord in senso orario (l'asse x del modello punta lì); la quota la dà il terreno; il centro lo dà lo scenario",
         f'nome = "{s["nome"]}"', "fonti = ["]
    r += [f'    "{f}",' for f in s["fonti"]] + ["]"]
    r.append(f"dimensioni_m = [{num(s['dimensioni_m'][0])}, {num(s['dimensioni_m'][1])}]")
    if "centro_latlon" in s:
        r.append(f"centro_latlon = [{s['centro_latlon'][0]}, {s['centro_latlon'][1]}]   # STIMA")
    r.append(f"prua_minaccia = {num(s['prua_minaccia'])}   # verso il confine, gradi dal nord in senso orario (STIMA)")
    r.append("stima = true")
    r.append(f'note = "{s["note"]}"')
    for e in s["elementi"]:
        r += ["", "[[elementi]]", f'ruolo = "{e["ruolo"]}"', f'modello = "{e["modello"]}"', f'nome = "{e["nome"]}"',
              f"x = {num(e['x'])}", f"y = {num(e['y'])}", f"prua = {num(e['prua'])}", "stima = true"]
    return "\n".join(r) + "\n"
