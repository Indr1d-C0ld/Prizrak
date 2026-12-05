#pragma once
// Il traffico aereo del teatro (nodo 48; dossier 23 §1–§2, progetto docs/06_progetto_mondo_vivo.md §3.1 e §3.2): ogni aereo vola perché ha un orario.
// Il calendario di un giorno nasce da seme e data, tutto insieme: code fisse, rotazioni coerenti, scali, ritardi che si propagano. Un volo sul piano non ha stato:
// dove sta si calcola dall'ora, così chi è lontano non costa niente, e quando ci arrivi è dov'è. Per ora non entra nella simulazione: radar e collisioni vengono col nodo 49.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace prizrak {

class Terreno;

enum class GenereVolo : std::uint8_t { linea, charter, cargo, posta, trasferimento, generale, militare };

struct TipoAereo {
    std::string id, modello;
    double tas_ms = 0, livello_min_m = 0, livello_max_m = 0, salita_ms = 0, discesa_ms = 0, vat_ms = 0, scalo_s = 0, sigma_m2 = 10.0;
    bool modo_c = true;   // il transponder dà la quota; i piccoli spesso no
    bool risponde_est = false;   // anche agli interrogatori sovietici: i tipi dell'est
    double massa_kg = 50000.0, apertura_m = 30.0;   // per la scia e per l'urto
    bool elicottero = false;
};

struct BaseMilitare {
    std::string id, nome;
    double x = 0, y = 0, z = 0, pista_deg = 0;
    bool patto = false;
    // 0.84.2: dove sta e com'è orientata la pista disegnata nel mondo, se i dati di prima dicevano altro (Köthen: 900 m e 20° di differenza
    // dai luoghi). Vale solo quando chi vola lo chiede (regola segnali_0842): CalendarioAereo::correggi_basi
    bool ha_corretta = false, corretta = false;
    double x_c = 0, y_c = 0, z_c = 0, pista_c = 0, x_0 = 0, y_0 = 0, z_0 = 0, pista_0 = 0;
};

struct AeroportoRete {
    std::string id, nome;
    double x = 0, y = 0, z = 0, pista_deg = 0;
    bool lontano = false;   // fuori dal teatro
    bool fissato = false;   // non un aeroporto: l'ingresso di chi viene da lontano, già in quota
    bool noto_est = false;  // chi ci va vola sopra la RDT, e il piano passa di là
    bool grande = false;    // rullaggi lunghi, pile d'attesa
    double pista_m = 3000.0, corsa_m = 1200.0;   // la corsa di decollo e d'atterraggio, dentro la pista
    std::vector<int> alternati;
};

struct RadarCivile {
    std::string nome, file, centro;
    std::string interrogatore;    // 0.101.1 (regola radar_01011): quello della stazione, «sovietico» o «icao», al posto di quello del tipo; vuoto: del tipo
    double x = 0, y = 0, z = 0;   // z: il suolo
};

struct PuntoNominato {
    std::string nome;
    double x = 0, y = 0;
};

struct CentroRete {
    std::string nome;
    bool militare = false, est = false;
};

struct PosaVolo {
    double x = 0, y = 0, z = 0, prua = 0, beccheggio = 0, rollio = 0, velocita = 0, vz = 0;
    bool a_terra = false, faro = false;   // il faro d'atterraggio: sotto i 10 000 piedi
};

enum class Imprevisto : std::uint8_t { niente, guasto_a_terra, riattaccata, rientro, motore, medico, uccello, radio_persa, nebbia };
const char* nome_imprevisto(Imprevisto i);

