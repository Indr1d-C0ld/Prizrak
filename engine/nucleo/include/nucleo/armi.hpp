#pragma once
// Armi (nodo 5, motore comune dal nodo 73): tutto ciò che cade o si spara come punto materiale a 3 gradi di libertà
// (dossier 06 §7, 29 §2; data/armi, formato in data/armi/FORMATO.md; formule in tools/armi/README.md). Cinque tipi con
// parametri comuni: bomba libera, frenata (paracadute o freno che si apre nel tempo), bomba guidata, missile, proietto.
// Resistenza dal Cd per Mach sull'aria vera, spinta a fasi, guida in navigazione proporzionale con limite di g: semiattiva
// (serve l'illuminatore sul bersaglio), laser (serve la macchia nel cono del cercatore) o a comando; tv e antiradar dal nodo 77,
// col riferimento del cercatore; dal nodo 81 anche ir, allo stesso modo. Le altre si leggono e si controllano, ma non guidano.
// Due integrazioni: quella della 0.72 (Eulero semi-implicito a 1/240 s, ISA, niente vento, impatto col solo terreno),
// tenuta bit per bit per i nastri di prima; quella della 0.73 (RK4 a 1/120 s, aria e vento del meteo, impatto su suolo,
// acqua, tetti e pareti, penetrazione di Young, spolette a impatto, ritardo, prossimità e quota). Vulnerabilità a tabelle
// (data/danni). Deterministico: il solo caso è il paracadute che non si apre, dal seme dell'ordigno.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/volo.hpp"   // Tabella1D, Aria

