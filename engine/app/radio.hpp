#pragma once
// La radio del teatro (nodo 52; dossier 23 §5, progetto docs/06_progetto_mondo_vivo.md §4). Nessuna frase senza evento: ogni trasmissione nasce da un fatto del piano di volo o da una decisione di un
// controllore, e quel che dice si verifica guardando il cielo. Un canale, uno alla volta: code con priorità, read-back ed errori coi tassi misurati (§5.8, §5.9). Fuori dalla simulazione: niente passa
// da qui all'impronta, e l'ascolto è solo del pilota. Deterministico: stessi voli, stesse frasi.

#include <bitset>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "meteo.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

class Terreno;
class QuadroRadar;

enum class GenereCanale : std::uint8_t { rotta, radar, partenze, torre, terra, atis, info, soccorso, base, gci };

struct AntennaRadio {
    double x = 0, y = 0, z = 0;
};

struct CanaleRadio {
    std::string id, stazione, conf;
    int khz = 0;
    GenereCanale genere = GenereCanale::rotta;
    int aeroporto = -1;
    std::vector<AntennaRadio> antenne;
    // il settore: un rettangolo in lat e lon, una fascia di quote
    bool ha_zona = false, est = false;
    double lat0 = 0, lon0 = 0, lat1 = 0, lon1 = 0, z0 = 0, z1 = 0;
    std::vector<int> per;   // solo per chi va o viene da questi aeroporti: i corridoi
    bool scheda = true;     // tra i venti dell'R-862
    int base = -1;          // la torre di una base militare: indice in CalendarioAereo::basi()
    // In che lingua si parla: 0 inglese, 1 tedesco, 2 russo (voci_radio.hpp). Il dato vince, poi la regola: all'est i militari in russo e i civili in tedesco, all'ovest in inglese
    int lingua() const {
        if (lingua_dato >= 0) return lingua_dato;
        if (!est) return 0;
        return base >= 0 || genere == GenereCanale::gci ? 2 : 1;
    }
    int lingua_dato = -1;
    std::string frequenza() const;   // «132,15», «118,025»
};

// Che cosa ha fatto nascere la frase: le prove la confrontano col piano
enum class EventoRadio : std::uint8_t {
    autorizzazione, rullaggio, cambio, chiamata, pronti, allineamento, decollo, identificato, salita, discesa, pila, lascia_pila, ils, atterraggio, libera, piazzola,
    riattaccata, mayday, pan, uccello, nebbia, persa, ritrovata, guasto, traffico_ignoto, traffico, separa, riprenda, base, gci, intercetta, rapporto, riporto, appello, atis, velocita, vettore, read_back, conferma, ripeta, ripetizione, correzione, stazione_chiama, tasto
};

struct Trasmissione {
    std::uint64_t numero = 0;
    double t0 = 0, t1 = 0;
    int canale = -1;   // indice in canali(); soccorso: canale_soccorso()
    bool da_terra = false;
    int volo = -1;     // indice nel calendario; −1 se parla a tutti
    double x = 0, y = 0, z = 0;   // chi parla, se è in aria o in piazzola
    std::string testo;
    EventoRadio evento = EventoRadio::chiamata;
    double valore = 0.0;   // il numero che dice: quota in metri, prua in gradi, ora in secondi. NaN se non ne dice
    bool doppia = false;   // due insieme: il fischio
    bool errore = false;   // un read-back sbagliato, o un nominativo scambiato
};

struct Ricezione {
    enum class Stato : std::uint8_t { niente, sporca, piena } stato = Stato::niente;
    double perdita_db = 0.0;
};

class EtereRadio {
public:
    // lancia std::runtime_error. Il terreno e il calendario devono vivere più di lui
    static EtereRadio carica(const std::string& file, const Terreno& terreno, const CalendarioAereo& calendario, std::uint64_t seme);

    // Una volta al secondo: t in secondi dall'inizio del giorno del calendario
    void passo(double t, const StatoMeteo& meteo);
    // Dal mondo: le decisioni dei controllori e quel che vedono gli equipaggi
    // Vero se la dice per radio: allora il volo vira quando ha ripetuto. Falso se quel volo non è su nessuna frequenza che abbiamo: vira da solo
    bool deviazione(const std::string& nominativo, double t, double gradi, double durata_s, bool ignoto, double eco_x, double eco_y, const std::string& per_chi);
    void traffico(double t, const QuadroRadar& quadro);   // ogni tanto: due correlati vicini. Solo aerei che il controllore vede sul suo schermo (§5.10)
    void rapporto(const std::string& nominativo, double t, double dx, double dy, double dz, bool senza_luci);
    void appello(double t, double x, double y, double z, double vx, double vy, bool ha_quota, const std::string& stazione, bool verso_est);   // su 121,5: «aereo non identificato»
    bool tasto(double t, int canale, double x, double y, double z);   // il Prizrak preme il tasto: se la stazione lo sente, chiede chi è. Vero se l'ha sentito

