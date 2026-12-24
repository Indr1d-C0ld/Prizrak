#pragma once
// Armi e reazione NATO (nodo 82, regola nato_082; docs/07_progetto_armi_e_balistica.md §6, dossier 30 per intero, 23 §3 e §8.1, 31, 04 §2 e §4,
// 06 §3). Tre cose, senza stato del volo, perché si provino da sole:
//  - lo SCHEMA d'ingaggio pace / allerta / guerra del dossier 30 §8.2, coi suoi ritardi: una PROPOSTA DI GIOCO dichiarata (voce C10 del catalogo,
//    parte NATO), costruita sui fatti del 30 §8.1 (WEAPONS HOLD, TIGHT e FREE; «the right of self-defense is never denied»). Dice a ogni reparto
//    se può sparare e perché, e il perché finisce nel debriefing;
//  - i REPARTI che il motore non aveva: batterie Nike Hercules e Patriot, e il corto raggio (Roland, Chaparral, Gepard, Vulcan, squadre Stinger e
//    Redeye, armi di reparto), ognuno coi suoi sensi (radar proprio, FAAR via radio, occhi), i suoi tempi, le sue scorte e ricariche;
//  - le ARMI in volo: missili col motore balistico del nodo 73 (nucleo/armi) e la navigazione proporzionale che c'è, guidati finché chi li guida
//    vede (il cercatore infrarosso con la legge di contrasto dell'IRST, il radar del caccia che illumina, il radar o l'occhio che punta sulla
//    linea di vista); proietti veri per i cannoni; gli effetti sul Prizrak col danno a componenti del nodo 74.
// Al livello di gioco del piano 07 §2: punto materiale con spinta e resistenza, soglie e tempi dei dossier. Nessuna legge di guida più fine,
// nessun dettaglio di cercatori, spolette o testate oltre ciò che serve al comportamento in gioco. Niente contromisure (nodo 83): ogni missile
// dice soltanto, come dato, che cosa lo ingannerebbe. Il Prizrak ne esce meglio per i sensori, non per una probabilità scontata a mano (30 §10.1).
// Deterministico: avanza col passo della simulazione; le estrazioni sono hash del seme. Dati in data/scenari/nato_fulda.toml e data/armi.

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "aria_aria.hpp"
#include "contromisure.hpp"
#include "danno_componenti.hpp"
#include "grafica/modello.hpp"
#include "irst.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/radar.hpp"
#include "qualita.hpp"

