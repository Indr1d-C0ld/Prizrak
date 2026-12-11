#pragma once
// Radar e firme (dossier 06 §1.9, §2.1–2.2, §3.4, §4.4; dossier 04 §6.1). Modello comune calibrato su una portata di
// riferimento: SNR = K_r·σ/R⁴ con K_r = SNR_richiesto(Pd_rif)·R_rif⁴/σ_rif; Pd di Swerling 1 per passaggio del fascio
// (Pd = Pfa^(1/(1+SNR))); orizzonte e mascheramento del terreno con la Terra di raggio 4/3; notch Doppler per i radar
// MTI, Doppler a impulsi e a onda continua; traccia con la logica M su N. Le estrazioni usano un generatore a contatore
// (seme, radar, bersaglio, scansione): il risultato non dipende dall'ordine di valutazione. Dati in data/radar e
// data/aerei/<aereo>/firma.toml (formato in data/radar/FORMATO.md).

#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace prizrak {

class Terreno;

enum class Elaborazione : std::uint8_t { nessuna, mti, pd, cw };
enum class TipoRadar : std::uint8_t { rotante, settore, inseguimento };

struct DatiRadar {
    std::string nome, banda;
    double f_ghz = 3.0;
    double r_rif_km = 100.0, sigma_rif = 5.0, pd_rif = 0.5, pfa = 1e-6;
    TipoRadar tipo = TipoRadar::rotante;
    double giri_min = 6.0, settore_deg = 360.0, el_min = -1.0, el_max = 30.0, fascio_az = 1.0;
    Elaborazione elaborazione = Elaborazione::mti;
    double v_min = 15.0, h_antenna = 5.0;
    int m = 2, n = 3;
    double potenza_picco_kw = 100.0, lobi_laterali_db = -30.0, guadagno_dbi = 33.0;
    double risoluzione_m = 1000.0, fascio_el = 0.0;   // la cella: dentro, più aerei fanno un'eco sola. fascio_el 0: un 2D, non separa in quota
    double ssr_km = 0.0;                              // l'interrogatore: chi ha il transponder risponde, senza contare l'eco
    // 0.102.1 (regola portata_01012, solo per i bersagli con `ssr_in_portata`): la portata dell'interrogatore dalla fonte, al posto di `ssr_km`
    // (che resta per i nastri di prima e per la Pd del secondario in `stima`). 0: vale `ssr_km`. Chiave `ssr_portata_km`
    double ssr_portata_km = 0.0;
    // 0.102.1 (regola portata_01012, solo per i bersagli con `portata_strumentale`): la portata strumentale, cioè lo schermo (dossier 04 §0:
    // «il limite dello schermo, non della scoperta»): oltre, nessuna eco, per grande che sia. 0: nessun limite. Chiave `portata_strumentale_km`
    double portata_strumentale_km = 0.0;
    bool interrogatore_sovietico = false;             // Kremniy o Parol': gli occidentali non rispondono
    double falsi_per_ora = 4.0;                       // echi senza nessuno dietro che fanno traccia: STIMA

    double ssr_regola_km() const { return ssr_portata_km > 0.0 ? ssr_portata_km : ssr_km; }   // 0.102.1: la portata dell'interrogatore a regola accesa
    double k_r() const;   // costante calibrata (m⁴/m²)
    static DatiRadar carica(const std::string& percorso);   // lancia std::runtime_error
};

// SNR richiesto per Pd e Pfa con Swerling 1 su un passaggio: Pd = Pfa^(1/(1+SNR))
double snr_richiesto_sw1(double pd, double pfa);
double pd_sw1(double snr, double pfa);

// Firma radar di un aereo per banda, aspetto e configurazione (dossier 06 §4.4)
class FirmaRadar {
public:
    static FirmaRadar carica(const std::string& percorso);
    // σ in m²; az 0 = radar di fronte all'aereo, 0–180 (simmetria); el positivo = radar sopra l'aereo
    double sigma(double f_ghz, double az_deg, double el_deg, unsigned configurazioni = 0) const;
    int indice_configurazione(const std::string& nome) const;   // −1 se manca; bit = 1 << indice
    // Per ogni configurazione vale la prima riga che contiene la direzione, estremi inclusi, come in tools/radar/modello.py
    // (0.72.7). Spento: tutte quelle che la contengono, e sul bordo fra due righe se ne applicano due (i nastri di prima)
    void prima_riga(bool si) { prima_riga_ = si; }