    // Gli ordini che un equipaggio ha ricevuto: chi guida il calendario li esegue e li toglie. Chi non è in frequenza, o ha perso la radio, non li riceve
    struct Ordine {
        int volo = -1;
        double t = 0, gradi = 0, durata_s = 0;
    };
    std::vector<Ordine>& ordini() { return ordini_; }
    const std::vector<CanaleRadio>& canali() const { return canali_; }   // l'ultimo è il soccorso: non è nella scheda dei 20
    int canale_soccorso() const { return static_cast<int>(canali_.size()) - 1; }
    int preimpostati() const { return preimpostati_; }
    int canale_id(const std::string& id) const;
    // Una frase militare, da chi guida un caccia o da chi lo vola: l'evento è di chi chiama. Da terra parla dalle antenne, se no da quel punto
    void parla(const std::string& canale, bool da_terra, double t, double x, double y, double z, const std::string& testo, EventoRadio evento, int priorita = 2);
    const std::deque<Trasmissione>& recenti() const { return recenti_; }   // quelle dell'ultimo minuto
    // Chi ascolta in quel punto sente quella trasmissione? Il raggio contro il terreno, con la Terra curva: dossier 23 §5.2
    Ricezione riceve(const Trasmissione& q, double x, double y, double z) const;
    AntennaRadio antenna_migliore(const Trasmissione& q, double x, double y, double z) const;   // da quale antenna arriva, se parla da terra
    static Ricezione collegamento(const Terreno& terreno, double xa, double ya, double za, double xb, double yb, double zb, double khz);

    int canale_del_volo(int volo) const { return volo >= 0 && volo < static_cast<int>(stati_.size()) ? stati_[static_cast<std::size_t>(volo)].canale : -1; }
    int canale_zona(const VoloCalendario& v, double x, double y, double z) const;
    // Per le prove: tiene tutto. E quante frasi non sono uscite in tempo: il canale era pieno
    void conserva(bool si) { conserva_ = si; }
    const std::vector<Trasmissione>& storico() const { return storico_; }
    int saltate() const { return saltate_; }

private:
    struct Messaggio {
        double voluto = 0, scade = 0;
        int priorita = 3, canale = -1, volo = -1;
        bool da_terra = false;
        std::string testo;
        EventoRadio evento = EventoRadio::chiamata;
        double valore = 0.0;
        std::vector<std::string> elementi;   // quel che il pilota ripete
        std::vector<Messaggio> seguito;      // chi risponde, dopo
        int ripetuto = 0;
        bool silenzio_dopo = false;          // MAYDAY: il settore tace
        bool non_raddoppia = false;
        // un ordine che cambia il piano: il volo lo esegue quando l'ha ricevuto e ripetuto
        bool ordine = false;
        double gradi = 0.0, durata_s = 0.0;
        double x = 0.0, y = 0.0, z = 0.0;    // chi parla, se non è un volo del calendario
    };
    struct Coda {
        std::vector<Messaggio> attesa;
        double libero_da = -1e18, silenzio_fino = -1e18, parlato = 0.0, parlato_t = 0.0;
        int volo_emergenza = -1;
    };
    enum class Fase : std::uint8_t { a_terra, partenza, rotta, avvicinamento, finale, arrivato };
    struct StatoVolo {
        bool visto = false;
        int canale = -1;
        Fase fase = Fase::a_terra;
        std::bitset<32> fatti;
        std::size_t ultimo_punto = 0;
    };
    struct Arrivo {
        double discesa = -1, z_discesa = 0, pila_in = -1, pila_out = -1, z_pila = 0, finale = -1, z_dopo_pila = 0;
    };

    void volo_passo(int i, const VoloCalendario& v, double t);
    void militare_passo(int i, const VoloCalendario& v, double t);
    Arrivo arrivo_di(const VoloCalendario& v) const;
    void passa_a(int i, const VoloCalendario& v, double t, int verso, const std::string& parole_prima = {});   // il cambio di frequenza: «contatti…», read-back, chiamata iniziale
    void metti(Messaggio m);
    void servi(int k, double t);
    double emetti(const Messaggio& m, double t0, bool doppia);   // restituisce quando finisce tutto lo scambio
    double risposta(const Messaggio& m, double t0);
    void atis(int k, double t);
    double pos_e_durata(Trasmissione& q) const;
    double caso(std::uint64_t a, std::uint64_t b = 0) const;
    std::string quota(double z) const;                // «LIVELLO 350», «QUOTA 4500 PIEDI»
    std::string pista(int aeroporto) const;
    std::string qnh() const;
    std::string vento() const;
    std::string aeroporto(int a) const;
    std::string lettera_atis(double t) const;
    std::string dove(double x, double y) const;       // «30 KM A EST DI FUL»
    int volo_di(const std::string& nominativo, double t) const;

    const Terreno* terreno_ = nullptr;
    const CalendarioAereo* calendario_ = nullptr;
    std::uint64_t seme_ = 0;
    std::vector<CanaleRadio> canali_;
    std::vector<Coda> code_;
    std::vector<StatoVolo> stati_;
    std::vector<int> torre_, terra_, radar_, partenze_, atis_;   // per aeroporto; e i canali ATIS
    int preimpostati_ = 0;
    std::vector<std::uint64_t> coppie_;
    std::vector<Ordine> ordini_;
    bool ricevuto_ = false;   // l'ultimo read-back: l'equipaggio ha capito
    std::deque<Trasmissione> recenti_;
    std::vector<Trasmissione> storico_;
    StatoMeteo meteo_;
    double t_ = 0.0;
    std::uint64_t numero_ = 0, estrazioni_ = 0;
    int saltate_ = 0;
    bool conserva_ = false;
};

}  // namespace prizrak
