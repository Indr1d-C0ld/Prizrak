// Prizrak: le scene di prova del motore. Simulazione a passo fisso di 1/60 s, disegno a ogni fotogramma dello schermo
// con lo stato interpolato, presentazione della tela a 256 colori indicizzati (la misura: grafica/tela.hpp).
//   prizrak                                    finestra: il volo nel cockpit (F1–F3, F6–F9), F11 banco della torretta
//   prizrak --dati <cartella>                  altri dati (predefinita: data/ del progetto)
//   prizrak --istantanea <file.bmp>            senza finestra: 3 s di brandeggio sul banco, poi l'istantanea
//   prizrak --istantanea-volo <file.bmp> [s]   senza finestra: s secondi (predefiniti 20) di volo di prova
//   prizrak --da lat,lon,m,prua ...            partenza del volo (metri sul terreno, prua in gradi)
//   prizrak --vista <id> ...                   vista del cockpit dell'istantanea (frontale, alta, carta, sensore, basso,
//                                              console_s, console_d, fianco_s, fianco_d) o esterna (esterna, esterna1 … esterna6)
//   prizrak --pagine <s>,<d> ...               pagine degli MFD nell'istantanea: 0–3 a sinistra (CART, NAV, PIAN, RCS) e a
//                                              destra (TV, ARMA, LASER, REG)
//   prizrak --zona <id>[,livello] ...          zona ingrandita nell'istantanea (mfd_d, volo, …; livello 2 o 3)
//   prizrak --guasti <lista> ...               guasti nell'istantanea: fuoco1, fuoco2, mot1, mot2, idr1, idr2, carb, riv, torr, baia
//   prizrak --sau ...                          con la missione: niente pilota di prova, il SAU in ROTTA dal decollo
//   prizrak --istantanea-opzioni <file.bmp> <scheda>   senza finestra: la pagina delle opzioni, scheda 0–7
//   prizrak --filtra <dentro.bmp> <fuori.bmp> <k> <tubo> [nudi]   un'istantanea attraverso l'immagine finita (tubo 0–6; nudi: senza bordi lisci), e quanto costa
//   prizrak --mascherina <cartella>            la mascherina da stampare, dai comandi di adesso
//   prizrak --calendario-aereo <giorno> [ora]  il calendario dei voli di un giorno; con l'ora, chi è in volo e dove
//   prizrak --diagnostica-ingressi             i joystick che vede SDL e il profilo di ciascuno
//   prizrak --puntatore <x>,<y> ...            puntatore fermo nell'istantanea: l'aiuto del tasto che ha sotto
//   prizrak --carta <tacche>,<x>,<y> ...       la carta F3 ingrandita di tante tacche sul punto (x, y) dello schermo
//   prizrak --radio <canale> ...               con --istantanea-volo: quel canale della scheda; finiti i secondi, va avanti finché qualcuno parla da 3 s
//   prizrak --regola r_firma=1000 ...          con --istantanea-volo: una regola, in forma di riga del nastro
//   prizrak --ora <h> ...                      con --istantanea-volo e --da: ora e luce di partenza, in ore del giorno
//   prizrak --scoppio <lat>,<lon>,<kg> ...     con --istantanea-volo: uno scoppio sul mondo prima dell'immagine, per vedere i danni
//   prizrak --cella <lat>,<lon>,<km>,<dBZ> ...  con --istantanea-volo: celle temporalesche di prova (a gruppi di quattro); il radar meteo in METEO
//   prizrak --attacco ...                      con --da: attacco con la KAB-500L sull'HPI della sezione A
//   prizrak --istantanea-missione <file> [s]   senza finestra: la missione «Porta aperta»; s = 0 il briefing, altrimenti
//                                              s secondi di volo col pilota di prova (o il debriefing, se è finita prima)
//   prizrak --istantanea-debriefing <file>     senza finestra: tutta la missione col pilota di prova, poi il debriefing
//   prizrak --debriefing-pagina <n> ...        con --istantanea-debriefing: quella pagina, da 0
//   prizrak --debriefing-evento <n> ...        e quell'evento, da 0
//   prizrak --debriefing-foto <n> ...          e sulla pagina FOTO quel fotogramma, da 1 (1.1.0)
//   prizrak --debriefing-rullo <n> ...         e sulla pagina FOTO quel rullo: 0 ФКП, 1 panoramica, 2 obliqua, 3 IR a righe, 4 ELINT (1.2.0)
//   prizrak --carico <righe> ...               con --istantanea-missione e --istantanea-debriefing: il carico sopra quello di serie, righe del nastro
//                                              separate da virgole («B2=rakurs», «B1=kab500l*1,colpi=0»; 1.2.0)
//   prizrak --ric <s>:<t>[:<t>…] ...           con le stesse: a quel secondo la pagina RIC (STAT, poi PAG) e i suoi tasti, da 0, poi TV; più volte.
//                                              Un −1 in fondo: niente TV, la pagina RIC resta (1.2.0)
//   prizrak --quote-ricognizione <b>,<s>[,<m>] con --istantanea-debriefing: il pilota di ricognizione a b metri nelle valli e a s sopra B, da m metri (1.5.0)
//   prizrak --interfaccia <righe> ...          con le stesse: l'interfaccia al decollo, righe separate da virgole («carta_km=10»; 1.2.0)
//   prizrak --pag-giu <n> ...                  con --istantanea-ordini: PagGiù n volte sulla scheda; con --istantanea-debriefing: sul sommario (0.89.1)
//   prizrak --configura <km/h> ...             con --istantanea-volo: a quella velocità, col carrello giù, i flap a fondo e l'aerofreno
//   prizrak --rompi <0–5> ...                  con --istantanea-volo: quella zona ceduta: ali interne, ali esterne, derive
//   prizrak --blocco ...                       con --istantanea-volo: col blocco appunti aperto (--foglio n: 0 lista, 1 carta, 2 decollo)
//   prizrak --a-terra ...                      con --istantanea-volo e --da: fermo sul suolo, carrello giù
//   prizrak --visiera ...                      con --istantanea-volo: con la visiera giù
//   prizrak --inquadratura <n> ...             con --istantanea-volo --vista esterna: quante volte F5
//   prizrak --bomba <lat>,<lon> ...            con --istantanea-missione e --istantanea-debriefing: dopo un secondo di volo una KAB nostra scoppia lì (più volte: più bombe); per vedere il voto
//   prizrak --chiudi <s> ...                   con le stesse: a quel secondo la missione è interrotta a comando, e si va al debriefing; le regole di volo restano di serie
//   prizrak --schermata carico ...             con --istantanea-missione e s = 0: la schermata del carico (carico_consigliato: dopo il bottone CARICO CONSIGLIATO)
//   prizrak --missione <nome> ...              con --istantanea-missione e --istantanea-debriefing: quella missione, senza .toml
//   prizrak --avversario <chiave> ...          con le stesse e con --istantanea-ordini: la qualità della NATO (in_addestramento, di_linea, esperto,
//                                              scelto; 0.92). Con --istantanea-ordini anche --riga-avversario: le frecce sulla riga AVVERSARIO
//   prizrak --patto <chiave> ...               con --istantanea-ordini --schermata rapida: la riga PATTO, la qualità del Patto (0.101.1, D86)
//   prizrak --intero ...                     con le stesse, per un foglio coi compiti: il volo intero dalla Sosna, decollo e atterraggio (0.88.1)
//   prizrak --evento <nome> ...                con le stesse: un evento di teatro imposto (0.88; app/eventi_teatro.cpp, forza_evento); non sta sul nastro (0.89: anche aereo_smarrito[:ora[:passaggio]])
//   prizrak --canale <n> ...                   con le stesse: la radio su quel canale al decollo (il 20 è quello del comando)
//   prizrak --risponde <s> ...                 con le stesse: a quel secondo SILENZIO giù e il tasto della radio, la risposta a un ordine
//   prizrak --obbedisce ...                    con le stesse: il pilota dei tratti obbedisce agli ordini in volo ricevuti
//   prizrak --teatro-ore <h> ...               con le stesse: il teatro a tante ore dalla mezzanotte del 17 ottobre, dopo una sortita
//   prizrak --guerra-aperta ...                con --teatro-ore: il teatro è già in guerra aperta (0.98: il cielo di guerra)
//   prizrak --salva-replay <file.prz> ...      con le due sopra: salva anche il nastro del volo
//   prizrak --replay <file.prz>                finestra: rivede un volo
//   prizrak --istantanea-replay <file> <nastro.prz> [s]   senza finestra: il replay all'istante s, in vista divina o --vista
//   prizrak --segui ...                        con la precedente: la carta segue il Prizrak
//   prizrak --rientro <n> ...                  con --istantanea-debriefing: il rientro a quel passo (1.4.0): 1 il rapporto rapido, 2 lo sviluppo,
//                                              3 il tavolo luminoso, 4 la velina, 5 lo schema di ricognizione; senza, il debriefing come prima
//   prizrak --tavolo <file.tav> ...            con --istantanea-debriefing e --istantanea-tavolo: il lavoro del tavolo da quel file (1.4.0)
//   prizrak --tavolo-foto <r>,<n> ...          con --rientro 3 e 4: il rullo (0 ФКП, 1 PAN, 2 OBL, 3 IR) e il fotogramma, da 1
//   prizrak --lente <u>,<v>,<x> ...            con --rientro 3: la lente sul punto (u, v) del fotogramma, a x ingrandimenti
//   prizrak --interprete ...                   con --rientro e --istantanea-tavolo: chiama l'interprete del reggimento (assistenza dichiarata)
//   prizrak --istantanea-tavolo <file> <nastro.prz> [<file.tav>]   senza finestra: rigioca il nastro, legge il lavoro del tavolo (di serie il
//                                              .tav accanto al nastro) e disegna il valore dell'informazione (il rullo VAL della pagina FOTO)
//   prizrak --libretto [<file>]                senza finestra: stampa il libretto del pilota, coi totali (1.9.0). Senza il file: quello in uso in
//                                              replay/libretti/, e poi l'elenco degli altri. Legge soltanto
//   prizrak --pilota "NOME"                    senza finestra: sceglie chi vola (1.9.0). Se c'è un libretto con quel nome lo mette in uso; se quello in uso
//                                              non ha nome glielo dà; se no ne comincia uno. Il numero va in replay/opzioni.txt
//   prizrak --obiettivi [<file>]               senza finestra: gli obiettivi del pilota (1.10.0): presi e da prendere, categoria per categoria. Senza il
//                                              file: il libretto in uso. Legge soltanto. Con un catalogo sbagliato dice dove ed esce con 1
//   prizrak --istantanea-quaderno <file> <cartella>   senza finestra: il quaderno del pilota (1.14.0), coi libretti di <cartella>/libretti; con --tasti
//   prizrak --telemetria <nastro.prz> [--csv] [--in <cartella>]   senza finestra: rigioca il nastro e scrive la sua telemetria, il file .tel (1.15.0); con
//                                              --csv anche la tabella. Accanto al nastro, o in quella cartella. Un nastro che diverge: niente, ed esce con 1
//   prizrak --tasti <a,b,…> ...                con la precedente e con quelle della missione: i tasti da premere prima dell'istantanea (premi, più sotto)
//   prizrak --cartella-replay <cartella> ...   con quelle della missione: lì si salvano il nastro e il libretto, come nel gioco in finestra
//   prizrak --segno, --senza-cartoncini ...    con le stesse: l'opzione «segno in volo» accesa, i cartoncini del debriefing spenti
//   prizrak --versione                         scrive la versione ed esce

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <exception>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>

