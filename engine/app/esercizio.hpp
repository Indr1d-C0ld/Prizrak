#pragma once
// L'addestramento (nodo 71; visione §10.6, dossier 05 §3.2 e §4, dossier 25 §E): un esercizio numerato, a fasi, come nel corso d'addestramento sovietico.
// Ogni fase ha un compito, una condizione che la chiude e le misure da tenere: per ciascuna lo scarto peggiore, e il voto dalle soglie del 5, del 4 e
// del 3. Oltre la terza soglia è 2. Il voto del volo viene dagli elementi (PROPOSTA DI GIOCO): un elemento da 2 fa 2 tutto il volo; se no la media:
// da 4,5 in su è 5, se nessun elemento è sotto il 4; da 3,5 è 4; se no 3. Un esercizio non finito, fuori dalla sua zona o con l'aereo perso è da 2.
// Il volo libero non ha fasi né voto.
// Deterministico: avanza col passo della missione e legge solo lo stato del volo. Non tocca la simulazione.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "guida_atterraggio.hpp"

namespace prizrak {

class VoloProva;
struct PuntoRotta;

struct MisuraEsercizio {
    // quota: sul mare; altezza: sul suolo; sulla_pista: sopra la pista della Sosna; velocita: indicata, km/h; inclinazione: assoluta, gradi; prua; vz: m/s;
    // asse: di lato dall'asse della pista, m; sentiero e course: gradi, fra il marker interno e i 12,5 km; contatto: m/s al contatto; soglia: metri dopo la soglia
    // al contatto, dal valore; tempo: secondi dal tempo previsto del punto (valore < 0) o dal valore
    enum class Cosa : std::uint8_t { quota, altezza, sulla_pista, velocita, inclinazione, prua, vz, asse, sentiero, course, contatto, soglia, tempo };
    Cosa cosa = Cosa::quota;
    double valore = 0.0;
    std::array<double, 3> soglie{};   // gli scarti massimi per il 5, il 4 e il 3
    double dopo_s = 0.0;              // si comincia a misurare tanti secondi dopo l'inizio della fase
    static bool alla_fine(Cosa c) { return c == Cosa::contatto || c == Cosa::soglia || c == Cosa::tempo; }
    static const char* nome(Cosa c);        // per la scheda
    static const char* nome_file(Cosa c);   // com'è nel file
    static const char* unita(Cosa c);
    static std::string con_unita(Cosa c, const std::string& numero);   // «42 m», «4,5°»
    static bool da_nome(const std::string& s, Cosa& c);
};

struct FaseEsercizio {
    // in_aria: sopra il valore in metri sul suolo; quota, sulla_pista: arrivato al valore (±30 m); virata: girato di tanti gradi (negativi a sinistra);
    // durata: secondi; punto: passato il punto della rotta; korobochka: al punto della virata 1–4 (dossier 25 §E2); finale_km: sull'asse, a tanti km
    // dalla soglia; contatto: le ruote toccano; fermo: fermo sulla pista
    enum class Fine : std::uint8_t { in_aria, quota, sulla_pista, virata, durata, punto, korobochka, finale_km, contatto, fermo };
    std::string nome, compito;   // breve, per la scheda; il compito per intero, nella striscia in volo
    Fine fine = Fine::durata;
    double valore = 0.0;
    std::string punto;
    std::vector<MisuraEsercizio> misure;
    static bool da_nome(const std::string& s, Fine& f);
    static const char* nome_fine(Fine f);
};

struct DatiEsercizio {
    std::string numero, classe;   // «1»; «3ª CLASSE»
    bool libero = false;          // il volo libero: niente fasi, niente voto
    double zona_x = 0.0, zona_y = 0.0, zona_raggio_m = 0.0;   // fuori da qui l'esercizio è da 2; 0: nessuna zona
    double zona_lat = 0.0, zona_lon = 0.0;
    std::vector<FaseEsercizio> fasi;
    bool attivo() const { return libero || !fasi.empty(); }
};

class Esercizio {
public:
    struct Elemento {
        MisuraEsercizio m;
        double peggio = -1.0;   // lo scarto peggiore; −1 se non misurato
        int voto = 0;           // 0 se non misurato
    };
    struct Risultato {
        double inizio = -1.0, fine = -1.0;
        std::vector<Elemento> elementi;
        bool fatta() const { return fine >= 0.0; }
        int voto() const;       // il più basso dei suoi elementi; 5 se non ne ha
    };

    Esercizio() = default;
    Esercizio(const DatiEsercizio& d, const std::vector<PuntoRotta>& rotta, double raggio_punto_m);

    bool attivo() const { return d_.attivo(); }
    bool libero() const { return d_.libero; }
    const DatiEsercizio& dati() const { return d_; }
    // un passo dopo quello del volo; t è il tempo della missione
    void passo(const VoloProva& v, double t);
    int fase() const { return fase_; }   // quella in corso; = numero delle fasi a esercizio finito
    bool compiuto() const { return d_.attivo() && !d_.libero && fase_ >= static_cast<int>(d_.fasi.size()); }
    bool fuori_zona() const { return fuori_zona_; }
    const std::vector<Risultato>& risultati() const { return ris_; }
    int voto(bool aereo_perso) const;    // 2–5; 0 nel volo libero
    // per la striscia in volo: il compito della fase, e le misure com'erano all'ultimo passo
    std::string compito() const;
    std::vector<std::string> letture() const { return letture_; }
    // per la scheda del debriefing: una riga per fase, «3. Sottovento», e una con le misure, «quota 42 m · vel. 18 km/h»
    std::string riga_misure(int fase) const;

private:
    double misura(const MisuraEsercizio& m, const VoloProva& v, double t, const FaseEsercizio& f, bool& valida) const;
    bool chiusa(const FaseEsercizio& f, const VoloProva& v, double t) const;

    DatiEsercizio d_;
    std::vector<std::array<double, 3>> punti_;   // per fase con fine «punto»: x, y, tempo previsto
    double raggio_punto_m_ = 2000.0;
    GuidaAtterraggio korobochka_;
    bool pista_pronta_ = false;
    std::vector<Risultato> ris_;
    int fase_ = 0;
    double girato_ = 0.0, prua_prima_ = 0.0, quota_prima_ = 0.0;
    bool decollato_ = false, fuori_zona_ = false;
    std::vector<std::string> letture_;
};

}  // namespace prizrak
