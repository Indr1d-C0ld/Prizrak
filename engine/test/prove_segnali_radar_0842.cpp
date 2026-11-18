#include <cstdio>

#include "doctest.h"
#include "nato_prova.hpp"
#include "nucleo/radar.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Correzione 0.84.2, punto 6: i caccia di notte a luci spente. La domanda dell'incarico: il radar di bordo dei caccia vede il Prizrak secondo
// la sua firma, e non a distanza fissa? Sì: il contatto viene dalla fisica del radar che c'è (nucleo/radar.*) con la firma del Prizrak; i 3 km
// di `radar_vicino_m` sono solo la distanza a cui il pilota, che il contatto l'ha già, decide di mettersi in coda. Qui si misura, coi pezzi
// veri (i radar dei dati, la firma vera, il Prizrak in volo), fin dove il Sapfir-23 del MiG-23 e l'APG-63 dell'F-15 tengono una traccia sul
// Prizrak visto da dietro e di fronte, con la firma vera e con quella delle prove (×1000). È una misura, non una soglia: la prova chiede solo
// che la firma conti.
namespace {

// la distanza più grande, fra quelle provate, a cui quel radar apre una traccia sul Prizrak in venti secondi; 0 se a nessuna
double portata_km(const std::string& radar, const VoloProva& v, bool di_fronte) {
    BersaglioRadar io = v.bersaglio();
    REQUIRE(io.id == 1);
    const double prua = std::atan2(io.vx, io.vy), ax = std::sin(prua), ay = std::cos(prua);
    for (const double km : {150.0, 110.0, 80.0, 60.0, 45.0, 35.0, 25.0, 18.0, 12.0, 8.0, 5.0, 3.0, 2.0, 1.2, 0.8, 0.5}) {
        // di fronte: il caccia davanti al Prizrak, che gli viene incontro; da dietro: il caccia in coda, che lo guarda allontanarsi
        const double sx = io.x + (di_fronte ? ax : -ax) * km * 1000.0, sy = io.y + (di_fronte ? ay : -ay) * km * 1000.0;
        Radar r(DatiRadar::carica(DATI + "/radar/" + radar + ".toml"), 700, sx, sy, io.z, (di_fronte ? prua + 3.14159265358979 : prua) / G);
        r.accendi(true);
        r.posiziona(sx, sy, io.z, (di_fronte ? prua + 3.14159265358979 : prua) / G);
        std::vector<TracciaRadar> viste;
        for (int n = 0; n < 60 * 20 && viste.empty(); ++n) {
            r.passo(n * DT, DT, {io}, v.firma(), v.terreno(), 1986);
            r.tracce(viste);
        }
        if (!viste.empty()) return km;
    }
    return 0.0;
}

}  // namespace

TEST_CASE("segnali 0.84.2, i caccia di notte: il radar di bordo prende il Prizrak secondo la sua firma, non a distanza fissa (misura coi radar e la firma veri)") {
    double misure[2][2][2] = {};   // radar, firma (vera, ×1000), aspetto (da dietro, di fronte)
    const char* radar[2] = {"sapfir23", "apg63"};
    for (int f = 0; f < 2; ++f) {
        VoloProva v(DATI);
        RegoleVolo reg = v.regole();
        reg.firma = f == 0 ? 1.0 : 1000.0;
        v.imposta_regole(reg);
        v.imposta_ora(23.0 * 3600.0);
        v.imposta_partenza(51.42, 11.70, 3000.0, 0.0);
        ComandiBanco k;
        k.volo.quota = true;
        v.passo(k, DT);
        for (int i = 0; i < 30; ++i) v.passo({}, DT);
        for (int q = 0; q < 2; ++q)
            for (int a = 0; a < 2; ++a) misure[q][f][a] = portata_km(radar[q], v, a == 1);
    }
    for (int q = 0; q < 2; ++q) {
        std::printf("  0.84.2, %s sul Prizrak a 3000 m: firma vera da dietro %.1f km, di fronte %.1f km; firma ×1000 da dietro %.1f km, di fronte %.1f km\n", radar[q], misure[q][0][0], misure[q][0][1], misure[q][1][0], misure[q][1][1]);
        MESSAGE(radar[q] << " sul Prizrak a 3000 m: firma vera, da dietro " << misure[q][0][0] << " km, di fronte " << misure[q][0][1] << " km; firma ×1000, da dietro " << misure[q][1][0] << " km, di fronte " << misure[q][1][1] << " km");
        // la firma conta: con quella vera la portata è più corta che con quella gonfiata delle prove, da tutte e due le parti
        CHECK(misure[q][0][0] <= misure[q][1][0]);
        CHECK(misure[q][0][1] < misure[q][1][1]);   // di fronte, dove il Prizrak è più piccolo, la differenza si vede sempre
        CHECK(misure[q][1][0] > 3.0);   // con la firma delle prove il contatto c'è ben prima dei 3 km a cui il pilota si mette in coda
    }
}
