#include <cstdio>

#include "colonne.hpp"
#include "doctest.h"
#include "nato_prova.hpp"
#include "patto.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Correzione 0.84.2: la prova rimasta dal nodo 84 (catalogo D61), «la crisi sopra le colonne», dentro il volo vero. Le armi a vista delle colonne
// del Patto (una squadra Strela-2M e una Shilka sul primo mezzo d'ogni colonna) esistono solo in crisi e in guerra; non hanno interrogatore, e
// davanti a un aereo fuori dal piano decidono con la loro probabilità (32 §8.5), una volta per incontro. Le frequenze su molti semi stanno in
// prove_patto.cpp; qui si vola davvero sopra la colonna della 79ª corazzata, avanti e indietro, e si guarda che cosa decide a ogni passaggio.
// Nessun contenuto d'armi nuovo: è il comportamento della 0.84.0, visto dal volo.
namespace {

enum { PACE, CRISI, GUERRA };

struct Esito {
    int passaggi = 0, decisioni = 0, fuoco = 0, raffiche_o_lanci = 0;
    bool nel_piano = false, schiantato = false, pezzi = false;
    std::string fatti, perche;
};

// Passaggi avanti e indietro sopra la testa della colonna, a 500 m sul terreno: ogni volta si va dieci chilometri oltre, si vira e si torna,
// così fra un passaggio e l'altro l'arma lo perde per più d'un minuto, e ogni passaggio è un incontro nuovo
Esito sopra_la_colonna(int livello, int quanti_passaggi, double ora_h = 11.0) {
    Esito r;
    auto vp = std::make_unique<VoloProva>(DATI);
    VoloProva& v = *vp;
    RegoleVolo reg = v.regole();
    reg.danni = 2, reg.guasti_avionica = false;   // nessun danno: qui si contano le decisioni, e il volo deve continuare dopo un colpo
    v.imposta_regole(reg);
    if (livello == CRISI) {
        StatoTeatro s;
        s.tensione = 1.0;
        v.imposta_stato(s);
    }
    if (livello == GUERRA) v.guerra_aperta(true);
    if (livello == PACE) v.armi_ferme(true);
    v.imposta_ora(ora_h * 3600.0);
    v.imposta_partenza(50.93, 11.44, 900.0, 90.0);   // dieci chilometri a ovest della testa della colonna, verso di lei
    v.imposta_sole(290, ora_h, 50.93, 11.44);
    v.prova_esercitazione(0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    v.passo({}, DT);
    v.imposta_corridoi({}, 5.0);   // la finestra della sortita è scaduta: fuori dal piano
    REQUIRE(v.colonne());
    int primo = -1;
    for (const auto& c : v.colonne()->colonne())
        if (c.nome.find("79") != std::string::npos && c.fazione == "patto") primo = c.primo;
    REQUIRE(primo >= 0);
    bool verso_la_colonna = true;
    int oltre_da = 0;
    double prua_oltre = 0.0;
    for (int n = 0; n < 60 * 60 * 30 && r.passaggi < quanti_passaggi && !v.schiantato(); ++n) {
        const Istanza& testa = v.colonne()->istanze()[static_cast<std::size_t>(primo)];
        const auto& s = v.aereo().stato();
        const double d = std::hypot(testa.x - s.x, testa.y - s.y);
        if (verso_la_colonna && d < 400.0) verso_la_colonna = false, oltre_da = n, prua_oltre = v.aereo().prua(), ++r.passaggi, r.nel_piano = r.nel_piano || v.nel_piano_patto();
        if (!verso_la_colonna && n - oltre_da > 60 * 45) verso_la_colonna = true;
        const double prua = verso_la_colonna ? std::atan2(testa.x - s.x, testa.y - s.y) / G : prua_oltre;
        ComandiBanco q;
        q.volo.cloche_analogica = true;
        q.volo.cloche_x = std::clamp((std::clamp(std::remainder(prua - v.aereo().prua(), 360.0) * 2.0, -50.0, 50.0) - v.aereo().rollio()) / 60.0, -0.5, 0.5);
        // la quota: 500 m sopra il punto più alto dei prossimi tre chilometri (in mezzo alle colline non si vola guardando sotto di sé)
        double suolo = v.terreno().quota(s.x, s.y);
        for (const double avanti_m : {1000.0, 2000.0, 3000.0}) suolo = std::max(suolo, v.terreno().quota(s.x + std::sin(v.aereo().prua() * G) * avanti_m, s.y + std::cos(v.aereo().prua() * G) * avanti_m));
        const double quota = suolo + 500.0;
        const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (quota - s.z) - 0.05 * v.aereo().velocita_verticale(), -1.0, 4.0);
        q.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        q.volo.manetta_analogica = true;
        q.volo.manetta = std::clamp(0.5 + (220.0 - v.aereo().velocita()) * 0.03, 0.0, 1.0);
        v.passo(q, DT);
    }
    r.schiantato = v.schiantato();
    for (const auto& f : v.fatti_nato()) {
        if (f.second.find("Colonna della 79") == std::string::npos || f.second.find("lo vede") == std::string::npos) continue;
        ++r.decisioni;
        if (f.second.find("apre il fuoco") != std::string::npos && f.second.find("non apre il fuoco") == std::string::npos) ++r.fuoco;
        r.fatti += "\n    " + std::to_string(static_cast<int>(f.first)) + " s  " + f.second;
    }
    if (v.patto()) {
        for (const FuocoNato& f : v.patto()->armi().fuoco()) {
            const bool della_colonna = f.chi.find("Colonna della 79") != std::string::npos;
            if (della_colonna) ++r.raffiche_o_lanci, r.perche = f.perche;
            r.fatti += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + (della_colonna ? "FUOCO della colonna: " : "(un'altra arma) ") + f.chi + " (" + f.arma + "): " + f.perche;
        }
    }
    r.pezzi = v.patto() != nullptr && v.livello_nato() != LivelloNato::pace;
    return r;
}

}  // namespace