namespace prizrak {

class Terreno;

enum class TipoArma : std::uint8_t { missile, bomba_guidata, bomba, frenata, proietto };
// sar, laser e comando guidano; dal nodo 77 anche tv e antiradar, col riferimento che dà chi le lancia (il punto agganciato dal cercatore
// TV, il radar sentito o la sua memoria). Le altre si leggono soltanto (nodi 78–81)
enum class TipoGuida : std::uint8_t { nessuna, sar, laser, comando, ir, tv, antiradar, banderuola, comando_vista, comando_sar };
inline bool guida_attiva(TipoGuida g) { return g == TipoGuida::sar || g == TipoGuida::laser || g == TipoGuida::comando; }
// nodo 77: guidano solo col riferimento. Dal nodo 81 anche `ir`: il riferimento è il bersaglio che il cercatore tiene, e lo dà chi lancia
// (app/aria_aria.*); senza, il missile va dritto. Restano solo lette, senza comportamento: banderuola, comando_vista, comando_sar, [[stadi]]
inline bool guida_cercatore(TipoGuida g) { return g == TipoGuida::tv || g == TipoGuida::antiradar || g == TipoGuida::ir; }
// nodo 82: le guide a comando sulla linea di vista. Guidano con la stessa navigazione proporzionale, sul riferimento che dà chi punta (l'operatore
// con l'ottica o il FLIR per `comando_vista`, il radar d'inseguimento per `comando_sar`): se chi punta perde il bersaglio il riferimento non vale
// più e il missile va dritto, cioè è perso. Una linea di vista semplice, al livello di gioco (docs/07 §2). Resta solo letta la banderuola; gli
// [[stadi]] restano letti, e chi ha un booster che si stacca parte con `v_lancio_m_s`
inline bool guida_linea(TipoGuida g) { return g == TipoGuida::comando_vista || g == TipoGuida::comando_sar; }
enum class TipoSpoletta : std::uint8_t { impatto, ritardo, prossimita, quota };

struct DatiArma {
    std::string nome;
    TipoArma tipo = TipoArma::missile;
    // identità e ingombro (dossier 29 §2): letti e controllati; li usano il carico e le baie (nodo 75)
    std::string famiglia, data_servizio, lanciatore, per_baia;
    std::string fuori_dal_carico;   // non vuoto: l'arma c'è nei dati ma la schermata del carico non la offre; dentro, il perché (0.77: la Kh-29L)
    int anno_servizio = 0;     // dalla data, per la regola delle date vere; 0: non detta
    double apertura = 0.0;     // m, alette o ali
    bool ripiegabile = false;
    int attacchi_mm = 0;
    double massa = 600.0, massa_vuota = 450.0, diametro = 0.37, lunghezza = 5.0;
    Tabella1D cd;   // per Mach
    Tabella1D cd_076;   // il Cd fino alla 0.76 (`cd_prima_della_077`), se il nodo 77 lo ha tarato: vuota se non è cambiato. Per il getto dei nastri di prima
    double cd_motore_acceso = 0.0;   // si somma al Cd finché il motore spinge (di solito negativo: niente scia di fondo)
    struct Fase {
        double durata = 0.0, spinta = 0.0;
    };
    std::vector<Fase> fasi;
    double ritardo_accensione = 0.0;   // s dopo lo sgancio: i missili espulsi si accendono sotto l'aereo
    // il freno delle bombe frenate: paracadute o alette, che si apre fra apertura e apertura + piena
    struct Frenata {
        bool presente = false;
        std::string tipo = "paracadute";   // paracadute, freno
        double area = 0.0, cd = 0.0, apertura = 0.0, piena = 0.0, leader = 0.0, p_mancata = 0.0;
    };
    Frenata frenata;
    TipoGuida guida = TipoGuida::nessuna;
    double navigazione = 4.0, g_max = 20.0, cono = 45.0, ritardo = 0.5;
    double finezza_max = 0.0;   // portanza su resistenza massima: la portanza costa resistenza indotta; 0: niente, come prima
    double portata_min = 0.0, portata_max = 40000.0, quota_min = 0.0, quota_max = 20000.0, tempo_max = 80.0;
    // le voci di guida nuove (dossier 29 §2, 30 §10.2, 32 §10): solo lette e controllate
    std::string aggancio, emette, illuminatore, operatore;
    // nodo 82 (dossier 30 §10.2): l'aspetto da cui il cercatore infrarosso aggancia («ogni» o «coda»), il fumo del motore per chi guarda il
    // missile arrivare («visibile» o «ridotto»), e che cosa lo ingannerebbe (bengala, chaff, disturbo…): quest'ultimo è solo un dato per il nodo 83
    std::string aspetto, fumo;
    std::vector<std::string> inganno;
    double avvio = 0.0;      // s: il cercatore che si raffredda e il giroscopio che parte, prima di poter agganciare (Stinger)
    double v_lancio = 0.0;   // m/s che dà il lanciatore: la rotaia, il tubo, o il booster che si stacca (Nike Hercules). 0: lo decide chi lancia
    double distanza_aggancio = 0.0, luce_min_lux = 0.0, inseguimento = 0.0, memoria = 0.0;
    struct Stadio {
        double massa = 0.0, separa = 0.0;
    };
    std::vector<Stadio> stadi;
    // La finestra di sgancio (bombe guidate): per tempo di caduta senza guida, quanto si può sganciare prima del punto balistico (corto,
    // negativo) o dopo (lungo) e di lato, in metri dell'indice di sgancio. Misurata con sganci veri; senza laser, ± balistico
    struct Finestra {
        Tabella1D corto, lungo, laterale;
        double balistico = 0.0;
        double velocita = 0.0;   // m/s al suolo della misura: più piano la bomba arriva meno lontano; 0: non conta
        struct Limiti {
            double corto, lungo, laterale;
        };
        Limiti limiti(double caduta, double v_suolo) const;
    };
    Finestra finestra;
    std::string testata = "frammentazione", spoletta = "prossimita";
    double esplosivo = 30.0, raggio_spoletta = 15.0;   // esplosivo: TNT equivalente per lo scoppio (dossier 16 §2.2)
    double massa_testata = 0.0, esplosivo_vero = 0.0, involucro = 0.0;   // kg, per il nodo 74; 0: non detto
    // dal nodo 74 (nucleo/testate.hpp): RE dell'esplosivo, √(2E) di Gurney in km/s, parete dell'involucro in mm. 0: dalla regola del nodo
    double re = 0.0, gurney_km_s = 0.0, parete_mm = 0.0;
    // la spoletta del motore comune: dalla sezione [spoletta], o dalla vecchia [testata] se manca
    struct Spoletta {
        TipoSpoletta tipo = TipoSpoletta::impatto;
        double ritardo = 0.0, armamento_s = 0.0, armamento_m = 0.0, autodistruzione = 0.0, raggio = 0.0, quota = 0.0;
        std::vector<std::string> modi;
    };
    Spoletta sp;
    double naso = 0.8;   // coefficiente d'ogiva N di Young (dossier 16 §2.9): 0,8 è un'ogiva di 2 calibri
    // i proietti
    double v0 = 0.0, tracciante = 0.0;   // m/s alla bocca, senza la velocità dell'aereo; s di tracciante

