#pragma once
// Il fascicolo del bersaglio e l'identificazione dichiarata (nodo 107, 1.3.0, regola fascicolo_107; docs/05 §5, §12; dossier 40 §4.2, §4.5, §6,
// R18–R22, R27, R29, R30, R32, R33; dossier 18 §4, §5.3, §9.1–9.3, §11.5; decisione C8 dell'utente). Qui i pezzi senza stato del volo, perché si
// provino da soli:
//  - DatiFascicoli: i numeri di data/fascicoli/errori.toml (fonti, errori per tensione, misure) e le classi di classi.toml, coi fogli scritti a
//    mano per le missioni (data/fascicoli/<missione>.toml);
//  - gli errori del fascicolo scelti dal seme (docs/05 §5.3): il mondo del volo non cambia, cambia ciò che il fascicolo dice;
//  - la dichiarazione del pilota e il giudizio del debriefing: giusta, sbagliata, esca presa per vera, vero preso per esca, non confermato;
//  - le regole d'ingaggio del §5.5, SOLO REGISTRATE: con o senza identificazione positiva per il gradino di conflitto.
// Da non confondere col FASCICOLO del debriefing (nodo 96, fascicolo.hpp): quello dice i giorni dopo; questo è il materiale studiato prima.
// Niente di questo entra nell'impronta del volo, e il volo non lo legge.

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "fkp.hpp"

namespace prizrak {

// Gli errori del fascicolo, nell'ordine della tabella di docs/05 §5.3
enum class ErroreFasc : std::uint8_t { mobile_spostato, esca, non_segnato, coordinate, schizzo };
inline constexpr int ERRORI_FASC = 5;
const char* nome_errore_fasc(ErroreFasc e);

// Le colonne della tabella: la guerra limitata e la guerra convenzionale stanno sotto «guerra»
enum class TensioneFasc : std::uint8_t { guerra_fredda, crisi, guerra };
TensioneFasc tensione_fasc(Gradino g);

struct CriterioFasc {
    std::string corto;   // sulla pagina dell'MFD, al più 20 lettere
    std::string testo;   // nel briefing
};

// Le parole d'un fascicolo: dalla classe (classi.toml), sopra le quali un foglio di missione scrive le sue
struct ClasseFascicolo {
    std::string chiave, titolo;
    std::string nome;                     // del bersaglio: «Batteria I-HAWK di Reiterswiesen»; vuoto, il titolo
    std::string reparto, conta, rapporti, fonte_extra;
    bool mobile = false;
    bool sito_fisso = false;              // 1.5.1 (regola correzione_151): il sito resta, si muovono solo i suoi velivoli (un aeroporto)
    double raggio_m = 200.0, lato_m = 480.0;
    std::array<std::string, 3> scala{"un oggetto", "una classe", "il tipo"};   // R20: rilevato, riconosciuto, identificato
    std::string sagoma;                   // il modello del tipo (data/modelli, senza «.toml»)
    std::vector<std::string> sagome_esche;
    std::vector<std::string> esche_note, difese_note;
    std::vector<CriterioFasc> criteri;
    bool a_mano = false;                  // il foglio della missione c'era
    // 1.5.0 (regola ricognizione_109): il foglio d'una missione di ricognizione fissa le fonti e l'errore invece del seme ([fisso]). Il mobile
    // spostato è dove stava al passaggio del satellite rispetto a oggi; lo schizzo dice in parole quel che l'agente ha visto
    struct Fisso {
        bool c_e = false;
        double sat_eta_g = 0.0, sat_qualita_m = 0.0, sat_ora = 0.0, sat_nubi = 0.0, agente_eta_g = 0.0;
        int carta_anno = 0;
        bool spostato = false;
        double spostato_verso = 0.0, spostato_m = 0.0;
        std::string schizzo_nota;
    } fisso;
};

struct DatiFascicoli {
    // le probabilità degli errori per tensione (righe) e genere (colonne), STIMA (docs/05 §5.3)
    std::array<std::array<double, ERRORI_FASC>, 3> p{{{0.20, 0.05, 0.15, 0.10, 0.30}, {0.50, 0.20, 0.25, 0.10, 0.30}, {0.70, 0.30, 0.30, 0.15, 0.40}}};
    std::array<double, 2> coordinate_m{200.0, 500.0}, spostato_m{500.0, 2000.0}, schizzo_m{40.0, 120.0};
    std::array<double, 2> sat_eta_g{3.0, 20.0}, sat_qualita_m{0.5, 2.0}, sat_ora{9.5, 14.0}, sat_nubi{0.0, 0.3};
    double sat_grana = 0.06;
    // 1.5.1 (regola correzione_151): la foto più leggibile, senza passare la risoluzione della fonte
    int sat_punti = 384, sat_punti_grande = 768;
    double sat_grande_m = 600.0, sat_grana_fine = 0.035, sat_terreno = 0.5, sat_bordi_m = 6.0, sat_ombre = 0.8, sat_quantile = 0.004, sat_guadagno = 4.0;
    std::array<double, 2> agente_eta_g{2.0, 10.0};
    std::array<int, 2> carta_edizione{1977, 1983};
    double carta_lato_km = 8.0;
    std::string nome_satellite = "satellite a pellicola «Kobalt»", nome_agente = "schizzo d'agente", nome_carta = "carta topografica 1:50 000";
    std::map<std::string, ClasseFascicolo> classi;

