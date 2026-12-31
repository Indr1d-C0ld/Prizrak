cmake_minimum_required(VERSION 3.25)
project(prizrak VERSION 1.16.1 LANGUAGES C CXX)   # 0.NODO.CORREZIONE; 1.0.0 alla fetta verticale completa (visione §16); dopo, ogni nodo una minore e ogni correzione una patch (1.1.0: nodo 105; 1.2.0: nodo 106; 1.3.0: nodo 107; 1.4.0: nodo 108; 1.5.0: nodo 109; 1.5.1: correzione; 1.6.0: nodo 110; 1.6.1: correzione; 1.7.0: nodo 111; 1.8.0: nodo 112; 1.9.0: nodo 117; 1.10.0: nodo 118; 1.11.0: nodo 113; 1.12.0: nodo 114; 1.13.0: nodo 115; 1.14.0: nodo 120; 1.15.0: nodo 121; 1.16.0: nodo 122; 1.16.1: correzione)

# Motore di «Prizrak» (docs/00_VISIONE.md §16). Struttura ripresa da melchior-688:
#   nucleo      simulazione deterministica a passo fisso, senza grafica né SDL
#   grafica     tela a 256 colori indicizzati (960x540: la misura sta solo in grafica/tela.hpp), palette, colormap, caratteri della guida di stile (senza SDL)
#   piattaforma finestra, ingressi (tastiere, mouse, joystick, gamepad) e presentazione con SDL3
#   prizrak     l'eseguibile; prove: i test (doctest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

option(PRIZRAK_FINESTRA "Compila la piattaforma SDL3 e l'eseguibile" ON)
set(PRIZRAK_DATI "${CMAKE_CURRENT_SOURCE_DIR}/../data" CACHE PATH "Cartella dei dati del progetto")

# determinismo del replay (dossier 09 §1.3): niente contrazioni FMA che cambiano gli arrotondamenti
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-ffp-contract=off)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra> $<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>
                      $<$<COMPILE_LANGUAGE:CXX>:-Wshadow> $<$<COMPILE_LANGUAGE:CXX>:-Wconversion> $<$<COMPILE_LANGUAGE:CXX>:-Wno-sign-conversion>)
endif()

add_library(nucleo STATIC
  nucleo/src/brandeggio.cpp
  nucleo/src/terreno.cpp
  nucleo/src/torretta.cpp
  nucleo/src/volo.cpp
  nucleo/src/configurazione.cpp
  nucleo/src/struttura.cpp
  nucleo/src/radar.cpp
  nucleo/src/armi.cpp
  nucleo/src/testate.cpp)
target_include_directories(nucleo PUBLIC nucleo/include)
target_include_directories(nucleo SYSTEM PRIVATE terzi/tomlplusplus)   # data/aerei/<aereo>/*.toml
target_compile_definitions(nucleo PRIVATE "TOML_ASSERT=(void)sizeof")

add_library(grafica STATIC
  grafica/src/tela.cpp
  grafica/src/palette.cpp
  grafica/src/caratteri.cpp
  grafica/src/resa_terreno.cpp
  grafica/src/modello.cpp
  grafica/src/popolamento.cpp grafica/src/lotti.cpp
  grafica/src/cockpit.cpp
  grafica/src/geometria_clic.cpp
  grafica/src/effetti.cpp
  grafica/src/immagine.cpp grafica/src/filo_immagine.cpp grafica/src/schermo.cpp)
target_include_directories(grafica PUBLIC grafica/include)
target_include_directories(grafica SYSTEM PRIVATE terzi/tomlplusplus)   # data/modelli/*.toml
target_compile_definitions(grafica PRIVATE "TOML_ASSERT=(void)sizeof")
find_package(Threads REQUIRED)
target_link_libraries(grafica PUBLIC nucleo Threads::Threads)