    // per le prove: una firma costante in tutte le direzioni
    static FirmaRadar costante(double sigma_m2);
    // 0.83: costante in tutte le direzioni, con un valore per banda (una nube di chaff): fra le bande si interpola come sempre
    static FirmaRadar per_bande(const std::vector<double>& f_ghz, const std::vector<double>& sigma_m2);

private:
    struct Picco {
        double az, larghezza, el_larghezza;
        std::vector<double> db;   // per banda
    };
    struct Configurazione {   // un settore di una configurazione; più settori possono avere lo stesso nome
        int nome;                 // indice in nomi_conf_
        double az0, az1, el0, el1;
        std::vector<double> db;
    };
    double sigma_banda(std::size_t b, double az, double el, unsigned conf) const;

    std::vector<double> bande_, az_, el_;
    std::vector<double> base_;   // [banda][el][az] in dBsm
    std::vector<Picco> picchi_;
    std::vector<Configurazione> conf_;
    std::vector<std::string> nomi_conf_;
    bool prima_riga_ = true;
};

// La pioggia fra il radar e il bersaglio: quella di tutto il regime, più i nuclei delle celle (dossier 06 §2.5, ITU-R P.838-3)
struct CampoPioggia {
    struct Nucleo {
        double x = 0, y = 0, raggio = 0, mm_h = 0;
    };
    double mm_h = 0.0;
    std::vector<Nucleo> nuclei;
    double attenuazione_db(double ax, double ay, double bx, double by, double f_ghz) const;   // a due vie
    double mm_h_a(double x, double y) const;                                                 // nel punto
};
double gamma_pioggia_db_km(double f_ghz, double mm_h);   // a una via, dB/km

// Un bersaglio come lo vede la simulazione radar
struct BersaglioRadar {
    int id = 0;
    double x = 0, y = 0, z = 0;             // m, piano locale
    double vx = 0, vy = 0, vz = 0;          // m/s
    // direzioni del corpo nel mondo (per l'aspetto): avanti e destra e giù, unitari
    std::array<double, 3> avanti{0, 1, 0}, destra{1, 0, 0}, giu{0, 0, -1};
    unsigned configurazioni = 0;
    double moltiplica_sigma = 1.0;          // il rivestimento danneggiato (nodo 10)
    const CampoPioggia* pioggia = nullptr;  // la pioggia sul percorso; nullptr: asciutto
    const FirmaRadar* firma = nullptr;      // la sua; nullptr: quella che si passa al radar
    int codice = -1;                        // il transponder (nodo 49): −1 non risponde
    int codice_est = -1;                    // agli interrogatori sovietici
    bool annunciato = false;                // non risponde, ma lo si sa: un guasto dichiarato. Per la difesa non è un problema
    bool modo_c = false;                    // e dà la quota
    // 0.98.2 (regola modo_c_0982; docs/10 §4.5, dossier 36 §3.3): la quota del modo C arriva solo a chi interroga quel risponditore. Falso: a un
    // radar con l'interrogatore sovietico la quota la dà solo chi gli risponde (codice_est); chi non risponde ha la quota che il radar misura, se
    // la misura (un 3D, col suo errore), altrimenti niente. Vero (di serie): com'era fino alla 0.98.1, la quota del modo C a chiunque
    bool modo_c_a_tutti = true;
    // 0.102.1 (regola portata_01012; dossier 39 §2, §6). `ssr_in_portata` vero: il codice (e con lui la quota del modo C) arriva a un radar solo
    // entro la portata del suo interrogatore (`ssr_portata_km`, se no `ssr_km`; 0: non ne ha, nessuna risposta), o di quello della sua batteria
    // (`Radar::iff_da`); falso (di serie): a qualunque distanza, come fino alla 0.102.0. `portata_strumentale` vero: un radar con la portata
    // strumentale nei dati non vede il bersaglio oltre quella distanza; falso (di serie): nessun limite, come fino alla 0.102.0.
    // 0.101.1 (regola radar_01011; docs/09 D85). `modo_c_da_chi_risponde` vero: per un radar con l'interrogatore occidentale la quota del modo C la
    // dà solo chi gli risponde (un volo del Patto non risponde mai); falso (di serie): a chiunque, come fino alla 0.101.0. I radar dell'est li regola
    // `modo_c_a_tutti`, come dalla 0.98.2
    bool ssr_in_portata = false;
    bool portata_strumentale = false;
    bool modo_c_da_chi_risponde = false;
    bool con_storia = true;                 // tiene i passaggi per il replay: non per il traffico
};

// Quel che un radar sa di una sua traccia aperta (nodo 49): dov'era all'ultima battuta, con l'errore dell'apparato. Chi la legge non sa chi è, salvo che si identifichi
struct TracciaRadar {
    int id = 0;                             // solo per il debriefing e le prove: nessuna mente lo usa
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, t = -1.0;
    double incertezza_m = 0.0;              // l'errore massimo della battuta: un metrico a 200 km sbaglia di chilometri
    bool ha_quota = false;
    int codice = -1;
};

