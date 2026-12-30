#pragma once
// Il foglio della telemetria (nodo 121): la strisciata del registratore stesa sulle due pagine del quaderno, con le sue fasce sullo stesso asse del tempo, il cursore,
// il confronto con un'altra sortita e la carta della rotta; a destra i numeri. Che cosa si guarda lo sceglie il quaderno (quaderno_telemetria.cpp): qui ci sono
// solo i conti e il disegno. Legge `TelemetriaVolo` e basta: quello che non c'è è «—».

#include <array>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "disposizioni.hpp"
#include "foglio_carta.hpp"
#include "grafica/caratteri.hpp"
#include "grafici.hpp"
#include "telemetria_volo.hpp"
#include "vista_carta.hpp"

namespace prizrak {

class Luoghi;
class Terreno;

// Le grandezze che si leggono al cursore, nell'ordine della colonna
struct GrandezzaTel {
    const char* nome;
    const char* unita;
    int decimali;
    double minimo;      // la scala non si stringe di più
    double giro;        // 360: è una direzione, e minimo, massimo e media non vogliono dire niente
    bool da_zero;       // la scala comprende lo zero
    int campo;          // CampoTel, o −1 per il consumo
};
inline constexpr int N_GRANDEZZE_TEL = 17;
enum class Grandezza : std::uint8_t { quota, sul_suolo, vi, mach, vario, carico, incidenza, rollio, beccheggio, prua, giri, pb, carburante, consumo, tracce, illuminato, beryoza };
const GrandezzaTel& dati_grandezza(Grandezza g);
std::string numero_tel(double v, int decimali);   // con la virgola, e il meno vero

// Quasi fermi l'incidenza è la direzione del vento sull'aereo, anche oltre i cento gradi: sotto questa velocità non si mostra. Nel file e nel .csv c'è
inline constexpr double INCIDENZA_DA_KMH = 60.0;
// Le serie di una telemetria, già in numeri; dove manca un campione c'è NaN
struct SerieTel {
    std::shared_ptr<const TelemetriaVolo> t;
    std::array<std::vector<double>, N_GRANDEZZE_TEL> v;
    std::vector<double> suolo;
    std::array<bool, N_GRANDEZZE_TEL> tagliata{};   // almeno un campione fuori dalla portata
    explicit SerieTel(std::shared_ptr<const TelemetriaVolo> q);
    const std::vector<double>& di(Grandezza g) const { return v[static_cast<std::size_t>(g)]; }
    int campioni() const { return t->campioni(); }
};

struct TrattoTel {   // minimo, massimo e media di una grandezza in un tratto
    std::optional<double> minimo, massimo, media;
};
TrattoTel tratto_tel(const std::vector<double>& v, int da, int a);   // compresi

class FoglioTelemetria {
public:
    enum class Foglio : std::uint8_t { volo, assetto, motori, esposizione, rotta };
    static constexpr int N_FOGLI = 5;
    // A che cosa si allineano due sortite: la prima volta di ciascuna
    enum class Momento : std::uint8_t { decollo, confine, sgancio, traccia, a_terra };
    static constexpr int N_ALLINEA = 5;

    // Che cosa si guarda. Cambiando la prima si torna a tutto il volo; `b` può mancare
    void imposta(std::shared_ptr<const TelemetriaVolo> a, std::shared_ptr<const TelemetriaVolo> b, bool da_capo);
    void terreno(const Terreno* t, const Luoghi* l, const std::vector<std::array<double, 2>>* confine);   // di chi li ha: prima di buttarli, terreno(nullptr...)
    bool vuoto() const { return !a_; }
    bool a_confronto() const { return a_ && b_; }
    const SerieTel* prima() const { return a_.get(); }
    const SerieTel* seconda() const { return b_.get(); }

    Foglio foglio() const { return foglio_; }
    void foglio(Foglio f) { foglio_ = f, cima_ = 0; }
    Momento allinea() const { return allinea_; }
    bool si_allinea(Momento q) const;             // ce l'hanno tutte e due
    void allinea(Momento q);
    void allinea_dopo();                          // la prossima che vale per tutte e due
    int spostamento() const { return sposta_; }   // il campione i della prima sta con i + spostamento della seconda