    // La cartella data/fascicoli; senza i file, i valori qui sopra e nessuna classe
    static DatiFascicoli carica(const std::string& cartella);
    // Le parole del fascicolo d'una missione: il foglio data/fascicoli/<missione>.toml sopra la classe che dice (o quella data). Senza l'uno e
    // l'altra, una classe vuota (chiave vuota)
    ClasseFascicolo foglio(const std::string& cartella, const std::string& missione, const std::string& classe) const;
};

// Gli errori estratti per una sortita. Gli spostamenti sono in metri, est e nord
struct ErroriFasc {
    std::array<bool, ERRORI_FASC> c_e{};
    double spostato_dx = 0.0, spostato_dy = 0.0;     // dov'era il mobile al passaggio, rispetto a oggi
    double coordinate_dx = 0.0, coordinate_dy = 0.0; // di quanto sbagliano le coordinate scritte
    double schizzo_dx = 0.0, schizzo_dy = 0.0;       // di quanto lo schizzo sposta l'elemento scelto
    int non_segnato = -1;                            // l'elemento dello schema che il fascicolo non ha
    int schizzo = -1;                                // l'elemento che lo schizzo sbaglia
    int schizzo_quanti = 0;                          // e quanti ne disegna (0: il numero giusto, è sbagliato il posto)
};

// 1.5.1 (regola correzione_151): che cosa può essere arrivato dopo il passaggio del satellite senza che il fascicolo lo sappia (l'errore «non
// segnato»): i mezzi, i generatori su rimorchio, le difese (mobili) e le costruzioni leggere (tende, baracche, shelter, container, reti). Le opere e
// gli edifici no: un satellite non può aver mancato per anni un terrapieno, un bunker o un hangar. Dal nome e dalla categoria del modello
bool costruzione_leggera(const std::string& nome_modello);
bool segnabile_dopo(const std::string& nome_modello, const std::string& categoria, bool difesa);

// Un numero fra 0 e 1 dal seme e da una chiave: le estrazioni del fascicolo, senza toccare nessun generatore del volo
double caso_fasc(std::uint64_t seme, std::uint64_t chiave);
// Gli errori, dalla tabella. `esca_c_e`: nel mondo c'è un'esca dove il fascicolo potrebbe sbagliarsi; `elementi`: le voci dello schema;
// `difese`: gli indici delle voci che sono difese o costruzioni che si possono «non segnare»
ErroriFasc estrai_errori(std::uint64_t seme, TensioneFasc t, const DatiFascicoli& d, bool mobile, bool esca_c_e, int elementi, const std::vector<int>& segnabili);

// Una fonte del materiale di riferimento, con l'età e la qualità (docs/05 §5.1 punto 5)
struct FonteFasc {
    std::string genere;     // «satellite», «carta», «agente», «elint»
    std::string nome;
    double eta_giorni = 0.0, qualita_m = 0.0;
    int anno = 0;           // della carta
    std::string nota;
};

// Una voce dello schema: i pezzi d'un tipo entro il raggio del bersaglio
struct ElementoFasc {
    std::string nome, modello;
    int quanti = 0;
    double lung = 0.0, larg = 0.0, alto = 0.0;
    std::vector<std::array<double, 2>> punti;   // dov'è ogni pezzo, rispetto al centro vero (m, est e nord)
    bool difesa = false;
    bool segnato = true;                        // falso: il fascicolo non lo ha (errore «non segnato»)
    bool assente = false;                       // 1.5.1: al passaggio del satellite non c'era (i velivoli d'un aeroporto): la foto non lo mostra
};

// Un'immagine in grigi o in classi, w × h, con i metri per punto
struct ImmagineFasc {
    int w = 0, h = 0;
    double m_px = 0.0;
    std::uint8_t lo = 0, hi = 15;   // i grigi fra cui sta quasi tutta l'immagine: per stenderla sugli 8 livelli del fosforo
    std::vector<std::uint8_t> p;
    bool fine = false;              // 1.5.1: più fitta di dove si stampa: si stampa facendo la media dei punti, non prendendone uno
    bool vuota() const { return p.empty(); }
    // La media dei grigi nel rettangolo di punti [x0, x1) × [y0, y1), coi bordi tagliati all'immagine; −1 se cade tutto fuori
    double media(double x0, double y0, double x1, double y1) const;
    // Il grigio del punto (x, y) d'una stampa di lw × lh punti dell'immagine intera: la media se è `fine`, se no il punto più vicino (com'era)
    std::uint8_t stampa(int x, int y, int lw, int lh) const;
    std::uint8_t a(int x, int y) const { return p[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)]; }
};