namespace prizrak {

class Terreno;
struct DatiErrore;

// --- lo schema d'ingaggio (30 §8.2) ---

enum class LivelloNato : std::uint8_t { pace, allerta, guerra };
enum class StatoArmi : std::uint8_t { hold, tight, free };
enum class CategoriaNato : std::uint8_t { sam, shorad, caccia, leggere };
const char* nome_livello(LivelloNato l);     // «pace», «allerta», «guerra»
const char* nome_stato_armi(StatoArmi s);    // «WEAPONS HOLD», «WEAPONS TIGHT», «WEAPONS FREE»
const char* nome_categoria(CategoriaNato c);

// I ritardi del 30 §8.2, in secondi, come coppie minimo–massimo: dove cade il valore lo dice il seme. Tutti PROPOSTA DI GIOCO
struct DatiSchema {
    std::array<double, 2> altri_tight_pace{180.0, 600.0};      // dopo un attacco gli altri siti passano a TIGHT: 3–10 min
    std::array<double, 2> altri_tight_allerta{60.0, 180.0};    // 1–3 min
    std::array<double, 2> allentamento{120.0, 600.0};          // allerta, TIGHT → FREE dal RADC dopo un attacco: 2–10 min
    std::array<double, 2> allarme_shorad_allerta{60.0, 120.0}; // ADCN → EWBN, fino alla squadra: 1–2 min
    std::array<double, 2> allarme_shorad_guerra{30.0, 90.0};   // 30–90 s
    std::array<double, 2> autorizza_caccia_allerta{30.0, 60.0};   // il SOC, dopo l'identificazione a vista: 30–60 s
    double autodifesa_m = 3000.0;        // un colpo più vicino di così al reparto è un attacco al reparto: STIMA
    double errore_griglia_m = 1000.0;    // la posizione detta a voce sulla griglia SHORAD: ±1 km (30 §7)
    double tensione_allerta = 1.0;       // da questa tensione del teatro il livello è «allerta» (app/prove.cpp: da 1 il nome è «allerta»)
    double radar_spento_dopo_s = 4.0;    // contro un'antiradar: da quando il lancio è visto a quando il radar tace. STIMA
    double radar_spento_per_s = 90.0;    // per quanto resta spento. STIMA
    double radar_spento_entro_m = 40000.0;   // entro tanto dal punto del lancio i radar si sentono minacciati. STIMA
};

struct Permesso {
    bool si = false;
    StatoArmi stato = StatoArmi::hold;
    std::string perche;   // per il debriefing: «autodifesa», «WEAPONS TIGHT: ha attaccato»…; se no, perché no
};

class SchemaNato {
public:
    void imposta(const DatiSchema& d, LivelloNato l, std::uint64_t seme);
    const DatiSchema& dati() const { return d_; }
    LivelloNato livello() const { return livello_; }
    // Un attacco del Prizrak su qualcosa della NATO (una bomba, un missile, una raffica), in quel punto. Il primo fa partire i ritardi
    void attacco(double t, double x, double y);
    // Un lancio o una raffica contro un caccia: lui e il suo gregario hanno l'autodifesa
    void attacco_a_caccia(double t, int id);
    void identificato_a_vista(double t);            // un caccia lo ha visto da vicino e sa che non è dei suoi
    bool attaccato(double t, double x, double y) const;   // quel punto è stato attaccato: l'autodifesa è sua
    bool caccia_attaccato(int id) const;
    bool c_e_stato_un_attacco() const { return t_attacco_ >= 0.0; }
    // 0.102 (regola rete_102): chi ha l'autorità lo ha dichiarato ostile (i criteri di WEAPONS TIGHT di puo_sparare: ha attaccato e la notizia ha
    // fatto il giro, o in allerta un caccia lo ha identificato a vista). Solo lettura
    bool ostile_dichiarato(double t) const { return (t_attacco_ >= 0.0 && t >= t_tight_) || (livello_ == LivelloNato::allerta && t_identificato_ >= 0.0); }
    double t_attacco() const { return t_attacco_; }
    double t_altri_tight() const { return t_tight_; }   // da quando gli altri siti lo trattano da ostile; 1e18 se mai
    double t_allarme_shorad() const;                    // il ritardo dell'allarme fino alla squadra, per questo volo
    // Lo stato generale delle armi di quella categoria a quell'ora (senza l'autodifesa, che è di chi è attaccato)
    StatoArmi stato(CategoriaNato c, double t) const;
    // Può sparare al Prizrak quel reparto, lì, adesso? `a_vista`: lo vede coi suoi occhi e lo riconosce come non amico (i criteri del corto
    // raggio sono visivi). `id_caccia`: per i caccia, chi chiede
    // 0.93 (regola zona_093): `bersaglio`, dove sta adesso chi si vuole colpire. Conta solo con la zona delle operazioni (qui sotto)
    Permesso puo_sparare(CategoriaNato c, double t, double x, double y, bool a_vista, int id_caccia = 0, const std::array<double, 2>* bersaglio = nullptr) const;
    // 0.93 (regola zona_093; docs/10 §3.3, §3.5, PROPOSTA DI GIOCO): la zona delle operazioni della guerra limitata, nel piano locale. Con lo schema
    // in allerta e una zona di almeno tre vertici, un bersaglio dentro la zona si tratta come in guerra (WEAPONS FREE, i caccia sparano a chi
    // non risponde al Mode 4), uno fuori come in allerta; l'autodifesa resta prima di tutto. Vuota, di serie e a regola spenta: niente cambia
    void zona(std::vector<std::array<double, 2>> poligono) { zona_ = std::move(poligono); }
    const std::vector<std::array<double, 2>>& zona() const { return zona_; }
    bool con_zona() const { return livello_ == LivelloNato::allerta && zona_.size() >= 3; }
    bool in_zona(double x, double y) const;   // con la zona: quel punto è dentro
    // 0.92 (regola qualita_092): dove cadono i ritardi dentro le loro forbici. Di serie, e a regola spenta, di linea: tutta la forbice
    void qualita(const ForbiceQualita& ritardi) { ritardi_q_ = ritardi; }

private:
    double tra(const std::array<double, 2>& r, std::uint64_t k) const;
    DatiSchema d_;
    ForbiceQualita ritardi_q_;
    LivelloNato livello_ = LivelloNato::pace;
    std::uint64_t seme_ = 1986;
    double t_attacco_ = -1.0, t_tight_ = 1e18, t_free_ = 1e18, t_identificato_ = -1.0;
    std::vector<std::array<double, 3>> attacchi_;   // t, x, y
    std::vector<int> caccia_attaccati_;
    std::vector<std::array<double, 2>> zona_;
};

// --- i dati dei sistemi e dei reparti (data/scenari/nato_fulda.toml) ---

// Un cannone del formato del nodo 79 ridotto (data/armi/<nome>.toml con tipo = "cannone")
struct DatiCannoneNato {
    std::string id, nome, proietto;
    double cadenza_colpi_min = 600.0, avvio_s = 0.0, fra_raffiche_s = 2.0, dispersione_mrad = 5.0, portata_utile_m = 1000.0, ricarica_s = 600.0;
    int raffica = 20, colpi = 100, riserva = 0, canne = 1;
    // la «nuvola» delle armi individuali (30 §6.2): niente proietti, una probabilità per passaggio
    bool nuvola = false;
    double p_passaggio = 0.0, v_rif = 100.0, d_rif = 100.0, massa_palla = 0.0095, v0_palla = 820.0;
    static DatiCannoneNato carica(const std::string& percorso);   // lancia std::runtime_error
};

struct DatiSistema {
    std::string id, nome;
    CategoriaNato categoria = CategoriaNato::shorad;
    std::string arma;             // il file di data/armi: un missile, o un cannone
    bool cannone = false;
    std::string senso;            // radar, faar, occhi: come scopre
    std::string puntamento;       // radar, ottico, flir, cercatore: chi tiene il bersaglio per sparare
    std::string radar_ricerca, radar_tiro;   // file di data/radar; vuoti se non ne ha
    std::string modello;          // data/modelli, per il disegno; vuoto: niente
    std::array<double, 2> reazione_s{8.0, 10.0};   // da quando lo tiene a quando spara il primo colpo
    double tra_colpi_s = 5.0;     // fra un lancio (o una raffica) e il successivo
    int pronti = 4, riserva = 0;  // missili sulle rampe e di scorta (per i cannoni la dotazione sta nel file del cannone)
    double ricarica_s = 300.0;    // per rimettere i pronti dalla riserva
    int in_volo_max = 1;          // missili in volo insieme (Nike 1; Patriot fino a 3 per bersaglio)
    double identifica_m = 3000.0; // entro tanto, a vista, si riconosce che non è un amico
    bool di_notte = true;         // può tenere il bersaglio di notte (radar, FLIR); se no solo con la luce
    double luce_min_lux = 0.0;    // sotto, l'ottica non serve
    bool con_nubi = true;         // tiene il bersaglio dietro una nube (radar)
    double errore_mira_mrad = 3.0;   // cannoni: l'errore della soluzione di tiro, per raffica (radar piccolo, ottica più grande)
    double settore_deg = 360.0;   // Patriot: il radar guarda un settore
    double v_bersaglio_max = 1e9; // oltre, il sistema non riesce a tenerlo (armi a mano)
    double el_lancio_min_deg = 10.0;   // la rampa: il Nike parte quasi in verticale, il Patriot dal contenitore inclinato. STIMA
    bool ottica_di_riserva = false;    // il Roland: col radar spento o accecato punta con l'ottica, di giorno
    // 0.84 (difese del Patto, app/patto.*): l'interrogatore IFF del sistema («kremniy», «parol», «entrambi», «nessuno»: dossier 32 §7) e la
    // probabilità d'aprire il fuoco a vista in un incontro, di giorno e di notte (32 §8.5, PROPOSTA DI GIOCO). Lo scenario NATO non li usa
    std::string iff = "nessuno";
    double p_fuoco_giorno = -1.0, p_fuoco_notte = -1.0;   // < 0: non è un'arma «a vista», decide la catena
};

struct DatiCercatoreNato {   // i cercatori infrarossi NATO, nella forma di DatiMissileAA: STIMA tarate sulla firma del caccia di firma_ir.toml
    std::string arma;
    DatiMissileAA m;
};

struct DatiCaricoCaccia {    // che cosa porta un caccia NATO della reazione (30 §2.1, §9)
    std::string tipo;        // il tipo del calendario: F15, F4…
    std::string sito;        // facoltativo: solo per quel sito d'allarme (WILDENRATH: il Phantom FGR.2)
    std::string sar, ir, cannone;
    int n_sar = 0, n_ir = 0, colpi = 0;
};

struct DatiReparto {
    std::string nome, sistema, posto;
    double x = 0, y = 0, prua = 0;   // la posizione di guerra
    int pezzi = 1;
    double intervallo_m = 150.0;
    bool faar = false;               // il reparto ha un radar d'allarme avanzato che avvisa le squadre per radio
    bool pronta_in_pace = true;      // SAM: in pace una batteria per battaglione è pronta in 5–20 min, le altre in ore (30 §8.2): queste non ci sono
    std::string nazione;             // 0.84: «urss» o «rdt» (app/patto.*); vuota per la NATO
    std::string iff;                 // 0.84: se non è vuoto vale al posto di quello del sistema (la squadra Igla-1 senza interrogatore)
    bool solo_guerra = false;        // 0.84: i reparti di mobilitazione: ci sono solo in guerra
};

struct DatiNato {
    DatiSchema schema;
    std::vector<DatiSistema> sistemi;
    std::vector<DatiReparto> reparti;
    std::vector<DatiCercatoreNato> cercatori;
    std::vector<DatiCaricoCaccia> carichi;
    std::string radar_faar;
    // i sensi a occhio (07 §5.3, Andrews): gli stessi numeri delle batterie I-HAWK, con meno occhi. STIMA
    double vista_beta = 30000.0, vista_frontale_m2 = 12.0, vista_pianta_m2 = 70.0, vista_postbruciatore_m2 = 2000.0, vista_tiene_s = 20.0;
    // la reazione dei caccia (RWR e missile visto): tempi e manovre STIMA
    double rwr_reazione_s = 2.0, evasione_g = 6.0, evasione_s = 12.0, missile_visto_m = 6000.0, missile_visto_notte_m = 12000.0;
    // la firma infrarossa del Prizrak: la classe di firma_ir.toml
    std::string classe_ir_prizrak = "prizrak";
    // D37: i proietti leggeri (sotto questo calibro) sulle parti esterne di un corazzato lo immobilizzano, non lo distruggono
    double calibro_leggero_m = 0.04;
    // B10: due echi più vicine di così, viste dall'illuminatore dell'HAWK, si possono scambiare
    double eco_vicina_m = 400.0, p_eco_sbagliata = 0.35;
    const DatiSistema* sistema(const std::string& id) const;
    const DatiCaricoCaccia* carico(const std::string& tipo, const std::string& sito) const;
    const DatiMissileAA* cercatore(const std::string& arma) const;
    static DatiNato carica(const std::string& percorso, const Terreno& terreno);   // lancia std::runtime_error
};

// --- i reparti e le armi nel mondo ---

enum class StatoPezzo : std::uint8_t { in_caserma, in_posizione, fuori_uso };
enum class FasePezzo : std::uint8_t { riposo, allarmato, scoperto, insegue, fuoco, ricarica };
const char* nome_fase(FasePezzo f);

struct PezzoNato {
    int sistema = 0, reparto = 0;
    std::string nome;
    double x = 0, y = 0, z = 0, prua = 0;
    StatoPezzo stato = StatoPezzo::in_caserma;
    FasePezzo fase = FasePezzo::riposo;
    double t_fase = 0.0, t_tiene = -1.0, t_pronto = 0.0, t_prossimo = 0.0, t_ricarica = -1.0, t_allarme = 1e18, t_visto = -1e18, t_riferito = -1e18;
    int pronti = 0, riserva = 0, colpi = 0, colpi_riserva = 0, lanciati = 0, raffiche = 0;
    int colpi_raffica = 0;         // quanti ne restano da sparare nella raffica in corso
    double resto_colpi = 0.0;      // frazione di colpo accumulata nel passo
    std::array<double, 2> errore{0.0, 0.0};   // l'errore di mira della raffica in corso (rad)
    double occhi_accumulo = 0.0, occhi_soglia = -1.0;
    std::uint64_t occhi_volte = 0;
    std::unique_ptr<Radar> ricerca, tiro;
    bool spento_arm = false;       // radar spenti per un'antiradar
    double t_riaccende = -1.0;
    std::string perche;            // l'ultimo permesso o divieto, per il debriefing
    bool tiene_ora = false;        // in questo passo tiene il bersaglio (per la guida a comando dei suoi missili)
    double reazione = 0.0;         // il tempo di reazione estratto per questo ingaggio
    bool a_secco_detto = false;
    int fuoco = -1;                // la raffica in corso: l'indice in fuoco()
    std::string iff = "nessuno", nazione;   // 0.84: dal sistema e dal reparto
};

// Un missile NATO in volo, con chi lo guida
struct MissileNato {
    Ordigno o;
    const DatiArma* d = nullptr;
    std::string arma;              // l'id del file
    int pezzo = -1;                // chi l'ha lanciato da terra; −1: un caccia
    int caccia = 0;                // l'id del caccia che l'ha lanciato e, se è semiattivo, lo illumina
    std::string chi;               // il nome, per il debriefing
    bool guidato = false;          // in questo passo
    double senza_guida_s = 0.0;    // da quanto non vede: oltre la memoria è perso
    bool perso = false;
    double d_min = 1e18;           // la distanza minima dal Prizrak, misurata qui (le spolette a impatto non la tengono)
    int fuoco = -1;                // l'indice in fuoco()
    StatoCercatoreCM cerca;        // 0.83: dove guarda il cercatore infrarosso, fra il bersaglio e i bengala
    int terzo = 0;                 // 0.95 (regola errore_095, porta 1): l'aereo civile che il cercatore ha preso al posto del bersaglio; 0 nessuno
};

enum class TipoEventoNato : std::uint8_t { lancio, raffica, scoppio, colpo_proietto, abbattuto, danneggiato, mancato, riferito, radar_spento, radar_acceso, in_posizione, a_secco, guida_persa, fuori_uso, sedotto, eco_terzo };   // 0.95: eco_terzo, la porta 1
struct EventoNato {
    TipoEventoNato tipo = TipoEventoNato::lancio;
    double t = 0, x = 0, y = 0, z = 0, distanza = 0;
    std::string chi, arma, perche;
    int colpi = -1;   // danneggiato: l'indice in colpi_prizrak()
    CategoriaNato categoria = CategoriaNato::sam;
    int terzo = 0;    // 0.95: scoppio ed eco_terzo, l'aereo civile su cui è andato il missile (porta 1); 0 il bersaglio di questo motore
};

// Ciò che è stato sparato contro il Prizrak in questo volo, per il debriefing: chi, con che cosa, da dove e perché gli era permesso
struct FuocoNato {
    double t = 0;
    std::string chi, arma, perche, esito;   // esito: «in volo», «mancato di 40 m», «a segno», «guida persa», «abbattuto»
    double x = 0, y = 0, z = 0, distanza_m = 0;
    int colpi = 0;   // per le raffiche: quanti colpi
    int numero = 0;  // il missile (id dell'ordigno); 0 per le raffiche
    int a_segno = 0; // quanti colpi hanno fatto danno
    bool su_altro = false;   // 1.9.0: lanciato per scelta contro un altro aereo (la batteria I-HAWK, regola rete_102): non è fuoco sul Prizrak
};

// Un caccia come lo vede questo modulo: lo dà ReazioneAerea a ogni passo
struct CacciaNato {
    int id = 0;
    std::string nominativo, tipo, sito;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, prua = 0;
    const Radar* radar = nullptr;
    bool vede = false;        // lo ha a vista
    bool identificato = false;
    bool rientra = false;     // sta tornando: non spara
};
struct ScorteCaccia {
    int sar = 0, ir = 0, colpi = 0;
    std::string arma_sar, arma_ir, cannone;
    double t_prossimo = 0.0;
    int colpi_raffica = 0;
    double resto_colpi = 0.0;
    std::array<double, 2> errore{0.0, 0.0};
    bool a_secco_detto = false;
    int raffiche = 0, fuoco = -1;
};
enum class ArmaCaccia : std::uint8_t { nessuna, sar, ir, cannone };

// Il mondo di un passo
struct MondoNato {
    double t = 0, dt = 1.0 / 60.0;
    BersaglioRadar prizrak;               // id 1
    const FirmaRadar* firma = nullptr;
    const std::vector<BersaglioRadar>* tutti = nullptr;   // quel che c'è nel cielo, per i radar; nullptr: il Prizrak solo
    SorgenteIR ir;                        // il Prizrak come sorgente infrarossa
    double lux = 20000.0, visibilita_m = 30000.0;
    bool notte = false, postbruciatore = false;
    double luci_m2 = 0.0;                 // le luci di bordo accese, di notte
    std::function<bool(double, double, double, double, double, double)> nube;   // una nube fra i due punti; vuota: sereno
    AmbienteIrst aria;                    // per i cercatori infrarossi
    Ambito ambito;                        // per la balistica
    int danni = 0;                        // la regola dei danni: 2 non lo toccano
    bool prova_guida = false;             // per le prove: chi guida un missile a comando o semiattivo vede sempre
    const std::vector<CacciaNato>* caccia = nullptr;   // i caccia NATO in aria in questo passo: chi illumina per i semiattivi
    // 0.83 (regola contromisure_083): i bengala, il disturbatore. nullptr: non ci sono, come alla 0.82.1
    const Contromisure* cm = nullptr;
    bool regola_083 = false;              // D56: la velocità minima di guida e il soffio con la durata
    double v_guida_min_mach = 1.0, jarrett_kg = 3175.0;
    bool prizrak_attacca = false;         // ha le baie aperte o ha appena sparato sopra un reparto: per i criteri visivi d'ostilità
    // 0.84: il bersaglio di questo motore non è il Prizrak (le difese del Patto contro un aereo NATO che sconfina): `prizrak` e `ir` sono quell'aereo,
    // nessun danno va al Prizrak, e l'esito lo decide chi legge gli eventi di scoppio. La classe infrarossa è quella che `ir` porta già
    bool altro = false;
    // 0.95 (regola errore_095, porta 1): i numeri delle porte e gli id dei voli civili in aria (ordinati). nullptr: niente porta, come alla 0.94
    const DatiErrore* errore = nullptr;
    const std::vector<int>* civili = nullptr;
    // 0.100 (regola canna_100, porta 1 delle armi a canna): i proietti toccano anche i voli civili di `civili` sulla loro strada. Ha bisogno di
    // `errore` e `civili`; spento: i proietti provano soltanto il bersaglio di questo motore, come alla 0.99
    bool canna = false;
};

// 0.97 (regola avversario_097; app/avversario.hpp): dove stanno i reparti dello scenario in questo volo. Gli spostamenti (per nome del reparto, in
// metri) li mettono altrove con tutti i loro pezzi e radar; `tutte_pronte`: in pace anche le batterie SAM non pronte sono in posizione (dopo che ci
// hanno scoperti). Senza, lo scenario com'è
struct SchieramentoNato {
    std::map<std::string, std::array<double, 2>> spostati;
    bool tutte_pronte = false;
};

class ArmiNato {
public:
    // Senza il file dello scenario non c'è niente: lancia std::runtime_error se il file c'è ed è sbagliato
    // `scenario`: il file di data/scenari. Dalla 0.84 lo stesso motore serve le difese del Patto (app/patto.*) con `patto_fulda.toml`
    ArmiNato(const std::string& dati, const Terreno& terreno, std::uint64_t seme, LivelloNato livello, const Sagome* sagome, const FirmeIR* firme, const DatiIrst* irst,
             const std::string& scenario = "nato_fulda.toml", const SchieramentoNato* schieramento = nullptr);
    // 0.84: chi dà il permesso di sparare al posto dello schema NATO (la catena del Patto). Vuote: lo schema del 30 §8.2, come sempre
    using PermessoPezzo = std::function<Permesso(int pezzo, bool a_vista, const MondoNato& m)>;
    using PermessoCaccia = std::function<Permesso(const CacciaNato& c, const MondoNato& m)>;
    void permessi(PermessoPezzo p, PermessoCaccia c) { permesso_pezzo_ = std::move(p), permesso_caccia_ = std::move(c); }
    const DatiArma* arma_per_nome(const std::string& nome) const;   // dal nome scritto negli eventi
    void abbandona() { missili_.clear(), proietti_.svuota(), di_chi_.clear(); }   // 0.84: il bersaglio non c'è più: ciò che è in volo si autodistrugge

