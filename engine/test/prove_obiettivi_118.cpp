#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "carico.hpp"
#include "doctest.h"
#include "fatti_sortita.hpp"
#include "libretto.hpp"
#include "meteo.hpp"
#include "obiettivi.hpp"
#include "opzioni.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"

#ifdef __linux__
#include <csignal>
#include <sys/resource.h>
#include <unistd.h>
#endif

using namespace prizrak;

// Nodo 118 (docs/07 §6, docs/17 §4): gli obiettivi. Prima il catalogo e chi lo valuta, con righe scritte qui: ogni grado ha il suo testimone e il suo
// quasi. Poi i voli veri: le righe `O` nel libretto, il tavolo luminoso, due piloti, un file che non si scrive

namespace {
const std::string DATI_118 = PRIZRAK_DATI;
constexpr double DT_118 = 1.0 / 60.0;
const std::string TESTA = "PRIZRAK LIBRETTO 1\n";

const Catalogo& catalogo() {
    static const Catalogo c = Catalogo::carica(DATI_118 + "/obiettivi");
    return c;
}

// --- voli scritti a mano ---

using Campi = std::map<std::string, std::string>;

// «a=1|b=2» sopra a quelli che ci sono; «a» da solo toglie il campo
void sopra(Campi& c, const std::string& testo) {
    for (std::size_t p = 0; p < testo.size();) {
        std::size_t q = testo.find(';', p);
        if (q == std::string::npos) q = testo.size();
        const std::string s = testo.substr(p, q - p);
        const std::size_t u = s.find('=');
        if (u == std::string::npos) c.erase(s);
        else c[s.substr(0, u)] = s.substr(u + 1);
        p = q + 1;
    }
}

// Un volo di missione riuscito, in guerra convenzionale, con le regole di serie: quello che ogni obiettivo si aspetta, e nient'altro
const std::string RIUSCITA = "genere=missione;missione=porta_aperta;gradino=guerra_convenzionale;regole_std=1;ripreso=0;esito=1;fine=rientro;aereo_perso=0;guerra=0;lampada=0";
const std::string ESERCIZIO = "genere=esercizio;missione=es07;regole_std=1;ripreso=0;esito=1;fine=rientro;aereo_perso=0";

struct QuadernoProva {
    Libretto l;
    int n = 0;
    void vola(const Campi& c) {
        RigaLibretto r;
        r.genere = "S";
        const std::string k = std::to_string(++n);
        r.campi = {{"chiave", "V." + k}, {"quando", "20261224_2130" + std::string(n % 60 < 10 ? "0" : "") + std::to_string(n % 60)}};
        for (const auto& [a, b] : c) r.campi.emplace_back(a, b);
        l.righe.push_back(std::move(r));
        l.stato = Libretto::Stato::buono;
    }
    void vola(const std::string& base, const std::string& poi = {}, const std::string& ancora = {}) {
        Campi c;
        sopra(c, base), sopra(c, poi), sopra(c, ancora);
        vola(c);
    }
};

// Quanti gradi di un obiettivo dà un libretto
int gradi_presi(const Obiettivo& o, const QuadernoProva& q) {
    Catalogo solo;
    solo.categorie.push_back({"x", "X", 1});
    solo.obiettivi.push_back(o);
    solo.obiettivi[0].categoria = 0;
    return valuta(solo, q.l).stati[0].presi();
}

// --- la tabella dei testimoni ---

// Le soglie sono scritte qui un'altra volta, nell'unità del libretto (secondi, metri, chili): se il catalogo cambia, questa prova lo dice
struct Testimone {
    enum Modo { voli, somma, meno, piu, diversi, fila, uguali, dopo };   // meno e piu: i record, meglio se basso e meglio se alto
    std::string id;
    Modo modo = voli;
    std::vector<double> soglie;
    std::string volo;                 // quello che serve, oltre al volo riuscito; «;» fra i campi
    std::vector<std::string> quasi = {};   // ognuna, messa sopra, lo guasta: una per condizione, appena di là dalla soglia
    std::string campo = {};           // quello che si somma, si confronta o si conta
    double passo = 1.0;               // l'appena di meno, o di più
    std::vector<std::string> valori = {};   // diversi, uguali, dopo: i valori del campo
};

const std::vector<Testimone>& testimoni() {
    using T = Testimone;
    const std::string SCUOLA = "@";   // al posto della riuscita, un esercizio
    static const std::vector<Testimone> t = {
        // Ombra
        {"antenne_mute", T::voli, {1, 5, 12}, "oltre_s=300;emesso_oltre_s=0", {"oltre_s=299.9", "emesso_oltre_s=1"}},
        {"sotto_il_crinale", T::somma, {600, 2700, 7200}, "", {}, "ombra_bassa_s"},
        {"mai_in_traccia", T::voli, {1, 5, 15}, "oltre_s=300;traccia_s=0", {"oltre_s=299.9", "traccia_s=1"}},
        {"a_un_passo", T::meno, {30000, 15000, 8000}, "illuminato_s=0", {"illuminato_s=1"}, "mai_visto_m"},
        {"porte_chiuse", T::voli, {1, 5, 12}, "lasciate=2;baie_s=5", {"lasciate=1", "baie_s=6"}},
        {"mai_stato_qui", T::voli, {1}, "gradino=guerra_fredda;oltre_s=300;visti=no;negabilita=piena", {"gradino=crisi", "oltre_s=299.9", "visti=sospettati", "negabilita=dubbi"}},
        {"perduto_di_vista", T::voli, {1}, "traccia_s=60;durata_s=1500;ultima_traccia_t=900", {"traccia_s=59", "ultima_traccia_t=901", "durata_s=1499"}},
        {"sotto_la_cupola", T::voli, {1}, "awacs_vicino_m=150000;awacs_traccia_s=300", {"awacs_vicino_m=150001", "awacs_traccia_s=301"}},
        {"cielo_pulito", T::voli, {1}, "alto_s=600;quota_max_m=8500;scia_s=0", {"alto_s=599", "quota_max_m=8499", "scia_s=1"}},
        {"traccia_ignota", T::voli, {1}, "sconosciuto_s=300;negabilita=dubbi", {"sconosciuto_s=299", "negabilita=sospetto"}},
        {"altra_eco", T::voli, {1}, "battute_nascoste=10", {"battute_nascoste=9"}},
        // Negabilità
        {"nessuno_chiede", T::voli, {1, 5, 15}, "gradino=crisi;negabilita=piena", {"gradino=guerra_limitata", "negabilita=dubbi"}},
        {"mani_pulite", T::voli, {5, 15, 40}, "lasciate=1;civili=0;protetti=0;non_assegnati=0", {"lasciate=0", "civili=1", "protetti=1", "non_assegnati=1"}},
        {"dito_fuori", T::voli, {1, 5, 12}, "fuoco_subito=1;lanci_aria=0;raffiche=0", {"fuoco_subito=0", "fuoco_subito=0;illuminato_s=600", "lanci_aria=1", "raffiche=1"}},
        {"prima_pagina", T::voli, {1}, "gradino=guerra_fredda;indizi_nato=1;negabilita=piena", {"gradino=crisi", "indizi_nato=0", "negabilita=dubbi"}},
        {"nessuna_spiegazione", T::voli, {1}, "missione=non_essere_la_spiegazione;accanto=0", {"missione=scorta_che_non_ce", "accanto=1"}},
        {"nessuno_alla_porta", T::voli, {1}, "missione=scorta_che_non_ce;scorta_notata=0", {"missione=misura", "scorta_notata=1"}},
        {"settimana_tranquilla", T::fila, {7}, "negabilita=piena", {"negabilita=dubbi", "fine=interrotta"}},
        {"senza_pubblico", T::voli, {1}, "gradino=guerra_fredda;osservatori=0;traccia_s=0;fermo=sosna", {"gradino=crisi", "osservatori=1", "traccia_s=1", "fermo=pista_amica"}},
        // Ricognizione
        {"interprete", T::voli, {1, 5, 12}, "tavolo_chiuso=1;tavolo_solo=1", {"tavolo_chiuso=0", "tavolo_solo=0"}},
        {"gomma_e_aria", T::somma, {1, 4, 9}, "", {}, "esche_dette"},
        {"detto_in_volo", T::somma, {1, 5, 15}, "", {}, "dich_piene"},
        {"strisce_buone", T::somma, {20, 90, 240}, "", {}, "strisce_buone"},
        {"orecchio_fino", T::somma, {1, 6, 15}, "", {}, "ellissi_buone"},
        {"primo_piano", T::somma, {5, 25, 75}, "", {}, "fkp_identificati"},
        {"cinque_su_cinque", T::voli, {1}, "eei_tot=5;eei_coperti=5", {"eei_coperti=4", "eei_tot=4;eei_coperti=4"}},
        {"fascicolo_smentito", T::voli, {1}, "eei_smentiti=1", {"eei_smentiti=0"}},
        {"valore_pieno", T::voli, {1}, "ric_parte=0.9", {"ric_parte=0.899"}},
        {"non_e_lui", T::voli, {1}, "dich_non_lui=1", {"dich_non_lui=0"}},
        {"ultimo_fotogramma", T::voli, {1}, "pellicola=0;fkp_identificati=10", {"pellicola=1", "fkp_identificati=9"}},
        {"da_lontano", T::voli, {1}, "dich_lontana_m=12000", {"dich_lontana_m=11999.9"}},
        // Volo
        {"passo_lieve", T::voli, {5, 15, 30}, "contatto_ms=1;fermo=pista_amica", {"contatto_ms=1.001", "fermo=fuori"}},
        {"raso_terra", T::piu, {180, 480, 900}, "", {}, "basso_fila_s"},
        {"mano_ferma", T::voli, {1, 5, 15}, "g_max=3;g_min=0", {"g_max=3.001", "g_min=-0.001"}},
        {"filo_del_suolo", T::somma, {600, 2700, 7200}, "", {}, "segue_suolo_s"},
        {"sul_numero", T::voli, {1}, "contatto_m=250;fermo=sosna", {"contatto_m=249.9", "contatto_m=350.1", "fermo=pista_amica"}},
        {"un_motore", T::voli, {1}, "uno_spento_s=120;fermo=sosna", {"uno_spento_s=119", "fermo=no"}},
        {"aliante", T::voli, {1}, "spenti_s=30;fermo=sosna", {"spenti_s=29", "fermo=fuori"}},
        {"buonasera_torre", T::voli, {1}, "torre=1", {"torre=0"}},
        {"sette_g", T::voli, {1}, "g_max=6.9;fermo=sosna", {"g_max=6.899", "fermo=no"}},
        {"sulla_pancia", T::voli, {1}, "pancia=1;fermo=sosna", {"pancia=-1", "pancia=2", "fermo=fuori"}},
        // Rotta
        {"al_minuto", T::voli, {1, 5, 12}, "punti_tutti=1;scarto_rotta_s=30", {"punti_tutti=0", "scarto_rotta_s=30.1"}},
        {"il_fix", T::somma, {3, 15, 40}, "", {}, "fix"},
        {"carta_consumata", T::somma, {1000, 5000, 20000}, "", {}, "km", 0.5},
        {"sull_attimo", T::voli, {1}, "scarto_b_s=5", {"scarto_b_s=5.1"}},
        {"stima_cieca", T::voli, {1}, "durata_s=1500.5;notte_s=1500.5;oltre_s=300;punti_tutti=1;fix=0;emesso_oltre_s=0", {"notte_s=1500", "oltre_s=299", "punti_tutti=0", "fix=1", "emesso_oltre_s=1"}},
        {"dentro_le_righe", T::voli, {1}, "missione=zona_stretta;lasciate=1;scoppi_fuori=0", {"missione=lauda", "lasciate=0", "scoppi_fuori=1"}},
        {"spaccato", T::voli, {1}, "scarto_punto_s=0.499", {"scarto_punto_s=0.5"}},
        // Armi
        {"uno_basta", T::voli, {1, 5, 12}, "primari=2;primari_tot=2;lasciate=2;colpi=0", {"primari=1", "lasciate=3", "lasciate=0", "colpi=1", "gradino=crisi"}},
        {"tutto_a_casa", T::voli, {1, 5, 15}, "lasciate=1;imbarcate=2", {"lasciate=0", "lasciate=2", "fine=altrove"}},
        {"nel_punto", T::meno, {30, 15, 5}, "lasciate=1;colpi=0;armi_a_segno=FAB-500 M-62,OFAB-250-270", {"lasciate=0", "colpi=1", "armi_a_segno=FAB-500 M-62,KAB-500L", "armi_a_segno=KAB-500L"}, "scarto_min_m", 0.1},
        {"ogni_chiave", T::diversi, {3, 6, 10}, "", {}, "armi_a_segno", 1, {"KAB-500L", "KAB-500Kr", "FAB-500 M-62", "FAB-250 M-62", "OFAB-250-270", "Kh-29L", "Kh-58", "R-73", "BetAB-500", "ZB-500Sh"}},
        {"fumo_e_stelle", T::somma, {1, 4, 10}, "", {}, "sedotti"},
        {"due_con_uno", T::voli, {1}, "primari=2;lasciate=1;colpi=0", {"primari=1", "lasciate=0", "colpi=1", "gradino=guerra_fredda"}},
        {"raffica_corta", T::voli, {1}, "mezzi_cannone=1;colpi=30", {"mezzi_cannone=0", "colpi=31"}},
        {"lampo", T::voli, {1}, "primari=1;primari_tot=1;lasciate=1;laser_s=15", {"primari=0", "lasciate=0", "laser_s=0", "laser_s=16", "gradino=crisi"}},
        {"rumore_bianco", T::voli, {1}, "agganci_rotti=3;danni=0", {"agganci_rotti=2", "danni=1"}},
        {"sordina", T::voli, {1}, "raffiche=1;raffiche_notate=0", {"raffiche=0", "raffiche_notate=1"}},
        // Casa
        {"di_nuovo_a_casa", T::voli, {5, 25, 100}, "fermo=sosna", {"fermo=pista_amica"}},
        {"aggancio_pulito", T::somma, {1, 10, 30}, SCUOLA, {}, "prese"},
        {"pieno_in_volo", T::somma, {5000, 20000, 60000}, SCUOLA, {}, "kg_presi"},
        {"come_nuovo", T::voli, {5, 20, 60}, "danni=0;fermo=sosna", {"danni=1", "fermo=pista_amica"}},
        {"te_del_ritorno", T::voli, {1}, "durata_s=2700;notte_s=2700;traccia_s=0;fermo=sosna", {"notte_s=2699", "durata_s=2699;notte_s=2699", "traccia_s=1", "fermo=pista_amica"}},
        {"al_primo_colpo", T::voli, {1}, SCUOLA + "tentativi=1;prese=1", {"tentativi=2", "prese=0"}},
        {"muto_al_tubo", T::voli, {1}, SCUOLA + "kg_presi=1000;frasi_rif=0", {"kg_presi=999", "frasi_rif=1"}},
        {"pista_non_sua", T::voli, {1}, "fermo=pista_amica", {"fermo=sosna", "fermo=pista_nemica"}},
        {"gocce", T::voli, {1}, "carburante_kg=150;fermo=sosna", {"carburante_kg=150.1", "fermo=pista_amica"}},
        {"a_piedi", T::voli, {1}, "aereo_perso=1;esito=3;fine=eiezione;ricerca=passato", {"ricerca=preso", "ricerca=non_trovato"}},
        {"gomma_a_terra", T::voli, {1}, "gomme=1;fermo=sosna", {"gomme=0", "fermo=fuori"}},
        // Addestramento
        {"lavagna", T::diversi, {3, 10, 18}, SCUOLA + "es_voto=3", {"es_voto=2"}, "es_n", 1, {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18"}},
        {"cinque_in_pagella", T::diversi, {3, 9, 18}, SCUOLA + "es_voto=5", {"es_voto=4"}, "es_n", 1, {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18"}},
        {"ore_di_scuola", T::somma, {7200, 28800, 72000}, SCUOLA, {}, "durata_s"},
        {"senza_sbavature", T::voli, {1}, SCUOLA + "es_fasi_5=1", {"es_fasi_5=0"}},
        {"ripetente", T::dopo, {1}, SCUOLA + "es_voto=5", {"es_voto=4"}, "es_n", 1, {"7", "8"}},
        {"tre_scepka", T::diversi, {3}, SCUOLA + "es_voto=4", {"es_voto=3", "es_n=15"}, "es_n", 1, {"16", "17", "18"}},
        {"da_capo", T::uguali, {10}, SCUOLA, {}, "es_n", 1, {"7", "8"}},
        // Ordini
        {"ricevuto_eseguo", T::somma, {1, 5, 12}, "", {}, "ordini_eseguiti"},
        {"pronta_risposta", T::meno, {30, 15, 8}, "", {}, "risposta_s", 0.1},
        {"annullata", T::voli, {1}, "missione=misura;annullata=1;lasciate=0", {"annullata=0", "lasciate=1", "missione=ospite_a_nohra", "missione=non_essere_la_spiegazione"}},
        {"attesa", T::voli, {1}, "attesa_tenuta=1", {"attesa_tenuta=0"}},
        {"voce_sbagliata", T::voli, {1}, "falso_ignorato=1", {"falso_ignorato=0"}},
        {"luce_rossa", T::voli, {1}, "lampada=1", {"lampada=0"}},
        // Mondo
        {"luna_nuova", T::somma, {3600, 18000, 54000}, "", {}, "buio_s"},
        {"ogni_cielo", T::diversi, {2, 4, 6}, "", {}, "regime", 1, {"tavola5", "sereno", "strato", "prefrontale", "settore_caldo", "fronte_freddo"}},
        {"occhio_allenato", T::somma, {10, 40, 100}, "", {}, "osservati_tipo"},
        {"fra_i_temporali", T::voli, {1}, "regime=fronte_freddo;cella_s=0", {"regime=postfrontale", "cella_s=1"}},
        {"nella_nebbia", T::voli, {1}, "nebbia=1;fermo=sosna", {"nebbia=0", "fermo=no"}},
        {"dal_buio", T::voli, {1}, "durata_s=1500;notte_s=60", {"notte_s=59", "notte_s=0", "notte_s=1441", "notte_s=1500"}},
        {"luna_rossa", T::voli, {1}, "eclissi_s=60", {"eclissi_s=59"}},
        {"in_ala", T::voli, {1}, "intercettato=1;fuoco_subito=0;fermo=sosna", {"intercettato=0", "fuoco_subito=1", "fermo=pista_amica"}},
        {"un_saluto", T::voli, {1}, "saluti=1", {"saluti=0"}},
        // Reparto
        {"ore_di_volo", T::somma, {36000, 180000, 720000}, "", {}, "durata_s"},
        {"libretto_pieno", T::voli, {10, 50, 150}, "", {"fine=interrotta"}},
        {"tutti_gli_ordini", T::diversi, {5, 10, 15}, "", {"missione=es07"}, "missione", 1,
         {"porta_aperta", "cintura_nord", "occhio_spento", "colonna_hersfeld", "waldheide", "lauda", "poligono_in_casa", "misura", "bersaglio_di_controllo", "ospite_a_nohra", "zona_stretta",
          "non_essere_la_spiegazione", "scorta_che_non_ce", "cavalleria_a_terra", "occhio_della_rhon"}},
        {"contro_i_migliori", T::voli, {1, 5, 15}, "avversario=esperto", {"avversario=di_linea"}},
        {"quattro_gradini", T::diversi, {4}, "", {}, "gradino", 1, {"guerra_fredda", "crisi", "guerra_limitata", "guerra_convenzionale"}},
        {"cinque_di_fila", T::fila, {5}, "voto=5", {"voto=4"}},
        {"carta_bianca", T::voli, {1}, "genere=editor", {"genere=veloce", "esito=2"}},
        {"ordini_volanti", T::voli, {3}, "genere=veloce", {"genere=missione", "esito=2"}},
        {"porta_aperta", T::voli, {1}, "voto=5", {"voto=4", "missione=lauda"}},
    };
    return t;
}

// Un libretto che porta l'obiettivo proprio alla soglia; `guasto`, messo sull'ultimo volo, lo fa mancare. `giusto` = false: appena sotto, senza guasto
QuadernoProva libretto_di(const Testimone& t, double soglia, bool giusto, const std::string& guasto) {
    using T = Testimone;
    const bool scuola = !t.volo.empty() && t.volo[0] == '@';
    const std::string base = scuola ? ESERCIZIO : RIUSCITA, suo = scuola ? t.volo.substr(1) : t.volo;
    const auto con = [&](const std::string& v) { return t.campo + "=" + v; };
    QuadernoProva q;
    const int n = static_cast<int>(soglia);
    switch (t.modo) {
        case T::voli:
        case T::fila:
            for (int i = 1; i < n; ++i) q.vola(base, suo);
            if (giusto || !guasto.empty()) q.vola(base, suo, guasto);
            break;
        case T::somma:   // in due voli: il conto passa da un volo all'altro
            if (soglia > t.passo) q.vola(base, suo, con(numero_libretto(soglia - t.passo)));
            q.vola(base, suo, giusto ? con(numero_libretto(t.passo)) + (guasto.empty() ? "" : ";" + guasto) : con("0"));
            break;
        case T::meno:
        case T::piu:
            q.vola(base, suo, con(numero_libretto(giusto ? soglia : t.modo == T::meno ? soglia + t.passo : soglia - t.passo)) + (guasto.empty() ? "" : ";" + guasto));
            break;
        case T::diversi:
            for (int i = 0; i < n; ++i) q.vola(base, suo, con(t.valori[static_cast<std::size_t>(i + 1 < n || giusto ? i : 0)]) + (i + 1 == n && !guasto.empty() ? ";" + guasto : ""));
            break;
        case T::uguali:
            for (int i = 0; i < n; ++i) q.vola(base, suo, con(t.valori[i + 1 < n || giusto ? 0 : 1]) + (i + 1 == n && !guasto.empty() ? ";" + guasto : ""));
            break;
        case T::dopo:
            q.vola(base, suo, con(t.valori[0]) + ";es_voto=2");
            q.vola(base, suo, con(t.valori[giusto ? 0 : 1]) + (guasto.empty() ? "" : ";" + guasto));
            break;
    }
    return q;
}

// --- una scena vera ---

std::string cartella_118(const std::string& nome) {
    const std::string c = (std::filesystem::temp_directory_path() / ("prizrak_prova_118_" + nome)).string();
    std::error_code e;
    std::filesystem::permissions(c + "/libretti/001.txt", std::filesystem::perms::owner_all, e);
    std::filesystem::permissions(c, std::filesystem::perms::owner_all, e);
    std::filesystem::remove_all(c);
    std::filesystem::create_directories(c);
    return c;
}
std::string leggi_118(const std::string& file) {
    std::ifstream f(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
void scrivi_118(const std::string& file, const std::string& testo) {
    std::filesystem::create_directories(std::filesystem::path(file).parent_path());
    std::ofstream(file, std::ios::binary) << testo;
}
ComandiBanco conferma() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
void vola_e_chiudi(ScenaMissione& m, double secondi) {
    m.decolla();
    for (int i = 0; i < static_cast<int>(secondi * 60.0) && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT_118);
    ComandiBanco c;
    c.fine_missione = true;
    m.passo(c, DT_118);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
}
std::vector<std::string> presi(const Libretto& l) {   // «id grado chiave», nell'ordine del file
    std::vector<std::string> o;
    for (const RigaLibretto& r : l.righe)
        if (r.genere == "O") o.push_back(*r.testo("obiettivo") + " " + *r.testo("grado") + " " + *r.testo("chiave"));
    return o;
}
int quante(const std::vector<std::string>& v, const std::string& inizio) {
    return static_cast<int>(std::count_if(v.begin(), v.end(), [&](const std::string& s) { return s.rfind(inizio, 0) == 0; }));
}
// un volo della 1.9.0, com'è nel suo libretto
std::string riga_190(const std::string& chiave, const std::string& campi) {
    Campi c;
    sopra(c, RIUSCITA), sopra(c, campi);
    std::string s = "S|chiave=" + chiave + "|versione=1.9.0|quando=20261223_201500";
    for (const auto& [a, b] : c) s += "|" + a + "=" + b;
    return s + "\n";
}
}  // namespace

// --- il catalogo ---

TEST_CASE("obiettivi 1.10.0: il catalogo: 42 serie, 58 singoli, 20 nascosti, 184 in tutto, categoria per categoria come in docs/17 §4.4") {
    const Catalogo& c = catalogo();
    struct Conto { const char* id; const char* nome; int serie, singoli, nascosti, tutti; };
    const Conto conti[] = {{"ombra", "Ombra", 5, 6, 2, 21}, {"negabilita", "Negabilità", 3, 5, 1, 14}, {"ricognizione", "Ricognizione", 6, 6, 2, 24}, {"volo", "Volo", 4, 6, 3, 18},
                           {"rotta", "Rotta", 3, 4, 1, 13}, {"armi", "Armi", 5, 5, 1, 20}, {"casa", "Casa", 4, 7, 3, 19}, {"addestramento", "Addestramento", 3, 4, 1, 13},
                           {"ordini", "Ordini", 2, 4, 2, 10}, {"mondo", "Mondo", 3, 6, 3, 15}, {"reparto", "Reparto", 4, 5, 1, 17}};
    REQUIRE(c.categorie.size() == std::size(conti));
    int serie = 0, singoli = 0, nascosti = 0;
    for (std::size_t k = 0; k < std::size(conti); ++k) {
        CAPTURE(conti[k].id);
        CHECK(c.categorie[k].id == conti[k].id);
        CHECK(c.categorie[k].nome == conti[k].nome);
        int s = 0, u = 0, n = 0;
        for (const Obiettivo& o : c.obiettivi)
            if (o.categoria == static_cast<int>(k)) (o.serie ? s : u)++, n += o.nascosto;
        CHECK(s == conti[k].serie);
        CHECK(u == conti[k].singoli);
        CHECK(n == conti[k].nascosti);
        CHECK(3 * s + u == conti[k].tutti);
        serie += s, singoli += u, nascosti += n;
    }
    CHECK(serie == 42);
    CHECK(singoli == 58);
    CHECK(nascosti == 20);
    CHECK(c.gradi() == 184);
    for (const Obiettivo& o : c.obiettivi) {
        CHECK(o.gradi.size() == (o.serie ? 3u : 1u));
        CHECK_FALSE((o.serie && o.nascosto));
    }
}

TEST_CASE("obiettivi 1.10.0: le parole che il catalogo prende dai dati ci sono: missioni, tempi, armi non guidate") {
    const Armeria armi = Armeria::carica(DATI_118 + "/armi");
    const Meteo meteo = Meteo::carica(DATI_118 + "/scenari/meteo.toml");
    std::set<std::string> missioni, usate;
    for (const auto& f : std::filesystem::directory_iterator(DATI_118 + "/missioni"))
        if (f.path().extension() == ".toml") missioni.insert(f.path().stem().string());
    CHECK(missioni.size() == 15u);
    std::map<std::string, TipoArma> nomi;
    for (const auto& v : armi.armi) nomi.emplace(v.d.nome, v.d.tipo);
    for (const Obiettivo& o : catalogo().obiettivi)
        for (const auto* elenco : {&o.condizioni, &o.prima})
            for (const Condizione& k : *elenco)
                for (const Confronto& q : k.uno_di) {
                    const std::string& campo = campi_obiettivi()[static_cast<std::size_t>(q.campo)].nome;
                    for (const std::string& p : q.parole) {
                        CAPTURE(o.id);
                        CAPTURE(p);
                        if (campo == "missione") CHECK(missioni.count(p) == 1u);
                        if (campo == "missione" && o.id == "tutti_gli_ordini") usate.insert(p);
                        if (campo == "regime") CHECK(meteo.ha_regime(p));
                        if (campo == "armi_a_segno") {
                            REQUIRE(nomi.count(p) == 1u);
                            CHECK((nomi[p] == TipoArma::bomba || nomi[p] == TipoArma::frenata));
                        }
                    }
                }
    CHECK(usate == missioni);
}

TEST_CASE("obiettivi 1.10.0: un catalogo sbagliato si ferma, e dice file e riga") {
    const std::string testa = "[categoria]\nid = \"a\"\nnome = \"A\"\nordine = 1\n";   // quattro righe: la voce comincia alla 5
    const auto errore = [&](const std::string& voce, const std::string& in_cima = {}) {
        try {
            Catalogo::da_testi({{"prova.toml", (in_cima.empty() ? testa : in_cima) + voce}});
        } catch (const std::exception& e) {
            return std::string(e.what());
        }
        return std::string();
    };
    const std::string singolo = "[[singolo]]\nid = \"x\"\nnome = \"X\"\ntesto = \"T\"\n", serie = "[[serie]]\nid = \"x\"\nnome = \"X\"\ntesto = \"T\"\n";
    CHECK(errore(singolo + "condizioni = [\"oltre_s >= 300\"]\n") == "");
    CHECK(errore(serie + "gradi = [1, 5, 12]\n") == "");
    struct Caso { std::string voce, dove, che; };
    const std::vector<Caso> casi = {
        {singolo + "condizioni = [\"oltre_m >= 300\"]\n", "prova.toml:9: ", "oltre_m"},                        // il campo
        {singolo + "condizioni = [\n  \"oltre_s >= 300\",\n  \"oltre_s => 300\",\n]\n", "prova.toml:11: ", "=>"},   // il confronto
        {singolo + "condizoni = [\"oltre_s >= 300\"]\n", "prova.toml:9: ", "condizoni"},                       // la chiave
        {serie + "gradi = [1, 5]\n", "prova.toml:9: ", "gradi"},                                               // il grado
        {serie + "gradi = [1, 5, 5]\n", "prova.toml:9: ", "gra"},
        {serie + "gradi = [5, 3, 1]\n", "prova.toml:9: ", "gra"},
        {serie + "gradi = [0, 3, 5]\n", "prova.toml:9: ", "gra"},
        {serie + "gradi = [1.5, 3, 5]\n", "prova.toml:5: ", "intere"},
        {serie, "prova.toml:5: ", "gradi"},
        {serie + "gradi = [30, 15, 20]\nconta = \"record\"\ncampo = \"mai_visto_m\"\nverso = \"al_piu\"\n", "prova.toml:9: ", "gra"},
        {serie + "quanti = 3\ngradi = [1, 2, 3]\n", "prova.toml:9: ", "quanti"},
        {singolo + "quanti = 0\n", "prova.toml:9: ", "quanti"},
        {singolo + "condizioni = [\"fermo = sosnaa\"]\n", "prova.toml:9: ", "sosnaa"},                         // una parola
        {singolo + "condizioni = [\"fermo >= sosna\"]\n", "prova.toml:9: ", "fermo"},
        {singolo + "condizioni = [\"torre = 1\"]\n", "prova.toml:9: ", "torre"},
        {singolo + "condizioni = [\"fuoco = 1\"]\n", "prova.toml:9: ", "fuoco"},                               // un elenco di voci non si confronta
        {singolo + "condizioni = [\"oltre_s >= 3 4\"]\n", "prova.toml:9: ", "3 4"},
        {singolo + "condizioni = [\"oltre_s >=\"]\n", "prova.toml:9: ", "oltre_s"},
        {singolo + "condizioni = [\"oltre_s >= 1|2\"]\n", "prova.toml:9: ", "più valori"},
        {singolo + "condizioni = \"oltre_s >= 300\"\n", "prova.toml:9: ", "condizioni"},
        {singolo + "voli = \"tutte\"\n", "prova.toml:9: ", "tutte"},
        {singolo + "generi = [\"gita\"]\n", "prova.toml:9: ", "gita"},
        {singolo + "conta = \"somma\"\n", "prova.toml:5: ", "campo"},
        {singolo + "conta = \"somma\"\ncampo = \"regime\"\n", "prova.toml:10: ", "regime"},
        {singolo + "conta = \"record\"\ncampo = \"km\"\n", "prova.toml:5: ", "verso"},
        {singolo + "conta = \"dopo\"\ncampo = \"es_n\"\n", "prova.toml:5: ", "prima"},
        {singolo + "nascosto = \"si\"\n", "prova.toml:9: ", "nascosto"},
        {singolo + singolo, "prova.toml:9: ", "x"},                                                            // due volte lo stesso identificativo
        {"[[singolo]]\nid = \"X y\"\nnome = \"X\"\ntesto = \"T\"\n", "prova.toml:6: ", "X y"},
        {"[[singolo]]\nid = \"x\"\nnome = \"\"\ntesto = \"T\"\n", "prova.toml:7: ", "nome"},
        {"[[singolo]]\nid = \"x\"\nnome = \"X\"\n", "prova.toml:5: ", "testo"},
        {"[[singoli]]\nid = \"x\"\n", "prova.toml:5: ", "singoli"},
        {"[[singolo]\n", "prova.toml:5: ", ""},                                                                // nemmeno TOML
    };
    for (const Caso& c : casi) {
        CAPTURE(c.voce);
        const std::string e = errore(c.voce);
        CAPTURE(e);
        CHECK(e.rfind(c.dove, 0) == 0);
        CHECK(e.find(c.che) != std::string::npos);
    }
    CHECK(errore(singolo, "[categoria]\nid = \"a\"\nnome = \"A\"\n").find("ordine") != std::string::npos);
    CHECK_THROWS(Catalogo::carica(DATI_118 + "/questa_cartella_non_c_e"));
}

// --- chi valuta ---

TEST_CASE("obiettivi 1.10.0: ogni grado ha il suo testimone, che lo fa scattare alla soglia, e il suo quasi, che non basta") {
    std::set<std::string> fatti;
    int gradi = 0, quasi = 0;
    for (const Testimone& t : testimoni()) {
        CAPTURE(t.id);
        const Obiettivo* o = catalogo().trova(t.id);
        REQUIRE(o != nullptr);
        CHECK(fatti.insert(t.id).second);
        REQUIRE(o->gradi.size() == t.soglie.size());
        for (std::size_t g = 0; g < t.soglie.size(); ++g) {
            ++gradi;
            const int prima = static_cast<int>(g), adesso = prima + 1;
            CAPTURE(adesso);
            CHECK(gradi_presi(*o, libretto_di(t, t.soglie[g], true, "")) == adesso);
            CHECK(gradi_presi(*o, libretto_di(t, t.soglie[g], false, "")) == prima);
            // i record e le somme prendono il grado col volo guasto fuori dal conto: al più quello di prima
            for (const std::string& s : t.quasi) {
                CAPTURE(s);
                ++quasi;
                CHECK(gradi_presi(*o, libretto_di(t, t.soglie[g], true, s)) < adesso);
            }
        }
    }
    CHECK(gradi == 184);
    CHECK(fatti.size() == catalogo().obiettivi.size());
    MESSAGE(gradi, " testimoni, ", gradi, " appena sotto, ", quasi, " guasti di una condizione");
}

TEST_CASE("obiettivi 1.10.0: regole cambiate, volo ripreso, editor, escalation, aereo perso e lampada tolgono ogni obiettivo; un campo che manca non vale zero") {
    for (const Testimone& t : testimoni()) {
        CAPTURE(t.id);
        const Obiettivo& o = *catalogo().trova(t.id);
        const bool scuola = !t.volo.empty() && t.volo[0] == '@', solo_scuola = scuola && o.generi.front() == "esercizio";
        const double s = t.soglie[0];
        const auto niente = [&](const std::string& guasto) {
            CAPTURE(guasto);
            CHECK(gradi_presi(o, libretto_di(t, s, true, guasto)) == 0);
        };
        niente("regole_std=0"), niente("ripreso=1"), niente("regole_std"), niente("ripreso");
        niente("genere=libero;es_n;durata_s;prese;kg_presi;tentativi;es_voto;es_fasi_5");
        if (o.id != "carta_bianca") niente("genere=editor");
        if (o.id != "a_piedi") niente("aereo_perso=1"), niente("aereo_perso");
        if (!scuola) niente("guerra=1"), niente("guerra"), niente("gradino=guerra_limitata;scoppi_fuori=1"), niente("gradino=guerra_limitata;protetti=1");
        if (solo_scuola) niente("genere=missione");
        if (o.voli == Obiettivo::Voli::riuscite) {
            niente("esito=2"), niente("esito=3"), niente("esito");
            if (!scuola) niente("lampada=1"), niente("lampada");
        }
        // ogni campo che il testimone scrive serve: senza, niente
        Campi c;
        sopra(c, scuola ? t.volo.substr(1) : t.volo);
        if (!t.campo.empty()) c[t.campo] = "";
        for (const auto& [campo, valore] : c)
            if (campo != "genere" && (o.id != "a_piedi" || campo == "ricerca")) niente(campo);   // «A piedi» vale comunque sia finito il volo
    }
    // un «oppure» in una voce: basta una metà, qualunque sia; nessuna delle due, o tutte e due che mancano, no
    const Catalogo due = Catalogo::da_testi({{"c.toml", "[categoria]\nid = \"a\"\nnome = \"A\"\nordine = 1\n[[singolo]]\nid = \"x\"\nnome = \"X\"\ntesto = \"T\"\nvoli = \"riuscite\"\n"
                                                      "condizioni = [\"fuoco_subito >= 1 oppure illuminato_s >= 10\"]\n"}});
    const auto una_meta = [&](const std::string& campi) {
        QuadernoProva q;
        q.vola(RIUSCITA, campi);
        return gradi_presi(due.obiettivi[0], q);
    };
    CHECK(una_meta("fuoco_subito=1;illuminato_s=0") == 1);
    CHECK(una_meta("fuoco_subito=0;illuminato_s=10") == 1);
    CHECK(una_meta("illuminato_s=10") == 1);
    CHECK(una_meta("fuoco_subito=0;illuminato_s=9") == 0);
    CHECK(una_meta("") == 0);
    // una guerra convenzionale non si allarga: lì uno scoppio fuori dalla zona o un sito protetto pesano sul voto, non cancellano il volo
    QuadernoProva g;
    g.vola(RIUSCITA, "scarto_b_s=1;scoppi_fuori=1;protetti=1");
    CHECK(gradi_presi(*catalogo().trova("sull_attimo"), g) == 1);
}

TEST_CASE("obiettivi 1.10.0: le strisce: un volo valido che non va le spezza, uno non valido non conta; la partita cancellata sì") {
    const Obiettivo& o = *catalogo().trova("cinque_di_fila");
    const auto dopo_quattro = [&](const std::string& in_mezzo, int ancora) {
        QuadernoProva q;
        for (int i = 0; i < 4; ++i) q.vola(RIUSCITA, "voto=5");
        if (!in_mezzo.empty()) q.vola(RIUSCITA, "voto=5", in_mezzo);
        for (int i = 0; i < ancora; ++i) q.vola(RIUSCITA, "voto=5");
        return gradi_presi(o, q);
    };
    CHECK(dopo_quattro("", 1) == 1);
    CHECK(dopo_quattro("voto=4", 1) == 0);
    CHECK(dopo_quattro("voto=4", 4) == 0);
    CHECK(dopo_quattro("voto=4", 5) == 1);
    CHECK(dopo_quattro("regole_std=0;voto=2", 1) == 1);
    CHECK(dopo_quattro("ripreso=1;voto=2", 1) == 1);
    CHECK(dopo_quattro("genere=esercizio;voto=2", 1) == 1);
    CHECK(dopo_quattro("genere=editor;voto=2", 1) == 1);
    CHECK(dopo_quattro("aereo_perso=1", 1) == 0);
    CHECK(dopo_quattro("guerra=1", 1) == 0);
}

TEST_CASE("obiettivi 1.10.0: quanto su quanto, le righe nuove nell'ordine dei voli, e un ricalcolo che non aggiunge niente") {
    QuadernoProva q;
    q.vola(RIUSCITA, "oltre_s=400;emesso_oltre_s=0;ombra_bassa_s=300;mai_visto_m=20000;illuminato_s=0;km=600");
    q.vola(RIUSCITA, "oltre_s=400;emesso_oltre_s=0;ombra_bassa_s=450;mai_visto_m=25000;illuminato_s=0;km=500");
    const auto stato = [&](const Valutazione& v, const std::string& id) { return v.stati[static_cast<std::size_t>(catalogo().trova(id) - catalogo().obiettivi.data())]; };
    const Valutazione v = valuta(catalogo(), q.l);
    REQUIRE(v.stati.size() == 100u);
    CHECK(stato(v, "antenne_mute").presi() == 1);
    CHECK(stato(v, "antenne_mute").gradi[0]->chiave == "V.1");
    CHECK(stato(v, "antenne_mute").valore == 2.0);
    CHECK(stato(v, "antenne_mute").soglia == 5.0);
    CHECK(stato(v, "antenne_mute").parte() == 0.4);
    CHECK(stato(v, "sotto_il_crinale").valore == 12.5);
    CHECK(stato(v, "sotto_il_crinale").gradi[0]->chiave == "V.2");
    CHECK(stato(v, "a_un_passo").valore == 20.0);
    CHECK(stato(v, "a_un_passo").soglia == 15.0);
    CHECK(stato(v, "a_un_passo").parte(true) == 0.75);
    CHECK(stato(v, "carta_consumata").gradi[0]->chiave == "V.2");
    CHECK_FALSE(stato(v, "pronta_risposta").valore);
    CHECK(avanzamento_a_parole(*catalogo().trova("antenne_mute"), stato(v, "antenne_mute")) == "2 su 5 voli");
    CHECK(avanzamento_a_parole(*catalogo().trova("sotto_il_crinale"), stato(v, "sotto_il_crinale")) == "12,5 su 45 min");
    CHECK(avanzamento_a_parole(*catalogo().trova("a_un_passo"), stato(v, "a_un_passo")) == "il migliore 20 km, serve al più 15 km");
    CHECK(avanzamento_a_parole(*catalogo().trova("pronta_risposta"), stato(v, "pronta_risposta")) == "mai; serve al più 30 s");

    // le righe: una per grado, coi voli in ordine, e con la data del volo che l'ha dato
    REQUIRE_FALSE(v.nuove.empty());
    std::string prima;
    for (const RigaLibretto& r : v.nuove) {
        CHECK(r.genere == "O");
        CHECK(*r.testo("chiave") >= prima);
        prima = *r.testo("chiave");
        CHECK(*r.testo("quando") == *q.l.sortita(prima)->testo("quando"));
    }
    CHECK(v.nuove[0].in_testo() == "O|obiettivo=antenne_mute|grado=1|chiave=V.1|quando=20261224_213001");
    // scritte, non tornano: il ricalcolo dà le stesse prese e nessuna riga
    Libretto l = q.l;
    l.righe.insert(l.righe.end(), v.nuove.begin(), v.nuove.end());
    const Valutazione w = valuta(catalogo(), l);
    CHECK(w.nuove.empty());
    for (std::size_t i = 0; i < v.stati.size(); ++i) {
        CHECK(w.stati[i].presi() == v.stati[i].presi());
        CHECK(w.stati[i].valore == v.stati[i].valore);
        for (std::size_t g = 0; g < 3; ++g)
            if (w.stati[i].gradi[g]) CHECK((w.stati[i].gradi[g]->scritta && w.stati[i].gradi[g]->chiave == v.stati[i].gradi[g]->chiave && w.stati[i].gradi[g]->missione == "porta_aperta"));
    }
    // un volo ancora aperto non conta
    const Valutazione a = valuta(catalogo(), q.l, "V.2");
    CHECK(stato(a, "sotto_il_crinale").presi() == 0);
    CHECK(stato(a, "antenne_mute").valore == 1.0);
}

TEST_CASE("obiettivi 1.10.0: un preso resta preso: la soglia che sale, il volo riscritto, l'obiettivo tolto dal catalogo") {
    const std::string testa = "[categoria]\nid = \"a\"\nnome = \"A\"\nordine = 1\n";
    const auto con = [&](const std::string& gradi, const std::string& id) {
        return Catalogo::da_testi({{"c.toml", testa + "[[serie]]\nid = \"" + id + "\"\nnome = \"X\"\ntesto = \"T\"\ncondizioni = [\"voto = 5\"]\ngradi = [" + gradi + "]\n"}});
    };
    QuadernoProva q;
    q.vola(RIUSCITA, "voto=5");
    Libretto l = q.l;
    const Valutazione v = valuta(con("1, 2, 3", "x"), l);
    REQUIRE(v.nuove.size() == 1u);
    l.righe.push_back(v.nuove[0]);
    // più difficile, e il volo che lo dava adesso ha 3: il bronzo resta, con la sua data
    RigaLibretto r;
    r.genere = "V", r.campi = {{"chiave", "V.1"}, {"voto", "3"}};
    l.righe.push_back(r);
    const Valutazione w = valuta(con("10, 20, 30", "x"), l);
    CHECK(w.stati[0].presi() == 1);
    CHECK(w.stati[0].valore == 0.0);
    CHECK(w.stati[0].soglia == 20.0);
    CHECK(w.nuove.empty());
    // tolto: non è di nessuno, ma la riga non si perde
    const Valutazione z = valuta(con("1, 2, 3", "y"), l);
    REQUIRE(z.fuori_catalogo.size() == 1u);
    CHECK(z.nuove.empty());
    CHECK(stampa_obiettivi(con("1, 2, 3", "y"), l, "prova").find("non più nel catalogo") != std::string::npos);
    // un grado che non esiste, o una riga guasta, non fanno danni
    l.righe.push_back(Libretto::da_testo(TESTA + "S|chiave=Z.1\nO|obiettivo=x|grado=7|chiave=Z.1\nO|grado=1\nO|obiettivo=x\n").righe.at(1));
    CHECK(valuta(con("1, 2, 3", "x"), l).fuori_catalogo.size() == 1u);
}

TEST_CASE("obiettivi 1.10.0: le condizioni di un volo in corso: soddisfatte, ancora possibili, perdute; e a volo finito niente resta in sospeso") {
    using S = StatoCondizione;
    FattiSortita f;
    f.genere = "missione", f.missione = "porta_aperta", f.gradino = "guerra_fredda", f.regole_std = true, f.ripreso = false, f.esito = 0, f.aereo_perso = false, f.guerra = false;
    f.durata_s = 100.0, f.oltre_s = 50.0, f.emesso_oltre_s = 0.0, f.notte_s = 100.0, f.g_max = 2.0, f.g_min = 0.5, f.mai_visto_m = 20000.0, f.illuminato_s = 0.0, f.lampada = false;
    const auto stato = [&](const char* id, bool finito = false, int grado = 0) { return nel_volo(*catalogo().trova(id), f, finito, grado); };
    const auto cond = [&](const char* id, const std::string& testo) {
        for (const CondizioneNelVolo& c : stato(id).condizioni)
            if (c.testo == testo) return c.stato;
        FAIL("non c'è la condizione ", testo);
        return S::perduta;
    };
    CHECK(stato("antenne_mute").stato == S::possibile);
    CHECK(cond("antenne_mute", "oltre_s >= 300") == S::possibile);
    f.oltre_s = 300.0;
    CHECK(cond("antenne_mute", "oltre_s >= 300") == S::soddisfatta);        // raggiunta, non si perde più
    CHECK(cond("antenne_mute", "emesso_oltre_s = 0") == S::possibile);      // regge, ma un secondo la rompe
    CHECK(cond("antenne_mute", "regole_std = si") == S::soddisfatta);
    CHECK(cond("antenne_mute", "esito = 1") == S::possibile);
    f.emesso_oltre_s = 1.0;
    CHECK(stato("antenne_mute").stato == S::perduta);
    CHECK(cond("stima_cieca", "notte_s = durata_s") == S::possibile);
    f.notte_s = 99.0;
    CHECK(cond("stima_cieca", "notte_s = durata_s") == S::perduta);         // il secondo di giorno non torna
    CHECK(cond("mano_ferma", "g_max <= 3") == S::possibile);
    f.g_max = 3.2;
    CHECK(stato("mano_ferma").stato == S::perduta);
    CHECK(cond("mano_ferma", "g_min >= 0") == S::possibile);
    f.risposta_s = 20.0;
    CHECK(stato("pronta_risposta", false, 0).condizioni.back().stato == S::soddisfatta);   // 20 s: sotto i 30, non ancora sotto i 15
    CHECK(stato("pronta_risposta", false, 1).condizioni.back().stato == S::possibile);
    CHECK(stato("a_un_passo", false, 0).condizioni.back().stato == S::possibile);          // quel radar può ancora aprire una traccia, e allora non vale più
    CHECK(stato("mai_stato_qui").stato == S::possibile);
    CHECK(stato("uno_basta").stato == S::perduta);                          // è guerra fredda: il gradino di questo volo non cambia
    f.regole_std = false;
    CHECK(stato("mai_stato_qui").stato == S::perduta);
    f.regole_std = true;
    // a volo finito: vere o perdute, e «regge» dice lo stesso di chi valuta il libretto
    f.esito = 1, f.fine = "rientro", f.visti = "no", f.negabilita = "piena", f.chiave = "V.1";
    CHECK(stato("mai_stato_qui", true).stato == S::soddisfatta);
    CHECK(stato("mai_stato_qui", true).regge);
    CHECK(stato("antenne_mute", true).stato == S::perduta);
    QuadernoProva q;
    q.l.righe.push_back(in_riga(f));
    q.l.stato = Libretto::Stato::buono;
    for (const Obiettivo& o : catalogo().obiettivi) {
        if (o.conta != Obiettivo::Conta::voli || o.gradi[0] != 1.0) continue;
        CAPTURE(o.id);
        const ObiettivoNelVolo n = nel_volo(o, f, true);
        for (const CondizioneNelVolo& c : n.condizioni) CHECK(c.stato != S::possibile);
        CHECK(n.regge == (gradi_presi(o, q) >= 1));
        CHECK((n.stato == S::soddisfatta) == n.regge);
    }
}

// --- le righe O ---

TEST_CASE("obiettivi 1.10.0: le righe O si aggiungono una volta sola, tutte insieme; un file che non si scrive resta com'era") {
    const std::string c = cartella_118("righe"), f = c + "/001.txt";
    const std::string prima = TESTA + "N|nome=Ivan\n" + riga_190("A.1", "oltre_s=400;emesso_oltre_s=0;scarto_b_s=2");
    scrivi_118(f, prima);
    const std::vector<RigaLibretto> nuove = valuta(catalogo(), Libretto::leggi(f)).nuove;
    REQUIRE(nuove.size() == 2u);
    std::string perche;
    REQUIRE(aggiungi_obiettivi(f, nuove, &perche) == EsitoScrittura::scritta);
    const std::string dopo = prima + "O|obiettivo=antenne_mute|grado=1|chiave=A.1|quando=20261223_201500\nO|obiettivo=sull_attimo|grado=1|chiave=A.1|quando=20261223_201500\n";
    CHECK(leggi_118(f) == dopo);
    CHECK(aggiungi_obiettivi(f, nuove, &perche) == EsitoScrittura::gia_c_e);
    CHECK(aggiungi_obiettivi(f, {nuove[0], nuove[0]}, &perche) == EsitoScrittura::gia_c_e);
    CHECK(leggi_118(f) == dopo);
    CHECK(perche.empty());
    CHECK(Libretto::leggi(f).sortite().size() == 1u);
    CHECK(totali(Libretto::leggi(f)).tutti.sortite == 1);
    // un formato che verrà, un file estraneo: non ci si scrive
    for (const std::string& t : {std::string("PRIZRAK LIBRETTO 7\n"), std::string("cara mamma\n")}) {
        scrivi_118(f, t);
        CHECK(aggiungi_obiettivi(f, nuove, &perche) == EsitoScrittura::negata);
        CHECK(leggi_118(f) == t);
    }
#ifdef __linux__
    // il disco che finisce a metà delle righe: quella tronca non si legge, e al volo dopo gli obiettivi mancanti tornano
    scrivi_118(f, prima);
    rlimit vecchio{};
    REQUIRE(getrlimit(RLIMIT_FSIZE, &vecchio) == 0);
    const auto segnale = std::signal(SIGXFSZ, SIG_IGN);
    rlimit corto = vecchio;
    corto.rlim_cur = prima.size() + 30;
    REQUIRE(setrlimit(RLIMIT_FSIZE, &corto) == 0);
    perche.clear();
    const EsitoScrittura e = aggiungi_obiettivi(f, nuove, &perche);
    setrlimit(RLIMIT_FSIZE, &vecchio);
    std::signal(SIGXFSZ, segnale);
    CHECK(e == EsitoScrittura::fallita);
    CHECK_FALSE(perche.empty());
    const std::vector<RigaLibretto> mancano = valuta(catalogo(), Libretto::leggi(f)).nuove;
    CHECK(mancano.size() == 2u);
    CHECK(aggiungi_obiettivi(f, mancano, &perche) == EsitoScrittura::scritta);
    CHECK(presi(Libretto::leggi(f)).size() == 2u);
    CHECK(valuta(catalogo(), Libretto::leggi(f)).nuove.empty());
#endif
}

TEST_CASE("obiettivi 1.10.0: quello che si stampa: presi con grado, data e missione; i nascosti solo come numero; il conto in fondo") {
    Libretto l = Libretto::da_testo(TESTA + "N|nome=Ivan\n" + riga_190("A.1", "oltre_s=400;emesso_oltre_s=0;missione=lauda") + "O|obiettivo=antenne_mute|grado=1|chiave=A.1|quando=20261223_201500\n");
    std::string s = stampa_obiettivi(catalogo(), l, "prova.txt");
    CHECK(s.find("«Ivan»") != std::string::npos);
    CHECK(s.find("Ombra: 1 su 21") != std::string::npos);
    CHECK(s.find("bronzo") != std::string::npos);
    CHECK(s.find("23/12/2026 20:15") != std::string::npos);
    CHECK(s.find("lauda") != std::string::npos);
    CHECK(s.find("1 su 5 voli") != std::string::npos);
    CHECK(s.find("IN TUTTO: 1 su 184 (bronzo 1, argento 0, oro 0, singoli 0); nascosti scoperti 0 su 20") != std::string::npos);
    CHECK(s.find("Non ancora scritti") == std::string::npos);
    for (const Obiettivo& o : catalogo().obiettivi)
        if (o.nascosto && o.id != "porta_aperta") {   // «Porta aperta» è anche il nome di una missione
            CAPTURE(o.id);
            CHECK(s.find("\n  " + in_colonna(o.nome, 26)) == std::string::npos);
            CHECK(s.find(o.testo) == std::string::npos);
        }
    CHECK(s.find("Nascosti ancora da scoprire: 3") != std::string::npos);
    // preso, un nascosto ha il suo nome
    l = Libretto::da_testo(TESTA + riga_190("A.1", "torre=1"));
    s = stampa_obiettivi(catalogo(), l, "prova.txt");
    CHECK(s.find("Buonasera, torre") != std::string::npos);
    CHECK(s.find("nascosti scoperti 1 su 20") != std::string::npos);
    CHECK(s.find("Non ancora scritti nel libretto: 1") != std::string::npos);
    CHECK(stampa_obiettivi(catalogo(), Libretto{}, "").find("IN TUTTO: 0 su 184") != std::string::npos);
    CHECK(stampa_obiettivi(catalogo(), Libretto::da_testo("cara mamma\n"), "x").find("Non è un libretto") != std::string::npos);
}

TEST_CASE("obiettivi 1.10.0: il catalogo non entra nell'impronta dei dati: un obiettivo ritoccato non fa sembrare diverso un nastro") {
    const std::string c = cartella_118("impronta");
    scrivi_118(c + "/armi/a.toml", "a = 1\n");
    const std::uint64_t prima = impronta_dati(c);
    scrivi_118(c + "/obiettivi/01_uno.toml", "b = 1\n");
    CHECK(impronta_dati(c) == prima);
    scrivi_118(c + "/armi/b.toml", "b = 1\n");
    CHECK(impronta_dati(c) != prima);
}

TEST_CASE("obiettivi 1.10.0: 1.10.0 viene dopo 1.9.0: nessuna regola si spegne rivedendo un nastro che la porta scritta") {
    ScenaMissione m(DATI_118, DATI_118 + "/missioni/porta_aperta.toml");
    vola_e_chiudi(m, 0.5);
    for (const std::string v : {"1.9.0", "1.10.0", "2.0.0"}) {
        CAPTURE(v);
        RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
        n.testa.versione = v;
        const RegistroComandi r = RegistroComandi::da_byte(n.in_byte());
        CHECK(r.testa.versione == v);
        ScenaReplay q(DATI_118, r);
        const RegoleVolo &a = q.dal_vivo().opzioni_gioco().regole, &b = m.opzioni_gioco().regole;
        CHECK(a.autodifesa_190 == b.autodifesa_190);
        CHECK(a.ricognizione_109 == b.ricognizione_109);
        CHECK(a.tavolo_108 == b.tavolo_108);
        CHECK(a.fkp_105 == b.fkp_105);
        CHECK(a.fronte_101 == b.fronte_101);
        CHECK(a.standard());
        q.completa();
        CHECK_FALSE(q.divergenza());
    }
}

// --- i voli veri ---

TEST_CASE("obiettivi 1.10.0: i voli della 1.9.0 contano: il primo volo scrive i loro; due piloti non si mescolano; un volo ripreso non ne scrive") {
    const std::string c = cartella_118("voli"), uno = c + "/libretti/001.txt", due = c + "/libretti/002.txt";
    // due libretti della 1.9.0: il primo ha 11 riuscite mute, il secondo una sola
    std::string a = TESTA + "N|nome=Ivan\n", b = TESTA + "N|nome=Olga\n" + riga_190("B.1", "oltre_s=400;emesso_oltre_s=0");
    for (int i = 1; i <= 11; ++i) a += riga_190("A." + std::to_string(i), "oltre_s=400;emesso_oltre_s=0");
    scrivi_118(uno, a), scrivi_118(due, b);
    ScenaMissione m(DATI_118, DATI_118 + "/missioni/porta_aperta.toml");
    m.salva_replay_in(c);
    m.opzioni_gioco().libretto = "001";
    vola_e_chiudi(m, 1.0);
    REQUIRE(m.fatti_sortita().chiave);
    CHECK(m.giudizio_fermo());   // niente pellicola: il giudizio è già fermo
    const Libretto l = Libretto::leggi(uno);
    std::vector<std::string> p = presi(l);
    CHECK(quante(p, "antenne_mute 1 A.1") == 1);
    CHECK(quante(p, "antenne_mute 2 A.5") == 1);
    CHECK(quante(p, "antenne_mute 3") == 0);
    CHECK(quante(p, "libretto_pieno 1 A.10") == 1);
    CHECK(p.size() == m.obiettivi_presi().size());
    CHECK(leggi_118(uno).rfind(a, 0) == 0);   // quello che c'era non si tocca
    CHECK(leggi_118(due) == b);
    CHECK(valuta(catalogo(), l).nuove.empty());
    // un volo ancora: niente due volte
    m.passo(conferma(), DT_118);
    CHECK(m.obiettivi_presi().empty());
    vola_e_chiudi(m, 1.0);
    CHECK(presi(Libretto::leggi(uno)).size() == p.size());
    // l'altro pilota
    m.passo(conferma(), DT_118);
    m.opzioni_gioco().libretto = "002";
    vola_e_chiudi(m, 1.5);   // un volo uguale bit per bit a quello di prima avrebbe la stessa chiave, e la sua riga c'è già nell'altro libretto
    p = presi(Libretto::leggi(due));
    CHECK(quante(p, "antenne_mute 1 B.1") == 1);
    CHECK(quante(p, "antenne_mute 2") == 0);
    // un volo ripreso da un nastro scrive la sua riga S, e nessuna O: nemmeno quelle che al libretto mancano
    const std::string solo = TESTA + riga_190("C.1", "torre=1");
    scrivi_118(c + "/libretti/003.txt", solo);
    ScenaReplay r(DATI_118, RegistroComandi::carica(m.ultimo_replay()));
    r.salva_replay_in(c);
    REQUIRE(Opzioni::scrivi_libretto(c + "/opzioni.txt", "003"));
    r.completa();
    r.salta(0.5);
    r.completa();
    ComandiBanco k;
    k.volo.riparti = true;
    r.passo(k, DT_118);
    REQUIRE(r.ripreso());
    r.gioco_chiuso(5.0);
    const Libretto t = Libretto::leggi(c + "/libretti/003.txt");
    REQUIRE(t.sortite().size() == 2u);
    CHECK(t.sortite()[1].si_no("ripreso") == true);
    CHECK(presi(t).empty());
    CHECK(valuta(catalogo(), t).nuove.size() == 1u);
}

TEST_CASE("obiettivi 1.10.0: con le regole cambiate ore e sortita si scrivono, obiettivi no") {
    const std::string c = cartella_118("regole");
    ScenaMissione m(DATI_118, DATI_118 + "/missioni/porta_aperta.toml");
    m.salva_replay_in(c);
    const auto minuto = [&] {
        m.decolla();
        ComandiBanco k;
        for (int i = 0; i < 60 * 3; ++i) m.passo(k, DT_118);
        k.fine_missione = true;
        m.passo(k, DT_118);
        FattiSortita f = m.fatti_sortita();
        m.passo(conferma(), DT_118);
        return f;
    };
    m.opzioni_gioco().regole.consumo = 0.5;
    const FattiSortita f = minuto();
    CHECK(f.regole_std == false);
    CHECK(*f.durata_s > 2.9);
    Libretto l = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(l.sortite().size() == 1u);
    CHECK(totali(l).tutti.ore > 0.0);
    CHECK(presi(l).empty());
    // lo stesso volo, con le regole di serie, sta nel conto dei chilometri; quello di prima no
    m.opzioni_gioco().regole.consumo = 1.0;
    const FattiSortita g = minuto();
    REQUIRE(g.regole_std == true);
    l = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(l.sortite().size() == 2u);
    const std::size_t i = static_cast<std::size_t>(catalogo().trova("carta_consumata") - catalogo().obiettivi.data());
    CHECK(*valuta(catalogo(), l).stati[i].valore == doctest::Approx(*g.km).epsilon(0.01));
}

TEST_CASE("obiettivi 1.10.0: chiedere in volo a che punto si è non cambia il volo; e a volo finito i fatti sono quelli del libretto") {
    auto uno = std::make_unique<ScenaMissione>(DATI_118, DATI_118 + "/missioni/porta_aperta.toml"), due = std::make_unique<ScenaMissione>(DATI_118, DATI_118 + "/missioni/porta_aperta.toml");
    uno->decolla(), due->decolla();
    PilotaProva p, q;
    for (int i = 0; i < 60 * 12; ++i) {
        uno->passo(p.comandi(uno->volo(), uno->missione()), DT_118);
        due->passo(q.comandi(due->volo(), due->missione()), DT_118);
        if (i % 30 != 0) continue;
        const FattiSortita f = uno->fatti_adesso();
        CHECK(f.fine == "in_corso");
        CHECK(f.esito == 0);
        for (const Obiettivo& o : catalogo().obiettivi) (void)nel_volo(o, f, false);
    }
    CHECK(uno->impronta() == due->impronta());
    const FattiSortita f = uno->fatti_adesso();
    CHECK(*f.durata_s == doctest::Approx(12.0));
    CHECK(*f.km > 1.0);
    REQUIRE(f.negabilita);
    ComandiBanco k;
    k.fine_missione = true;
    uno->passo(k, DT_118), due->passo(k, DT_118);
    CHECK(uno->impronta() == due->impronta());
    CHECK(uno->fatti_adesso() == uno->fatti_sortita());
    CHECK(in_riga(uno->fatti_sortita()) == in_riga(due->fatti_sortita()));
}

TEST_CASE("obiettivi 1.10.0: la ricognizione: niente finché il tavolo può cambiare il giudizio, tutto quando si lascia il debriefing, niente che resti per un giudizio cambiato") {
    const std::string c = cartella_118("tavolo"), f = c + "/libretti/001.txt";
    // un volo di prima, della 1.9.0, che al libretto non ha ancora dato il suo
    scrivi_118(f, TESTA + riga_190("A.1", "torre=1"));
    ScenaMissione m(DATI_118, DATI_118 + "/missioni/occhio_della_rhon.toml");
    m.salva_replay_in(c);
    m.passo(conferma(), DT_118);
    PilotaRicognizione pilota(90.0, 215.0, 1200.0);
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_118);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(m.fatti_sortita().regole_std == true);
    const std::string mio = *m.fatti_sortita().chiave;
    // il volo di prima ha avuto il suo; di questo si sa già che cosa darebbe, ma nel libretto non c'è niente
    CHECK_FALSE(m.giudizio_fermo());
    std::vector<std::string> p = presi(Libretto::leggi(f));
    CHECK(p == std::vector<std::string>{"buonasera_torre 1 A.1"});
    const auto darebbe = [&](const std::string& id) {
        return std::any_of(m.obiettivi_presi().begin(), m.obiettivi_presi().end(), [&](const RigaLibretto& r) { return *r.testo("obiettivo") == id && *r.testo("chiave") == mio; });
    };
    CHECK(darebbe("orecchio_fino"));
    CHECK_FALSE(darebbe("interprete"));
    // il tavolo del pilota, come nelle prove dei nodi 109 e 117
    LavoroTavolo& lavoro = m.lavoro_tavolo();
    const FascicoloBersaglio& fa = m.volo().fascicolo_bersaglio();
    std::set<std::string> visti;
    for (const FotoTavolo& q : m.foto_del_tavolo()) {
        if (!q.oggetti) continue;
        for (const OggettoFkp& o : *q.oggetti) {
            if (o.u < 0.0 || o.lettura < LetturaFkp::rilevato || std::hypot(o.x - fa.x, o.y - fa.y) > fa.raggio_m + 30.0 || !visti.insert(o.chi).second) continue;
            MarcaTavolo k;
            k.rullo = q.rullo, k.fotogramma = q.indice, k.u = o.u, k.v = o.v;
            k.livello = o.esca ? LetturaFkp::identificato : LetturaFkp::rilevato;
            if (o.esca) k.tipo = TIPO_ESCA;
            lavoro.marche.push_back(k);
        }
    }
    RigaRapido rr;
    rr.bersaglio = 0, rr.classe = "radar", rr.quadrato = quadrato_km(fa.x, fa.y), rr.ora_s = 200.0;
    lavoro.rapido = {rr};
    lavoro.rapido_fatto = true, lavoro.sviluppato = true;
    m.chiudi_rientro();
    REQUIRE(m.missione().esito() == EsitoMissione::riuscita);
    CHECK(darebbe("interprete"));   // da solo, e consegnato: adesso lo darebbe
    CHECK_FALSE(m.giudizio_fermo());
    CHECK(presi(Libretto::leggi(f)) == p);
    // ci ripensa: riapre il tavolo e chiama l'interprete. Quello che aveva quasi in mano non resta
    m.apri_rientro(ScenaMissione::Rientro::tavolo);
    lavoro.interprete = true;
    m.chiudi_rientro();
    CHECK_FALSE(darebbe("interprete"));
    CHECK(presi(Libretto::leggi(f)) == p);
    // si lascia il debriefing: adesso sì, una volta sola, e solo quelli del giudizio finale
    const Libretto attesi = Libretto::leggi(f);
    m.gioco_chiuso(0.0);
    CHECK(m.giudizio_fermo());
    const Libretto l = Libretto::leggi(f);
    CHECK(l.sortite().size() == 2u);
    CHECK(presi(l).size() == p.size() + valuta(catalogo(), attesi).nuove.size());
    CHECK(quante(presi(l), "interprete") == 0);
    CHECK(quante(presi(l), "orecchio_fino 1 " + mio) == 1);
    CHECK(quante(presi(l), "gomma_e_aria 1 " + mio) == 1);
    CHECK(valuta(catalogo(), l).nuove.empty());
    const std::string testo = leggi_118(f);
    m.passo(conferma(), DT_118);
    CHECK(leggi_118(f) == testo);
}

TEST_CASE("obiettivi 1.10.0: se il libretto non si scrive, o il catalogo non si legge, il debriefing si apre lo stesso") {
#ifdef __linux__
    if (geteuid() != 0) {
        const std::string c = cartella_118("guasto"), f = c + "/libretti/001.txt", prima = TESTA + riga_190("A.1", "torre=1");
        scrivi_118(f, prima);
        std::filesystem::permissions(f, std::filesystem::perms::owner_read);
        ScenaMissione m(DATI_118, DATI_118 + "/missioni/porta_aperta.toml");
        m.salva_replay_in(c);
        vola_e_chiudi(m, 0.5);   // richiede il debriefing
        CHECK(leggi_118(f) == prima);
        CHECK_FALSE(m.giudizio_fermo());
        std::filesystem::permissions(f, std::filesystem::perms::owner_all);
        // il volo dopo si scrive, e l'obiettivo che mancava arriva con lui
        m.passo(conferma(), DT_118);
        vola_e_chiudi(m, 0.5);
        CHECK(presi(Libretto::leggi(f)) == std::vector<std::string>{"buonasera_torre 1 A.1"});
    }
#endif
    const std::string c = cartella_118("disco"), f = c + "/libretti/001.txt";
    scrivi_118(f, TESTA + riga_190("A.1", "torre=1"));
    ScenaMissione m(DATI_118, DATI_118 + "/missioni/porta_aperta.toml");
    m.salva_replay_in(c);
#ifdef __linux__
    // il disco pieno: nessun file può crescere oltre il libretto com'è, più mezza riga
    rlimit vecchio{};
    REQUIRE(getrlimit(RLIMIT_FSIZE, &vecchio) == 0);
    const auto segnale = std::signal(SIGXFSZ, SIG_IGN);
    rlimit corto = vecchio;
    corto.rlim_cur = std::filesystem::file_size(f) + 40;
    REQUIRE(setrlimit(RLIMIT_FSIZE, &corto) == 0);
    m.decolla();
    m.passo({}, DT_118);
    ComandiBanco k;
    k.fine_missione = true;
    m.passo(k, DT_118);
    setrlimit(RLIMIT_FSIZE, &vecchio);
    std::signal(SIGXFSZ, segnale);
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(presi(Libretto::leggi(f)).empty());
    CHECK(Libretto::leggi(f).sortite().size() == 1u);
    m.passo(conferma(), DT_118);
#endif
    vola_e_chiudi(m, 0.5);
    CHECK(presi(Libretto::leggi(f)) == std::vector<std::string>{"buonasera_torre 1 A.1"});

    // un catalogo sbagliato: si vola, la riga si scrive, obiettivi niente
    const std::string r = cartella_118("catalogo"), dati = r + "/dati";
    std::filesystem::create_directories(dati);
    for (const auto& q : std::filesystem::directory_iterator(DATI_118))
        if (q.path().filename() != "obiettivi") std::filesystem::create_symlink(std::filesystem::absolute(q.path()), dati + "/" + q.path().filename().string());
    scrivi_118(dati + "/obiettivi/01_rotto.toml", "[categoria]\nid = \"a\"\nnome = \"A\"\nordine = 1\n[[singolo]]\nid = \"x\"\nnome = \"X\"\ntesto = \"T\"\ncondizioni = [\"torri = si\"]\n");
    scrivi_118(r + "/libretti/001.txt", TESTA + riga_190("A.1", "torre=1"));
    ScenaMissione z(dati, dati + "/missioni/porta_aperta.toml");
    z.salva_replay_in(r);
    vola_e_chiudi(z, 0.5);
    CHECK(z.catalogo_obiettivi() == nullptr);
    CHECK_FALSE(z.giudizio_fermo());
    CHECK(Libretto::leggi(r + "/libretti/001.txt").sortite().size() == 2u);
    CHECK(presi(Libretto::leggi(r + "/libretti/001.txt")).empty());
}