#include "banco_prova.hpp"
#include "civili.hpp"
#include "grafica/immagine.hpp"
#include "grafica/tela.hpp"
#include "nucleo/orologio.hpp"
#include "piattaforma/audio.hpp"
#include "piattaforma/comandi.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/ingressi.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "mascherina.hpp"
#include "opzioni.hpp"
#include "scena_missione.hpp"
#include "segno_volo.hpp"
#include "tablet_mfd.hpp"
#include "traffico_aereo.hpp"
#include "regia.hpp"
#include "scena_intro.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {

void salva(Scena& s, const std::string& file, const char* nota) {
    Tela t;
    const auto t0 = std::chrono::steady_clock::now();
    s.disegna(t, 0.0, {{nota}, 0.0});
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    t.salva_bmp(file, s.palette());
    std::printf("%s: %llu passi, impronta %016llX, disegno %.1f ms\n", file.c_str(),
                static_cast<unsigned long long>(s.passi()), static_cast<unsigned long long>(s.impronta()), ms);
}

// Cosa mostra l'istantanea: la vista, le pagine degli MFD, la zona ingrandita
struct SceltaVista {
    std::string vista, zona;
    int pagine[2] = {-1, -1}, livello = 2;
    int puntatore[2] = {-1, -1};
    bool comandi = false;   // la cornice di ogni comando dei pannelli
    int carta[3] = {0, CARTA_PROVA_X, CARTA_PROVA_Y};   // la carta F3: quante tacche di rotella, su quale punto dello schermo
    bool sau = false;     // la missione col SAU in ROTTA invece del pilota di prova
    std::string guasti;   // fuoco1, fuoco2, mot1, mot2, idr1, idr2, carb, riv, torr, baia, separati da virgole
};

// --vista: un id del telaio, oppure «esterna», «esterna1» … «esterna6» per le inquadrature della vista esterna
void scegli(VoloProva& v, const SceltaVista& s) {
    if (s.vista.rfind("esterna", 0) == 0) {
        const int n = s.vista.size() > 7 ? s.vista[7] - '0' : 0;
        for (int k = 0; k <= n; ++k) v.scegli_vista("esterna");
    } else if (!s.vista.empty()) {
        v.scegli_vista(s.vista);
    }
    for (int m = 0; m < 2; ++m)
        if (s.pagine[m] >= 0) v.scegli_pagina(m, s.pagine[m]);
    if (s.puntatore[0] >= 0) v.puntatore({s.puntatore[0], s.puntatore[1], 10.0});
    if (s.comandi) v.mostra_comandi(true);
    using K = SistemiAereo::Sistema;
    for (std::size_t p = 0; p < s.guasti.size();) {
        const std::size_t q = std::min(s.guasti.find(',', p), s.guasti.size());
        const std::string g = s.guasti.substr(p, q - p);
        p = q + 1;
        if (g == "fuoco1") v.sistemi_prova().incendia(0);
        else if (g == "fuoco2") v.sistemi_prova().incendia(1);
        else if (g == "mot1") v.sistemi_prova().colpisci(K::motore1, v.aereo_prova());
        else if (g == "mot2") v.sistemi_prova().colpisci(K::motore2, v.aereo_prova());
        else if (g == "idr1") v.sistemi_prova().colpisci(K::idraulica1, v.aereo_prova());
        else if (g == "idr2") v.sistemi_prova().colpisci(K::idraulica2, v.aereo_prova());
        else if (g == "carb") v.sistemi_prova().colpisci(K::carburante, v.aereo_prova());
        else if (g == "riv") v.sistemi_prova().colpisci(K::rivestimento, v.aereo_prova());
        else if (g == "torr") v.sistemi_prova().colpisci(K::torretta, v.aereo_prova());
        else if (g == "baia") v.sistemi_prova().colpisci(K::baia, v.aereo_prova());
    }
    for (int k = 0; k < s.carta[0]; ++k) v.zoom_carta_controllo(1, s.carta[1], s.carta[2]);
    if (!s.zona.empty()) {
        const Rettangolo r = v.cockpit().zona(v.vista(), s.zona);
        for (int k = 2; k <= s.livello; ++k) v.ingrandisci(s.zona, r.x + r.w / 2, r.y + r.h / 2);
    }
}

// Senza finestra, banco: campo medio, un tocco a destra, poi mezzo secondo tenuto in basso
int istantanea_banco(const std::string& dati, const std::string& file) {
    BancoProva banco(dati);
    for (int i = 0; i < 180; ++i) {
        ComandiBanco c;
        c.campo_stretto = i == 0;
        if (i == 10) c.brandeggio.dir_x = 1;
        if (i >= 60 && i < 90) c.brandeggio.dir_y = -1;
        banco.passo(c, 1.0 / 60.0);
    }
    salva(banco, file, "ISTANTANEA SENZA FINESTRA: 180 PASSI DI BRANDEGGIO DI PROVA");
    return 0;
}

// Senza finestra, volo: virata a destra con una tirata, torretta spostata e poi lasciata (si stabilizza sul terreno)
// Con --attacco: SAU in quota, torretta sull'HPI della sezione A, a 5 s laser e baie, sgancio della prima KAB quando
// l'indice di sgancio arriva sul bersaglio, baie chiuse un secondo dopo
int pagina_debriefing_scelta = 0, evento_debriefing_scelto = -1, foto_debriefing_scelta = -1;   // per le istantanee (la foto dalla 1.1.0: 1 il primo fotogramma)
int pag_giu_scelte = 0;   // --pag-giu: quante volte PagGiù sulla scheda degli ordini o sul sommario del debriefing (0.89.1)
int rullo_debriefing_scelto = -1;   // --debriefing-rullo (1.2.0)
std::string carico_scelto;          // --carico (1.2.0): righe del carico, separate da virgole
std::string interfaccia_scelta;     // --interfaccia (1.2.0): righe dell'interfaccia al decollo, separate da virgole
std::vector<std::pair<int, std::vector<int>>> ric_scelti;   // --ric (1.2.0): al passo, i tasti della pagina RIC
std::string missione_scelta = "porta_aperta";
std::string situazione_scelta;   // --situazione: il gradino di conflitto (chiave di app/conflitto.hpp); vuoto: quello di serie
std::string avversario_scelto;    // --avversario: la qualità della NATO (chiave di app/qualita.hpp); vuoto: quella del foglio (0.92)
std::string patto_scelto;         // --patto: con --istantanea-ordini --schermata rapida, la qualità del Patto della riga PATTO (0.101.1, D86)
int riga_testa_scelta = 0;        // --riga-avversario: con --istantanea-ordini, la riga AVVERSARIO scelta (frecce su e giù)
std::string schermata_scelta;    // --schermata: con --istantanea-ordini, «rapida» o «editor» invece della scheda
std::vector<double> bombe_scelte;   // --bomba: lat e lon, a coppie
double chiudi_scelto = -1.0;        // --chiudi: il secondo a cui la missione è interrotta
std::vector<std::string> eventi_scelti;   // --evento: un evento di teatro imposto (0.88, app/eventi_teatro.hpp)
int canale_scelto = 0;              // --canale: il canale della radio al decollo, da 1 a 20 (il 20 è quello del comando)
double risponde_scelto = -1.0;      // --risponde: a quel secondo il pilota abbassa SILENZIO e preme il tasto della radio
bool intero_scelto = false;         // --intero: un foglio coi compiti volato dalla Sosna fino a fermarsi sulla pista (0.88.1)
bool obbedisce_scelto = false;      // --obbedisce: a un richiamo ricevuto il pilota di prova vira verso la base e la passa
bool irst_scelto = false;           // --irst: 0.96, un secondo dopo il decollo il pilota dei tratti accende l'IRST col suo interruttore (sul nastro)
double teatro_ore = -1.0;           // --teatro-ore: le ore passate nel teatro dalla mezzanotte del 17 ottobre (dopo una sortita): la missione vola a quell'ora di quel giorno, coi suoi eventi dal seme
bool guerra_aperta_scelta = false;  // --guerra-aperta: 0.98, con --teatro-ore il teatro è già in guerra aperta (dopo la sortita che l'ha aperta): il cielo di guerra
bool foglio_regole_scelto = false;   // --foglio-regole: nel briefing, il foglio 2 dell'ordine
std::string tasti_scelti, cartella_replay_scelta;                   // --tasti, --cartella-replay (1.14.0)
bool segno_scelto = false, senza_cartoncini_scelto = false;        // --segno, --senza-cartoncini
int fascicolo_scelto = -1;   // --fascicolo: nel briefing, il fascicolo del bersaglio aperto a quella pagina, da 1 a 5 (1.3.0)
int rientro_scelto = 0;              // --rientro: il passo del rientro, da 1 a 5 (1.4.0)
std::string tavolo_scelto;           // --tavolo: il lavoro del tavolo da un file .tav (1.4.0)
int tavolo_rullo_scelto = -1, tavolo_foto_scelta = 0;   // --tavolo-foto
std::array<double, 3> lente_scelta{-1.0, -1.0, 0.0};      // --lente
bool interprete_scelto = false;      // --interprete
std::array<double, 5> quote_ric{90.0, 215.0, 1200.0, -1.0, -1.0};   // --quote-ricognizione: il pilota di ricognizione, bassa, sopra B e da quanto lontano (1.5.0)
int inquadratura_scelta = 0;   // per le istantanee: quante volte F5 dalla vista esterna
int rompi_scelto = -1;   // per le istantanee: quella zona della struttura ceduta
bool blocco_scelto = false;   // per le istantanee: col blocco aperto
int foglio_scelto = -1;       // e su quale foglio
bool a_terra_scelta = false;  // fermo sulla pista
bool visiera_scelta = false;  // con la visiera giù
bool sonda_scelta = false;    // 0.90: con la sonda fuori (la leva al primo passo)
double rifornimento_scelto = -1.0;   // 0.90: un rifornimento dichiarato, con l'incontro tanti minuti dopo l'ora scelta (--ora)
double configura_kmh = 0.0;   // per le istantanee: a quella velocità, col carrello giù, i flap e l'aerofreno
std::vector<double> nubi_scelte;   // --nubi: base, cima, ottavi, scala a gruppi di quattro

