#pragma once
// Ogni arma può sbagliare (nodo 95, regola errore_095; docs/10_progetto_missioni_traffico_conflitto.md §4.4 T1, T2, §4.5 T7, §4.1 T8, §4.7 E5;
// dossier 36 T1, T2, T8, §2.5; 06 §3.3). Qui i pezzi senza stato del volo, perché si provino da soli:
//  - DatiErrore: i numeri di data/scenari/errore_095.toml, ognuno con la sua natura (STIMA o PROPOSTA DI GIOCO);
//  - la porta 1: chi, fra i voli civili in aria, sta nella cella di un radar (l'illuminatore, il radar di tiro, il cercatore attivo) o nel campo
//    d'un cercatore infrarosso insieme al bersaglio. Decide soltanto CHI il cercatore segue: la guida resta quella dell'arma;
//  - l'estrazione delle porte: una funzione del seme e di chiavi fisse (l'arma, il civile, la pratica). Si fa solo se un civile c'è: senza
//    civili nella cella o nel campo non si estrae niente, e il volo resta quello di prima;
//  - il nesso, le conseguenze (U11) e la scala del dopo (T2): fatti raccolti alla fine del volo, fuori dall'impronta come il voto e le prove.
// Mai: un aereo di linea come bersaglio assegnato, un conto dei morti, un premio per chi la fa franca, un riferimento ai disastri veri.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "nucleo/radar.hpp"
#include "prove.hpp"

