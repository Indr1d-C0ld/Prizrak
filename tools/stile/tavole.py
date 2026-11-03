"""Genera le tavole di prova in tavole/ e i dati di palette in data/stile/.

Uso: python3 -I tools/stile/tavole.py <radice del progetto> [numeri delle tavole]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import caratteri  # noqa: E402
import palette  # noqa: E402


def main():
    radice = sys.argv[1]
    scelte = set(sys.argv[2:])
    uscita = os.path.join(radice, "tavole")
    os.makedirs(os.path.join(uscita, "anteprime_2x"), exist_ok=True)
    f = caratteri.tutti()

    def salva(nome, t, pal):
        t.salva(os.path.join(uscita, nome + ".png"), pal, os.path.join(uscita, "anteprime_2x", nome + ".png"))
        print("scritta", nome)

    if not scelte or "1" in scelte:
        import tavola1_palette
        for var in ("giorno", "crepuscolo", "notte"):
            salva(f"01_palette_{var}", *tavola1_palette.disegna(var, f))
        palette.salva_dati(os.path.join(radice, "data", "stile"))
    if not scelte or "2" in scelte:
        import tavola2_caratteri
        salva("02_caratteri", *tavola2_caratteri.disegna(f))
    if not scelte or "3" in scelte or "4" in scelte:
        import tavola3_cockpit
        if not scelte or "3" in scelte:
            salva("03_cockpit_giorno", *tavola3_cockpit.disegna(f, notte=False))
        if not scelte or "4" in scelte:
            salva("04_cockpit_notte", *tavola3_cockpit.disegna(f, notte=True))
    if not scelte or "5" in scelte:
        import tavola5_terreno
        dem = os.path.join(radice, "data", "grezzi", "dem_glo90")
        for var in ("giorno", "crepuscolo", "notte"):
            salva(f"05_terreno_{var}", *tavola5_terreno.disegna(f, dem, var))
    if not scelte or "6" in scelte:
        import tavola6_sensori
        salva("06_sensori", *tavola6_sensori.disegna(f))
    if not scelte or "7" in scelte:
        import tavola7_briefing
        salva("07_briefing", *tavola7_briefing.disegna(f, os.path.join(radice, "data", "grezzi", "dem_glo90")))
    if not scelte or "8" in scelte:
        import tavola8_simboli
        salva("08_simboli", *tavola8_simboli.disegna(f))
    if not scelte or "9" in scelte:
        import tavola9_effetti
        salva("09_effetti", *tavola9_effetti.disegna(f))
    if not scelte or "10" in scelte:
        import tavola10_fluidita
        salva("10_fluidita", *tavola10_fluidita.disegna(f, uscita))
    if "cockpit" in scelte:
        import pannelli
        import telaio_cockpit
        pannelli.genera(f, telaio_cockpit.carica(radice), uscita)
    if "prizrak" in scelte:
        import tavola_prizrak
        cartella = os.path.join(uscita, "prizrak")
        os.makedirs(os.path.join(cartella, "anteprime_2x"), exist_ok=True)
        dem = os.path.join(radice, "data", "grezzi", "dem_glo90")
        for nome, fz in (("p1_in_volo", lambda: tavola_prizrak.disegna(f, dem)),
                         ("p2_tre_viste", lambda: tavola_prizrak.tecnica(f))):
            t, pal = fz()
            t.salva(os.path.join(cartella, nome + ".png"), pal, os.path.join(cartella, "anteprime_2x", nome + ".png"))
            print("scritta prizrak/" + nome)
    if "confronto" in scelte:
        # le stesse tavole con le due disposizioni della palette, affiancate per il confronto (dossier 14 §10.3)
        import tavola1_palette
        import tavola1b_vernici
        import tavola3_cockpit
        import tavola5_terreno
        cartella = os.path.join(uscita, "confronto_palette")
        os.makedirs(os.path.join(cartella, "anteprime_2x"), exist_ok=True)
        dem = os.path.join(radice, "data", "grezzi", "dem_glo90")
        for layout in ("16", "12"):
            palette.usa_layout(layout)
            for nome, fz in (("01_palette", lambda: tavola1_palette.disegna("giorno", f)),
                             ("01b_vernici", lambda: tavola1b_vernici.disegna(f)),
                             ("03_cockpit", lambda: tavola3_cockpit.disegna(f, notte=False)),
                             ("05_terreno", lambda: tavola5_terreno.disegna(f, dem, "giorno"))):
                t, pal = fz()
                n = f"{nome}_{layout}"
                t.salva(os.path.join(cartella, n + ".png"), pal, os.path.join(cartella, "anteprime_2x", n + ".png"))
                print("scritta confronto_palette/" + n)
        palette.usa_layout("12")
    if "telaio" in scelte:
        import telaio_cockpit
        telaio_cockpit.genera(f, radice, uscita)
    if "concept" in scelte:
        import concept_torretta
        concept_torretta.genera(f, uscita)
    if not scelte or "11" in scelte:
        import tavola11_debriefing
        salva("11_debriefing", *tavola11_debriefing.disegna(f, os.path.join(radice, "data", "grezzi", "dem_glo90")))


if __name__ == "__main__":
    main()
