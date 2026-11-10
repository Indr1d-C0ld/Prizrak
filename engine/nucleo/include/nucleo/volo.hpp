#pragma once
// Modello di volo a 6 gradi di libertà (dossier 09 §1–§5): corpo rigido in assi corpo (x avanti, y a destra, z in
// basso) con quaternione d'assetto, integrato con RK4 a sotto-passi di 1/120 s; atmosfera ISA; aerodinamica a somma
// di contributi da data/aerei/<aereo>/aereo.toml; due motori con dinamica dei giri e postbruciatore; fly-by-wire nel
// beccheggio (SDU-6S, sul modello SDU-10 del Su-27) con limitatori di α e di g, rollio a comando di velocità,
// smorzatore e coordinazione nell'imbardata; autopilota SAU-6S (ritorno all'orizzonte, quota). Leggi e guadagni in
// comandi_volo.toml. Posizione nel piano locale del terreno (x est, y nord, z in alto). Deterministico.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/casuale.hpp"

#include "nucleo/configurazione.hpp"

namespace prizrak {

// --- atmosfera ISA fino a 20 km (dossier 09 §1.5) ---
struct Aria {
    double t = 288.15, p = 101325.0, rho = 1.225, a = 340.29;   // K, Pa, kg/m³, m/s
};
Aria isa(double quota_m);

// --- tabelle interpolate linearmente, bloccate agli estremi ---
struct Tabella1D {
    std::vector<double> x, y;
    double operator()(double v) const;
};
struct Tabella2D {
    std::vector<double> righe, colonne;   // righe: primo ingresso; colonne: secondo
    std::vector<double> valori;           // righe × colonne
    double operator()(double r, double c) const;
};

struct DatiAereo {
    std::string nome;
    double superficie = 62.0, apertura = 14.0, corda = 5.08;
    double vuoto = 15300.0, pilota = 100.0, carburante_massimo = 9300.0, carico = 1600.0;
    Tabella1D ixx, iyy, izz, ixz;                         // per massa
    Tabella1D cl_alfa, cl_mach;                           // CL(α°), fattore di Mach
    double cl_q = 0.0, cl_de = 0.0;
    double cd0 = 0.02, k_sub = 0.126, cl_rottura = 0.55, k_alto = 0.2, allungamento = 3.16, freccia_ba = 48.0;
    Tabella1D cd_onda, cd_alto;                           // per Mach; per α° oltre lo stallo
    double cm0 = 0.0, cm_alfa = 0.0, cm_alfa_super = 0.0, cm_q = 0.0, cm_alfa_punto = 0.0, cm_de = 0.0;
    double cy_beta = 0.0, cy_dr = 0.0;
    Tabella1D cl_beta, cn_beta;                           // per α°
    double cl_p = 0.0, cl_r = 0.0, cl_da = 0.0, cl_dr = 0.0, cn_p = 0.0, cn_r = 0.0, cn_da = 0.0, cn_dr = 0.0;
    int motori = 2;
    double spinta_secco = 7600.0, spinta_pb = 12500.0, minimo = 0.045;   // kgf
    Tabella2D lapse_secco, lapse_pb;                      // (quota km, Mach)
    double tempo_minimo_massimale = 4.0, pb_ritardo = 1.2, pb_salita = 1.0;
    double consumo_secco = 0.75, consumo_pb = 1.92;       // kg/(kgf·h)

    static DatiAereo carica(const std::string& percorso);   // lancia std::runtime_error
};

struct LeggiVolo {
    double alfa_max = 24.0, nz_max = 7.0, nz_min = -2.5, p_max = 200.0;   // gradi, g, °/s
    double de_min = -25.0, de_max = 15.0, da_max = 20.0, dr_max = 30.0;   // gradi
    double attuatore_tau = 0.04, attuatore_vel = 60.0;                    // s, °/s
    double q_rif = 30000.0, q_min = 4000.0;                               // Pa, per i guadagni
    double kq = 0.5, kp_nz = 0.4, ki_nz = 0.8, k_alfa = 1.5;              // beccheggio
    double kp_rollio = 0.35;                                              // rollio
    double k_beta = 1.5, k_r = 2.0;                                       // imbardata
    double sau_k_rollio = 2.0, sau_k_gamma = 4.0, sau_k_quota = 0.004, sau_k_vz = 0.06;   // autopilota
    double sau_rollio_rotta = 40.0;                                       // seguendo la rotta, inclinazione massima, gradi
    double sau_rollio_max = 55.0, sau_k_rotta = 1.2;                      // circuitazione: inclinazione massima, gradi; inclinazione per errore di rotta
    double sau_k_suolo = 1.0;                                             // seguendo il suolo: 1/s sulla traiettoria (STIMA)
    double sau_soglia = 0.12;                                             // cloche oltre: scollega