# la scena di prova si disegna anche senza finestra (istantanee per le verifiche)
add_library(scene STATIC app/obiettivi.cpp app/libretto.cpp app/statistiche.cpp app/spille.cpp app/quaderno.cpp app/quaderno_fogli.cpp app/quaderno_telemetria.cpp app/foglio_telemetria.cpp app/grafici.cpp app/telemetria_volo.cpp app/segno_volo.cpp app/scena_quaderno.cpp app/fatti_sortita.cpp app/scena_libretto.cpp app/tablet_mfd.cpp app/banco_prova.cpp app/colonne.cpp app/danni_mondo.cpp app/danno_componenti.cpp app/volo_tempo.cpp app/volo_danni.cpp app/volo_effetti.cpp app/volo_comandi.cpp app/traffico_aereo.cpp app/quadro_radar.cpp app/controllore.cpp app/radio.cpp app/volo_radio.cpp app/voli_vivi.cpp app/caccia.cpp app/prove.cpp
  app/autenticazione.cpp app/opzioni.cpp app/scena_missione_schermo.cpp app/regole.cpp app/comandi_dati.cpp app/mascherina.cpp app/volo_radar_meteo.cpp app/foglio_carta.cpp app/meteo.cpp app/luoghi.cpp app/stato_teatro.cpp app/campagna.cpp app/avionica.cpp app/volo_bersagli.cpp app/volo_prova.cpp app/volo_mfd.cpp app/volo_viste.cpp app/volo_rotta.cpp app/volo_hud.cpp app/aggancio.cpp app/volo_puntamento.cpp app/guidate.cpp app/localizzatore.cpp app/volo_guidate.cpp app/irst.cpp app/volo_sensori.cpp app/cannone.cpp app/volo_cannone.cpp app/radar_bordo.cpp app/volo_radar_bordo.cpp app/aria_aria.cpp app/volo_aria_aria.cpp app/nato.cpp app/nato_armi.cpp app/volo_nato.cpp app/patto.cpp app/volo_patto.cpp app/segnali.cpp app/caccia_segnali.cpp app/volo_segnali.cpp app/contromisure.cpp app/volo_contromisure.cpp app/sistemi.cpp app/difesa.cpp app/missione.cpp app/scena_missione.cpp app/scena_ordini.cpp app/scena_briefing.cpp app/scena_opzioni.cpp app/scena_pausa.cpp app/profilo_rotta.cpp app/scena_debriefing.cpp app/replay.cpp app/geometria_nastro_640.cpp app/interprete_clic.cpp
  app/scena_replay.cpp app/vista_divina.cpp app/regia.cpp app/missione_rapida.cpp app/scena_editor.cpp app/esercizio.cpp app/scena_addestramento.cpp app/scena_carico.cpp app/carico.cpp app/volo_awacs.cpp app/conflitto.cpp app/avvisi_hud.cpp app/giudizio.cpp app/volo_compiti.cpp app/eventi_teatro.cpp app/volo_ordini.cpp app/volo_firma.cpp app/volo_rifornimento.cpp app/cestello.cpp app/volo_cestello.cpp app/volo_appuntamento.cpp app/qualita.cpp app/volo_qualita.cpp app/civili.cpp app/volo_civili.cpp app/errore.cpp app/volo_errore.cpp app/fascicolo.cpp app/volo_fascicolo.cpp app/avversario.cpp app/volo_avversario.cpp app/volo_guerra.cpp app/volo_fronte.cpp app/fkp.cpp app/volo_fkp.cpp app/rakurs.cpp app/volo_rakurs.cpp app/fascicolo_bersaglio.cpp app/volo_fascicolo_bersaglio.cpp app/scena_fascicolo_bersaglio.cpp app/tavolo_luminoso.cpp app/scena_tavolo.cpp app/ricognizione.cpp)
target_include_directories(scene PUBLIC app)
target_include_directories(scene SYSTEM PRIVATE terzi/tomlplusplus)   # data/scenari, data/siti
target_compile_definitions(scene PRIVATE "TOML_ASSERT=(void)sizeof")
target_link_libraries(scene PUBLIC grafica)
target_compile_definitions(scene PUBLIC PRIZRAK_VERSIONE="${PROJECT_VERSION}")

if(PRIZRAK_FINESTRA)
  find_package(SDL3 3.2 REQUIRED CONFIG COMPONENTS SDL3-shared)
  add_library(piattaforma STATIC piattaforma/src/finestra.cpp piattaforma/src/audio.cpp piattaforma/src/miscelatore.cpp piattaforma/src/ingressi.cpp piattaforma/src/comandi.cpp)
  target_include_directories(piattaforma PUBLIC piattaforma/include)
  target_include_directories(piattaforma SYSTEM PRIVATE terzi/tomlplusplus)   # data/comandi/comandi.toml
  target_compile_definitions(piattaforma PRIVATE "TOML_ASSERT=(void)sizeof")   # un file rovinato: errore, non assert
  target_link_libraries(piattaforma PUBLIC scene SDL3::SDL3-shared)   # gli ingressi producono i comandi del banco

  add_executable(prizrak app/main.cpp)
  target_link_libraries(prizrak PRIVATE piattaforma scene)
  target_compile_definitions(prizrak PRIVATE PRIZRAK_DATI_PREDEFINITI="${PRIZRAK_DATI}")
endif()