    void passo(const MondoNato& m);
    SchemaNato& schema() { return schema_; }
    const SchemaNato& schema() const { return schema_; }
    const DatiNato& dati() const { return dati_; }
    const std::vector<PezzoNato>& pezzi() const { return pezzi_; }
    const std::vector<MissileNato>& missili() const { return missili_; }
    const Proietti& proietti() const { return proietti_; }
    const std::vector<Istanza>& istanze() const { return istanze_; }        // i pezzi in posizione, per il disegno
    std::vector<EventoNato>& eventi() { return eventi_; }                   // da consumare
    const std::vector<FuocoNato>& fuoco() const { return fuoco_; }          // tutto il volo
    const std::vector<EsitoComponenti>& colpi_prizrak() const { return colpi_prizrak_; }
    std::vector<const Radar*> radar_accesi() const;                         // per la Beryoza: quelli che emettono
    std::vector<Radar*> radar_tutti();                                      // 0.101: tutti, accesi o no, per metterci il disturbo
    const DatiArma* arma(const std::string& id) const;
    const DatiCannoneNato* cannone(const std::string& id) const;
    const DatiArma* proietto_di(const std::string& cannone) const;
    int in_posizione() const;
    // 0.100 (regola canna_100): quanti controlli colpo–civile ha fatto, e in quanti passi un civile stava nel riquadro dei proietti in volo.
    // Solo per misurare il costo: fuori dallo stato e dall'impronta
    std::uint64_t controlli_canna() const { return controlli_canna_; }
    std::uint64_t passi_civile_canna() const { return passi_civile_canna_; }