    static LeggiVolo carica(const std::string& percorso);
};

// Ingressi del pilota (o dell'IA) per un passo
struct ComandiVolo {
    double cloche_x = 0.0, cloche_y = 0.0;   // -1..1; y positivo = tirare (muso su)
    double pedaliera = 0.0;                  // -1..1; positivo = muso a destra
    double manetta = 0.7;                    // 0 minimo … 1 massimale
    bool postbruciatore = false;
};

// La turbolenza di Dryden (dossier 09 §1.6, dossier 07 §3.5, MIL-F-8785C), dal vento a 6 m: raffiche lineari negli assi corpo, una volta per sotto-passo, col generatore
// deterministico. Sotto i 300 m le formule della norma; sopra i 600 m la scala di 533 m e, al posto della tabella che il dossier non ha riletto, la σ dei 300 m (STIMA).
// Niente raffiche di rotazione: p, q e r vengono solo dalla risposta dell'aereo
class Turbolenza {
public:
    void imposta(double w20, std::uint64_t seme) { w20_ = w20, seme_ = seme, azzera(); }
    void azzera();
    bool attiva() const { return w20_ > 0.0; }
    double w20() const { return w20_; }
    void avanza(double h_suolo, double velocita, double dt);
    double u = 0.0, v = 0.0, w = 0.0;   // m/s, assi corpo
    struct Scale { double sigma_u, sigma_w, l_u, l_w; };
    Scale scale(double h_suolo) const;

private:
    double gauss();
    double w20_ = 0.0;
    std::uint64_t seme_ = 0;
    Casuale g_{0};
    double xv_[2]{}, xw_[2]{};
};

enum class ModoSau : std::uint8_t { spento, orizzonte, quota, circuito, rotta };

struct StatoVolo {
    double x = 0.0, y = 0.0, z = 1000.0;               // m, piano locale (est, nord, su)
    double u = 220.0, v = 0.0, w = 0.0;                // m/s, assi corpo
    std::array<double, 4> q{1.0, 0.0, 0.0, 0.0};       // quaternione corpo → NED
    double p = 0.0, qr = 0.0, r = 0.0;                 // rad/s
};

// Le ruote (nodo 59; dossier 25 §P3). Molle e smorzatori per gamba, in posizione vera: da lì rotazione, beccheggio e imbardata. Solo vicino al suolo: in aria non costa e non cambia niente
struct GambaSuolo {
    double x = 0.0, y = 0.0, z = 2.0;      // m dal baricentro, assi corpo
    double k = 4.0e5, c = 6.3e4;           // N/m, N/(m/s): STIMA, a tenere 0,25 m da fermi
    bool fuori = false;                    // giù e bloccata
    double freno_n = 0.0, sterzo = 0.0;    // N; gradi, positivo a destra
    double mu_extra = 0.0;                 // la gomma a terra rotola peggio
};
struct ContattoSuolo {
    bool attivo = false;
    double suolo_z = 0.0, mu_rot = 0.03, mu_lat = 0.7, mu_freno = 0.5;   // asciutto: dossier 09 §6.2
    std::array<GambaSuolo, 3> gambe{};
    // lo scafo: dove tocca senza ruote (dossier 24 §P2). x, y, z dal baricentro; rigidezza con la sua corsa di schiacciamento: STIMA
    double mu_scafo = 0.22;
    bool scafo_attivo = true;   // spento con la regola senza schianti: lì il suolo regge e basta
    std::array<GambaSuolo, 7> scafo{GambaSuolo{7.0, 0.0, 1.0, 1.5e6, 3.0e5}, GambaSuolo{1.0, -1.8, 1.2, 1.5e6, 3.0e5}, GambaSuolo{1.0, 1.8, 1.2, 1.5e6, 3.0e5}, GambaSuolo{-2.0, -1.2, 1.25, 1.5e6, 3.0e5},
                                    GambaSuolo{-2.0, 1.2, 1.25, 1.5e6, 3.0e5}, GambaSuolo{-7.0, -1.5, 0.5, 1.5e6, 3.0e5}, GambaSuolo{-7.0, 1.5, 0.5, 1.5e6, 3.0e5}};
};

// Le ruote in questo passo, da quel che dicono carrello e pilota. v_kmh: sul suolo. freno 0–1; oltre un quarto di pedaliera, il freno di quel lato scarica l'altro (dossier 25 §P3)
ContattoSuolo contatto_ruote(const Configurazione& conf, double suolo_z, double v_kmh, double pedaliera, double freno, bool pista, bool idraulica);

// Il carico di missione (nodo 75): la sua massa al posto di `carico` dei dati, e le inerzie in più come masse puntiformi. Le tabelle
// d'inerzia sono dell'aereo col carico di riferimento (dossier 09 §7.1): si leggono alla massa che l'aereo avrebbe con quello, e ci si
// sommano le differenze. Spento: `carico` fisso, come fino alla 0.74. Il baricentro spostato passa per ContributoAero (dx_cg, dy_cg)
struct CaricoAereo {
    bool attivo = false;
    double massa = 0.0, riferimento = 0.0;             // kg: adesso, e quello delle tabelle
    double dixx = 0.0, diyy = 0.0, dizz = 0.0, dixz = 0.0;   // kg·m²: adesso meno il riferimento
};

class Aereo {
public:
    Aereo(DatiAereo dati, LeggiVolo leggi);