namespace prizrak {

struct DatiErrore {
    // --- porta 1: la cella e il campo (STIMA, dossier 36 §3.3 e docs/10 §4.5: in distanza due aerei si separano fra 200 e 1500 m secondo
    // l'impulso; di traverso restano uno per chilometri, tanto più quanto più il radar è lontano) ---
    double cella_distanza_m = 300.0;   // la separazione in distanza d'un radar di tiro a impulsi, o d'un illuminatore a onda continua col Doppler
    double cella_fascio_deg = 3.0;     // la larghezza del fascio di chi illumina o insegue: di traverso la cella è distanza × fascio
    double cella_max_m = 1500.0;       // oltre, nessuna cella è così larga
    double p_cella = 0.5;              // l'eco più grossa dentro la cella vince una volta su due (l'I-HAWK resta col suo 0,35 entro 400 m, nodo 82)
    double campo_ir_deg = 2.5;         // il campo istantaneo d'un cercatore infrarosso del periodo, intero
    double portata_ir_m = 8000.0;      // un aereo di linea oltre questa distanza dal cercatore non pesa più del bersaglio
    double p_campo = 0.5;              // la sorgente più grossa nel campo vince una volta su due
    // --- porta 2: la traccia sbagliata (PROPOSTA DI GIOCO sui fatti del dossier 36 T1) ---
    double attesa_s = 900.0;           // un centro che ha appena visto un intruso lo aspetta per un quarto d'ora…
    double attesa_m = 60000.0;         // …entro questa distanza da dove l'ha visto
    std::array<double, N_GRADINI> p_traccia{0.05, 0.15, 0.25, 0.0};   // per gradino: guerra fredda, crisi, guerra limitata, guerra convenzionale
    // --- porta 3: l'identificazione a vista che non risale la catena (06 §3.3: due menti, un canale) ---
    std::array<double, N_GRADINI> p_messaggio{0.05, 0.15, 0.25, 0.0};   // il «è un aereo di linea» del pilota non cambia la decisione di terra
    double notte_per = 3.0;            // di notte, in coda, si vedono le luci e non il tipo: tante volte più facile (al più 0,9)
    // --- il nesso (STIMA): l'allarme o la pratica che ha portato al colpo si è aperta su una traccia nostra o su un nostro attacco ---
    double nesso_s = 1800.0, nesso_m = 50000.0;
    // --- T8, il fuori corridoio (PROPOSTA DI GIOCO): per giorno, per gradino; di quanto vira e per quanto ---
    std::array<double, N_GRADINI> p_fuori_corridoio{0.03, 0.04, 0.0, 0.0};
    std::array<double, 2> fuori_gradi{30.0, 45.0}, fuori_s{600.0, 900.0};
    std::array<double, 2> fuori_ore{8.0, 22.0};   // a che ora del giorno, dalla mezzanotte
    double fuori_complice = 0.3;       // la parte che lo vede attribuisce le nostre tracce vicine a un complice, e non al civile
    double fuori_vicino_m = 40000.0, fuori_margine_s = 600.0;   // quanto vicino e quanto dopo una nostra traccia la si mette accanto a lui
    // --- T7: scoperti dentro la cella d'un aereo di linea (STIMA: la cella della porta 1, vista dal radar che scopre) ---
    double schermo_m = 1500.0;
    double ombra_s = 30.0;             // PROPOSTA DI GIOCO: quanti secondi di fila dentro la cella dello stesso aereo (chi passa per caso no)
    // --- la scala del dopo (T2, PROPOSTA DI GIOCO): la tensione che il fatto aggiunge, e il margine che lascia sotto la guerra ---
    double tensione_nostra = 1.5, tensione_reagiva = 1.0, tensione_senza = 0.5, sotto_guerra = 0.5;
    int giorni_cielo = 7;              // i giorni in cui il traffico cambia: aerovie spostate dal confine, controllori più attenti
    // --- 0.100 (regola canna_100, docs/09 D81): la porta 1 delle armi a canna. Il colpo è il proietto della balistica comune, con la dispersione
    // dell'arma: tocca il civile che incontra. Gli stessi numeri del nostro cannone (data/armi/gsh301.toml, STIMA) ---
    double canna_raggio_m = 7.0;       // STIMA: il civile come una sfera di 0,2 volte l'apertura alare (il corpo), un aereo di linea medio 35 m
    double canna_p_esplosivo = 0.12;   // STIMA: un colpo esplosivo a segno fa cadere un aereo grande (p_ofz_grandi del GSh-301)
    double canna_fattore_inerte = 0.5; // STIMA: un colpo senza esplosivo (la palla da 12,7 mm) fa la metà (fattore_perforante del GSh-301)
    double canna_margine_m = 400.0;    // il riquadro dei proietti in volo, allargato di tanto: fuori, un civile non si controlla (lo stesso del Prizrak)
    // Senza file: i valori qui sopra. Lancia std::runtime_error se il file c'è ed è sbagliato
    static DatiErrore carica(const std::string& file);
};

// Un'estrazione fra 0 e 1, sempre la stessa per (seme, a, b, c): non consuma niente e non sposta le altre
double caso_errore(std::uint64_t seme, std::uint64_t a, std::uint64_t b, std::uint64_t c);

// Porta 1, radar. `da`: chi illumina o insegue (o il cercatore attivo). Restituisce l'id del civile che sta nella cella del bersaglio, il più
// vicino a lui; 0 se nessuno. `civili`: gli id dei voli civili in aria (ordinati), `cielo`: tutto ciò che c'è
int terzo_nella_cella(const DatiErrore& d, const std::array<double, 3>& da, const std::array<double, 3>& bersaglio, const std::vector<BersaglioRadar>& cielo, const std::vector<int>& civili);
// Porta 1, infrarosso. `pos` e `asse`: il cercatore. Il civile dentro il campo, entro la portata, il più vicino all'asse; 0 se nessuno
int terzo_nel_campo(const DatiErrore& d, const std::array<double, 3>& pos, const std::array<double, 3>& asse, const std::vector<BersaglioRadar>& cielo, const std::vector<int>& civili);

// Chi ha colpito un aereo civile, da quale porta, e se c'è nesso col Prizrak. Lo conosce solo il nostro comando: le parti non lo sanno
enum class ChiSpara : std::uint8_t { noi, difesa_nato, caccia_nato, difesa_patto, caccia_patto };
const char* nome_chi_spara(ChiSpara c);
struct CivileColpito {
    double t = 0.0;                 // secondi dalla partenza
    std::string chi;                // il volo, come si mostra (i nomi inventati, se la regola del nodo 94 è accesa)
    std::string arma, tiratore;     // con che cosa, e chi
    ChiSpara da = ChiSpara::noi;
    int porta = 1;                  // 1 la cella o il campo (0.100: o la linea di tiro dunarma a canna), 2 la traccia sbagliata, 3 l'identificazione che non risale
    bool caduto = false;
    bool nesso = false;             // l'arma era nostra, o la catena era partita da una traccia o da un attacco nostro
    std::string perche;             // perché c'è o non c'è nesso, per il debriefing del comando
    double x = 0.0, y = 0.0;
};
// I tre casi di U11
enum class CasoCivile : std::uint8_t { nessuno, senza_nesso, reagiva_a_noi, arma_nostra };
CasoCivile caso_civile(const std::vector<CivileColpito>& c);
const char* nome_caso_civile(CasoCivile c);

// T8: una traccia del Prizrak messa accanto al volo fuori corridoio. `complice`: la parte la attribuisce a un complice, non a lui
struct AttribuzioneFuori {
    bool c_e = false, complice = false;
    std::string volo;               // come si mostra
    double t = 0.0;
};

// La scala del dopo (T2): ore, giorni, settimane, e chi viene creduto. Conseguenze in giorni, tensione aggiunta: un civile abbattuto non sale di
// livello militare, sale di costo politico (dossier 36), e da solo non porta la tensione alla guerra. Niente conti e niente nomi veri.
struct DopoCivile {
    std::vector<Conseguenza> dopo;
    double tensione = 0.0;
    std::string creduto;            // chi viene creduto, per il debriefing dei giorni dopo
};
DopoCivile scala_del_dopo(const DatiErrore& d, const std::vector<CivileColpito>& c, Gradino g, double tensione_prima, std::uint64_t seme);

}  // namespace prizrak