struct VoloCalendario {
    std::string nominativo;     // «CLIPPER 630»
    int coda = 0, tipo = 0, da = 0, a = 0;
    int codice_ssr = -1;        // quello che risponde al radar secondario, il numero in ottale come si legge
    bool transponder_guasto = false, noto_est = false;
    bool patto = false;         // del Patto: all'interrogatore occidentale non risponde
    int base = -1;              // militare: la sua base
    std::string missione;       // militare: il compito
    std::string radio;          // militare: su che frequenza parla. «zona»: col controllo del settore; vuoto: silenzio radio (§3.3)
    GenereVolo genere = GenereVolo::linea;
    double t_partenza = 0, t_arrivo = 0;   // secondi dall'inizio del giorno chiesto: negativi ieri, oltre 86400 domani
    double ritardo_s = 0;
    bool decolla = true, atterra = true;   // no se viene o va oltre il bordo, già in quota
    int terra_testa = 0, terra_coda = 0;   // quanti tratti a terra all'inizio (rullaggio, attesa, corsa) e alla fine (corsa, rullaggio)
    double t_stacco = 0, t_contatto = 0;   // quando lascia la pista, e quando la tocca
    double t_al_punto = 0, t_via = 0;      // quando arriva al punto d'attesa, e quando entra in pista
    double t_colpito = -1.0;               // colpito: da lì cade
    double attesa_s = 0;                   // in pila, sopra la destinazione
    double fermo_fino = 0;                 // resta al parcheggio fino al volo dopo
    Imprevisto imprevisto = Imprevisto::niente;
    double t_imprevisto = 0;
    double t_riattacca = 0;                // dove ha riattaccato; 0 se non l'ha fatto
    double t_sul_bersaglio = -1.0;         // 0.98: un attacco (pacchetto, ondata): quando è sull'ultimo punto della sua via; da lì rientra. −1 gli altri
    bool colpito = false;                  // c'è stato un urto o un missile: cade, e al suolo finisce
    int codice_a(double t) const;          // chi ha un'emergenza mette 7700; radio persa 7600 se è una vera avaria
    bool oggi = true;   // del giorno chiesto, e non la coda di ieri o l'inizio di domani
    struct Punto {
        double t, x, y, z;
    };
    std::vector<Punto> punti;   // in ordine di tempo: si interpola fra loro
    bool attivo(double t) const { return t >= t_partenza && t < t_arrivo; }
    PosaVolo posa(double t) const;
    PosaVolo posa_liscia(double t) const;   // per il disegno: gli angoli delle aerovie diventano virate
    using Suolo = std::function<double(double, double)>;
    void cade(double t, const Suolo& suolo);   // da quell'istante è un relitto: rallenta, si avvita e scende fino al suolo. Dossier 23 §6.12, STIMA
    std::size_t indice_finale() const { return punti.size() - 2 - static_cast<std::size_t>(terra_coda); }   // dove comincia il finale, se atterra
    // Un controllore lo sposta: vira di quei gradi per quel tempo, poi torna sul piano e arriva più tardi. Falso se è troppo tardi per farlo
    bool devia(double t, double gradi, double durata_s);
    double attendi(double z_pila, double durata_s, double velocita);   // pila d'attesa, sulla discesa: quanto ci ha messo davvero
    bool riattacca(double t_g, double vf);   // sotto i minimi o la pista occupata: risale, fa il giro e riprova
    bool cambia_livello(double da_z, double a_z);   // falso se la salita diventerebbe da caccia: tratta troppo corta
    double livello() const;                  // la quota di crociera
    bool passa_entro(double x, double y, double raggio, double t0, double t1) const;   // sul tratto volato fra quei due istanti
};

// Il confine interno da solo, dalla [confine] di rete.toml (0.73.1): da che parte sta un punto, e quanto è lontano dalla linea. Serve anche
// quando il calendario non c'è (guerra aperta, traffico spento). La chiusura verso est è quella di CalendarioAereo::a_est
struct ConfineInterno {
    std::vector<std::array<double, 2>> linea, poligono_est;
    static ConfineInterno carica(const std::string& file, const Terreno& terreno);   // lancia std::runtime_error; senza [confine], vuoto
    bool a_est(double x, double y) const;
    double distanza(double x, double y) const;   // dalla linea, metri; senza linea, infinita
};