int istantanea_volo(const std::string& dati, const std::string& file, double secondi, const std::vector<double>& da,
                    const SceltaVista& vista, bool attacco, double ora_h, const std::vector<double>& scoppio, const std::vector<double>& celle, int radio = 0, const std::string& regola = {}) {
    VoloProva volo(dati);
    if (!regola.empty()) volo.imposta_regole(RegoleVolo::da_testo(regola + "\n"));
    if (ora_h >= 0.0) volo.imposta_ora(ora_h * 3600.0);
    if (rifornimento_scelto >= 0.0) volo.imposta_rifornimento(true, std::max(ora_h, 0.0) * 3600.0 + rifornimento_scelto * 60.0);
    if (da.size() == 4 && a_terra_scelta) volo.imposta_partenza_a_terra(da[0], da[1], da[3], 7000.0);
    else if (da.size() == 4) volo.imposta_partenza(da[0], da[1], da[2], da[3]);
    if (visiera_scelta) volo.cambia_visiera();
    if (ora_h >= 0.0 && da.size() == 4) volo.imposta_sole(290, ora_h, da[0], da[1]);   // il 17 ottobre, il giorno dell'eclissi
    scegli(volo, vista);
    if (configura_kmh > 0.0) volo.alla_velocita(configura_kmh);
    else if (sonda_scelta) volo.alla_velocita(520.0);   // 0.90: la sonda si tira fuori sotto i 700 km/h
    if (blocco_scelto) volo.cambia_blocco();
    if (foglio_scelto >= 0) volo.foglio_blocco(foglio_scelto);
    if (rompi_scelto >= 0) volo.struttura().cedi_per_prova(static_cast<ZonaStruttura>(rompi_scelto));
    if (nubi_scelte.size() >= 4) {
        StatoMeteo m = volo.meteo();
        m.strati.clear();
        for (std::size_t k = 0; k + 3 < nubi_scelte.size(); k += 4) {
            StratoNube s;
            s.base = nubi_scelte[k], s.cima = nubi_scelte[k + 1], s.copertura = nubi_scelte[k + 2] / 8.0, s.scala = nubi_scelte[k + 3];
            m.strati.push_back(s);
        }
        volo.imposta_meteo(m);
    }
    if (celle.size() >= 4) {
        StatoMeteo m = volo.meteo();
        for (std::size_t k = 0; k + 3 < celle.size(); k += 4) {
            CellaMeteo c;
            volo.terreno().metri(celle[k], celle[k + 1], c.x0, c.y0);
            c.nascita_h = m.tempo_h - 0.25, c.vita_h = 1.0, c.raggio_m = celle[k + 2] * 1000.0, c.dbz = celle[k + 3];
            m.celle.push_back(c);
        }
        volo.imposta_meteo(m);
        volo.rm_comando(5);
    }
    if (scoppio.size() >= 3)
        for (std::size_t k = 0; k + 2 < scoppio.size(); k += 3) {
            double x = 0.0, y = 0.0;
            volo.terreno().metri(scoppio[k], scoppio[k + 1], x, y);
            volo.colpo_mondo(x, y, volo.terreno().quota(x, y), scoppio[k + 2]);
            const auto& q = volo.conteggio_mondo();
            std::printf("scoppio: crollati %d, gravi %d, lievi %d, civili %d, protetti %d, massa %.0f t\n", q.crollati, q.gravi, q.lievi, q.civili, q.protetti, q.massa_kg / 1000.0);
        }
    const int n = static_cast<int>(secondi * 60.0);
    int sganciata = -1;
    for (int i = 0; i < n; ++i) {
        ComandiBanco c;
        c.torretta = i == 0;   // fuori: dopo 4 s l'immagine
        if (radio > 0 && i == 0) c.volo.quota = true;   // dritto, col SAU: si aspetta
        if (i >= 1 && i <= inquadratura_scelta) c.vista = "esterna";
        if (sonda_scelta && i == 0) c.sonda = true;
        if (configura_kmh > 0.0) {
            c.volo.quota = i == 0;
            c.carrello = i == 0;
            c.flap_giu = i == 0 || i == 2;
            c.aerofreno = true;
        }
        if (da.size() == 4) {
            // dritti verso il punto scelto, torretta sul primo oggetto della difesa (il centro della batteria) o sull'HPI A
            if (i == 1 && volo.difesa() && !volo.difesa()->istanze().empty()) {
                const Istanza* o = &volo.difesa()->istanze().front();
                if (attacco)
                    for (const auto& e : volo.difesa()->elementi())
                        if (e.nome == "HPI della sezione A") o = &volo.difesa()->istanze()[e.istanza];
                volo.punta_torretta_su(o->x, o->y, o->z + (attacco ? 0.0 : 2.0));
            }
            if (i == 2) c.campo_stretto = true;
            if (attacco) {
                c.volo.quota = i == 0;
                if (i == 5 * 60) c.laser = c.baie = true;
                if (sganciata < 0 && volo.kab_rimaste() < 2) sganciata = i;
                const auto sc = volo.scarto_sgancio();
                if (sganciata < 0 && volo.baie_aperte() && sc && *sc >= 0.0) c.sgancio = true;
                if (sganciata >= 0 && i == sganciata + 60) c.baie = true;
            }
        } else {
            c.campo_stretto = i == 0;
            if (i < 40) c.volo.dir_x = 1;
            if (i >= 60 && i < 200) c.volo.dir_y = 1;
            if (i < 90) c.brandeggio.asse_x = 0.6;
            if (i >= 90 && i < 150) c.brandeggio.asse_y = -0.5;
        }
        volo.passo(c, 1.0 / 60.0);
    }
    if (radio > 0) {
        volo.radio_sintonia(radio - 1);
        int parla = 0;
        for (int i = 0; i < 60 * 300 && parla < 180; ++i) {
            volo.passo({}, 1.0 / 60.0);
            parla = volo.suono_radio().aperta ? parla + 1 : 0;
        }
    }
    salva(volo, file, "ISTANTANEA SENZA FINESTRA");
    for (const auto& r : volo.registro()) std::printf("  %5.1f S · %s\n", r.t, r.testo.c_str());
    // tempi di disegno su 60 fotogrammi di volo (vista dal muso e torretta)
    Tela t;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 60; ++i) {
        volo.passo({}, 1.0 / 60.0);
        volo.disegna(t, 0.5, {});
    }
    std::printf("disegno medio su 60 fotogrammi: %.1f ms\n",
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 60.0);
    return 0;
}

// Senza finestra: un joystick finto e i tasti col loro nome, per le pagine dei comandi
struct FintoServizi final : ServiziIngressi {
    std::string nome_tasto(int sc) const override { return std::string(sc & ALT_PIU ? "Alt+" : "") + SDL_GetScancodeName(static_cast<SDL_Scancode>(sc & ~ALT_PIU)); }
    std::vector<StatoDispositivo> dispositivi() const override { return {{"Thrustmaster T.A320 Pilot", {0.1, -0.4, 0.0, 0.6}, std::vector<bool>(17, false), 1, 1}}; }
    void applica(const Comandi&) override {}
    void cattura(bool) override {}
    int tasto_catturato() override { return -1; }
    bool salva(const Comandi&, const std::string&) override { return true; }
    bool carica(const std::string&, Comandi&) override { return false; }
    std::string testo;   // 1.14.0: quel che «si scrive»
    std::string scritto() override { return std::exchange(testo, {}); }
};


// Senza finestra: i tasti premuti uno dopo l'altro, separati da virgole, ognuno col suo passo e uno a mani ferme (1.14.0). I numeri 1–0, `su`, `giu`, `sin`, `des`,
// `pagsu`, `paggiu`, `invio`, `esc`, `l`, `r`, `o`, `c`, `e`, `g`, `+`, `-`, `<` e `>` (la virgola e il punto), `pausa`, `clic:<x>:<y>`, `rotella:<x>:<tacche>[:<y>]`
// (giù se positive), `scrivi:<testo>`, `aspetta:<passi>`, `tieni:<passi>:<tasto>` (tenuto), `rifai` (fino in fondo alla telemetria che si rifà da un nastro)
void premi(Scena& s, FintoServizi& servizi, const std::string& tasti) {
    for (std::size_t p = 0; p < tasti.size();) {
        const std::size_t e = std::min(tasti.find(',', p), tasti.size());
        std::string q = tasti.substr(p, e - p);
        p = e + 1;
        if (q == "rifai") {
            auto* m = dynamic_cast<ScenaMissione*>(&s);
            while (m && m->telemetria_da_rifare()) s.passo({}, 1.0 / 60.0);
            continue;
        }
        ComandiBanco c;
        int x = 0, y = 270, volte = 1, tenuto = 0;
        if (int n = 0; std::sscanf(q.c_str(), "tieni:%d:%n", &tenuto, &n) == 1 && n > 0) q.erase(0, static_cast<std::size_t>(n));
        if (q.size() == 1 && q[0] >= '0' && q[0] <= '9') c.mfd_tasto = q[0] == '0' ? 9 : q[0] - '1';
        else if (q == "su") c.volo.dir_y = -1;
        else if (q == "giu") c.volo.dir_y = 1;
        else if (q == "sin") c.volo.dir_x = -1;
        else if (q == "des") c.volo.dir_x = 1;
        else if (q == "pagsu") c.bersaglio = -1;
        else if (q == "paggiu") c.bersaglio = 1;
        else if (q == "invio") c.conferma = true;
        else if (q == "esc") c.indietro = true;
        else if (q == "l") c.laser = true;
        else if (q == "r") c.volo.riparti = true;
        else if (q == "o") c.opzioni = true;
        else if (q == "c") c.carrello = true;
        else if (q == "e") c.fine_missione = true;
        else if (q == "g") c.ingrandisci = true;
        else if (q == "+") c.volo.manetta_dir = 1;
        else if (q == "-") c.volo.manetta_dir = -1;
        else if (q == "<") c.volo.pedale = -1;
        else if (q == ">") c.volo.pedale = 1;
        else if (q == "pausa") c.pausa = true;
        else if (std::sscanf(q.c_str(), "clic:%d:%d", &x, &y) == 2) c.clic = {ClicSchermo::Tipo::sinistro, x, y};
        else if (std::sscanf(q.c_str(), "rotella:%d:%d:%d", &x, &volte, &y) >= 2) c.clic = {volte > 0 ? ClicSchermo::Tipo::riduci : ClicSchermo::Tipo::ingrandisci, x, y}, volte = std::abs(volte);
        else if (q.rfind("scrivi:", 0) == 0) servizi.testo = q.substr(7);
        else if (std::sscanf(q.c_str(), "aspetta:%d", &volte) != 1) throw std::runtime_error("--tasti: non so premere «" + q + "»");
        for (int k = 1; k < tenuto; ++k) s.passo(c, 1.0 / 60.0);
        for (int k = 0; k < volte; ++k) {
            s.passo(c, 1.0 / 60.0);
            if (c != ComandiBanco{}) s.passo({}, 1.0 / 60.0);
        }
    }
}

