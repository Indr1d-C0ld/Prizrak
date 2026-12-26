#pragma once

// Nodo 115: la spia delle scritte del nodo 114, da usare anche fuori da doctest (gli strumenti che rivedono tutti i nastri di riferimento)

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "scena.hpp"

namespace prizrak {

// Ogni scritta sta in un foglio, nessun foglio ne taglia una, e nessuna sta sopra un'altra. I nomi dentro un riquadro ritagliato (le carte) non contano
// per il bordo: li taglia la cornice, come sulla carta F3. Due righe possono toccarsi di due punti: è la gamba di una «g» accanto alla cima di una «l»
inline int scritte_fuori_posto(Scena& s, const std::string& nome, std::vector<std::string>& difetti, std::vector<std::string>* testi = nullptr) {
    Tela t;
    SpiaScritte spia;
    spia_scritte = &spia;
    s.disegna(t, 1.0, {});
    spia_scritte = nullptr;
    int male = 0;
    const auto dice = [&](const std::string& che) {
        ++male;
        difetti.push_back(nome + ": " + che);
    };
    std::vector<SpiaScritte::Scritta> v;
    for (const auto& q : spia.scritte) {
        // l'alone scrive lo stesso testo più volte attorno al suo posto: ne vale uno
        if (std::any_of(v.begin(), v.end(), [&](const auto& p) { return p.testo == q.testo && std::abs(p.x - q.x) <= 4 && std::abs(p.y - q.y) <= 4; })) continue;
        v.push_back(q);
    }
    for (const auto& q : spia.tagliate)
        if (!q.ritagliata) dice("un foglio taglia «" + q.testo + "»");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& q = v[i];
        if (!q.ritagliata && std::none_of(spia.fogli.begin(), spia.fogli.end(), [&](const auto& f) { return q.x > f.x && q.y > f.y && q.x + q.w < f.x + f.w && q.y + q.h < f.y + f.h; }))
            dice("«" + q.testo + "» esce dal suo foglio (" + std::to_string(q.x) + "," + std::to_string(q.y) + ")");
        for (std::size_t k = 0; k < i; ++k) {
            const auto& p = v[k];
            const int dx = std::min(p.x + p.w, q.x + q.w) - std::max(p.x, q.x), dy = std::min(p.y + p.h, q.y + q.h) - std::max(p.y, q.y);
            if (dx > 2 && dy > 2) dice("«" + p.testo + "» e «" + q.testo + "» una sull'altra (" + std::to_string(q.x) + "," + std::to_string(q.y) + ")");
        }
    }
    if (testi)
        for (const auto& q : v) testi->push_back(q.testo);
    return male;
}

}  // namespace prizrak