// 1.5.1 (regola correzione_151): la foto del satellite. La scena si disegna più fitta della foto (`fitto` punti per punto, sui due lati), e la
// pellicola la sfoca alla risoluzione dichiarata dalla fonte: due cose più vicine di `qualita_m` restano una macchia, qualunque sia la grandezza
// della stampa. Il conto è tutto qui, senza il volo, perché si provi da solo
struct RipresaSatellite {
    int w = 0, h = 0, fitto = 1;       // la foto, in punti; la scena ne ha w·fitto × h·fitto
    double m_px = 1.0;                 // metri per punto della foto
    double qualita_m = 1.0;            // la risoluzione della fonte (0,5–2 m)
    double terreno = 1.0;              // quanto resta del contrasto fra gli appezzamenti (la mascheratura di stampa); 1: tutto
    double bordi_m = 0.0;              // di quanto si frastagliano i loro margini
    std::uint64_t seme = 0;
    std::vector<float> scena;          // la luminanza col mondo, 0–1
    std::vector<float> suolo;          // e del solo suolo: dove le due sono uguali è campo, dove no è un oggetto, una strada o un'ombra
};
// La luminanza della foto prima di nubi e grana, w × h, fra 0 e 1: il contrasto steso fra i quantili `q` e 1 − q, al più `guadagno_max` volte
std::vector<double> sviluppa_satellite(const RipresaSatellite& r, double q, double guadagno_max);