// Senza finestra: il quaderno del pilota coi libretti di <cartella>/libretti, quello in uso secondo <cartella>/opzioni.txt (1.14.0)
int istantanea_quaderno(const std::string& dati, const std::string& file, const std::string& cartella, const std::string& tasti) {
    static FintoServizi finto;
    static const Comandi serie = Comandi::carica(dati + "/comandi/comandi.toml");
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella);   // prima: la scheda degli ordini legge da lì le opzioni e lo stato del teatro, come nel gioco in finestra
    m.apri_scelta();
    m.usa_comandi(&finto, serie, serie);
    m.quaderno_senza_attese();
    premi(m, finto, "l" + (tasti.empty() ? std::string{} : "," + tasti));
    salva(m, file, "ISTANTANEA DEL QUADERNO");
    return 0;
}

// Senza finestra: la telemetria di un nastro, rifatta come la rifà il quaderno (1.15.0). Il nastro si legge soltanto
int telemetria_del_nastro(const std::string& dati, const std::string& nastro, const std::string& cartella, bool csv) {
    ScenaReplay r(dati, RegistroComandi::carica(nastro));
    r.completa();
    if (r.divergenza() || !r.telemetria()) {
        if (r.divergenza()) std::fprintf(stderr, "prizrak: %s diverge a %.1f s: niente telemetria\n", nastro.c_str(), *r.divergenza());
        else std::fprintf(stderr, "prizrak: %s è vuoto: niente telemetria\n", nastro.c_str());
        return 1;
    }
    const TelemetriaVolo& t = *r.telemetria();
    const std::string base = cartella.empty() ? nastro : (std::filesystem::path(cartella) / std::filesystem::path(nastro).filename()).string();
    std::string perche;
    for (const bool tabella : {false, true}) {
        if (tabella && !csv) continue;
        const std::string f = tabella ? file_csv(base) : file_tel(base);
        if (!(tabella ? salva_csv(t, f, &perche) : salva_tel(t, f, &perche))) throw std::runtime_error(perche);
        std::printf("%s: %d campioni, %zu eventi, %zu radar, %ju byte\n", f.c_str(), t.campioni(), t.eventi.size(), t.radar.size(), static_cast<std::uintmax_t>(std::filesystem::file_size(f)));
    }
    return 0;
}

// Senza finestra, missione: il briefing (s = 0), il volo col pilota di prova fino a s secondi, o il debriefing (s < 0:
// fino alla fine della missione, al più 15 minuti)
int istantanea_missione(const std::string& dati, const std::string& file, double secondi, const SceltaVista& vista,
                        const std::string& salva_nastro) {
    ScenaMissione m(dati, dati + "/missioni/" + missione_scelta + ".toml");
    PilotaProva pilota;
    // 0.87: un compito senza bombe lo vola il pilota dei tratti: di serie si parte in aria e si finisce all'ultimo punto. Dalla 0.88.1, con
    // --intero, dalla Sosna fino a fermarsi sulla pista (pilota_pista.hpp)
    PilotaTratti pilota_tratti;
    PilotaRicognizione pilota_ric(quote_ric[0], quote_ric[1], quote_ric[2], quote_ric[3], quote_ric[4]);   // 1.5.0
    const bool compiti = m.dati_missione().compiti.attivo() && secondi != 0.0 && chiudi_scelto < 0.0;
    const bool ricognizione = m.missione_di_ricognizione();   // 1.5.0: in tempo di pace nessuno spara: le regole di volo restano di serie
    if (ricognizione) {
    } else if (compiti) {
        if (!intero_scelto) m.opzioni_gioco().regole.partenza_in_volo = m.opzioni_gioco().regole.fine_al_punto = true;   // con --intero, le regole di serie e basta
    } else if (chiudi_scelto < 0.0) PilotaProva::regole(m.opzioni_gioco().regole);   // con --chiudi il volo dura pochi secondi: le regole di volo restano di serie, e il coefficiente della sortita si vede a 1
    if (Gradino g{}; !situazione_scelta.empty()) {
        if (!gradino_da_chiave(situazione_scelta, g)) throw std::runtime_error("--situazione: gradino sconosciuto (guerra_fredda, crisi, guerra_limitata, guerra_convenzionale)");
        m.imposta_gradino(g);
    }
    if (Qualita q{}; !avversario_scelto.empty()) {
        if (!qualita_da_chiave(avversario_scelto, q)) throw std::runtime_error("--avversario: qualità sconosciuta (in_addestramento, di_linea, esperto, scelto)");
        m.imposta_avversario(q);
    }
    m.foglio_regole(foglio_regole_scelto);
    if (!cartella_replay_scelta.empty()) m.salva_replay_in(cartella_replay_scelta);   // 1.14.0: come nel gioco in finestra: il nastro, il libretto, gli obiettivi
    m.opzioni_gioco().segno_in_volo = segno_scelto;
    if (senza_cartoncini_scelto) m.opzioni_gioco().cartoncini = false;
    if (fascicolo_scelto >= 1) m.apri_fascicolo(fascicolo_scelto - 1);   // 1.3.0
    // 0.88: il teatro a un'altra ora (un altro giorno): per vedere gli eventi che escono dal seme in quel giorno, e averli sul nastro
    if (teatro_ore >= 0.0) {
        StatoTeatro st;
        st.sortite = 1, st.ora_h = teatro_ore;
        st.guerra_aperta = guerra_aperta_scelta;
        m.imposta_stato(st);
        m.ricarica();
    }
    // 0.88: un evento di teatro imposto, per vederlo senza aspettare il caso. Vale dal prossimo briefing: si ricarica la missione
    if (!eventi_scelti.empty()) {
        for (const std::string& e : eventi_scelti) m.forza_evento(e);
        m.ricarica();
    }
    if (secondi == 0.0 && schermata_scelta.rfind("carico", 0) == 0) {
        // 0.86: la schermata del carico. Col gradino imposto da riga di comando il carico resta quello dell'ordine (e la schermata avvisa);
        // «carico_consigliato» preme il bottone, che propone quello del gradino
        ComandiBanco c;
        c.mfd_tasto = 9;
        m.passo(c, 1.0 / 60.0);
        if (schermata_scelta == "carico_consigliato") {
            ComandiBanco b;
            b.clic.tipo = ClicSchermo::Tipo::sinistro;
            b.clic.x = ScenaMissione::BOTTONE_CONSIGLIATO.x + 4, b.clic.y = ScenaMissione::BOTTONE_CONSIGLIATO.y + 4;
            m.passo(b, 1.0 / 60.0);
        }
    }
    // 1.2.0: il carico imposto, sopra quello di serie (come una missione che dice il suo)
    if (!carico_scelto.empty()) {
        const CaricoMissione cm = CaricoMissione::da_testo(m.carico_scelto().in_testo() + carico_scelto + "\n");
        if (const std::string e = verifica(cm, m.volo().armeria(), m.volo().dati_baie(), std::nullopt); !e.empty()) throw std::runtime_error("--carico: " + e);
        m.carico_scelto() = cm;
    }
    if (!interfaccia_scelta.empty()) m.interfaccia_scelta() = InterfacciaDecollo::da_testo(m.interfaccia().in_testo() + interfaccia_scelta + "\n");
    if (secondi != 0.0) {
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, 1.0 / 60.0);
        scegli(m.volo(), vista);
        if (vista.sau) m.volo().comando_rotta();
        if (canale_scelto > 0) m.volo().radio_sintonia(canale_scelto - 1);   // 0.88: il canale del comando è il 20
        if (obbedisce_scelto) pilota_tratti.obbedisce = true;
        // 0.87: «Poligono in casa» dura più di 15 minuti. 0.88.1: dalla Sosna, col decollo e il rientro, fino a un'ora
        const bool da_pista = m.volo().a_terra();
        const int n = static_cast<int>((secondi > 0.0 ? secondi : da_pista ? 3600.0 : compiti ? 1500.0 : 900.0) * 60.0);
        // il registratore prende l'immagine della torretta mentre si disegna: con una bomba in volo, 6 volte al secondo
        Tela t;
        int segnato = -1;
        for (int i = 0; i < n && m.fase() == ScenaMissione::Fase::volo; ++i) {
            ComandiBanco cp = vista.sau ? ComandiBanco{} : ricognizione ? pilota_ric.comandi(m.volo(), m.missione()) : compiti ? pilota_tratti.comandi(m.volo(), m.missione()) : pilota.comandi(m.volo(), m.missione());   // 0.88.2: col foglio, per la colonna assegnata
            if (chiudi_scelto >= 0.0 && i >= static_cast<int>(chiudi_scelto * 60.0)) cp.fine_missione = true;
            // 1.2.0: la pagina RIC e i suoi tasti, come li premerebbe il pilota: STAT, PAG fino alla RIC, i tasti, TV
            for (const auto& [passo, tasti] : ric_scelti) {
                const int k = i - passo, n = static_cast<int>(tasti.size()) - (tasti.back() < 0 ? 1 : 0);
                if (k == 0) cp.pagina_stato = true;
                else if (k == 1) cp.mfd_tasto = 9;
                else if (k >= 2 && k < 2 + n) cp.mfd_tasto = tasti[static_cast<std::size_t>(k - 2)];
                else if (k == 2 + n && tasti.back() >= 0) cp.mfd_tasto = 7;
            }
            if (irst_scelto && i == 60 && !m.volo().irst_acceso()) m.volo().prova_comando("irst", cp);   // 0.96: l'interruttore dell'IRST, come un clic
            if (risponde_scelto >= 0.0 && i == static_cast<int>(risponde_scelto * 60.0)) {
                // 0.88: la risposta a un ordine in volo, col tasto della radio (il 5 delle manette); prima va abbassata la leva SILENZIO
                m.volo().radio_leve(true, false, 2);
                m.volo().prova_comando("man_radio", cp);
            }
            if (i == 60)
                for (std::size_t k = 0; k + 1 < bombe_scelte.size(); k += 2) {
                    double x = 0, y = 0;
                    m.volo().terreno().metri(bombe_scelte[k], bombe_scelte[k + 1], x, y);
                    m.volo().prova_bomba_a(x, y);
                }
            m.passo(cp, 1.0 / 60.0);
            if (const PossibileInVolo* q = segno_scelto ? m.segno_in_vista() : nullptr; q && q->obiettivo != segnato)   // 1.14.0: quando il cartellino compare
                segnato = q->obiettivo, std::printf("segno in volo a %.1f s: %s\n", (i + 1) / 60.0, m.catalogo_obiettivi()->obiettivi[static_cast<std::size_t>(segnato)].nome.c_str());
            const auto& im = m.volo().impatti();
            if (i % 10 == 0 && (!m.volo().bombe().empty() || (!im.empty() && m.volo().registrazione().t > m.volo().tempo() - 1.5)))
                m.disegna(t, 1.0, {});
        }
    }
    if (m.fase() == ScenaMissione::Fase::debriefing) {
        for (int k = 0; k < pag_giu_scelte; ++k) {   // sul sommario, prima di scegliere la pagina del debriefing
            ComandiBanco giu, niente;
            giu.bersaglio = 1;
            m.passo(giu, 1.0 / 60.0);
            m.passo(niente, 1.0 / 60.0);
        }
        m.pagina_debriefing(pagina_debriefing_scelta);
        if (evento_debriefing_scelto >= 0) m.evento_debriefing(evento_debriefing_scelto);
        if (rullo_debriefing_scelto >= 0) m.rullo_debriefing(rullo_debriefing_scelto);
        if (foto_debriefing_scelta >= 1) m.foto_debriefing(foto_debriefing_scelta - 1);
        // 1.4.0: il lavoro del tavolo da un file, e il rientro a quel passo. Senza, il debriefing come prima
        if (!tavolo_scelto.empty()) m.carica_tavolo(tavolo_scelto);
        if (interprete_scelto) m.lavoro_tavolo().interprete = true;
        m.rigiudica();   // 1.5.0: una ricognizione si giudica col lavoro del tavolo
        if (rientro_scelto >= 1 && rientro_scelto <= 5) {
            m.apri_rientro(static_cast<ScenaMissione::Rientro>(rientro_scelto));
            if (tavolo_rullo_scelto >= 0) m.scegli_foto_tavolo(static_cast<RulloTavolo>(tavolo_rullo_scelto), std::max(tavolo_foto_scelta - 1, 0));
            if (lente_scelta[2] > 0.0) m.lente_tavolo(lente_scelta[0], lente_scelta[1], static_cast<int>(lente_scelta[2]));
        }
    }
    if (!tasti_scelti.empty()) {   // 1.14.0
        static FintoServizi finto;
        static const Comandi serie = Comandi::carica(dati + "/comandi/comandi.toml");
        m.usa_comandi(&finto, serie, serie);
        premi(m, finto, tasti_scelti);
    }
    salva(m, file, "ISTANTANEA DELLA MISSIONE");
    if (!salva_nastro.empty()) {
        m.registro().salva(salva_nastro);
        std::printf("nastro %s: %u passi, %zu cambi, %ju byte\n", salva_nastro.c_str(), m.registro().passi(), m.registro().cambi(),
                    static_cast<std::uintmax_t>(std::filesystem::file_size(salva_nastro)));
    }
    const Missione& mi = m.missione();
    std::printf("fase %d, fine %d, esito %s, voto %d, tempo %.1f s\n", static_cast<int>(m.fase()), static_cast<int>(mi.fine()),
                nome_esito(mi.esito()), mi.voto(), mi.tempo());
    // 1.5.0: una ricognizione dice il suo giudizio e la traccia tenuta dal centro di controllo
    if (mi.ricognizione()) {
        int ir = 0, elint = 0;
        for (const auto& f : m.volo().fotogrammi_rakurs()) ir += f.sensore == SensoreRakurs::ir;
        elint = static_cast<int>(m.volo().righe_elint().size());
        std::printf("ricognizione: traccia tenuta %.1f s; nome automatico %s; fotogrammi IR %d, ФКП %zu, righe ELINT %d\n", mi.traccia_tenuta_s(),
                    m.volo().regole().nome_automatico ? "acceso" : "spento", ir, m.volo().fotogrammi_fkp().size(), elint);
        if (const auto& g = mi.giudizio_ricognizione())
            for (const std::string& r : g->righe_testo()) std::printf("  %s\n", r.c_str());
    }
    for (const auto& e : mi.cronologia(m.volo())) std::printf("  %s %s\n", mi.dati().orologio(e.t).c_str(), e.testo.c_str());
    return 0;
}