// 0.101 (regola fronte_101; dossier 06 §6.2, §6.4, §6.5): un disturbatore di rumore a distanza come lo vede un radar, messo da chi conosce il
// cielo. Il rumore entra dal lobo principale se il bersaglio sta nella sua direzione, se no dai lobi laterali, e non ha il guadagno d'integrazione
// del radar: J/N = P_j·G_j·G_r·λ²/((4π)²·R_j²·B_j·k·T₀·F_n), per la frazione del tempo in cui il disturbatore sta sulla frequenza del radar. La SNR
// del bersaglio diventa SNR/(1 + J/N). Nessun disturbatore: niente cambia, bit per bit
struct DisturboRadar {
    double x = 0, y = 0, z = 0;
    double erp_w = 0.0;          // P_j·G_j verso il radar
    double banda_hz = 240e6;     // B_j: la banda istantanea del rumore
    double presenza = 1.0;       // la frazione del tempo sulla frequenza di questo radar
    double rumore_db = 5.0;      // F_n del ricevitore: STIMA, come nell'esempio del dossier 06 §6.4
};

// Esito di un passaggio del fascio, per le bolle di scoperta e il debriefing
struct Passaggio {
    double t = 0, distanza = 0, sigma = 0, snr = 0, pd = 0;
    double disturbo = 0;   // 0.101: J/N in quel passaggio (lineare); 0 senza disturbo
    double x = 0, y = 0;   // dove era il bersaglio
    bool visibile = false, nel_notch = false, scoperto = false;
    int nascosto_da = 0;   // un'eco sola con quel bersaglio, più forte: questa non è uscita
};

class Radar {
public:
    Radar(DatiRadar d, int id, double x, double y, double z_suolo, double prua_settore = 0.0);

    // Avanza di dt: ruota l'antenna e valuta ogni bersaglio su cui passa il fascio
    void passo(double t, double dt, const std::vector<BersaglioRadar>& bersagli, const FirmaRadar& firma,
               const Terreno& terreno, std::uint64_t seme);
    // Un illuminatore in inseguimento punta il bersaglio indicato (−1: nessuno) e lo valuta a ogni passo
    void insegui(int id_bersaglio) { inseguito_ = id_bersaglio; }
    // 0.83: anche un radar in inseguimento ha una cella. Gli echi con l'id in quell'intervallo (le nubi di chaff) che cadono nella cella del
    // bersaglio puntato e valgono di più lo coprono, come per i radar che girano. Intervallo vuoto (di serie): nessuno, come alla 0.82.1
    void celle_inseguimento(int id_da, int id_a) { cella_da_ = id_da, cella_a_ = id_a; }
    // 0.101: i disturbatori in vista di questo radar in questo passo (vuoto di serie: come prima)
    void disturbi(std::vector<DisturboRadar> d) { disturbi_ = std::move(d); }
    const std::vector<DisturboRadar>& disturbi() const { return disturbi_; }
    double disturbo_verso(double bx, double by, double bz) const;   // J/N lineare per un bersaglio in quel punto; 0 senza disturbatori

    // 0.102.1 (regola portata_01012, IFF di batteria; dossier 39 §2–§3: il TPX-46 sta sull'ICC e serve PAR e CWAR, che girano sincroni; dossier
    // 04 §2.3): un radar senza interrogatore suo che riceve le risposte raccolte da quello di un altro radar della stessa batteria, entro la portata
    // di quell'interrogatore (`ssr_portata_km` dell'altro, se no `ssr_km`, misurata dalla sua antenna) e finché quel radar è acceso. Vale solo per
    // i bersagli con `ssr_in_portata`: a regola spenta il codice arriva a ogni distanza come prima. nullptr (di serie): il suo interrogatore, o nessuno
    void iff_da(const Radar* r) { iff_da_ = r; }
    const Radar* iff_da() const { return iff_da_; }
    const DatiRadar& dati() const { return d_; }
    int id() const { return id_; }
    double x() const { return x_; }
    double y() const { return y_; }
    double z() const { return z_; }                 // quota dell'antenna
    double antenna() const { return antenna_; }     // gradi dal nord
    bool acceso() const { return acceso_; }
    void accendi(bool si) { acceso_ = si; }
    void posiziona(double x, double y, double z, double prua_settore) { x_ = x, y_ = y, z_ = z, prua_settore_ = prua_settore; }   // sul naso di un caccia
    bool traccia(int id_bersaglio) const;            // traccia aperta (M su N)
    bool emette_su(int id_bersaglio) const;          // illuminatore puntato su quel bersaglio
    bool traccia_senza_risposta() const;             // una traccia aperta che all'IFF non risponde
    int senza_risposta_vicina() const;               // la più vicina al radar di quelle: l'id, 0 se non ce n'è. Un eco falso ha l'id negativo
    // 0.102 (regola rete_102): la stessa scelta, saltando le tracce che chi chiede sa amiche da un'altra fonte (`salta(id)` vero: l'identità che
    // il centro ha mandato alla batteria). Senza funzione è `senza_risposta_vicina()`
    int senza_risposta_vicina(const std::function<bool(int)>& salta) const;
    const TracciaRadar* traccia_di(int id_bersaglio) const;
    int inseguito() const { return inseguito_; }
    void falsi(bool si) { falsi_attivi_ = si; }      // gli echi falsi: solo quando il radar ha davanti il traffico
    void tracce(std::vector<TracciaRadar>& fuori) const;   // le aperte, in fondo a quelle che ci sono già
    int nascoste(int id_bersaglio) const;            // i passaggi in cui l'eco era sotto quella di un altro
    const std::vector<Passaggio>& storia(int id_bersaglio) const;
    std::uint64_t impronta() const;