// Gli eventi di teatro che cambiano il calendario d'un giorno (nodo 88, regola eventi_088; app/eventi_teatro.hpp): il reparto di copertura
// della Sosna coi suoi turni (P20) e l'alba dell'allarme generale (P13). Di serie niente: il calendario è quello di prima, volo per volo
struct EventiCalendario {
    bool copertura = false;
    bool allarme_generale = false;
    double allarme_ora_s = 0.0;   // secondi dalla mezzanotte del giorno chiesto
    // 0.89 (regola firma_089; P18): l'aereo leggero smarrito e i due elicotteri di Nohra che lo portano a terra. L'ora è quella in cui passa
    // il confine, in secondi dalla mezzanotte del giorno chiesto; lat e lon dove lo passa; u sceglie il suo vagare
    bool smarrito = false;
    double smarrito_ora_s = 0.0, smarrito_lat = 0.0, smarrito_lon = 0.0, smarrito_u = 0.5;
    double smarrito_decollo_s = 600.0, smarrito_quota_m = 900.0;
    // 0.90 (regola rifornimento_090; docs/11 §4): un foglio che dichiara un rifornimento. L'ora dell'incontro in secondi dalla mezzanotte del
    // giorno chiesto; quota e velocità indicata della cisterna (0: quelle di [rifornimento] in militari.toml)
    bool rifornimento = false;
    double rif_ora_s = 0.0, rif_quota_m = 0.0, rif_kmh = 0.0;
    // 0.91 (regola rifornimento_091; docs/11 §4.5, §7.4): la cisterna che non parte (nessun volo), che rientra a Brand a quella frazione della
    // trasferta, la finestra d'attesa (0: quella di militari.toml; la variante di guerra la porta a 10 minuti), le luci (0 tutte, 1 minime: il
    // contenitore e il fanale di coda, 2 spente salvo il contenitore: la variante di guerra). Di serie: la cisterna della 0.90.1
    bool rif_non_parte = false;
    double rif_rientra = -1.0;
    double rif_finestra_s = 0.0;
    int rif_luci = 0;
    // 0.93 (regola zona_093; docs/10 §4.3): il cielo civile del gradino. −1 come prima (guerra fredda, guerra convenzionale, regola spenta);
    // 1 crisi; 2 guerra limitata, con la zona delle operazioni nel piano locale (vuota: il gradino senza zona)
    int cielo = -1;
    std::vector<std::array<double, 2>> zona;
    // 0.96 (regola fascicolo_096; docs/10 §4.6 T11 e T13): i voli che un foglio dichiara, inventati e detti tali (un trasporto del comando, l'aereo
    // d'una persona importante). Si aggiungono dopo tutti gli altri, come l'aereo smarrito: quelli di sempre non cambiano. Vuoto: niente
    struct VoloDichiarato {
        std::string nominativo, tipo = "AN26", missione = "DICHIARATO";
        bool patto = true;
        double ora_s = 0.0;                          // quando è al primo punto, in secondi dalla mezzanotte del giorno chiesto
        double quota_m = 3000.0;                     // sul mare, in crociera
        std::vector<std::array<double, 2>> via;      // lat, lon: già in quota al primo, poi dritto da un punto all'altro
        std::string atterra;                         // l'id della base dove atterra dopo l'ultimo punto; vuoto: all'ultimo punto esce dal cielo
        bool operator==(const VoloDichiarato&) const = default;
    };
    std::vector<VoloDichiarato> dichiarati;
    // 0.97 (regola avversario_097; docs/10 §3.5): l'attività dell'avversario per gradino. −1 come prima (regola spenta, guerra fredda, guerre);
    // 1 crisi: le missioni d'evento «crisi» di militari.toml (pattuglie, rinforzi, ricognizione più fitta, pattuglie del Patto lungo il confine),
    // dopo tutti gli altri voli e con una serie loro, e meno addestramento NATO (una parte delle formazioni resta a terra, senza toccare le altre)
    // 0.98 (regola avversario_098; docs/10 §3.5): 2 guerra limitata, le missioni d'evento «guerra_limitata» dopo tutti gli altri voli e con la loro
    // serie, solo quelle la cui via sta dentro la zona; 3 guerra convenzionale col teatro già in guerra aperta: il cielo di pace è chiuso (come
    // sempre dalla 0.55) e si generano solo le missioni d'evento «guerra», con la loro serie
    // 0.101 (regola fronte_101): 4 come 3, ma le missioni che hanno `basi_101` e `quota_m_101` (i Mi-8PPA) partono da lì e volano a quella quota.
    // Stesse estrazioni, stesse code: gli altri voli di guerra non cambiano d'un numero
    int avversario = -1;
    bool operator==(const EventiCalendario&) const = default;
};

