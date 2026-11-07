#pragma once
// Dopo la caduta: chi arriva, e quando (nodo 67; dossier 24 §P6, tempi da tarare, STIMA [B]). Senza stato: gli stessi dati, gli stessi numeri estratti da chi chiama, lo stesso esito.
// Non è un'altra simulazione: quel che succede nelle ore dopo la fine del volo, per il debriefing e per la sortita dopo.

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace prizrak {

struct Caduta {
    enum class Pilota { a_bordo_morto, illeso, ferito, morto };
    enum class Rottame { nessuno, bruciato, intero, in_acqua };
    bool ovest = false, notte = false, in_acqua = false, radio = false, guerra = false;
    double bosco = 0.0, abitato = 0.0;   // quanto ce n'è attorno, da 0 a 1
    double km_dal_confine = 100.0;       // quello interno, per chi cammina
    double km_nostra_base = 100.0;       // il Mi-8 più vicino: si conta solo all'est
    Pilota pilota = Pilota::a_bordo_morto;
    Rottame rottame = Rottame::nessuno;
};

struct EsitoRicerca {
    enum class Pilota { nessuno, recuperato, passato, preso, trovato_morto, non_trovato };
    double testimone_min = 0.0, militari_min = 0.0, pilota_min = 0.0;
    Pilota pilota = Pilota::nessuno;
    std::vector<std::string> righe;   // per il debriefing, in ordine di tempo
    std::string notizia;              // per il comando, prima della sortita dopo
};

// In ore e minuti, per la gente
inline std::string tempo_ricerca(double minuti) {
    if (minuti < 60.0) return std::to_string(std::lround(std::max(minuti, 1.0))) + " minuti";
    const long h = std::lround(minuti / 60.0);
    return h == 1 ? std::string("un'ora") : std::to_string(h) + " ore";
}

inline EsitoRicerca ricerca(const Caduta& c, const std::array<double, 4>& u) {
    const auto fra = [](double a, double b, double f) { return a + (b - a) * std::clamp(f, 0.0, 1.0); };
    EsitoRicerca e;
    // Quanto è nascosto: da 0, giorno e città, a 1, notte e bosco. La tabella del dossier ha i due estremi: in mezzo si sta in mezzo
    const double nascosto = std::clamp(0.45 * (c.notte ? 1.0 : 0.0) + 0.55 * c.bosco - 0.5 * c.abitato + 0.15, 0.0, 1.0);
    if (c.ovest) {
        e.testimone_min = fra(fra(5.0, 30.0, nascosto), fra(15.0, 60.0, nascosto), u[0]);
        e.militari_min = fra(fra(30.0, 60.0, nascosto), fra(60.0, 180.0, nascosto), u[1]);
        e.pilota_min = fra(fra(60.0, 240.0, nascosto), fra(720.0, 1440.0, nascosto), u[2]);
        if (c.radio) e.pilota_min /= 3.0;   // chi trasmette si fa trovare, e non solo dai suoi
    } else {
        e.testimone_min = fra(15.0, 60.0, u[0]);
        e.militari_min = fra(60.0, 120.0, u[1]);
        e.pilota_min = fra(60.0, 360.0, u[2]) + c.km_nostra_base / 220.0 * 60.0 * 0.5;   // Mi-8: 220 km/h, STIMA; col prontamento già nella forbice
    }
    if (c.in_acqua) e.testimone_min *= 2.0, e.militari_min *= 1.5;   // un lago di notte non lo guarda nessuno: STIMA

    const bool vivo = c.pilota == Caduta::Pilota::illeso || c.pilota == Caduta::Pilota::ferito;
    if (c.pilota == Caduta::Pilota::a_bordo_morto) {
        e.pilota = EsitoRicerca::Pilota::nessuno;
    } else if (!c.ovest) {
        e.pilota = vivo ? EsitoRicerca::Pilota::recuperato : EsitoRicerca::Pilota::trovato_morto;
    } else if (!vivo) {
        e.pilota = EsitoRicerca::Pilota::trovato_morto;
    } else {
        // A piedi, di notte, nel bosco: 2 km all'ora, e ferito la metà. STIMA. Se arriva al confine prima che lo trovino, è passato: quel confine, però, è il più sorvegliato d'Europa
        const double kmh = c.pilota == Caduta::Pilota::ferito ? 1.0 : 2.0;
        const double ci_vuole = c.km_dal_confine / kmh * 60.0;
        e.pilota = ci_vuole < e.pilota_min && u[3] < 0.5 ? EsitoRicerca::Pilota::passato : EsitoRicerca::Pilota::preso;
    }

    const std::string da = c.ovest ? "La NATO" : "I nostri";
    if (c.rottame != Caduta::Rottame::nessuno) {
        e.righe.push_back("Primo testimone dopo " + tempo_ricerca(e.testimone_min) + (c.in_acqua ? ": qualcosa è caduto in acqua." : "."));
        const char* cosa = c.rottame == Caduta::Rottame::intero ? "l'aereo quasi intatto" : c.rottame == Caduta::Rottame::in_acqua ? "il punto dove è affondato" : "il rottame bruciato";
        e.righe.push_back(da + (c.ovest ? " sul posto" : " sul posto") + " dopo " + tempo_ricerca(e.militari_min) + ": " + cosa + ".");
    }
    switch (e.pilota) {
        case EsitoRicerca::Pilota::recuperato: e.righe.push_back("Un Mi-8 recupera il pilota dopo " + tempo_ricerca(e.pilota_min) + "."); break;
        case EsitoRicerca::Pilota::passato: e.righe.push_back("Il pilota cammina di notte e ripassa il confine: " + tempo_ricerca(c.km_dal_confine / (c.pilota == Caduta::Pilota::ferito ? 1.0 : 2.0) * 60.0) + " a piedi."); break;
        case EsitoRicerca::Pilota::preso: e.righe.push_back("La NATO prende il pilota vivo dopo " + tempo_ricerca(e.pilota_min) + (c.radio ? ": la sua radio l'ha fatto trovare." : ".")); break;
        case EsitoRicerca::Pilota::trovato_morto: e.righe.push_back(std::string(c.ovest ? "La NATO" : "I nostri") + " trovano il corpo dopo " + tempo_ricerca(e.pilota_min) + "."); break;
        default: break;
    }
    if (c.ovest && c.rottame != Caduta::Rottame::nessuno)
        e.notizia = c.rottame == Caduta::Rottame::in_acqua ? "Il relitto è in acqua, oltre il confine: specialisti e sommozzatori in zona, una settimana al più"
                                                           : "Il rottame è oltre il confine: specialisti NATO sul posto, voli di ricerca sulla zona";
    else if (e.pilota == EsitoRicerca::Pilota::preso)
        e.notizia = "Il pilota è nelle loro mani: non si nega più";
    else if (!c.ovest && c.rottame != Caduta::Rottame::nessuno)
        e.notizia = "Il rottame è da noi: zona chiusa, un Mi-8 sul posto, si porta via tutto";
    return e;
}

}  // namespace prizrak