    // Che cosa succederebbe se il fascio passasse ora su quel bersaglio: σ, visibilità, notch, Pd, senza estrazioni e
    // senza toccare lo stato. La stessa fisica del passaggio vero.
    Passaggio stima(const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno) const;
    // La bolla di scoperta, per il replay e il debriefing: per ogni direzione attorno al radar, in quale tratto di distanze
    // un bersaglio come `b` (stessa quota, stessi assi, stessa velocità, stesse configurazioni) avrebbe Pd ≥ `pd`. Dipende
    // dall'aspetto (i lobi della firma), dal notch Doppler, dal settore, dai limiti di elevazione (il cono di silenzio sopra
    // il radar, e sotto di lui se il bersaglio vola più basso) e dal terreno. Vale il primo tratto visibile da vicino verso
    // fuori; un tratto vuoto ha dentro = r = 0.
    struct RaggioBolla {
        double az = 0.0, dentro = 0.0, r = 0.0;   // gradi dal nord; distanze al suolo, metri
        bool notch = false, mascherato = false;
    };
    std::vector<RaggioBolla> bolla(const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno, int raggi,
                                   double pd = 0.5) const;
    // un raggio solo, il k-esimo di `raggi`: in quota costa, e chi disegna può distribuirli su più fotogrammi
    RaggioBolla raggio_bolla(const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno, int k, int raggi,
                             double pd = 0.5) const;

    // Visibilità geometrica: orizzonte 4/3 e terreno lungo il raggio (dossier 06 §2.1–2.2)
    static bool linea_di_vista(const Terreno& t, double xa, double ya, double za, double xb, double yb, double zb);

private:
    struct Stato {
        int id = 0;
        std::deque<bool> esiti;   // ultimi N passaggi
        bool traccia = false;
        std::vector<Passaggio> storia;
        std::uint64_t scansioni = 0;
        int codice = -1, nascoste = 0;
        bool annunciato = false;
        TracciaRadar ultima;
    };
    Stato& stato(int id);
    void valuta(double t, const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno, std::uint64_t seme, const std::vector<BersaglioRadar>* tutti = nullptr);
    int risposta(const BersaglioRadar& b) const { return d_.interrogatore_sovietico ? b.codice_est : b.codice; }
    void aggiorna_esiti(Stato& s, bool preso);
    void battuta(Stato& s, double t, double x, double y, double z, double distanza, bool modo_c, int codice, std::uint64_t seme);
    struct Falso {
        int id = 0;
        double x0 = 0, y0 = 0, z = 0, vx = 0, vy = 0, t0 = 0, fine = 0;
    };
    void passo_falsi(double t, double prima, double giro, const Terreno& terreno, std::uint64_t seme);
    std::vector<Falso> falsi_;
    bool falsi_attivi_ = false;
    std::uint64_t giri_ = 0;
    int chi_copre(const BersaglioRadar& b, const Passaggio& p, const FirmaRadar& firma, const Terreno& terreno, const std::vector<BersaglioRadar>& tutti) const;

    DatiRadar d_;
    int id_;
    double x_, y_, z_, prua_settore_;
    double antenna_ = 0.0, k_r_ = 0.0;
    bool acceso_ = true;
    int inseguito_ = -1;
    int cella_da_ = 0, cella_a_ = -1;
    std::vector<Stato> stati_;
    std::vector<DisturboRadar> disturbi_;
    const Radar* iff_da_ = nullptr;   // 0.102.1: l'interrogatore comune della batteria
    // 0.102.1 (regola portata_01012): il bersaglio, a distanza r (m), è oltre lo schermo
    bool oltre_lo_schermo(const BersaglioRadar& b, double r) const { return b.portata_strumentale && d_.portata_strumentale_km > 0.0 && r > d_.portata_strumentale_km * 1000.0; }
};

}  // namespace prizrak
