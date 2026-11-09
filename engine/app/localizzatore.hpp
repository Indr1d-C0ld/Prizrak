#pragma once
// Il localizzatore del Prizrak (nodo 77, regola guidate_077): un ricevitore interno passivo, sul modello della Fantasmagoriya (dossier 02 §4.3, §7;
// 29 §5.5; 33 §2.6). È una FINZIONE dichiarata, già prevista dal dossier 03 §8.3: il Prizrak non ha piloni per il contenitore vero. Sente i radar
// accesi davanti entro ±30° dall'asse [B], in due sottobande scelte a terra fra le quattro del cercatore della Kh-58; dà la direzione con un errore
// di 2–3° (STIMA) e il tipo dalla libreria della Beryoza, con i suoi limiti. Non misura la distanza: la stima dal rilievo che cambia mentre l'aereo
// si sposta, o dalla lista dei bersagli se il radar è una voce nota. Non emette. Dati in data/sensori/localizzatore.toml; deterministico: l'errore
// di ogni radar viene dal seme della sortita

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "guidate.hpp"

namespace prizrak {

class Terreno;

struct DatiLocalizzatore {
    std::vector<Sottobanda> bande;            // A, A', B, C
    std::array<std::string, 2> di_serie{"A", "C"};   // le due sottobande montate a terra di serie
    double campo_az_deg = 30.0, el_min_deg = -47.0, el_max_deg = 10.0;
    double errore_deg = 2.5;
    double sensibilita_dbm = -65.0, guadagno_dbi = 10.0, perdite_db = 3.0;
    double portata_max_m = 150000.0;
    double stima_s = 10.0, stima_deg = 3.0, stima_errore = 0.15;   // il rilievo che cambia: dopo tanto e tanto, la distanza con quell'errore
    static DatiLocalizzatore carica(const std::string& percorso);   // lancia std::runtime_error
};

// Un radar acceso visto da fuori, come lo dà la difesa: quel che serve a sentirlo
struct RadarSentibile {
    int indice = -1;                 // in DifesaAerea::radar()
    double x = 0, y = 0, z = 0;
    double f_ghz = 0.0, potenza_kw = 0.0, guadagno_dbi = 0.0, lobi_laterali_db = -30.0;
    bool acceso = false, su_di_noi = false, onda_continua = false;
    double dist_lista_m = -1.0;      // la distanza dalla voce della lista che gli corrisponde, con l'errore della lista; −1 se non c'è
};

// Un radar sentito: direzione misurata dall'asse dell'aereo (gradi, a destra e in su), banda, tipo e distanza stimata
struct Emettitore {
    int indice = -1;
    double az = 0.0, el = 0.0;
    double x = 0, y = 0, z = 0;      // dove è davvero (per la guida e le prove: mai mostrato al pilota)
    double f_ghz = 0.0;
    std::string banda;               // la sottobanda del localizzatore che lo sente
    char tipo = 0;                   // lettera della libreria della Beryoza, o 0
    double distanza_m = -1.0;        // stimata; −1 non si sa
    double sentito_s = 0.0;          // da quanto lo sente di fila
};

class Localizzatore {
public:
    void imposta(const DatiLocalizzatore& d, std::uint64_t seme) { d_ = d, seme_ = seme, sentiti_.clear(); }
    void azzera() { sentiti_.clear(); }
    // Un passo: l'aereo (posizione, versori avanti, destra, giù nel mondo), le sottobande montate, quale delle due è accesa (1, 2, 3 tutte e due; 0
    // spento), i radar che ci sono. Chi tace sparisce subito (08 §3.7.3)
    void passo(double dt, const std::array<double, 3>& pos, const std::array<double, 3>& avanti, const std::array<double, 3>& destra,
               const std::array<double, 3>& giu, const std::array<std::string, 2>& sottobande, int acceso, const std::vector<RadarSentibile>& radar,
               const Terreno& terreno);
    const std::vector<Emettitore>& sentiti() const { return sentiti_; }
    const Emettitore* trova(int indice) const;
    const DatiLocalizzatore& dati() const { return d_; }

private:
    DatiLocalizzatore d_;
    std::uint64_t seme_ = 1986;
    std::vector<Emettitore> sentiti_;
    struct Traccia {
        int indice;
        double s, rilevamento_0;
    };
    std::vector<Traccia> tracce_;    // per stimare la distanza dal rilievo che cambia
};

}  // namespace prizrak