    // Il tempo si conta in campioni della prima; col confronto si può uscire dai suoi
    int primo() const;
    int ultimo() const;
    int cursore() const { return cursore_; }
    void cursore(int u);                          // la finestra lo segue
    void evento(int verso);                       // al prossimo evento, delle due
    int da() const { return f_.da; }
    int a() const { return f_.a(); }   // l'ultimo che si vede
    void finestra(int da, int quanti);
    void ingrandisci(int verso, int fermo);       // +1 più vicino; `fermo` resta dov'è
    void scorri(int campioni);
    void tutto() { finestra(primo(), ultimo() - primo() + 1); }
    bool tutto_in_vista() const { return f_.da <= primo() && a() >= ultimo(); }
    bool altri_radar() const { return foglio_ == Foglio::esposizione && radar_ > radar_visti_; }   // sul foglio ESPOSIZIONE non ci stanno tutti
    void altri_radar_dopo() { cima_ = cima_ + radar_visti_ >= radar_ ? 0 : cima_ + radar_visti_; }

    std::optional<double> al_cursore(Grandezza g, bool seconda) const;
    TrattoTel nel_tratto(Grandezza g, bool seconda) const;
    std::uint32_t passo_al_cursore() const;       // del nastro della prima
    double zero_del_tempo() const;                // il campione da cui si conta
    static std::uint32_t passo_di(const TelemetriaVolo& t, Momento q, bool* c_e = nullptr);
    static const char* nome(Foglio f);
    static const char* dal(Momento q);   // «DAL DECOLLO»
    std::string da_quando() const;       // da che cosa si conta il tempo, com'è scritto sul foglio: «DALL'INIZIO» se si comincia in volo
    std::vector<Grandezza> grandezze() const;     // quelle del foglio che si guarda

    // Il mouse: vero se il punto era suo
    bool clic(int x, int y);
    bool rotella(int x, int y, int verso);        // +1 ingrandisce

    struct Caratteri {
        const Carattere &b7, &b10, &b10i, &a14;
    };
    void disegna(Tela& t, const Caratteri& f);
    bool in_attesa() const { return stesura_.valid(); }   // la carta si sta stendendo: si ridisegna quando è pronta
    bool pronta();                                        // la carta è arrivata adesso
    void aspetta();                                       // prima di lasciare il terreno a chi l'ha
    const VistaCarta* vista_carta() const { return carta_ ? &carta_->vista : nullptr; }   // per le prove: quella stesa per ultima
    void subito(bool si) { subito_ = si; }                // per le istantanee e le prove: la carta si aspetta

private:
    struct Segno {   // un evento sull'asse
        int u = 0;
        std::string testo, corto;
        bool seconda = false;
        int peso = 0;
    };
    struct Scritto {   // dove sta il nome di un evento, per il mouse
        Rettangolo r;
        int u = 0;
    };
    struct Testata {   // il nome di un grafico: si scrive per ultimo, sopra le righe degli eventi e del cursore
        int x = 0, y = 0;
        std::string testo;
        int colore = 0;
        bool a_destra = false;
    };
    std::vector<Testata> testate_;
    std::vector<Segno> segni() const;
    std::vector<Scritto> scritti_;
    void segna_sposta();
    void disegna_eventi(Tela& t, const Caratteri& f, const grafici::Asse& a);
    void disegna_fascia(Tela& t, const Caratteri& f, const grafici::Asse& a, Grandezza q, int y, int posto);   // un grafico, con la sua testata
    void disegna_fasce(Tela& t, const Caratteri& f, const grafici::Asse& a);
    void disegna_strisce(Tela& t, const Caratteri& f, const grafici::Asse& a, int y);
    void disegna_esposizione(Tela& t, const Caratteri& f, const grafici::Asse& a);
    void disegna_rotta(Tela& t, const Caratteri& f);
    void disegna_tutto_il_volo(Tela& t, const grafici::Asse& a);
    void disegna_numeri(Tela& t, const Caratteri& f);
    void stendi_carta();

    std::shared_ptr<const SerieTel> a_, b_;
    Foglio foglio_ = Foglio::volo;
    Momento allinea_ = Momento::decollo;
    int sposta_ = 0, cursore_ = 0, cima_ = 0, radar_ = 0, radar_visti_ = 0;
    grafici::Finestra f_;
    // la carta della rotta: si stende da sola, in disparte, e intanto resta quella di prima
    const Terreno* terreno_ = nullptr;
    const Luoghi* luoghi_ = nullptr;
    const std::vector<std::array<double, 2>>* confine_ = nullptr;
    struct Carta {
        FoglioCarta foglio;
        VistaCarta vista;
    };
    std::shared_ptr<Carta> carta_;
    std::future<std::shared_ptr<Carta>> stesura_;
    bool subito_ = false;
};

}  // namespace prizrak
