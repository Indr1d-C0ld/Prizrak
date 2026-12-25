#pragma once
// Il profilo della rotta nel briefing (1.12.0, nodo 114): il terreno sotto la rotta e, punto per punto, la quota da cui in su almeno uno dei radar noti è in
// linea di vista. La visibilità è quella del gioco (Radar::linea_di_vista: la griglia del terreno, i crateri, la Terra di raggio 4/3) coi limiti in
// elevazione dell'antenna (Radar::stima), risolta per la quota invece che provata quota per quota.
//
// Dice solo la linea di vista, che non è la scoperta: quella dipende da portata, aspetto, eco del suolo e da chi guarda. Non entra nella simulazione né sul
// nastro, e non sa niente che la carta del briefing non mostri: i radar glieli dà chi disegna la carta.

#include <array>
#include <string>
#include <vector>

namespace prizrak {

class Terreno;

struct RadarNoto {
    double x = 0.0, y = 0.0, z = 0.0;        // l'antenna, m
    double el_min = -1.0, el_max = 85.0;     // gradi
    double schermo_m = 0.0;                  // oltre, lo schermo non mostra niente; 0: nessun limite
    std::string nome;
    bool operator==(const RadarNoto&) const = default;
};

// La fascia di quote in cui un punto è in vista di quel radar: vuota se sotto > sopra
struct FasciaVista {
    double sotto = 1e9, sopra = -1e9;
    bool c_e() const { return sotto <= sopra; }
    bool contiene(double z) const { return z >= sotto && z <= sopra; }
};
FasciaVista fascia_vista(const RadarNoto& r, const Terreno& t, double x, double y);

struct ProfiloRotta {
    static constexpr int CAMPIONI = 232;          // uno per colonna del grafico
    static constexpr double ALTEZZA_M = 200.0;    // la riga di riferimento: la più bassa che il SAU tiene da solo sul terreno
    struct Campione {
        double s = 0.0, x = 0.0, y = 0.0, suolo = 0.0;
        double nascosta = 1e9;   // la quota sul mare sotto cui nessun radar noto è in linea di vista; 1e9: nessuno lo è mai
        int radar = -1;          // di chi è quella quota
        bool visto = false;      // a ALTEZZA_M sul terreno c'è almeno un radar in linea di vista
    };
    std::vector<Campione> campioni;
    std::vector<double> punti_s;   // dove cadono i punti della rotta, lungo la strada
    double lungo = 0.0, visto_m = 0.0;
    // la chiave: con questi stessi ingressi non si rifà
    std::vector<std::array<double, 2>> rotta;
    std::vector<RadarNoto> radar;
    bool uguale(const std::vector<std::array<double, 2>>& q, const std::vector<RadarNoto>& r) const { return q == rotta && r == radar; }
};
ProfiloRotta calcola_profilo(const Terreno& t, const std::vector<std::array<double, 2>>& rotta, const std::vector<RadarNoto>& radar);

}  // namespace prizrak