    // Volo livellato a quota, prua (gradi) e velocità date, con l'assetto e la manetta di equilibrio approssimati
    void inizia(double x, double y, double z, double prua_deg, double velocita, double carburante_kg);
    // Fermo sulle ruote, al minimo, sul suolo a quella quota
    // fermo sul suolo: il baricentro a quell'altezza sul suolo, la gamba meno quanto si schiaccia da fermo
    void inizia_a_terra(double x, double y, double z_suolo, double prua_deg, double carburante_kg, double baricentro_m = 1.75);
    void contatto(const ContattoSuolo& c) { contatto_ = c; }
    const DatiAereo& dati() const { return d_; }
    bool scafo_a_terra() const { return scafo_terra_; }       // la pancia tocca
    bool a_terra() const { return a_terra_; }                 // almeno una ruota tocca
    double carico_gamba(int i) const { return carico_[i]; }   // N
    double velocita_suolo() const;                            // m/s rispetto al suolo
    void passo(const ComandiVolo& c, double dt);   // dt = passo della simulazione; dentro, sotto-passi da 1/120 s
    void sau(ModoSau m);                           // inserisce un modo (o lo spegne)
    // La circuitazione (modello AC-130): gira attorno al punto (x, y) a quel raggio e alla quota di adesso, verso +1 in senso
    // orario, −1 antiorario. L'inclinazione viene dal raggio e dalla velocità, fino a sau_rollio_max: troppo stretto per la
    // velocità, si vola il cerchio più stretto possibile. La cloche scollega, come negli altri modi
    void sau_circuito(double x, double y, double raggio, int verso);
    struct Circuito {
        double x = 0.0, y = 0.0, raggio = 0.0;
        int verso = 1;
    };
    const Circuito& circuito() const { return circuito_; }
    void circuito_raggio(double r) { circuito_.raggio = r; }
    void circuito_verso(int v) { circuito_.verso = v; }
    // La rotta (dossier 09 §3.3, «Rotta e percorso»): dritti verso il punto dato, alla quota impostata. Chi usa l'aereo lo aggiorna a ogni
    // passo. Passando fra rotta, cerchio e quota la quota impostata non cambia
    void sau_rotta(double x, double y);
    double quota_impostata() const { return sau_quota_; }
    void quota_impostata(double z) { sau_quota_ = z; }
    // Il vento sposta la massa d'aria: lo stato resta rispetto all'aria, come i conti aerodinamici, e la posizione ci aggiunge il vento. Le variazioni di vento non fanno forza (dossier 09 §1.6)
    void vento(double est, double nord) { vento_e_ = est, vento_n_ = nord; }
    void fattore_spinta(double f) { fattore_spinta_ = f; }   // il ghiaccio nelle prese d'aria
    // Le regole del volo, dalle opzioni (nodo 47): di serie non cambiano niente
    void regole_fisica(double spinta, double resistenza, double consumo, double nz_max, double alfa_max) {
        regola_spinta_ = spinta, regola_consumo_ = consumo, cd_regola_ = d_.cd0 * (resistenza - 1.0);
        l_.nz_max = nz_max, l_.alfa_max = alfa_max;
    }
    void appoggia(double z) { s_.z = z; }   // senza schianti: resta sopra il suolo
    std::array<double, 2> vento() const { return {vento_e_, vento_n_}; }
    void turbolenza(double w20, std::uint64_t seme) { turb_.imposta(w20, seme); }
    const Turbolenza& turbolenza() const { return turb_; }
    void altezza_suolo(double h) { h_suolo_ = h; }   // per le scale della turbolenza
    // La scia di un altro (nodo 51): l'aria che si muove, in assi corpo, e la differenza di verticale fra le due semiali: quella dà il rollio. Zeri: niente
    void scia(double u, double v, double w, double differenza_ali);
    // Seguendo il suolo la traiettoria viene da fuori, dal calcolo sul profilo davanti (volo_rotta.cpp): prende il posto della quota nei modi che la tengono
    void sau_traiettoria(double gamma, double nz_min, double nz_max) { sau_gamma_ = gamma, sau_nz_min_ = nz_min, sau_nz_max_ = nz_max, sau_gamma_attivo_ = true; }
    void sau_traiettoria_via() { sau_gamma_attivo_ = false; }
    double sau_k_suolo() const { return l_.sau_k_suolo; }

