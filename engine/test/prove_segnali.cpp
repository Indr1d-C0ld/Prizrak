#include <cmath>

#include "doctest.h"
#include "segnali.hpp"

using namespace prizrak;
using namespace prizrak::segnali;

// Correzione 0.84.1 (regola segnali_0841; dossier 37): i gesti del pilota riconosciuti dai comandi che ci sono, e la regola del «visto e
// capito» (S4), senza il volo attorno. Le prove dentro il volo vero stanno in prove_segnali_volo.cpp.
namespace {
constexpr double DT = 1.0 / 60.0;
// dondola: l'ala va a ±ampiezza con quel periodo, per tanti secondi. Rende quanti dondolii sono stati riconosciuti
int dondola(GestiPilota& g, double& t, double ampiezza, double periodo_s, double per_s) {
    int n = 0;
    for (const double fine = t + per_s; t < fine; t += DT)
        if (g.passo(t, ampiezza * std::sin(2.0 * 3.14159265358979 * t / periodo_s), false, false) == Gesto::dondolio) ++n;
    return n;
}
// le luci accese e spese con quegli intervalli (secondi), uno dopo l'altro. Rende l'ultimo gesto riconosciuto
Gesto lampeggia(GestiPilota& g, double& t, const std::vector<double>& intervalli) {
    Gesto ultimo = Gesto::nessuno;
    bool luci = false;
    g.passo(t, 0.0, luci, false);
    for (const double dt : intervalli) {
        for (const double fine = t + dt; t < fine; t += DT)
            if (const Gesto q = g.passo(t, 0.0, luci, false); q != Gesto::nessuno) ultimo = q;
        luci = !luci;
    }
    if (const Gesto q = g.passo(t, 0.0, luci, false); q != Gesto::nessuno) ultimo = q;
    return ultimo;
}
Sguardo da_caccia(double avanti, double destra, double su) {
    Sguardo s;
    s.avanti_m = avanti, s.destra_m = destra, s.su_m = su;
    return s;
}
}  // namespace

TEST_CASE("segnali, il dondolio: due inversioni nette oltre i 15° dentro dieci secondi; un'ala sola, o piano, o poco, non è un dondolio") {
    // i numeri sono STIMA dichiarata: la carta non ne dà (dossier 37 §2.2)
    CHECK(DONDOLIO_INVERSIONI == 2);
    CHECK(DONDOLIO_GRADI == doctest::Approx(15.0));
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(dondola(g, t, 30.0, 4.0, 6.0) >= 1);   // sinistra e destra in quattro secondi
    }
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(dondola(g, t, 10.0, 4.0, 20.0) == 0);   // dieci gradi non bastano
    }
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(dondola(g, t, 30.0, 30.0, 14.0) == 0);   // una virata da una parte: un'ala sola
        CHECK(dondola(g, t, 30.0, 30.0, 16.0) == 0);   // e l'altra quindici secondi dopo: troppo piano
    }
    {
        // una virata tenuta e poi l'ala livellata: nessuna inversione
        GestiPilota g;
        int n = 0;
        for (double t = 0.0; t < 30.0; t += DT)
            if (g.passo(t, t < 20.0 ? 40.0 : 0.0, false, false) == Gesto::dondolio) ++n;
        CHECK(n == 0);
    }
}

TEST_CASE("segnali, le luci: quattro cicli a ritmo regolare sono «non posso», a ritmo irregolare «emergenza», a metà strada non si capisce; tre cicli non bastano") {
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(lampeggia(g, t, {6.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0}) == Gesto::luci_regolari);
    }
    {
        // un po' a orecchio, come una mano: entro il 60% resta regolare
        GestiPilota g;
        double t = 0.0;
        CHECK(lampeggia(g, t, {6.0, 1.0, 1.2, 0.9, 1.1, 1.3, 1.0, 0.9}) == Gesto::luci_regolari);
    }
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(lampeggia(g, t, {6.0, 0.4, 1.5, 0.3, 2.0, 0.5, 1.2, 0.4}) == Gesto::luci_irregolari);
    }
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(lampeggia(g, t, {6.0, 1.0, 2.0, 1.0, 2.0, 1.0, 2.0, 1.0}) == Gesto::luci_confuse);
    }
    {
        GestiPilota g;
        double t = 0.0;
        CHECK(lampeggia(g, t, {6.0, 1.0, 1.0, 1.0, 1.0, 1.0}) == Gesto::nessuno);   // tre cicli
    }
    {
        // una pausa lunga spezza la serie: si ricomincia a contare
        GestiPilota g;
        double t = 0.0;
        CHECK(lampeggia(g, t, {6.0, 1.0, 1.0, 1.0, 8.0, 1.0, 1.0, 1.0}) == Gesto::nessuno);
    }
}

TEST_CASE("segnali, il carrello: giù e su sono due gesti, una volta sola per cambio") {
    GestiPilota g;
    g.passo(0.0, 0.0, false, false);
    CHECK(g.passo(1.0, 0.0, false, true) == Gesto::carrello_giu);
    CHECK(g.passo(2.0, 0.0, false, true) == Gesto::nessuno);
    CHECK(g.passo(3.0, 0.0, false, false) == Gesto::carrello_su);
}