    // --- i caccia (li muove ReazioneAerea; qui armi, scorte e scelta) ---
    ScorteCaccia& scorte(const CacciaNato& c);   // la prima volta le carica dal tipo e dal sito
    // Quale arma per quella distanza e quell'aspetto (30 §3): il semiattivo lontano se il radar lo tiene, l'infrarosso se il cercatore lo vede,
    // il cannone da vicino e in coda. Nessuna se niente va
    ArmaCaccia scegli_arma(const CacciaNato& c, const MondoNato& m);
    // Il caccia spara, se lo schema glielo permette. Vero se è partito qualcosa
    bool fuoco_caccia(const CacciaNato& c, const MondoNato& m, Permesso* detto = nullptr);
    VistaCercatore vista_cercatore(const std::string& arma, const std::array<double, 3>& pos, const std::array<double, 3>& asse, const MondoNato& m) const;
    bool cercatore_vede(const std::string& arma, const std::array<double, 3>& pos, const std::array<double, 3>& asse, const MondoNato& m, double* rapporto = nullptr) const;

    // --- quel che viene da fuori ---
    // Un colpo del Prizrak a terra (bomba, missile, proietto): chi è vicino è attaccato; un pezzo dentro lo scoppio è fuori uso (per distanza e
    // carica: STIMA semplice, i pezzi non hanno ancora la sagoma del nodo 74)
    void colpo_a_terra(double t, double x, double y, double z, double W_kg);
    // Un'antiradar lanciata dal Prizrak in quel punto: chi vede il lancio (o lo sa dalla rete) spegne i radar col ritardo, e li riaccende dopo
    void antiradar_lanciata(double t, double x, double y, double z, bool visto);
    bool radar_spenti_per_arm(double t) const { return t >= t_spegni_ && t < t_riaccendi_; }
    double t_spegni() const { return t_spegni_; }
    double t_riaccendi() const { return t_riaccendi_; }