    const StatoVolo& stato() const { return s_; }
    // Angoli di Eulero in gradi (prua 0–360 dal nord in senso orario, beccheggio, rollio con l'ala destra in basso)
    double prua() const;
    double beccheggio() const;
    double rollio() const;
    double velocita() const;          // m/s rispetto all'aria
    double alfa() const { return alfa_; }   // gradi
    double beta() const { return beta_; }
    double mach() const { return mach_; }
    double nz() const { return nz_; }        // fattore di carico (g)
    double velocita_indicata() const;        // m/s (equivalente)
    double velocita_verticale() const;       // m/s, positiva in salita
    double massa() const { return massa_; }
    double carburante() const { return carburante_; }
    double spinta() const { return spinta_; }   // N, totale
    double giri() const { return (motori_[0].n2 + motori_[1].n2) / 2.0; }   // 0..1 (frazione del massimale), media
    double postbruciatore() const { return (motori_[0].pb + motori_[1].pb) / 2.0; }

    // --- i due motori e i danni (nodo 10; dossier 09 §4.2, §8.3, §8.6). 0 il sinistro, 1 il destro ---
    double giri(int i) const { return motori_[i].n2; }
    double postbruciatore(int i) const { return motori_[i].pb; }
    double spinta(int i) const { return motori_[i].spinta; }   // N; negativa da spento: la resistenza di autorotazione
    bool motore_acceso(int i) const { return motori_[i].acceso; }
    bool motore_grippato(int i) const { return motori_[i].grippato; }
    void motore_acceso(int i, bool si) { motori_[i].acceso = si; }
    void motore_grippa(int i) { motori_[i].acceso = false, motori_[i].grippato = true; }
    void motore_limite(int i, double n2_max) { motori_[i].n2_max = n2_max; }
    void motore_pompaggio(int i, double s) { motori_[i].pompaggio_s = s; }   // per tanto la spinta crolla
    void impianti_idraulici(int n) { impianti_ = n; }   // 2 tutto bene, 1 attuatori a metà velocità, 0 comandi fermi
    int impianti_idraulici() const { return impianti_; }
    void contributo(const ContributoAero& c) { contributo_ = c; }   // flap, aerofreno e carrello (nodo 56)
    void carico_missione(const CaricoAereo& c) { missione_ = c; aggiorna_masse(); }   // resta anche dopo inizia()
    const CaricoAereo& carico_missione() const { return missione_; }
    void aggiungi_resistenza(double cd) { cd_extra_ += cd; }   // i fori e quanto sporge
    // Una forza e un momento in più negli assi del corpo, per il prossimo passo e finché non si cambiano (nodo 79: il rinculo del cannone).
    // Spenta non entra nei conti: il volo resta bit per bit quello di prima
    struct ForzaEsterna {
        bool attiva = false;
        double fx = 0.0, fy = 0.0, fz = 0.0, l = 0.0, m = 0.0, n = 0.0;   // N e N·m
    };
    void forza_esterna(const ForzaEsterna& f) { esterna_ = f; }
    const ForzaEsterna& forza_esterna() const { return esterna_; }
    double resistenza_extra() const { return cd_extra_; }
    void perdi_carburante(double kg) { carburante_ = std::max(0.0, carburante_ - kg); }
    void riprendi_carburante(double kg) { carburante_ += kg; }   // la pompa di un serbatoio riaccesa
    // Il carburante che non arriva ai motori resta a bordo e pesa: chi chiude un serbatoio non si alleggerisce
    void chiudi_carburante(double kg) { const double k = std::min(kg, carburante_); carburante_ -= k, zavorra_ += k; }
    void apri_carburante(double kg) { const double k = std::min(kg, zavorra_); carburante_ += k, zavorra_ -= k; }
    void limite_massa(double nz) { limite_massa_ = nz; }   // massa × n costante: dalla struttura
    ModoSau modo_sau() const { return sau_; }
    const LeggiVolo& leggi() const { return l_; }
    bool limite_alfa() const { return limite_alfa_; }
    bool limite_g() const { return limite_g_; }
    double equilibratore() const { return de_; }   // gradi
    double manetta_equilibrio() const { return manetta_equilibrio_; }   // quella trovata da inizia()
    // Direzioni tra assi corpo (x avanti, y destra, z giù) e piano locale (x est, y nord, z su)
    std::array<double, 3> verso_mondo(const std::array<double, 3>& corpo) const;
    std::array<double, 3> verso_corpo(const std::array<double, 3>& mondo) const;
    std::uint64_t impronta() const;

private:
    struct Derivate {
        double dx, dy, dz, du, dv, dw, dq0, dq1, dq2, dq3, dp, dqr, dr;
    };
    Derivate derivate(const StatoVolo& s) const;
    void leggi_di_controllo(const ComandiVolo& c, double dt);
    StatoVolo in_aria(const StatoVolo& s) const {   // la velocità rispetto all'aria, con la raffica
        StatoVolo o = s;
        o.u -= turb_.u + scia_u_, o.v -= turb_.v + scia_v_, o.w -= turb_.w + scia_w_;
        return o;
    }
    void aggiorna_motore(const ComandiVolo& c, double dt);
    void calcola_uscite();
    void aggiorna_masse();   // massa e inerzie, dal carburante e dal carico