TEST_CASE("segnali, visto e capito (S4): lo stesso gesto visto e non visto per lato, distanza, notte e luci") {
    // --- il pilota d'un caccia che guarda il Prizrak ---
    // di giorno, il Prizrak 155 m dietro e a destra del caccia che gli sta davanti a sinistra: visto e capito
    Lettura l = leggi_gesto(da_caccia(-150.0, 40.0, -15.0));
    CHECK(l.visto);
    CHECK(l.capito);
    // dritto dietro la coda: il pilota non lo vede
    l = leggi_gesto(da_caccia(-500.0, 20.0, 0.0));
    CHECK_FALSE(l.visto);
    CHECK(std::string(l.perche).find("dietro la sua coda") != std::string::npos);
    // troppo lontano: a 3 km un dondolio non si legge più (alla 0.84.0 bastava)
    l = leggi_gesto(da_caccia(0.0, 3000.0, 0.0));
    CHECK_FALSE(l.visto);
    CHECK(std::string(l.perche).find("troppo lontano") != std::string::npos);
    // al limite della vista: una volta sì e una no, secondo l'estrazione
    Sguardo bordo = da_caccia(0.0, 900.0, 0.0);
    bordo.caso_visto = 0.2;
    CHECK(leggi_gesto(bordo).visto);
    bordo.caso_visto = 0.8;
    CHECK_FALSE(leggi_gesto(bordo).visto);
    // di notte a luci spente: mai
    Sguardo notte = da_caccia(50.0, 150.0, 0.0);
    notte.notte = true;
    l = leggi_gesto(notte);
    CHECK_FALSE(l.visto);
    CHECK(std::string(l.perche).find("luci spente") != std::string::npos);
    // di notte con le luci: visto; capito spesso, non sempre
    notte.luci = true, notte.caso_letto = 0.3;
    l = leggi_gesto(notte);
    CHECK(l.visto);
    CHECK(l.capito);
    notte.caso_letto = 0.9;
    l = leggi_gesto(notte);
    CHECK(l.visto);
    CHECK_FALSE(l.capito);
    // un lampeggio di luci di giorno si nota solo da vicino; di notte da chilometri
    Sguardo luci = da_caccia(0.0, 800.0, 0.0);
    luci.di_luci = luci.luci = true;
    CHECK_FALSE(leggi_gesto(luci).visto);
    luci.notte = true;
    CHECK(leggi_gesto(luci).visto);
    // la nebbia taglia tutto
    Sguardo nebbia = da_caccia(0.0, 400.0, 0.0);
    nebbia.visibilita_m = 300.0;
    CHECK_FALSE(leggi_gesto(nebbia).visto);

    // --- il pilota del Prizrak che guarda il caccia: la cabina ha un lato cieco e due montanti ---
    Sguardo io = da_caccia(150.0, -40.0, 15.0);   // davanti a sinistra, un po' sopra: il posto della serie 1
    io.dalla_cabina = true;
    CHECK(leggi_gesto(io).visto);
    io = da_caccia(-300.0, 150.0, 0.0);   // dietro a destra: come il Su-15 del 1978, dalla parte sbagliata
    io.dalla_cabina = true;
    l = leggi_gesto(io);
    CHECK_FALSE(l.visto);
    CHECK(std::string(l.perche).find("dietro le spalle") != std::string::npos);
    io = da_caccia(100.0, 10.0, -40.0);   // sotto il muso: come il Su-15 del 1983, dietro e sotto
    io.dalla_cabina = true;
    l = leggi_gesto(io);
    CHECK_FALSE(l.visto);
    CHECK(std::string(l.perche).find("sotto l'aereo") != std::string::npos);
    io = da_caccia(100.0, -60.0, 10.0);   // a 31° a sinistra: dietro il montante
    io.dalla_cabina = true;
    l = leggi_gesto(io);
    CHECK_FALSE(l.visto);
    CHECK(std::string(l.perche).find("montante") != std::string::npos);
    io = da_caccia(2500.0, -800.0, 0.0);   // lontano
    io.dalla_cabina = true;
    CHECK_FALSE(leggi_gesto(io).visto);
}

TEST_CASE("segnali, il verbale: una riga dice il gesto, se è stato visto, come è stato letto e perché no") {
    RigaVerbale r;
    r.chi = "214", r.gesto = "serie 1: davanti a sinistra, dondola le ali, «seguimi»";
    CHECK(r.testo().find("214: serie 1") != std::string::npos);
    CHECK(r.testo().find("Si vedeva dalla cabina") != std::string::npos);
    r.visto = false, r.perche = "era dietro le spalle del pilota: dalla cabina non si vede";
    CHECK(r.testo().find("Dalla cabina non si vedeva: era dietro le spalle") != std::string::npos);
    RigaVerbale p;
    p.del_caccia = false, p.chi = "214", p.gesto = nome_gesto(Gesto::dondolio), p.seguito = "Letto come «capito, eseguo»";
    CHECK(p.testo().find("Prizrak: dondola le ali. 214 l'ha visto e capito. Letto come") != std::string::npos);
    p.visto = false, p.perche = "di notte, a luci spente, non si vede", p.seguito.clear();
    CHECK(p.testo().find("214 non l'ha visto: di notte, a luci spente") != std::string::npos);
}