    // `prima_della_073`: i valori della sezione [prima_della_073], quelli con cui l'arma volava alla 0.72 (per i nastri di prima)
    static DatiArma carica(const std::string& percorso, bool prima_della_073 = false);   // lancia std::runtime_error
};

// Un file di data/armi che descrive un cannone (`tipo = "cannone"`, nodo 79: gsh301.toml) e non un'arma del formato comune: chi scorre la
// cartella lo salta. Lancia std::runtime_error se il file non si legge
bool file_di_cannone(const std::string& percorso);

// La sovrappressione incidente di uno scoppio emisferico al suolo, in kPa, a R metri da W kg di TNT: Kingery-Bulmash nella forma di Swisdak (dossier 16 §2.4). Vicino resta al valore di Z = 0,2
double sovrappressione_kpa(double W_kg, double R_m);

// Probabilità di distruzione e di danno contro una testata, per distanza (data/danni)
struct Vulnerabilita {
    std::string testata;
    Tabella1D p_distruzione, p_danno;
};
// Un file di vulnerabilità: per il Prizrak le tabelle stanno alla radice; per un sito, una sezione per ruolo
struct TabelleDanni {
    std::vector<std::pair<std::string, std::vector<Vulnerabilita>>> per_ruolo;   // ruolo "" = il file intero
    static TabelleDanni carica(const std::string& percorso);
    const Vulnerabilita* contro(const std::string& ruolo, const std::string& testata) const;
};

// inerte: arriva prima che la spoletta sia armata; autodistrutto: la spoletta a tempo, in aria
enum class EsitoOrdigno : std::uint8_t { in_volo, esploso_prossimita, esploso_impatto, perso, inerte, autodistrutto };
// Che cosa ha toccato per primo
enum class Superficie : std::uint8_t { nessuna, suolo, acqua, tetto, parete };

// Un missile o una bomba in volo
struct Ordigno {
    const DatiArma* d = nullptr;
    int id = 0, bersaglio = -1;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
    double t = 0.0, massa = 0.0;
    EsitoOrdigno esito = EsitoOrdigno::in_volo;
    bool guidato = false;              // il cercatore vede quello che deve vedere in questo passo
    double distanza_minima = 1e18;     // dal bersaglio (missili)
    double ex = 0, ey = 0, ez = 0;     // dove è esploso
    // dalla 0.73
    std::uint64_t seme = 0;            // per il freno che non si apre
    double percorso = 0.0;             // m dallo sgancio: l'armamento dei proietti
    bool fermo = false;                // ha toccato e aspetta la spoletta a ritardo: è già al punto dello scoppio
    double t_scoppio = 0.0;
    Superficie superficie = Superficie::nessuna;
    double profondita = 0.0;           // m sotto la superficie toccata, allo scoppio: 0 in superficie
    double v_impatto = 0.0;            // m/s al primo contatto
    bool dentro = false;               // ha passato un tetto o una parete: scoppia dentro il corpo
};

// Ciò che il cercatore vede in un passo: il punto da inseguire (bersaglio o macchia laser) con la sua velocità
struct Riferimento {
    bool valido = false;                 // illuminatore acceso sul bersaglio, o macchia laser accesa
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
};

// L'aria in cui volano le armi (0.73): la temperatura per quota sul mare (la pressione resta quella dell'ISA) e il vento
// medio per altezza sul suolo, dal meteo della missione. Tabelle vuote: ISA e aria ferma
struct Ambiente {
    Tabella1D temperatura;             // K per quota sul mare
    Tabella1D vento_est, vento_nord;   // m/s verso est e verso nord, per altezza sul suolo
    Aria aria(double z) const;
    void vento(double h_suolo, double& e, double& n) const;
};

// Un corpo del mondo toccato sul segmento a → b: la frazione del segmento, il punto, la faccia e lo strato da passare
struct Urto {
    double f = 1.0, x = 0, y = 0, z = 0;
    Superficie superficie = Superficie::tetto;
    double spessore = 0.2, s_young = 1.5;   // m, e penetrabilità di Young dello strato
    double pavimento = 0.0;                 // la quota del suolo dentro il corpo
};
class Ostacoli {
public:
    virtual ~Ostacoli() = default;
    virtual bool primo(const std::array<double, 3>& a, const std::array<double, 3>& b, Urto& u) const = 0;
};

// Dove si vola con il motore della 0.73
struct Ambito {
    const Terreno* terreno = nullptr;
    const Ambiente* ambiente = nullptr;   // nullptr: ISA e aria ferma
    const Ostacoli* ostacoli = nullptr;   // nullptr: solo il terreno
    double sottopasso = 1.0 / 120.0;
};

// Penetrabilità di Young del suolo per tipo di cella (dossier 16 §2.9), STIMA [B] dentro i campi pubblicati
double s_young_suolo(int tipo_suolo);
// Lunghezza del percorso di Young (dossier 16 §2.9), m: massa, sezione, velocità d'impatto, S, N
double young_percorso(double massa_kg, double area_m2, double v_m_s, double s, double naso);

class Balistica {
public:
    // 0.72: avanza di dt in sotto-passi da 1/240 s, Eulero semi-implicito, ISA, impatto sul terreno. `bersaglio` serve per la
    // spoletta di prossimità (missili); `rif` per la guida (il bersaglio stesso per la semiattiva, la macchia laser per la KAB).
    // `sottopasso`: 0 quello del volo vero; più largo, per le previsioni
    static void avanza(Ordigno& o, double dt, const Riferimento& rif, const Riferimento& bersaglio, const Terreno& terreno, double sottopasso = 0.0);
    // 0.73: RK4 a sotto-passi di `ambito.sottopasso`, aria e vento dell'ambiente, impatto su suolo, acqua e corpi, spolette
    static void avanza(Ordigno& o, double dt, const Riferimento& rif, const Riferimento& bersaglio, const Ambito& ambito);
    // Punto d'impatto di una bomba lasciata cadere senza guida da questo stato (per l'indice di sgancio). 0.72 e 0.73
    static std::array<double, 3> impatto_balistico(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel,
                                                   const Terreno& terreno, double* tempo = nullptr);
    static std::array<double, 3> impatto_balistico(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel,
                                                   const Ambito& ambito, double* tempo = nullptr);
};

// Un colpo di proietto arrivato: dove, su che cosa, con che velocità, e quando scoppia (ritardo della spoletta)
struct ColpoProietto {
    int id = 0, dati = 0;
    EsitoOrdigno esito = EsitoOrdigno::esploso_impatto;
    Superficie superficie = Superficie::nessuna;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
    double t = 0.0;            // s dallo sparo, allo scoppio
    double profondita = 0.0;
    bool dentro = false;
};

// I proietti in volo, per raffiche di centinaia di colpi: un vettore compatto in ordine di sparo, che resta in quell'ordine
// quando i colpi arrivati se ne vanno. Solo resistenza e gravità, sull'aria e col vento dell'ambito
class Proietti {
public:
    // i dati restano di chi li possiede: il contenitore tiene il puntatore
    int tipo(const DatiArma* d);
    // spara un colpo del tipo `tipo` con quella velocità (bocca più aereo, già sommate); restituisce il suo numero
    int spara(int tipo, std::array<double, 3> pos, std::array<double, 3> vel);
    // avanza tutti di dt; i colpi arrivati (o autodistrutti, o persi) vanno in `arrivati`, nell'ordine del contenitore
    void avanza(double dt, const Ambito& ambito, std::vector<ColpoProietto>& arrivati);
    std::size_t in_volo() const { return colpi_.size(); }
    // toglie quel colpo (ha toccato qualcosa che il contenitore non conosce: un mezzo, un aereo); gli altri restano in ordine. Falso se non c'è
    bool togli(int id);
    void svuota() { colpi_.clear(); }
    struct Colpo {
        double x, y, z, vx, vy, vz, t, percorso;
        int id;
        std::uint16_t tipo;
    };
    const std::vector<Colpo>& colpi() const { return colpi_; }

private:
    std::vector<const DatiArma*> tipi_;
    std::vector<Colpo> colpi_;
    int prossimo_ = 1;
};

}  // namespace prizrak