// Senza finestra, la regia registrata: fotogrammi a 30 al secondo, k volte la tela, dentro ffmpeg. I tempi di ogni inquadratura in un file a parte, per chi monta
int regia_video(const std::string& dati, const std::string& file, const std::string& video, const std::string& tempi, int k) {
    const Regia regia = Regia::carica(file);
    Riproduttore p(dati, regia);
    static FintoServizi finto;
    static const Comandi serie = Comandi::carica(dati + "/comandi/comandi.toml");
    p.collega([](ScenaMissione& m) { m.usa_comandi(&finto, serie, serie); });
    Immagine im;
    Tela t;
    const int w = LARGHEZZA_TELA * k, h = ALTEZZA_TELA * k;
    const std::string comando = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s " + std::to_string(w) + "x" + std::to_string(h) +
                                " -r 30 -i - -c:v libx264 -preset medium -crf 14 -pix_fmt yuv420p \"" + video + "\"";
    std::FILE* f = popen(comando.c_str(), "w");
    if (!f) throw std::runtime_error("regia: ffmpeg non parte");
    std::FILE* ft = std::fopen(tempi.c_str(), "w");
    int ultima = -1, n = 0;
    std::uint32_t lut[256];
    const auto t0 = std::chrono::steady_clock::now();
    while (p.fotogramma(t, 1.0 / 30.0)) {
        const Palette& pal = p.palette();
        for (int i = 0; i < 256; ++i) lut[i] = pal.argb(i);
        im.elabora(t.dati(), lut, p.immagine(OpzioniImmagine{}), k);
        std::fwrite(im.pixel(), 4, static_cast<std::size_t>(w) * h, f);
        if (p.indice() != ultima && ft) {
            ultima = p.indice();
            const Inquadratura& q = regia.scene[static_cast<std::size_t>(ultima)];
            std::fprintf(ft, "%d\t%.3f\t%.3f\t%s\n", ultima, n / 30.0, n / 30.0 + q.secondi, q.didascalia.c_str());
            std::printf("  %3d/%zu  %6.1f s  %s\n", ultima + 1, regia.scene.size(), n / 30.0, q.didascalia.substr(0, q.didascalia.find('|')).c_str());
            std::fflush(stdout);
        }
        ++n;
    }
    if (ft) std::fclose(ft);
    pclose(f);
    std::printf("regia: %d fotogrammi, %.1f s di video, %.0f s di lavoro\n", n, n / 30.0, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return 0;
}

// Senza finestra, replay: analisi del nastro, salto all'istante scelto, l'istantanea
// 1.4.0: il tavolo d'un nastro. Si rigioca il nastro (gli stessi fotogrammi), si legge il lavoro del tavolo, si disegna il valore
int istantanea_tavolo(const std::string& dati, const std::string& file, const std::string& nastro, std::string tav) {
    if (tav.empty()) tav = file_tavolo(nastro);
    ScenaReplay r(dati, RegistroComandi::carica(nastro));
    r.completa();
    r.salta(r.durata());
    r.completa();
    ScenaMissione& m = r.dal_vivo();
    m.carica_tavolo(tav);
    if (interprete_scelto) m.lavoro_tavolo().interprete = true;
    m.rigiudica();   // 1.5.1: come in volo, con l'interprete se c'è
    const ValoreInformazione v = m.valore_informazione();
    Tela t;
    m.disegna_valore(t);
    t.salva_bmp(file, m.palette());
    std::printf("%s: nastro v%s, %s; tavolo %s: %zu marche (%zu del pilota), %s\n", file.c_str(), r.nastro().testa.versione.c_str(), r.divergenza() ? "DIVERGE" : "fedele", tav.c_str(),
                v.marche.size(), m.lavoro_tavolo().marche.size(), m.riga_valore().c_str());
    if (const auto& g = m.missione().giudizio_ricognizione())   // 1.5.1: gli EEI, uno per riga
        for (const std::string& riga : g->righe_testo()) std::printf("  %s\n", riga.c_str());
    for (std::size_t k = 0; k < v.marche.size(); ++k)
        std::printf("  marca %zu %s %s %d (%.1f, %.1f): %s, %+.2f%s\n", k + 1, v.marche[k].autore == AutoreMarca::pilota ? "P" : "I", sigla_rullo(v.marche[k].rullo), v.marche[k].fotogramma + 1,
                    v.marche[k].u, v.marche[k].v, nome_giudizio(v.esiti[k].giudizio), v.esiti[k].punti, v.esiti[k].oltre_il_grado ? " (oltre il grado)" : "");
    return 0;
}

int istantanea_replay(const std::string& dati, const std::string& file, const std::string& nastro, double secondi,
                      const SceltaVista& vista, bool segui) {
    ScenaReplay r(dati, RegistroComandi::carica(nastro));
    const auto t0 = std::chrono::steady_clock::now();
    r.completa();
    const double ms_analisi = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (!vista.vista.empty()) r.scegli_vista(vista.vista);
    r.segui(segui);
    r.salta(secondi);
    r.completa();
    r.pausa(true);
    salva(r, file, "ISTANTANEA DEL REPLAY");
    std::printf("nastro v%s, %u passi, %zu cambi; analisi %.0f ms; %zu eventi; %s; passo %s (%d letture)\n", r.nastro().testa.versione.c_str(), r.nastro().passi(),
                r.nastro().cambi(), ms_analisi, r.eventi().size(), r.divergenza() ? "DIVERGE" : "fedele", r.passo_nastro() == 1.0 / 60.0 ? "1/60" : "16 667 µs", r.tentativi());
    // il disegno mentre il nastro corre, con le bolle che si rifanno a turno
    r.pausa(false);
    Tela t;
    double totale = 0.0, peggiore = 0.0;
    for (int i = 0; i < 60; ++i) {
        r.passo({}, 1.0 / 60.0);
        const auto t1 = std::chrono::steady_clock::now();
        r.disegna(t, 1.0, {});
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
        totale += ms;
        peggiore = std::max(peggiore, ms);
    }
    std::printf("disegno su 60 fotogrammi: medio %.1f ms, peggiore %.1f ms\n", totale / 60.0, peggiore);
    return 0;
}

// --pilota "NOME": sceglie il libretto, dice che cosa ha fatto ed esce. Con un nome che non va non scrive niente
int scegli_il_pilota(const std::string& nome) {
    const std::string cartella = "replay/libretti", opzioni = "replay/opzioni.txt";
    if (nome.rfind("--", 0) == 0) {
        std::fprintf(stderr, "prizrak: --pilota vuole un nome: prizrak --pilota \"NOME\"\n");
        return 1;
    }
    using Fatto = SceltaPilota::Fatto;
    const SceltaPilota s = scegli_pilota(cartella, Opzioni::leggi(opzioni, {}).libretto, nome);
    if (s.fatto == Fatto::non_valido || s.fatto == Fatto::fallito) {
        std::fprintf(stderr, "prizrak: --pilota: %s\n", s.perche.c_str());
        return 1;
    }
    const std::string file = file_del_libretto(cartella, s.numero);
    std::printf(s.fatto == Fatto::aperto ? "«%s» ha già il suo libretto, %s: adesso è quello in uso\n" : s.fatto == Fatto::nominato ? "«%s»: il libretto in uso non aveva un nome, adesso è il suo, coi voli che ci sono già: %s\n" : "«%s»: cominciato un libretto nuovo, %s: adesso è quello in uso\n",
                s.nome.c_str(), file.c_str());
    if (Opzioni::scrivi_libretto(opzioni, s.numero)) return 0;
    std::fprintf(stderr, "prizrak: --pilota: non riesco a scrivere %s: il libretto in uso resta quello di prima\n", opzioni.c_str());
    return 1;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        int scheda_o = 0;
        bool diagnostica_i = false;
        std::string cartella_m;
        int giorno_c = 0;
        double ora_c = -1.0;
        std::string dati = PRIZRAK_DATI_PREDEFINITI, istantanea_ord, istantanea_q, istantanea, istantanea_o, istantanea_v, istantanea_m, istantanea_r, istantanea_t, nastro, salva_nastro, replay;
        double secondi_r = 0.0;
        bool segui = false;
        SceltaVista vista;
        bool senza_intro = false;
        double secondi_m = 0.0;
        bool attacco = false;
        double ora_h = -1.0;
        std::string nastro_tel, cartella_tel;   // 1.15.0
        bool csv_tel = false;
        int radio_scelta = 0;
        std::string regola_scelta;
        std::vector<double> scoppio, celle;
        double secondi = 20.0;
        std::vector<double> da;   // --da lat,lon,metri_sul_terreno,prua
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--versione") {
                std::printf("prizrak %s\n", PRIZRAK_VERSIONE);
                return 0;
            }
            if (a == "--libretto") {
                if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0) {
                    std::fputs(stampa_libretti("replay/libretti", Opzioni::leggi("replay/opzioni.txt", {}).libretto).c_str(), stdout);
                    return 0;
                }
                const Libretto l = Libretto::leggi(argv[i + 1]);
                std::fputs(stampa_libretto(l, argv[i + 1]).c_str(), stdout);
                return l.stato == Libretto::Stato::estraneo || l.stato == Libretto::Stato::illeggibile ? 1 : 0;
            }
            if (a == "--obiettivi") {
                const bool suo = i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0;
                std::string file = suo ? argv[i + 1] : "";
                for (int k = i + 1 + suo; k + 1 < argc; ++k)
                    if (std::string(argv[k]) == "--dati") dati = argv[k + 1];
                if (!suo)
                    if (const std::string n = libretto_in_uso("replay/libretti", Opzioni::leggi("replay/opzioni.txt", {}).libretto); !n.empty()) file = file_del_libretto("replay/libretti", n);
                const Libretto l = file.empty() ? Libretto{} : Libretto::leggi(file);
                std::fputs(stampa_obiettivi(Catalogo::carica(dati + "/obiettivi"), l, file).c_str(), stdout);
                return l.stato == Libretto::Stato::estraneo || l.stato == Libretto::Stato::illeggibile ? 1 : 0;
            }
            if (a == "--pilota") return scegli_il_pilota(i + 1 < argc ? argv[i + 1] : "");
            if (a == "--dati" && i + 1 < argc) dati = argv[++i];
            else if (a == "--replay" && i + 1 < argc) replay = argv[++i];
            else if (a == "--salva-replay" && i + 1 < argc) salva_nastro = argv[++i];
            else if (a == "--segui") segui = true;
            else if (a == "--istantanea-replay" && i + 2 < argc) {
                istantanea_r = argv[++i];
                nastro = argv[++i];
                if (i + 1 < argc && argv[i + 1][0] != '-') secondi_r = std::stod(argv[++i]);
            }
            else if (a == "--istantanea-tavolo" && i + 2 < argc) {
                istantanea_t = argv[++i];
                nastro = argv[++i];
                if (i + 1 < argc && argv[i + 1][0] != '-') tavolo_scelto = argv[++i];
            }
            else if (a == "--rientro" && i + 1 < argc) rientro_scelto = std::stoi(argv[++i]);
            else if (a == "--quote-ricognizione" && i + 1 < argc) {
                const std::string q = argv[++i];
                std::sscanf(q.c_str(), "%lf,%lf,%lf,%lf,%lf", &quote_ric[0], &quote_ric[1], &quote_ric[2], &quote_ric[3], &quote_ric[4]);
            }
            else if (a == "--tavolo" && i + 1 < argc) tavolo_scelto = argv[++i];
            else if (a == "--tavolo-foto" && i + 1 < argc) std::sscanf(argv[++i], "%d,%d", &tavolo_rullo_scelto, &tavolo_foto_scelta);
            else if (a == "--lente" && i + 1 < argc) std::sscanf(argv[++i], "%lf,%lf,%lf", &lente_scelta[0], &lente_scelta[1], &lente_scelta[2]);
            else if (a == "--interprete") interprete_scelto = true;
            else if (a == "--istantanea" && i + 1 < argc) istantanea = argv[++i];
            else if (a == "--vista" && i + 1 < argc) vista.vista = argv[++i];
            else if (a == "--pagine" && i + 1 < argc) std::sscanf(argv[++i], "%d,%d", &vista.pagine[0], &vista.pagine[1]);
            else if (a == "--guasti" && i + 1 < argc) vista.guasti = argv[++i];
            else if (a == "--sau") vista.sau = true;
            else if (a == "--regia" && i + 3 < argc) {
                // --regia <file.toml> <video.mkv> <tempi.tsv> [k]
                const int kk = i + 4 < argc && argv[i + 4][0] != '-' ? std::atoi(argv[i + 4]) : 2;
                return regia_video(dati, argv[i + 1], argv[i + 2], argv[i + 3], kk);
            } else if (a == "--senza-intro") {
                senza_intro = true;
            }
            else if (a == "--filtra" && i + 4 < argc) {
                // solo per vedere e misurare: legge un'istantanea a 256 colori, com'è scritta da salva_bmp
                std::ifstream f(argv[i + 1], std::ios::binary);
                std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
                if (b.size() != 54 + 1024 + LARGHEZZA_TELA * ALTEZZA_TELA) throw std::runtime_error("--filtra: non è un'istantanea");
                std::vector<std::uint8_t> ind(LARGHEZZA_TELA * ALTEZZA_TELA);
                std::uint32_t lut[256];
                for (int c = 0; c < 256; ++c) {
                    const auto* q = reinterpret_cast<const std::uint8_t*>(&b[54 + static_cast<std::size_t>(c) * 4]);
                    lut[c] = 0xFF000000u | static_cast<std::uint32_t>(q[2]) << 16 | static_cast<std::uint32_t>(q[1]) << 8 | q[0];
                }
                constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;   // in un BMP le righe vanno dal basso
                for (int y = 0; y < H; ++y) std::memcpy(&ind[static_cast<std::size_t>(y) * W], &b[1078 + static_cast<std::size_t>(H - 1 - y) * W], W);
                OpzioniImmagine o;
                o.scegli_tubo(std::atoi(argv[i + 4]));
                o.bordi_lisci = !(i + 5 < argc && std::string(argv[i + 5]) == "nudi");
                Immagine im;
                im.elabora(ind.data(), lut, o, std::atoi(argv[i + 3]));
                const auto t0 = std::chrono::steady_clock::now();
                for (int n = 0; n < 20; ++n) im.elabora(ind.data(), lut, o, std::atoi(argv[i + 3]));
                std::printf("%.2f ms al fotogramma, %d per %d\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 20.0, im.larghezza(), im.altezza());
                im.salva_bmp(argv[i + 2]);
                return 0;
            }
            else if (a == "--istantanea-opzioni" && i + 2 < argc) {
                istantanea_o = argv[++i];
                scheda_o = std::atoi(argv[++i]);
            } else if (a == "--calendario-aereo" && i + 1 < argc) {
                giorno_c = std::atoi(argv[++i]);
                if (i + 1 < argc && argv[i + 1][0] != '-') ora_c = std::stod(argv[++i]);
            } else if (a == "--diagnostica-ingressi") {
                diagnostica_i = true;
            } else if (a == "--mascherina" && i + 1 < argc) {
                cartella_m = argv[++i];
            }
            else if (a == "--comandi") vista.comandi = true;
            else if (a == "--puntatore" && i + 1 < argc) std::sscanf(argv[++i], "%d,%d", &vista.puntatore[0], &vista.puntatore[1]);
            else if (a == "--carta" && i + 1 < argc) std::sscanf(argv[++i], "%d,%d,%d", &vista.carta[0], &vista.carta[1], &vista.carta[2]);
            else if (a == "--zona" && i + 1 < argc) {
                vista.zona = argv[++i];
                if (const auto k = vista.zona.find(','); k != std::string::npos) {
                    vista.livello = std::stoi(vista.zona.substr(k + 1));
                    vista.zona.resize(k);
                }
            } else if (a == "--attacco") attacco = true;
            else if (a == "--ora" && i + 1 < argc) ora_h = std::stod(argv[++i]);
            else if (a == "--radio" && i + 1 < argc) radio_scelta = std::stoi(argv[++i]);
            else if (a == "--debriefing-pagina" && i + 1 < argc) pagina_debriefing_scelta = std::stoi(argv[++i]);
            else if (a == "--debriefing-evento" && i + 1 < argc) evento_debriefing_scelto = std::stoi(argv[++i]);
            else if (a == "--debriefing-foto" && i + 1 < argc) foto_debriefing_scelta = std::stoi(argv[++i]);
            else if (a == "--debriefing-rullo" && i + 1 < argc) rullo_debriefing_scelto = std::stoi(argv[++i]);
            else if (a == "--carico" && i + 1 < argc) {
                carico_scelto = argv[++i];
                std::replace(carico_scelto.begin(), carico_scelto.end(), ',', '\n');
            } else if (a == "--interfaccia" && i + 1 < argc) {
                interfaccia_scelta = argv[++i];
                std::replace(interfaccia_scelta.begin(), interfaccia_scelta.end(), ',', '\n');
            } else if (a == "--ric" && i + 1 < argc) {
                // «30:4:3:6»: a 30 s, l'ELINT, l'IR e AUTO
                std::vector<int> v;
                std::string q = argv[++i];
                for (std::size_t p = 0; p <= q.size();) {
                    const std::size_t e = std::min(q.find(':', p), q.size());
                    v.push_back(std::stoi(q.substr(p, e - p)));
                    p = e + 1;
                }
                if (v.size() < 2) throw std::runtime_error("--ric: secondi:tasto[:tasto…]");
                ric_scelti.push_back({v.front() * 60, std::vector<int>(v.begin() + 1, v.end())});
            }
            else if (a == "--istantanea-quaderno" && i + 2 < argc) istantanea_q = argv[++i], cartella_replay_scelta = argv[++i];
            else if (a == "--telemetria" && i + 1 < argc) nastro_tel = argv[++i];
            else if (a == "--csv") csv_tel = true;
            else if (a == "--in" && i + 1 < argc) cartella_tel = argv[++i];
            else if (a == "--tasti" && i + 1 < argc) tasti_scelti = argv[++i];
            else if (a == "--cartella-replay" && i + 1 < argc) cartella_replay_scelta = argv[++i];
            else if (a == "--segno") segno_scelto = true;
            else if (a == "--senza-cartoncini") senza_cartoncini_scelto = true;
            else if (a == "--pag-giu" && i + 1 < argc) pag_giu_scelte = std::stoi(argv[++i]);
            else if (a == "--missione" && i + 1 < argc) missione_scelta = argv[++i];
            else if (a == "--situazione" && i + 1 < argc) situazione_scelta = argv[++i];
            else if (a == "--avversario" && i + 1 < argc) avversario_scelto = argv[++i];
            else if (a == "--patto" && i + 1 < argc) patto_scelto = argv[++i];
            else if (a == "--riga-avversario") riga_testa_scelta = 1;
            else if (a == "--schermata" && i + 1 < argc) schermata_scelta = argv[++i];
            else if (a == "--foglio-regole") foglio_regole_scelto = true;
            else if (a == "--fascicolo" && i + 1 < argc) fascicolo_scelto = std::stoi(argv[++i]);
            else if (a == "--evento" && i + 1 < argc) eventi_scelti.push_back(argv[++i]);
            else if (a == "--canale" && i + 1 < argc) canale_scelto = std::stoi(argv[++i]);
            else if (a == "--risponde" && i + 1 < argc) risponde_scelto = std::stod(argv[++i]);
            else if (a == "--obbedisce") obbedisce_scelto = true;
            else if (a == "--irst") irst_scelto = true;
            else if (a == "--intero") intero_scelto = true;
            else if (a == "--teatro-ore" && i + 1 < argc) teatro_ore = std::stod(argv[++i]);
            else if (a == "--guerra-aperta") guerra_aperta_scelta = true;
            else if (a == "--bomba" && i + 1 < argc) {
                double la = 0, lo = 0;
                if (std::sscanf(argv[++i], "%lf,%lf", &la, &lo) != 2) throw std::runtime_error("--bomba: lat,lon");
                bombe_scelte.push_back(la), bombe_scelte.push_back(lo);
            } else if (a == "--chiudi" && i + 1 < argc) chiudi_scelto = std::stod(argv[++i]);
            else if (a == "--istantanea-ordini" && i + 1 < argc) istantanea_ord = argv[++i];
            else if (a == "--inquadratura" && i + 1 < argc) inquadratura_scelta = std::stoi(argv[++i]);
            else if (a == "--rompi" && i + 1 < argc) rompi_scelto = std::stoi(argv[++i]);
            else if (a == "--blocco") blocco_scelto = true;
            else if (a == "--foglio" && i + 1 < argc) foglio_scelto = std::stoi(argv[++i]);
            else if (a == "--a-terra") a_terra_scelta = true;
            else if (a == "--visiera") visiera_scelta = true;
            else if (a == "--sonda") sonda_scelta = true;
            else if (a == "--rifornimento" && i + 1 < argc) rifornimento_scelto = std::stod(argv[++i]);
            else if (a == "--configura" && i + 1 < argc) configura_kmh = std::stod(argv[++i]);
            else if (a == "--regola" && i + 1 < argc) regola_scelta = argv[++i];
            else if (a == "--nubi" && i + 1 < argc) {
                std::string v = argv[++i];
                for (std::size_t p = 0; p <= v.size();) {
                    const std::size_t q = std::min(v.find(',', p), v.size());
                    nubi_scelte.push_back(std::stod(v.substr(p, q - p)));
                    p = q + 1;
                }
            }
            else if (a == "--cella" && i + 1 < argc) {
                std::string v = argv[++i];
                for (std::size_t p = 0; p <= v.size();) {
                    const std::size_t q = std::min(v.find(',', p), v.size());
                    celle.push_back(std::stod(v.substr(p, q - p)));
                    p = q + 1;
                }
            } else if (a == "--scoppio" && i + 1 < argc) {
                std::string v = argv[++i];
                for (std::size_t p = 0; p <= v.size();) {
                    const std::size_t q = std::min(v.find(',', p), v.size());
                    scoppio.push_back(std::stod(v.substr(p, q - p)));
                    p = q + 1;
                }
            }
            else if (a == "--da" && i + 1 < argc) {
                std::string v = argv[++i];
                for (std::size_t p = 0; p <= v.size();) {
                    const std::size_t q = std::min(v.find(',', p), v.size());
                    da.push_back(std::stod(v.substr(p, q - p)));
                    p = q + 1;
                }
            } else if (a == "--istantanea-missione" && i + 1 < argc) {
                istantanea_m = argv[++i];
                secondi_m = 0.0;
                if (i + 1 < argc && argv[i + 1][0] != '-') secondi_m = std::stod(argv[++i]);
            } else if (a == "--istantanea-debriefing" && i + 1 < argc) {
                istantanea_m = argv[++i];
                secondi_m = -1.0;
            } else if (a == "--istantanea-volo" && i + 1 < argc) {
                istantanea_v = argv[++i];
                if (i + 1 < argc && argv[i + 1][0] != '-') secondi = std::stod(argv[++i]);
            }
        }
        if (!nastro_tel.empty()) return telemetria_del_nastro(dati, nastro_tel, cartella_tel, csv_tel);
        if (!istantanea_o.empty()) {
            // la pagina con una scheda, e un joystick finto: per vedere com'è fatta
            FintoServizi finto;
            const Comandi serie = Comandi::carica(dati + "/comandi/comandi.toml");
            ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
            m.apri_scelta();
            m.usa_comandi(&finto, serie, serie);
            ComandiBanco apri;
            apri.opzioni = true;
            m.passo(apri, 1.0 / 60.0);
            m.pagina_opzioni()->scegli_scheda(static_cast<PaginaOpzioni::Scheda>(scheda_o));
            ComandiBanco asse;
            asse.brandeggio.asse_x = 0.8;
            asse.brandeggio.asse_y = 0.4;
            for (int i = 0; i < 12; ++i) m.passo(asse, 1.0 / 60.0);
            Tela t;
            m.disegna(t, 0.0, {});
            t.salva_bmp(istantanea_o, m.palette());
            return 0;
        }
        if (giorno_c > 0) {
            const Terreno terreno = Terreno::carica(dati + "/terreno/fulda");
            CalendarioAereo c = CalendarioAereo::carica(dati + "/traffico_aereo/rete.toml", terreno);
            c.genera(giorno_c, 1986);
            const NomiVoli nomi = NomiVoli::carica(dati + "/traffico_aereo/nomi_inventati.toml");   // 0.94: i nomi che il gioco mostra
            const auto hhmm = [](double s) {
                const int m = static_cast<int>(std::lround((s + 86400.0) / 60.0)) % 1440;
                char b[8];
                std::snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60);
                return std::string(b);
            };
            for (const VoloCalendario& v : c.voli()) {
                if (ora_c < 0.0 ? !v.oggi : !v.attivo(ora_c * 3600.0)) continue;
                const auto& da = c.aeroporti()[static_cast<std::size_t>(v.da)];
                const auto& al = c.aeroporti()[static_cast<std::size_t>(v.a)];
                std::printf("%s-%s %-20s %-5s %-7s %-7s coda %d", hhmm(v.t_partenza).c_str(), hhmm(v.t_arrivo).c_str(), nomi.mostra(v.nominativo).c_str(), c.tipi()[static_cast<std::size_t>(v.tipo)].id.c_str(), da.id.c_str(), al.id.c_str(), v.coda);
                if (ora_c >= 0.0) {
                    const PosaVolo p = v.posa(ora_c * 3600.0);
                    double lat = 0, lon = 0;
                    terreno.gradi(p.x, p.y, lat, lon);
                    std::printf("  %.3f,%.3f %5.0f m prua %3.0f %3.0f m/s", lat, lon, p.z, p.prua, p.velocita);
                }
                std::printf("\n");
            }
            return 0;
        }
        if (!cartella_m.empty()) {
            // la mascherina senza aprire il gioco: dai comandi di adesso
            const std::string personale = "replay/comandi.toml";
            const Comandi cmd = Comandi::carica(std::filesystem::exists(personale) ? personale : dati + "/comandi/comandi.toml");
            Mascherina::crea(cmd, true, std::string("VERSIONE ") + PRIZRAK_VERSIONE).scrivi(cartella_m);
            std::printf("%s/mascherina_tastiera.pdf\n", cartella_m.c_str());
            return 0;
        }
        if (diagnostica_i) {
            // che cosa vede SDL: nome, assi, pulsanti, e quale profilo gli tocca
            SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD);
            const Comandi cmd = Comandi::carica(dati + "/comandi/comandi.toml");
            int n = 0;
            SDL_JoystickID* ids = SDL_GetJoysticks(&n);
            std::printf("%d dispositivi\n", n);
            for (int i = 0; i < n; ++i) {
                SDL_Joystick* j = SDL_OpenJoystick(ids[i]);
                if (!j) continue;
                const char* nome = SDL_GetJoystickName(j);
                const MappaJoystick* mp = cmd.per_joystick(nome ? nome : "");
                std::printf("%s: assi %d, pulsanti %d, cappelli %d, gamepad %s, profilo %s\n", nome, SDL_GetNumJoystickAxes(j), SDL_GetNumJoystickButtons(j), SDL_GetNumJoystickHats(j), SDL_IsGamepad(ids[i]) ? "sì" : "no", mp ? mp->nome.c_str() : "nessuno");
                SDL_CloseJoystick(j);
            }
            SDL_free(ids);
            SDL_Quit();
            return 0;
        }
        if (!istantanea_ord.empty()) {
            // 0.85: la scheda degli ordini a una situazione, o la partita veloce, o l'editor; senza finestra e senza toccare il teatro salvato
            ScenaMissione m(dati, dati + "/missioni/" + missione_scelta + ".toml");
            m.apri_scelta();
            m.imposta_stato({});
            Gradino g = Gradino::guerra_fredda;
            if (!situazione_scelta.empty() && !gradino_da_chiave(situazione_scelta, g)) throw std::runtime_error("--situazione: gradino sconosciuto");
            if (!situazione_scelta.empty()) m.imposta_situazione(g), m.cambia_situazione(0);
            Qualita q = Qualita::di_linea;   // 0.92: la riga AVVERSARIO, e quale delle due righe in testa è scelta
            if (!avversario_scelto.empty() && !qualita_da_chiave(avversario_scelto, q)) throw std::runtime_error("--avversario: qualità sconosciuta");
            m.imposta_avversario(q);
            m.riga_testa(riga_testa_scelta);
            ComandiBanco c;
            if (schermata_scelta == "rapida") c.mfd_tasto = 8;
            if (schermata_scelta == "editor") c.mfd_tasto = 9;
            for (int k = 0; k < pag_giu_scelte; ++k) {   // 0.89.1: le pagine della scheda
                ComandiBanco giu;
                giu.bersaglio = 1;
                m.passo(giu, 1.0 / 60.0);
            }
            m.passo(c, 1.0 / 60.0);
            if (schermata_scelta == "rapida" && !situazione_scelta.empty()) m.rapida().gradino = g;
            if (schermata_scelta == "rapida") m.rapida().avversario = q;
            if (Qualita qp = Qualita::di_linea; schermata_scelta == "rapida" && !patto_scelto.empty()) {
                if (!qualita_da_chiave(patto_scelto, qp)) throw std::runtime_error("--patto: qualità sconosciuta");
                m.rapida().patto = qp;
            }
            Tela t;
            m.disegna(t, 1.0, {});
            t.salva_bmp(istantanea_ord, m.palette());
            std::printf("%s: situazione %s\n", istantanea_ord.c_str(), nome_gradino(m.situazione()));
            return 0;
        }
        if (!istantanea_q.empty()) return istantanea_quaderno(dati, istantanea_q, cartella_replay_scelta, tasti_scelti);
        if (!istantanea.empty()) return istantanea_banco(dati, istantanea);
        if (!istantanea_r.empty()) return istantanea_replay(dati, istantanea_r, nastro, secondi_r, vista, segui);
        if (!istantanea_t.empty()) return istantanea_tavolo(dati, istantanea_t, nastro, tavolo_scelto);
        if (!istantanea_m.empty()) return istantanea_missione(dati, istantanea_m, secondi_m, vista, salva_nastro);
        if (!istantanea_v.empty()) return istantanea_volo(dati, istantanea_v, secondi, da, vista, attacco, ora_h, scoppio, celle, radio_scelta, regola_scelta);

        // i comandi: il file distribuito, o i predefiniti se manca (un file sbagliato invece ferma tutto, con il punto)
        const std::string file_comandi = dati + "/comandi/comandi.toml";
        Comandi comandi = std::filesystem::exists(file_comandi) ? Comandi::carica(file_comandi) : Comandi::predefiniti();
        // la copia personale, se c'è e si legge, sopra quella di serie
        const Comandi comandi_serie = comandi;
        const std::string file_personale = "replay/comandi.toml";
        if (std::filesystem::exists(file_personale)) {
            try {
                comandi = Comandi::carica(file_personale);
            } catch (const std::exception& e) {
                std::fprintf(stderr, "prizrak: %s: valgono i comandi di serie\n", e.what());
            }
        }
        RegolazioniBrandeggio regolazioni = comandi.brandeggio;
        Finestra finestra(std::string("Prizrak ") + PRIZRAK_VERSIONE + " — scene di prova del motore");
        Ingressi ingressi(finestra, std::move(comandi));
        struct Servizi final : ServiziIngressi {
            Ingressi& i;
            explicit Servizi(Ingressi& in) : i(in) {}
            std::string nome_tasto(int sc) const override { return std::string(sc & ALT_PIU ? "Alt+" : "") + SDL_GetScancodeName(static_cast<SDL_Scancode>(sc & ~ALT_PIU)); }
            std::vector<StatoDispositivo> dispositivi() const override { return i.dispositivi(); }
            void applica(const Comandi& c) override { i.applica(c); }
            void cattura(bool si) override { i.cattura(si); }
            int tasto_catturato() override { return i.tasto_catturato(); }
            void scrittura(bool si) override { i.scrittura(si); }
            std::string scritto() override { return i.scritto(); }
            bool negli_appunti(const std::string& s) override { return SDL_SetClipboardText(s.c_str()); }
            std::string dagli_appunti() override {
                char* c = SDL_GetClipboardText();
                std::string s = c ? c : "";
                SDL_free(c);
                return s;
            }
            bool salva(const Comandi& c, const std::string& p) override {
                try {
                    c.scrivi(p);
                    return true;
                } catch (const std::exception& e) {
                    std::fprintf(stderr, "prizrak: %s\n", e.what());
                    return false;
                }
            }
            bool carica(const std::string& p, Comandi& c) override {
                try {
                    c = Comandi::carica(p);
                    return true;
                } catch (const std::exception& e) {
                    std::fprintf(stderr, "prizrak: %s\n", e.what());
                    return false;
                }
            }
        } servizi(ingressi);
        // la missione, se c'è il suo file; altrimenti il volo libero
        const std::string file_missione = dati + "/missioni/porta_aperta.toml";
        auto volo = [&]() -> std::unique_ptr<Scena> {
            if (std::filesystem::exists(file_missione)) {
                auto m = std::make_unique<ScenaMissione>(dati, file_missione, regolazioni);
                m->salva_replay_in("replay");
                m->rientro_al_tavolo(true);   // 1.4.0: nel gioco, a volo finito, il rientro e il tavolo luminoso
                m->usa_comandi(&servizi, ingressi.comandi(), comandi_serie);
                m->apri_scelta();
                if (const MisuraSchermo s = finestra.schermo(); conviene_sfumata(s.w, s.h)) m->proponi_sfumata(s.w, s.h);
                return m;
            }
            return std::make_unique<VoloProva>(dati, regolazioni);
        };
        std::unique_ptr<Scena> scena;
        if (!replay.empty()) {
            auto r = std::make_unique<ScenaReplay>(dati, RegistroComandi::carica(replay), regolazioni);
            r->salva_replay_in("replay");
            scena = std::move(r);
        } else if (!senza_intro && std::filesystem::exists(dati + "/regia/intro.toml")) {
            scena = std::make_unique<ScenaIntro>(dati, dati + "/regia/intro.toml");   // ogni volta, e si salta con un tasto qualsiasi
        } else {
            scena = volo();
        }
        TabletMfd tablet;
        Orologio orologio(1.0 / 60.0);
        double tono_hz = 1020.0;
        Audio audio;   // il Morse dell'ARK: senza audio tace, e il resto va uguale
        audio.carica_suoni(dati + "/suoni");
        Tela tela;
        double prima = Finestra::secondi(), fps = 0.0;
        int n_istantanea = 0;
        bool voci_radio = true, musica_si = true;
        double volume_musica = 0.56;
        std::string scheda_musica = "mt32", scheda_caricata;
        for (;;) {
            const auto ev = ingressi.raccogli();
            if (ev.esci || (ev.indietro && !scena->ingrandita()) || scena->chiede_uscita()) break;
            if (auto* in = dynamic_cast<ScenaIntro*>(scena.get()); in && (in->finita() || ev.qualcosa || ev.indietro)) {
                scena = volo();
                continue;
            }
            if (!ev.file_lasciato.empty()) scena->file_ricevuto(ev.file_lasciato);
            if (ev.cambia_musica) {
                if (scena->opzioni()) scena->cambia_musica();
                else musica_si = !musica_si;
            }
            if (ev.cambia_uscita) {
                if (scena->opzioni()) scena->cambia_uscita();
                else finestra.cambia_uscita();
            }
            // quel che delle opzioni tocca la piattaforma
            if (const Opzioni* o = scena->opzioni()) {
                if (finestra.nitida() != o->uscita_nitida) finestra.cambia_uscita();
                finestra.imposta(o->scala_finestra, o->schermo_intero, o->vsync, o->gamma);
                finestra.immagine(o->grafica.immagine);
                voci_radio = o->voci_radio;
                musica_si = o->musica;
                volume_musica = o->volume_generale / 10.0 * o->volume_musica / 10.0;
                scheda_musica = o->scheda_musica == 0 ? "mt32" : "sb";
                audio.livello(o->volume_generale / 10.0 * o->volume / 10.0);
                audio.generale(o->volume_generale / 10.0);
                audio.effetti(o->volume_generale / 10.0 * o->volume_effetti / 10.0);
                tono_hz = o->tono_hz;
                if (!scena->in_cattura()) ingressi.regolazioni(o->brandeggio);
                regolazioni = o->brandeggio;
            }
            if (ev.scena == 1) scena = std::make_unique<BancoProva>(dati, regolazioni);
            if (ev.scena == 2 && dynamic_cast<BancoProva*>(scena.get())) scena = volo();
            // il mouse a sfera afferra l'immagine della torretta dove la scena la mostra
            ingressi.area_sfera(scena->area_sfera());
            ingressi.area_carta(scena->area_carta());
            scena->puntatore(ingressi.puntatore());
            const double ora = Finestra::secondi();
            const double dt = ora - prima;
            prima = ora;
            if (dt > 0) fps += (1.0 / dt - fps) * 0.05;
            const int passi = orologio.avanza(dt);
            for (int i = 0; i < passi; ++i) {
                auto comandi_pilota = ingressi.comandi_passo();
                tablet.ingressi(*scena, comandi_pilota);
                scena->passo(comandi_pilota, orologio.passo());
            }
            tablet.disegna(*scena, tela, orologio.alfa(), {ingressi.diagnostica(), fps});
            {
                StatoSuoni q;
                scena->suoni(q);
                audio.miscelatore().stato(q);
                for (const EventoSuono& e : q.eventi) audio.miscelatore().suona(e);
            }
            // la musica: il brano lo sceglie la scena. Spenta, sfuma e basta. La scheda si carica quando serve
            if (musica_si && scheda_caricata != scheda_musica) audio.carica_musica(dati + "/musica/" + scheda_musica, scheda_musica), scheda_caricata = scheda_musica;
            {
                const char* brano = musica_si ? scena->brano() : nullptr;
                audio.miscelatore().musica(brano ? "musica/" + scheda_musica + "/" + brano : std::string{}, !brano || (std::string(brano) != "vittoria" && std::string(brano) != "sconfitta"), volume_musica);
            }
            SuonoRadio in_cuffia = scena->suono_radio();
            if (!voci_radio) in_cuffia.parlato = nullptr;
            audio.tono(scena->tono_morse(), tono_hz, in_cuffia);
            if (ev.istantanea) {
                std::filesystem::create_directories("istantanee");
                const std::string f = "istantanee/scena_" + std::to_string(++n_istantanea) + ".bmp";
                tela.salva_bmp(f, scena->palette());
                std::printf("istantanea: %s\n", f.c_str());
            }
            finestra.presenta(tela, scena->palette());
        }
        scena->gioco_chiuso();   // 1.9.0: dalla finestra o dalla pausa, un volo in corso si chiude come «CHIUDI IL VOLO»
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "prizrak: %s\n", e.what());
        return 1;
    }
}