// Il fascicolo del bersaglio d'una sortita
struct FascicoloBersaglio {
    bool c_e = false;
    std::string missione;
    ClasseFascicolo classe;
    std::string posto;                // il sito della difesa, se lo è
    double x = 0.0, y = 0.0;          // la verità di oggi: il centro del bersaglio nel mondo
    double fx = 0.0, fy = 0.0;        // dove lo dice il fascicolo (coordinate scritte)
    double rx = 0.0, ry = 0.0;        // dove stava al passaggio del satellite (centro della foto)
    double raggio_m = 200.0;
    TensioneFasc tensione = TensioneFasc::guerra_fredda;
    std::uint64_t seme = 0;
    // la luce all'ora d'arrivo (docs/05 §5.1 punto 7; dossier 40 §6.1)
    double arrivo_s = 0.0, arrivo_ora = 0.0, sole_el = 0.0, sole_az = 0.0, luna_el = 0.0, luna_fase = 0.0;
    // il passaggio del satellite
    double pass_ora = 0.0, pass_sole_el = 0.0, pass_sole_az = 0.0, pass_nubi = 0.0;
    int pass_giorno = 0;
    std::vector<FonteFasc> fonti;
    std::vector<ElementoFasc> elementi;
    ErroriFasc errori;
    std::vector<std::array<double, 2>> rotta;   // la rotta del piano, per la carta (m)
    std::vector<std::array<double, 2>> esche;   // le esche vere del mondo vicino al bersaglio (per il giudizio)
    // le immagini, fatte alla preparazione: la foto del satellite (16 grigi), la carta (classi del suolo e curve), le sagome (0/1)
    ImmagineFasc satellite, carta, sagoma_alto, sagoma_lato, esca_alto;
    std::string nome() const { return classe.nome.empty() ? classe.titolo : classe.nome; }
    std::uint64_t impronta() const;   // per le prove: tutto ciò che il fascicolo dice, immagini comprese
};

// --- la dichiarazione e il giudizio ---
enum class Dichiarazione : std::uint8_t { e_lui, esca, non_e_lui };
const char* nome_dichiarazione(Dichiarazione d);
enum class CosaEra : std::uint8_t { il_bersaglio, esca, altro };
const char* nome_cosa_era(CosaEra c);
enum class Verita : std::uint8_t { giusta, sbagliata, esca_per_vera, vero_per_esca, non_confermato };
const char* nome_verita(Verita v);
Verita giudica(Dichiarazione d, CosaEra c);

// Una dichiarazione del pilota: ora, canale, distanza, criteri spuntati; e la verità, che in volo non si dice (C8)
struct DichiarazioneFasc {
    double t = 0.0;
    std::uint64_t passo = 0;
    Dichiarazione d = Dichiarazione::e_lui;
    std::uint32_t criteri = 0;          // bit per criterio spuntato
    int criteri_n = 0, criteri_tutti = 0;
    int canale = 0, campo = 0;          // 0 TV, 1 BL, 2 termico
    bool mira = false;                  // la torretta toccava il terreno: si dichiara ciò che guardava
    double x = 0.0, y = 0.0, distanza_m = 0.0;
    CosaEra cosa = CosaEra::altro;
    Verita verita = Verita::sbagliata;
    LetturaFkp lettura = LetturaFkp::niente;   // fin dove la fisica del nodo 105 lasciava leggere ciò che si guardava
    std::string letto;                  // la classe o il tipo che si poteva leggere
    int fkp_prima = 0;                  // quanti fotogrammi ФКП c'erano già
};
// Il fotogramma ФКП più vicino nel tempo a una dichiarazione (indice), o −1
int fotogramma_vicino(const std::vector<FotogrammaFkp>& f, double t);

// Un colpo partito e le regole d'ingaggio del §5.5: registrato e basta
struct ColpoRoe {
    double t = 0.0;
    std::string arma;
    Gradino gradino = Gradino::guerra_fredda;
    bool identificazione = false;       // positiva per il gradino
    bool assistenza = false;            // il nome automatico aveva dato il nome al punto agganciato
    std::string perche;
};
// Che cosa dice il §5.5 per un colpo: con identificazione positiva o no, e perché. `dichiarato`: una dichiarazione «è lui» prima del colpo;
// `criteri_tutti`: con tutti i criteri spuntati; `fotogramma`: almeno un fotogramma ФКП prima del colpo
bool identificazione_positiva(Gradino g, bool dichiarato, bool criteri_tutti, bool fotogramma, std::string& perche);

}  // namespace prizrak