TEST_CASE("patto 0.84.2 nel volo, la crisi sopra le colonne: le armi a vista della colonna decidono a ogni passaggio con la loro probabilità; in guerra più spesso; in pace non ci sono") {
    const Esito crisi = sopra_la_colonna(CRISI, 5);
    INFO("crisi: " << crisi.passaggi << " passaggi, " << crisi.decisioni << " decisioni, " << crisi.fuoco << " col fuoco; i fatti:" << crisi.fatti);
    std::printf("  0.84.2, la crisi sopra la colonna della 79ª: %d passaggi, %d decisioni, %d col fuoco%s\n", crisi.passaggi, crisi.decisioni, crisi.fuoco, crisi.fatti.c_str());
    REQUIRE_FALSE(crisi.schiantato);
    CHECK(crisi.passaggi == 5);
    CHECK_FALSE(crisi.nel_piano);   // a finestra scaduta, sopra una colonna: fuori dal piano
    // le due armi della colonna (lo Strela-2M e la Shilka) decidono una volta per incontro: almeno una decisione a passaggio
    CHECK(crisi.decisioni >= 5);
    CHECK(crisi.fatti.find("(crisi, di giorno)") != std::string::npos);
    // in crisi le probabilità sono un quinto di quelle di guerra (0,10 lo Strela, 0,04 la Shilka): il fuoco è l'eccezione, non la regola
    CHECK(crisi.fuoco * 2 <= crisi.decisioni);
    // chi ha deciso di no non spara. Chi ha deciso di sì ha il permesso: che poi il colpo parta dipende dall'arma (il cercatore dello Strela-2M
    // deve agganciare, la Shilka deve averlo a tiro), ed è materia del nodo 84, non di questa prova: qui si conta e si dice
    if (crisi.fuoco == 0) CHECK(crisi.raffiche_o_lanci == 0);
    if (crisi.raffiche_o_lanci > 0) CHECK(crisi.perche.find("crisi, fuoco a vista senza ordine") != std::string::npos);

    const Esito guerra = sopra_la_colonna(GUERRA, 4);
    INFO("guerra: " << guerra.passaggi << " passaggi, " << guerra.decisioni << " decisioni, " << guerra.fuoco << " col fuoco; i fatti:" << guerra.fatti);
    std::printf("  0.84.2, la guerra sopra la colonna della 79ª: %d passaggi, %d decisioni, %d col fuoco%s\n", guerra.passaggi, guerra.decisioni, guerra.fuoco, guerra.fatti.c_str());
    REQUIRE_FALSE(guerra.schiantato);
    CHECK(guerra.decisioni >= 4);
    CHECK(guerra.fatti.find("(guerra, di giorno)") != std::string::npos);
    // in guerra lo Strela decide per il fuoco una volta su due e la Shilka una su cinque: su quattro passaggi qualcuno decide di sì
    CHECK(guerra.fuoco >= 1);
    if (guerra.raffiche_o_lanci > 0) CHECK(guerra.perche.find("guerra, fuoco a vista senza ordine") != std::string::npos);
    // più spesso che in crisi
    CHECK(guerra.fuoco * crisi.decisioni > crisi.fuoco * guerra.decisioni);
    MESSAGE("sopra la colonna della 79ª: in crisi " << crisi.fuoco << " decisioni di fuoco su " << crisi.decisioni << " e " << crisi.raffiche_o_lanci << " colpi partiti; in guerra " << guerra.fuoco << " su " << guerra.decisioni << " e "
                                                    << guerra.raffiche_o_lanci << " colpi partiti");

    const Esito pace = sopra_la_colonna(PACE, 1);
    INFO("pace: " << pace.passaggi << " passaggi; i fatti:" << pace.fatti);
    REQUIRE_FALSE(pace.schiantato);
    CHECK(pace.passaggi == 1);
    // in pace le armi delle colonne sono chiuse: non esistono nemmeno come pezzi
    CHECK(pace.decisioni == 0);
    CHECK(pace.raffiche_o_lanci == 0);
}