    std::uint64_t impronta() const;
    std::uint64_t seme() const { return seme_; }
    // 0.92 (regola qualita_092): la qualità di questa parte. I ritardi dello schema e la reazione dei pezzi (da quando tengono il bersaglio al
    // primo colpo) cadono nella parte della loro forbice che la qualità dice; di linea, tutta
    void qualita(const QualitaParte& q) { qualita_ = q, schema_.qualita(q.ritardi); }
    const QualitaParte& qualita() const { return qualita_; }

    // per le prove: un reparto in più, o lo stato di un pezzo
    int aggiungi_pezzo(const std::string& sistema, double x, double y, const std::string& nome, double prua = 0.0);
    void aggiungi_faar(double x, double y);
    // 0.104 (regola sickels_104): un reparto dichiarato dal foglio della missione, dopo quelli dello scenario, con lo stato che il livello gli dà
    // come a quelli (in pace il corto raggio in caserma). Lancia std::runtime_error se il sistema non c'è
    void aggiungi_reparto(const DatiReparto& rep, LivelloNato livello);
    void togli_reparti();   // via i reparti dello scenario, coi loro radar d'allarme: resta solo quel che la prova aggiunge   // un radar d'allarme avanzato lì: avvisa per radio i pezzi entro la sua rete
    PezzoNato& pezzo(int k) { return pezzi_[static_cast<std::size_t>(k)]; }
    // lancia un missile di quel tipo da un punto contro il Prizrak, senza catena: per provare le armi una per una
    int prova_lancio(const std::string& arma, const std::array<double, 3>& pos, const std::array<double, 3>& vel, int pezzo = -1, int caccia = 0, const std::string& chi = "prova");

private:
    void metti_reparto(std::size_t r, LivelloNato livello, const SchieramentoNato* schieramento);   // i pezzi e il radar d'allarme d'un reparto dei dati
    void passo_pezzo(int k, const MondoNato& m);
    bool tiene(PezzoNato& p, const DatiSistema& s, const MondoNato& m, bool* a_vista);
    bool occhi(PezzoNato& p, const MondoNato& m, double beta);
    void lancia(int pezzo, const DatiSistema& s, const MondoNato& m, const Permesso& perm);
    void spara(std::array<double, 3> bocca, std::array<double, 3> vel_bocca, const DatiCannoneNato& c, const MondoNato& m, std::array<double, 2> errore, int quanti, std::uint64_t chi, int fuoco);
    void colpo_palla(const DatiCannoneNato& c, const std::array<double, 3>& vel, const MondoNato& m, int fuoco, std::uint64_t n);
    int nuovo_pezzo(const DatiSistema& s, double x, double y, double prua, const std::string& nome, int reparto, StatoPezzo stato);
    std::string radar_file(const std::string& nome) const;
    void aggiorna_istanza(int k);
    void passo_missili(const MondoNato& m);
    void passo_proietti(const MondoNato& m);
    void esito_scoppio(MissileNato& q, const MondoNato& m);
    void colpo_diretto(const DatiArma& d, const std::array<double, 3>& h, const std::array<double, 3>& vel, const MondoNato& m, int fuoco, std::uint64_t n);
    void danno_prizrak(const ColpiSchegge& c, const Testata* barre, double distanza, const MondoNato& m, int fuoco, std::uint64_t n, const std::string& arma, const std::array<double, 3>& dove);
    bool riferimento(MissileNato& q, const MondoNato& m, Riferimento& rif, const BersaglioRadar& b);
    void porta_uno(MissileNato& q, const MondoNato& m);   // 0.95
    std::array<double, 3> mira(const std::array<double, 3>& da, const std::array<double, 3>& vel_da, const DatiArma& proietto, const MondoNato& m) const;
    double caso(std::uint64_t a, std::uint64_t b) const;   // 0..1

