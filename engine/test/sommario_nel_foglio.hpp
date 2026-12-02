#pragma once
// Correzione 0.89.1 (docs/07 §6, D53 e D73): il sommario del debriefing sta nel foglio. Lo chiamano i voli interi della suite alla fine del
// volo: ogni riga a penna sotto il voto ha l'inchiostro dentro la sua larghezza (misurato col carattere vero) e sopra il fondo del foglio, o
// sopra la riga della pagina; nessuna parola delle osservazioni si perde; PagGiù e PagSu arrivano a tutte le pagine e non oltre.

#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/caratteri.hpp"
#include "missione.hpp"
#include "scena_missione.hpp"

namespace prizrak::prova_0891 {

inline std::vector<std::string> parole(const std::string& s) {
    std::vector<std::string> o;
    std::istringstream i(s);
    for (std::string p; i >> p;) o.push_back(p);
    return o;
}

// m deve essere sul debriefing; torna quante pagine ha il sommario
inline int sommario_nel_foglio(ScenaMissione& m) {
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    static const Carattere penna = Carattere::carica(std::string(PRIZRAK_DATI) + "/stile/caratteri/gost_b10i.fnt");
    const auto pagine = m.pagine_sommario();
    const int n = static_cast<int>(pagine.size());
    const int fondo = n > 1 ? ScenaMissione::RIGA_PAGINA_SOMMARIO.y - 1 : 433;   // il foglio del sommario va da 22 a 434
    std::vector<std::string> scritte;
    int righe = 0;
    for (const auto& p : pagine)
        for (const auto& r : p) {
            ++righe;
            const Carattere::Ingombro g = penna.ingombro(r.testo);
            CHECK_MESSAGE(r.x + g.dx + g.w <= r.x + r.larghezza, "riga troppo larga: «" << r.testo << "»");
            CHECK_MESSAGE(r.x + r.larghezza <= 336 + 292, "larghezza oltre il foglio: «" << r.testo << "»");
            CHECK_MESSAGE(r.y + g.dy + g.h - 1 <= fondo, "riga sotto il fondo: «" << r.testo << "» a " << r.y);
            CHECK(r.y + g.dy >= 22);
            for (const auto& w : parole(r.testo)) scritte.push_back(w);
        }
    std::vector<std::string> attese;
    for (const auto& o : m.missione().osservazioni())
        for (const auto& w : parole(o)) attese.push_back(w);
    CHECK(scritte == attese);   // nessuna parola persa, nessuna in più, nell'ordine
    // PagGiù fino all'ultima pagina, e oltre non va; PagSu torna alla prima
    ComandiBanco giu, su, niente;
    giu.bersaglio = 1, su.bersaglio = -1;
    CHECK(m.pagina_debriefing() == 0);
    CHECK(m.pagina_sommario() == 0);
    for (int k = 1; k < n + 2; ++k) {
        m.passo(giu, 1.0 / 60.0);
        m.passo(niente, 1.0 / 60.0);
        CHECK(m.pagina_sommario() == std::min(k, n - 1));
    }
    for (int k = 0; k < n + 1; ++k) m.passo(su, 1.0 / 60.0);
    CHECK(m.pagina_sommario() == 0);
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    MESSAGE(m.missione().dati().nome << ": sommario in " << n << (n == 1 ? " pagina, " : " pagine, ") << righe << " righe a penna");
    return n;
}

}  // namespace prizrak::prova_0891