class CalendarioAereo {
public:
    static CalendarioAereo carica(const std::string& file, const Terreno& terreno);   // lancia std::runtime_error
    // Il giorno: dell'anno, come per il Sole: 1 è il 1° gennaio 1986, un mercoledì. Scala: la regola del traffico.
    // Ci sono anche la coda di ieri e l'inizio di domani: gli aerei restano gli stessi a cavallo della mezzanotte
    // Imprevisti: moltiplica i tassi del dossier. Sotto i minimi: se in quell'aeroporto, in quell'istante, non si atterra
    using SottoMinimi = std::function<bool(int, double)>;
    // Militari: la regola dei voli militari (data/traffico_aereo/militari.toml, dossier 23 §3): 0 nessuno
    void genera(int giorno_anno, std::uint64_t seme, double scala = 1.0, double imprevisti = 1.0, const SottoMinimi& sotto_minimi = {}, double militari = 0.0);
    double imprevisti() const { return imprevisti_x_; }
    double militari() const { return militari_x_; }
    void rifai() { genera(giorno_, seme_, scala_, imprevisti_x_, sotto_minimi_, militari_x_); }
    const std::vector<BaseMilitare>& basi() const { return basi_; }
    // --- nodo 88 ---
    // Gli eventi del giorno: valgono dalla prossima `genera`. I voli che ne nascono si aggiungono in coda a quelli di sempre (con le code
    // dopo le loro), così i voli di sempre restano gli stessi anche a eventi accesi
    void eventi(const EventiCalendario& e) { eventi_ = e; }
    const EventiCalendario& eventi() const { return eventi_; }
    // 0.89: i voli dell'aereo smarrito (l'aereo e i due elicotteri), come code; −1 se oggi non c'è. Quando passa il confine, quando decollano gli
    // elicotteri, quando lo raggiungono, e quando sono tutti a terra a Nohra: secondi dalla mezzanotte del giorno chiesto, −1 se non c'è
    const std::array<int, 3>& code_smarrito() const { return code_smarrito_; }
    struct TempiSmarrito {
        double confine = -1.0, decollo = -1.0, incontro = -1.0, a_terra = -1.0;
    };
    const TempiSmarrito& tempi_smarrito() const { return tempi_smarrito_; }
    // 0.96: le code dei voli dichiarati dal foglio, nell'ordine di EventiCalendario::dichiarati; −1 se non c'è (un tipo o una base che mancano)
    const std::vector<int>& code_dichiarati() const { return code_dichiarati_; }
    // --- 0.90: la cisterna del rifornimento in volo (docs/11 §3, §4) ---
    struct DatiRifornimento {
        bool ci_sono = false;   // [rifornimento] in militari.toml
        std::string base = "BRAND", tipo = "SU24M_UPAZ", nominativo = "548";
        double lat0 = 50.85, lat1 = 51.25, lon0 = 11.95, lon1 = 12.30;
        double c_lon_ovest = 12.05, c_lon_est = 12.20, c_lat_sud = 50.91, c_lat_nord = 51.19;
        double ingresso_lat = 51.05, ingresso_lon = 12.55;
        double quota_m = 4000.0, velocita_kmh = 550.0, trasferta_m = 6000.0, finestra_s = 1200.0;
        double riserva_bassa_m = 2000.0, riserva_alta_m = 6000.0, riserva_margine_s = 900.0, pavimento_m = 2000.0;
        // la zona in metri del teatro
        double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    };
    const DatiRifornimento& dati_rifornimento() const { return rif_; }
    // La coda della cisterna di oggi, −1 se non c'è; quando arriva al circuito (l'ora dell'incontro) e quando lo lascia, in secondi dalla
    // mezzanotte del giorno chiesto; quota e velocità vera del circuito
    struct TempiCisterna {
        int coda = -1;
        double incontro = -1.0, fine = -1.0, quota_m = 0.0, tas_ms = 0.0;
        double riserva0 = -1.0, riserva1 = -1.0;   // la zona riservata, dalle alle
        int spostati = 0;                          // i voli militari spostati di quota dalla zona riservata
        // 0.91: quando decolla da Brand (o quando sarebbe decollata, se non parte), quando ha il guasto che la fa rientrare (−1: nessuno), le luci
        double decollo = -1.0, guasto = -1.0;
        bool non_parte = false;
        int luci = 0;
    };
    const TempiCisterna& cisterna() const { return cisterna_; }
    // --- 0.93: il cielo civile per gradino (docs/10 §4.3; data/traffico_aereo/cielo_gradini.toml, PROPOSTA DI GIOCO) ---
    struct DatiCielo {
        bool ci_sono = false;   // il file c'è
        // crisi: le aerovie a ridosso del confine. Chi ci passa più basso di quota_min_m entro confine_km dalla linea sale a quota_min_m, se il
        // tipo ci arriva e la salita resta da linea; se no resta a terra. Charter e aviazione generale: una parte resta a terra
        double crisi_confine_km = 30.0, crisi_quota_min_m = 7470.0, crisi_charter = 0.3, crisi_generale = 0.75;
        // guerra limitata: chi passa dentro la zona (più un margine) resta a terra, corridoi di Berlino compresi; charter e aviazione generale
        // a terra; della linea, del cargo e della posta occidentali fuori dalla zona vola una parte
        double limitata_margine_km = 10.0, limitata_resta = 0.35;
    };
    const DatiCielo& dati_cielo() const { return cielo_; }
    // Che cosa ha fatto il gradino al cielo dell'ultima `genera`: voli rimasti a terra (in tutto, e perché passavano dalla zona), voli alzati
    struct EffettoCielo {
        int a_terra = 0, zona = 0, alzati = 0, corridoi = 0, confine = 0;   // confine: in crisi, le aerovie basse vicino al confine chiuse
    };
    const EffettoCielo& effetto_cielo() const { return effetto_cielo_; }
    // --- 0.97: l'avversario in crisi (data/traffico_aereo/militari.toml [avversario_097], STIMA) ---
    struct DatiAvversario097 {
        double addestramento_resta = 0.5;              // delle formazioni d'addestramento NATO, in crisi ne vola questa parte
        std::vector<std::string> addestramento;        // quali missioni sono addestramento
    };
    const DatiAvversario097& dati_avversario() const { return avv_; }
    struct EffettoAvversario {
        int nuovi = 0, a_terra = 0;   // i voli delle missioni di crisi; i voli d'addestramento rimasti a terra
        int guerra = 0;               // 0.98: i voli delle missioni di guerra
    };
    const EffettoAvversario& effetto_avversario() const { return effetto_avv_; }
    int indice_cisterna() const;   // in voli(), −1 se oggi non c'è
    // Dentro la zona riservata adesso? Il riquadro, la fascia di quota e il tempo (solo se oggi c'è un rifornimento)
    bool nella_riserva(double x, double y, double z, double t) const;
    // Una base di un volo: quelle di sempre, e dopo di loro quelle riservate ([[base_riservata]] in militari.toml: la Sosna). Le riservate non
    // stanno in basi(): chi guida i caccia a un campo, e chi cerca il campo più vicino, non le conosce
    const BaseMilitare& base_di(int i) const { return i < static_cast<int>(basi_.size()) ? basi_[static_cast<std::size_t>(i)] : basi_riservate_[static_cast<std::size_t>(i) - basi_.size()]; }
    // Quando è in aria il reparto di quella missione d'evento in quel giorno, da seme e data, senza toccare il calendario: coppie (stacco del
    // primo, contatto dell'ultimo) in secondi dalla mezzanotte, in ordine, fuse dove si toccano. Vuoto: quel giorno il reparto non vola
    std::vector<std::array<double, 2>> in_volo(const std::string& missione, int giorno_anno, std::uint64_t seme, double militari = 1.0) const;
    // 0.84.2 (regola segnali_0842): le basi che hanno una posizione corretta (militari.toml: lat_0842, lon_0842, pista_0842) la prendono, o
    // tornano a quella di prima. Di serie, appena caricato, valgono quelle di prima. Poi va rifatto il calendario (genera)
    void correggi_basi(bool si);
    bool basi_corrette() const { return basi_corrette_; }
    int indice_base(const std::string& id) const;
    int indice_tipo(const std::string& id) const;
    void chiudi_su(VoloCalendario& v, double t, int aeroporto) const;   // da lì va dritto a quell'aeroporto, e atterra
    void colpito(const std::string& nominativo, double t, const VoloCalendario::Suolo& suolo);   // cade; i voli dopo di quell'aereo non ci sono più
    // 0.81: preso dalle schegge ma non abbattuto. Al livello che c'è: da lì dichiara l'emergenza (7700, come un guasto al motore) e continua il suo piano
    // 0.82 (D49, regola nato_082), con `devia`: non continua il suo piano. Da lì va dritto al campo più vicino dalla sua parte del confine e atterra;
    // i voli dopo di quell'aereo non ci sono più. Restituisce l'aeroporto scelto, o −1 se ha solo dichiarato l'emergenza
    int danneggiato(const std::string& nominativo, double t, bool devia = false);
    // 0.101 (regola fronte_101): un militare colpito che non cade torna dritto alla sua base da lì, come per un guasto (abort). Falso se non vola
    bool rientra_dritto(const std::string& nominativo, double t);
    bool sotto_minimi(int aeroporto, double t) const { return sotto_minimi_ && sotto_minimi_(aeroporto, t); }
    // Il piazzale: tratti di cemento, nell'asse della pista. STIMA: la fila delle piazzole e il raccordo, non le piante vere
    struct TrattoPiazzale {
        double x = 0, y = 0, z = 0, prua = 0;
        bool raccordo = false;
    };
    const std::vector<TrattoPiazzale>& tratti_piazzale(int aeroporto) const { return piazzali_[static_cast<std::size_t>(aeroporto)]; }