    DatiAereo d_;
    LeggiVolo l_;
    StatoVolo s_;
    double massa_ = 21650.0, carburante_ = 4650.0;
    double ixx_ = 0, iyy_ = 0, izz_ = 0, ixz_ = 0;
    double scia_u_ = 0.0, scia_v_ = 0.0, scia_w_ = 0.0, scia_dp_ = 0.0;
    // superfici (gradi) e comandi interni
    double de_ = 0.0, da_ = 0.0, dr_ = 0.0;
    double int_nz_ = 0.0;
    // motori
    struct Motore {
        double n2 = 0.7, pb = 0.0, pb_attesa = 0.0, spinta = 0.0, n2_max = 1.0, pompaggio_s = 0.0;
        bool acceso = true, grippato = false;
    };
    Motore motori_[2];
    double spinta_ = 0.0, imbardata_motori_ = 0.0;   // N e N·m
    int impianti_ = 2;
    double cd_extra_ = 0.0;
    ForzaEsterna esterna_;
    ContributoAero contributo_;
    CaricoAereo missione_;
    ContattoSuolo contatto_;
    bool a_terra_ = false, scafo_terra_ = false;
    std::array<double, 3> carico_{0.0, 0.0, 0.0};
    void ruote(const StatoVolo& s, double& fx, double& fy, double& fz, double& l, double& m, double& n) const;
    double zavorra_ = 0.0, limite_massa_ = 1e9;
    double vento_e_ = 0.0, vento_n_ = 0.0, fattore_spinta_ = 1.0;
    // uscite del passo
    double alfa_ = 0.0, beta_ = 0.0, mach_ = 0.0, nz_ = 1.0;
    bool limite_alfa_ = false, limite_g_ = false;
    ModoSau sau_ = ModoSau::spento;
    double sau_quota_ = 0.0;
    double sau_gamma_ = 0.0;
    double sau_nz_min_ = 0.0, sau_nz_max_ = 4.0;
    double regola_spinta_ = 1.0, regola_consumo_ = 1.0, cd_regola_ = 0.0;
    bool sau_gamma_attivo_ = false;
    Turbolenza turb_;
    double h_suolo_ = 1000.0;
    Circuito circuito_;
    double rotta_x_ = 0.0, rotta_y_ = 0.0;
    double manetta_equilibrio_ = 0.7;
};

}  // namespace prizrak