enable_testing()
add_executable(prove test/prove_strumenti_123.cpp test/prove_campagna_1161.cpp test/prove_lotti_122.cpp test/prove_telemetria_121.cpp test/prove_quaderno_120.cpp test/prove_obiettivi_118.cpp test/prove_libretto_117.cpp test/prove_correzioni_117.cpp test/prove_tablet.cpp test/prove.cpp test/prove_nucleo.cpp test/prove_grafica.cpp test/prove_terreno.cpp test/prove_volo.cpp test/prove_radar.cpp test/prove_cockpit.cpp test/prove_armi.cpp
  test/prove_armi_scena.cpp test/prove_missione.cpp test/prove_mfd.cpp test/prove_replay.cpp test/prove_rotta.cpp test/prove_sistemi.cpp test/prove_hud.cpp test/prove_pannelli.cpp test/prove_traffico_aereo.cpp test/prove_quadro_radar.cpp test/prove_controllore.cpp test/prove_fasi_volo.cpp test/prove_radio.cpp test/prove_voli_vivi.cpp test/prove_militari.cpp test/prove_prove.cpp test/prove_suolo.cpp test/prove_corpo.cpp test/prove_configurazione.cpp test/prove_autenticazione.cpp test/prove_struttura.cpp test/prove_danno.cpp test/prove_carta.cpp test/prove_immagine.cpp test/prove_regia.cpp test/prove_editor.cpp test/prove_addestramento.cpp test/prove_awacs.cpp test/prove_balistica.cpp test/prove_effetti.cpp test/prove_carico.cpp test/prove_aggancio.cpp test/prove_guidate.cpp test/prove_sensori.cpp test/prove_cannone.cpp test/prove_radar_bordo.cpp test/prove_hud_zone.cpp test/prove_radar_d42.cpp test/prove_aria_aria.cpp test/prove_nato.cpp test/prove_nato_schema.cpp test/prove_nato_sensi.cpp test/prove_nato_volo.cpp test/prove_nato_nel_volo.cpp test/prove_nato_foto.cpp test/prove_nato_aim.cpp test/prove_nato_caccia.cpp test/prove_contromisure.cpp test/prove_contromisure_volo.cpp test/prove_pannelli_scritte.cpp test/prove_patto.cpp test/prove_patto_volo.cpp test/prove_segnali.cpp test/prove_segnali_volo.cpp test/prove_segnali_0842.cpp test/prove_segnali_inverso_0842.cpp test/prove_segnali_radar_0842.cpp test/prove_patto_colonne_0842.cpp test/prove_radio_0843.cpp test/prove_conflitto.cpp test/prove_caccia_0850.cpp test/prove_avvisi_hud.cpp test/prove_voto_086.cpp test/prove_compiti_087.cpp test/prove_eventi_088.cpp test/prove_volo_intero_0881.cpp test/prove_correzione_0881.cpp test/prove_correzione_0882.cpp test/prove_correzione_0883.cpp test/prove_firma_089.cpp test/prove_firma_089_volo.cpp test/prove_correzione_0891.cpp test/prove_rifornimento_090.cpp test/prove_rifornimento_0901.cpp test/prove_rifornimento_0901_volo.cpp test/prove_rifornimento_091_volo.cpp test/prove_correzione_0911.cpp test/prove_qualita_092.cpp test/prove_zona_093.cpp test/prove_civili_094.cpp test/prove_errore_095.cpp test/prove_fascicolo_096.cpp test/prove_avversario_097.cpp test/prove_avversario_098.cpp test/prove_modo_c_0982.cpp test/prove_forbici_099.cpp test/prove_canna_100.cpp test/prove_fronte_101.cpp test/prove_radar_01011.cpp test/prove_controllore_01021.cpp test/prove_portata_01012.cpp test/prove_rete_102.cpp test/prove_allarme_01022.cpp test/prove_sickels_104.cpp test/prove_d93_01041.cpp test/prove_fkp_105.cpp test/prove_rakurs_106.cpp test/prove_fascicolo_107.cpp test/prove_tavolo_108.cpp test/prove_ricognizione_109.cpp test/prove_correzione_151.cpp test/prove_azioni_110.cpp test/prove_correzione_161.cpp test/prove_misure_111.cpp test/prove_tela_112.cpp test/prove_cabina_113.cpp test/prove_prima_del_volo_114.cpp test/prove_dopo_il_volo_115.cpp)
target_include_directories(prove SYSTEM PRIVATE terzi/doctest terzi/tomlplusplus)
target_link_libraries(prove PRIVATE scene)
target_compile_definitions(prove PRIVATE PRIZRAK_DATI="${PRIZRAK_DATI}" "TOML_ASSERT=(void)sizeof")
add_test(NAME prove COMMAND prove)
if(PRIZRAK_FINESTRA)   # il file dei comandi usa i nomi dei tasti di SDL
  target_sources(prove PRIVATE test/prove_comandi.cpp test/prove_libretto_117_finestra.cpp)
  target_link_libraries(prove PRIVATE piattaforma)
endif()