    const std::vector<VoloCalendario>& voli() const { return voli_; }
    const std::vector<TipoAereo>& tipi() const { return tipi_; }
    std::vector<std::vector<std::array<double, 2>>> vie_missione(const std::string& id) const;
    std::vector<std::array<double, 2>> via_evento(const std::string& id) const;   // 0.101: la via d'una missione d'evento (x, y); vuota se non c'è   // i punti delle missioni militari con quell'id (le orbite)
    const std::vector<AeroportoRete>& aeroporti() const { return aeroporti_; }
    int giorno() const { return giorno_; }
    std::uint64_t seme() const { return seme_; }
    double scala() const { return scala_; }
    int code() const { return code_; }
    const std::vector<RadarCivile>& radar_civili() const { return radar_civili_; }
    const std::vector<CentroRete>& centri() const { return centri_; }
    const std::vector<PuntoNominato>& punti_nominati() const { return punti_nominati_; }   // i punti delle aerovie: la radio li nomina
    static int piazzole(bool grande) { return grande ? 40 : 12; }
    static int numero_piazzola(int coda, bool grande) { return (coda * 7) % piazzole(grande) + 1; }
    bool a_est(double x, double y) const;   // dall'altra parte del confine interno
    double dal_confine(double x, double y) const;   // 0.91: metri in pianta dalla linea del confine interno (anche il tratto bavarese)
    bool devia(const std::string& nominativo, double t, double gradi, double durata_s);
    std::uint64_t impronta() const;   // del calendario: per le prove
    int indice_aeroporto(const std::string& id) const;

private:
    struct Servizio {
        int da = 0, a = 0;
        std::vector<std::array<double, 2>> via;   // x, y
        GenereVolo genere = GenereVolo::linea;
        std::string compagnia, sigla, gruppo;
        int numero = 0, quanti = 0, giorni = 0;   // giorni: 0 tutti, 1 feriali, 2 tutti meno il sabato
        std::vector<int> tipi;
        std::vector<double> partenze;   // secondi dall'inizio del giorno
        double quota_max_m = 1e9;
        bool ritorno = false;
    };
    struct Coda {
        int id, tipo;
        std::string compagnia;
        int dove;
        double pronto;   // da quando può ripartire, in secondi dall'inizio del suo giorno: lo scalo accorciato al massimo
        int ultimo;      // l'ultimo volo in voli_, di questo giorno o di ieri
    };
    void genera_giorno(int giorno_anno, int quale, std::vector<Coda>& flotta);
    struct MissioneMilitare {
        // 0.98: «attacco», un pacchetto o un'ondata: in transito fino al primo punto della via, poi bassi lungo la via fino all'ultimo (il
        // bersaglio), e indietro per la stessa via (il corridoio) prima di risalire verso casa
        enum class Tipo : std::uint8_t { area, confine, orbita, trasferta, attacco } tipo = Tipo::area;
        std::string id;
        std::vector<int> basi, tipi;
        std::vector<std::string> nominativi;
        int a = -1, aerei = 1, giorni = 1;   // giorni: 0 tutti, 1 feriali
        double formazioni = 1.0, ora0 = 9.0, ora1 = 17.0, inverno0 = -1.0, inverno1 = -1.0, turno = 1.0, scarto_s = 30.0, lato_m = 1000.0, agl_m = 0.0, quota_m = 0.0, transito_m = 0.0, tratto_min = 30.0;
        double lat0 = 0, lon0 = 0, lat1 = 0, lon1 = 0, fascia0 = 0, fascia1 = 0, fascia_lon0 = -180.0, fascia_lon1 = 180.0;
        bool pausa = false, guasti = true;
        std::string radio;
        std::vector<std::array<double, 2>> via;   // x, y
        std::string evento;   // nodo 88: «copertura», «allarme_generale». Le ore dell'allarme sono ore dopo il suo inizio
        // 0.101 (regola fronte_101): col cielo di guerra della 0.101 (EventiCalendario::avversario 4) la missione parte da queste basi e vola a
        // questa quota, se ci sono. Servono ai Mi-8PPA: il reparto con fonte è a Cochstedt, e la quota con fonte è 500–1000 m
        std::vector<int> basi_101;
        double quota_m_101 = 0.0;
        double ora0_101 = -1.0, ora1_101 = -1.0;   // e le ore delle partenze, se ci sono: i disturbatori stanno in orbita durante i colpi
        bool solo_101 = false;                     // una missione che vola solo col cielo di guerra della 0.101: in fondo alla lista, gli altri non cambiano
    };
    // `lista`: le missioni di sempre, o quelle degli eventi (nodo 88), che estraggono con un loro sale e dicono a quale evento appartengono
    void genera_militari(int giorno_anno, int quale, const std::vector<MissioneMilitare>& lista, std::uint64_t sale, std::uint64_t seme, double militari,
                         const EventiCalendario& eventi, std::vector<VoloCalendario>& dove, int& code) const;
    void prepara_militare(VoloCalendario& v, const MissioneMilitare& m, std::uint64_t h) const;
    void abort_militare(VoloCalendario& v, double t) const;   // un guasto: da lì dritto alla sua base
    std::vector<BaseMilitare> basi_;
    std::vector<BaseMilitare> basi_riservate_;        // nodo 88: la Sosna, per i voli del reparto di copertura
    std::vector<MissioneMilitare> missioni_eventi_;   // nodo 88: [[missione_evento]] in militari.toml
    EventiCalendario eventi_;
    std::array<int, 3> code_smarrito_{-1, -1, -1};
    TempiSmarrito tempi_smarrito_;
    void genera_smarrito(std::vector<VoloCalendario>& dove, int& code);   // 0.89
    std::vector<int> code_dichiarati_;
    void genera_dichiarati(std::vector<VoloCalendario>& dove, int& code);   // 0.96
    DatiRifornimento rif_;
    TempiCisterna cisterna_;
    DatiCielo cielo_;
    EffettoCielo effetto_cielo_;
    void cielo_del_gradino();   // 0.93: dopo tutto il resto; i voli che restano in aria non cambiano d'un bit, salvo quelli alzati in crisi
    void riserva_zona();                                                  // 0.90: sposta di quota i voli militari che entrerebbero nella zona riservata
    void genera_cisterna(std::vector<VoloCalendario>& dove, int& code);   // 0.90
    static constexpr std::uint64_t SALE_EVENTI = 0x0E7E0880C0FFEEull;   // le missioni degli eventi estraggono per conto loro
    static constexpr std::uint64_t SALE_097 = 0xA77E0970C0FFEEull;      // 0.97: le missioni di crisi, con la loro serie
    static constexpr std::uint64_t SALE_098 = 0x6E7E0980C0FFEEull;      // 0.98: le missioni di guerra, con la loro serie
    static constexpr std::uint64_t SALE_101 = 0xF2017E101C0FFEEull;     // 0.101: le missioni del solo cielo di guerra della 0.101, dopo tutte
    DatiAvversario097 avv_;
    mutable EffettoAvversario effetto_avv_;   // lo conta genera_militari
    bool basi_corrette_ = false;
    std::vector<MissioneMilitare> missioni_;
    std::vector<std::array<double, 2>> confine_;   // la linea, senza la chiusura verso est
    double militari_x_ = 0.0;
    void separa_livelli();        // chi in crociera si incrocia a meno di 5 NM e 1000 ft: il secondo cambia livello
    void piazzola(int coda, const AeroportoRete& a, double& x, double& y) const;
    void aggiungi_rullaggio_finale(VoloCalendario& v, const AeroportoRete& a, double t_centro) const;
    void prepara_volo(VoloCalendario& v, const Servizio& s, bool al_contrario, std::uint64_t h) const;
    std::vector<RadarCivile> radar_civili_;
    std::vector<CentroRete> centri_;
    std::vector<PuntoNominato> punti_nominati_;
    const Terreno* terreno_ = nullptr;
    std::vector<std::vector<TrattoPiazzale>> piazzali_;   // per aeroporto
    std::vector<TrattoPiazzale> costruisci_piazzale(const AeroportoRete& a) const;
    double su_cemento(const AeroportoRete& a, double x, double y) const;   // la quota del cemento lì: si rulla sopra
    int a_terra_fino(std::vector<VoloCalendario::Punto>& punti, double& t, const AeroportoRete& a, double x1, double y1, double v_ms) const;   // da dov'è fin là, tratto per tratto: quanti tratti
    std::vector<std::array<double, 2>> poligono_est_;
    double transponder_guasto_ = 0.005;
    struct Tassi {
        double non_operato = 0.01, guasto_a_terra = 0.025, riattaccata = 0.004, rientro = 0.0003, motore_ora = 0.00002, medico = 0.0001, uccello = 0.0005, radio_persa = 0.0005;
        std::array<double, 3> attesa_grandi{0.70, 0.25, 0.05};
    } tassi_;
    double imprevisti_x_ = 1.0;
    double v_attesa_pista_ = 0.0;   // quanto aspetta al punto d'attesa: per prepara_volo
    SottoMinimi sotto_minimi_;
    int separati_ = 0;
public:
    int separati() const { return separati_; }
private:
    std::vector<TipoAereo> tipi_;
    std::vector<AeroportoRete> aeroporti_;
    std::vector<Servizio> servizi_;
    std::vector<VoloCalendario> voli_;
    std::array<double, 24> profilo_{};
    double ritardo_p_ = 0.08, ritardo_max_s_ = 2700.0, assorbe_ = 0.4, sabato_ = 0.8, domenica_ = 0.7;
    int giorno_ = -1, code_ = 0;
    std::uint64_t seme_ = 0;
    double scala_ = 1.0;
};

}  // namespace prizrak