    const Terreno& terreno_;
    std::uint64_t seme_ = 1986;
    std::string radice_;
    DatiNato dati_;
    SchemaNato schema_;
    QualitaParte qualita_;
    const Sagome* sagome_ = nullptr;
    const FirmeIR* firme_ = nullptr;
    const DatiIrst* irst_ = nullptr;
    std::map<std::string, std::unique_ptr<DatiArma>> armi_;
    std::map<std::string, DatiCannoneNato> cannoni_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<PezzoNato> pezzi_;
    std::vector<int> istanza_di_;   // per pezzo: l'indice in istanze_, o −1
    std::vector<Istanza> istanze_;
    std::vector<std::unique_ptr<Radar>> faar_;   // uno per reparto che lo ha
    std::vector<int> faar_reparto_;
    std::vector<double> faar_t_traccia_;
    std::vector<MissileNato> missili_;
    Proietti proietti_;
    std::map<std::string, int> tipo_proietto_;
    std::map<int, std::pair<int, std::string>> di_chi_;   // colpo → (indice in fuoco(), cannone)
    std::vector<EventoNato> eventi_;
    std::vector<FuocoNato> fuoco_;
    std::vector<StatoComponente> stati_prizrak_;
    std::vector<EsitoComponenti> colpi_prizrak_;
    std::map<int, ScorteCaccia> scorte_;
    int prossimo_missile_ = 5000;
    std::uint64_t colpi_ = 0;
    std::uint64_t controlli_canna_ = 0, passi_civile_canna_ = 0;   // 0.100: per misurare il costo, fuori dall'impronta
    double t_ = 0.0, t_spegni_ = 1e18, t_riaccendi_ = -1e18, arm_x_ = 0.0, arm_y_ = 0.0;
    int secondo_ = -1;
    PermessoPezzo permesso_pezzo_;
    PermessoCaccia permesso_caccia_;
};

double uniforme_nato(std::uint64_t seme, std::uint64_t a, std::uint64_t b);   // 0..1 da tre interi

}  // namespace prizrak
