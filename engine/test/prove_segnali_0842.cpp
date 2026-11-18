#include <cmath>
#include <string>
#include <vector>

#include "doctest.h"
#include "segnali.hpp"

using namespace prizrak;
using namespace prizrak::segnali;

// Correzione 0.84.2 (regola segnali_0842): il dondolio più severo e le luci più comode, senza il volo attorno. Sempre necessità del
// programma, sempre STIMA: la carta non dà numeri (dossier 37 §2.2). Le prove dentro il volo vero stanno in prove_segnali_volo_0842.cpp.
namespace {
constexpr double DT = 1.0 / 60.0, PI = 3.14159265358979;
// un profilo d'inclinazione e di prua nel tempo, passato al riconoscitore severo. Rende quanti dondolii
template <typename F>
int vola(GestiPilota& g, double da_s, double a_s, F rollio_e_prua) {
    int n = 0;
    for (double t = da_s; t < a_s; t += DT) {
        double rollio = 0.0, prua = 0.0;
        rollio_e_prua(t, rollio, prua);
        if (g.passo(t, rollio, prua, 0u, false) == Gesto::dondolio) ++n;
    }
    return n;
}
// la prua che viene da quell'inclinazione, a 200 m/s: gradi al secondo
double giro(double rollio) { return 9.80665 * std::tan(rollio * PI / 180.0) / 200.0 * 180.0 / PI; }
GestiPilota severo() {
    GestiPilota g;
    g.severo(true);
    return g;
}
// le luci accese e spente con quegli intervalli, su quel gruppo (1 navigazione, 2 formazione), con l'altro gruppo fisso com'è
Gesto lampeggia(GestiPilota& g, const std::vector<double>& intervalli, unsigned gruppo = 2u, unsigned fisse = 0u) {
    Gesto ultimo = Gesto::nessuno;
    bool acceso = false;
    double t = 0.0;
    g.passo(t, 0.0, 0.0, fisse, false);
    for (const double dt : intervalli) {
        for (const double fine = t + dt; t < fine; t += DT)
            if (const Gesto q = g.passo(t, 0.0, 0.0, fisse | (acceso ? gruppo : 0u), false); q != Gesto::nessuno) ultimo = q;
        acceso = !acceso;
    }
    if (const Gesto q = g.passo(t, 0.0, 0.0, fisse | (acceso ? gruppo : 0u), false); q != Gesto::nessuno) ultimo = q;
    return ultimo;
}
}  // namespace

TEST_CASE("segnali 0.84.2, il dondolio severo: l'uscita da una virata, una correzione brusca e una S di rotta non sono segnali; un dondolio vero sì, anche fatto male") {
    CHECK(DONDOLIO_LATI == 3);
    CHECK(DONDOLIO_AMPIEZZA_GRADI == doctest::Approx(20.0));
    {
        // l'uscita da una virata breve col pilota automatico: 45° tenuti sei secondi, poi le ali in piano passando 22° dall'altra parte, e
        // ferme. Alla 0.84.1 era un dondolio
        GestiPilota g = severo();
        GestiPilota vecchio;
        int n_vecchio = 0;
        double prua = 0.0;
        const int n = vola(g, 0.0, 40.0, [&](double t, double& r, double& p) {
            r = t < 1.0 ? 0.0 : t < 7.0 ? 45.0 : t < 9.0 ? 45.0 - 67.0 * (t - 7.0) / 2.0 : t < 11.0 ? -22.0 + 22.0 * (t - 9.0) / 2.0 : 0.0;
            prua += giro(r) * DT, p = prua;
            if (vecchio.passo(t, r, false, false) == Gesto::dondolio) ++n_vecchio;
        });
        CHECK(n == 0);
        CHECK(n_vecchio == 1);   // la regola di prima lo prendeva: è il difetto che si chiude
    }
    {
        // una correzione brusca a mano: 30° a sinistra, 30° a destra, e in piano. Due lati soli
        GestiPilota g = severo();
        double prua = 0.0;
        const int n = vola(g, 0.0, 20.0, [&](double t, double& r, double& p) {
            r = t < 5.0 ? 0.0 : t < 6.5 ? -30.0 : t < 8.0 ? 30.0 : 0.0;
            prua += giro(r) * DT, p = prua;
        });
        CHECK(n == 0);
    }
    {
        // una S di rotta: 30° da una parte per otto secondi, poi dall'altra, poi di nuovo. Troppo piano, e la prua va via
        GestiPilota g = severo();
        double prua = 0.0;
        const int n = vola(g, 0.0, 40.0, [&](double t, double& r, double& p) {
            r = t < 2.0 ? 0.0 : t < 10.0 ? 30.0 : t < 18.0 ? -30.0 : t < 26.0 ? 30.0 : 0.0;
            prua += giro(r) * DT, p = prua;
        });
        CHECK(n == 0);
    }
    {
        // dondolare dentro una virata (attorno a 40° invece che attorno alle ali in piano) non è un dondolio
        GestiPilota g = severo();
        double prua = 0.0;
        const int n = vola(g, 0.0, 12.0, [&](double t, double& r, double& p) {
            r = t < 1.0 ? 0.0 : t < 7.0 ? 40.0 + 35.0 * std::sin(2.0 * PI * t / 2.0) : 0.0;
            prua += giro(r) * DT, p = prua;
        });
        CHECK(n == 0);
    }
    {
        // un dondolio vero: 30° da una parte e dall'altra, un secondo e mezzo per parte, tre volte, e in piano
        GestiPilota g = severo();
        double prua = 0.0;
        const int n = vola(g, 0.0, 15.0, [&](double t, double& r, double& p) {
            r = t < 2.0 || t > 8.0 ? 0.0 : 30.0 * std::sin(2.0 * PI * (t - 2.0) / 3.0);
            prua += giro(r) * DT, p = prua;
        });
        CHECK(n == 1);
    }
    {
        // fatto male, entro una tolleranza ragionevole: ampiezze diverse (24°, 45°, 21°), tempi diversi (1 s, 3 s, 2 s), un po' di prua persa
        GestiPilota g = severo();
        double prua = 0.0, prua_max = 0.0;
        const int n = vola(g, 0.0, 15.0, [&](double t, double& r, double& p) {
            r = t < 2.0 ? 0.0 : t < 3.0 ? 24.0 : t < 6.0 ? -45.0 : t < 8.0 ? 21.0 : 0.0;
            prua += giro(r) * DT, p = prua;
            prua_max = std::max(prua_max, std::abs(prua));
        });
        CHECK(n == 1);
        CHECK(prua_max > 5.0);   // la prua si è mossa davvero, e dentro la tolleranza
        CHECK(prua_max < DONDOLIO_PRUA_GRADI);
    }
    {
        // poco: 15° per parte bastavano alla 0.84.1, non bastano più
        GestiPilota g = severo();
        const int n = vola(g, 0.0, 15.0, [&](double t, double& r, double& p) { r = 15.0 * std::sin(2.0 * PI * t / 3.0), p = 0.0; });
        CHECK(n == 0);
    }
    {
        // senza la regola (i nastri di prima) il riconoscitore nuovo fa esattamente quello di prima
        GestiPilota a, b;
        int na = 0, nb = 0;
        for (double t = 0.0; t < 30.0; t += DT) {
            const double r = 30.0 * std::sin(2.0 * PI * t / 4.0);
            if (a.passo(t, r, false, false) == Gesto::dondolio) ++na;
            if (b.passo(t, r, 123.0, 0u, false) == Gesto::dondolio) ++nb;
        }
        CHECK(na == nb);
        CHECK(na >= 1);
        CHECK(a.impronta() == b.impronta());
    }
}

TEST_CASE("segnali 0.84.2, le luci comode: un inciampo non rovina il ritmo regolare; nel dubbio «non chiaro»; conta ogni gruppo di luci, anche con l'altro acceso") {
    {
        // una mano che intanto vola: un secondo circa, con uno scarto del 30% e un inciampo di due secondi e mezzo. Alla 0.84.1 era «emergenza»
        const std::vector<double> mano = {7.0, 1.0, 1.3, 0.8, 2.5, 1.1, 0.9, 1.2};
        GestiPilota g = severo();
        CHECK(lampeggia(g, mano) == Gesto::luci_regolari);
        GestiPilota vecchio;   // la regola di prima, con gli stessi intervalli
        Gesto v = Gesto::nessuno;
        bool acceso = false;
        double t = 0.0;
        vecchio.passo(t, 0.0, acceso, false);
        for (const double dt : mano) {
            for (const double fine = t + dt; t < fine; t += DT)
                if (const Gesto q = vecchio.passo(t, 0.0, acceso, false); q != Gesto::nessuno) v = q;
            acceso = !acceso;
        }
        if (const Gesto q = vecchio.passo(t, 0.0, acceso, false); q != Gesto::nessuno) v = q;
        CHECK(v == Gesto::luci_irregolari);
    }
    {
        // irregolare, com'è detto nel manuale: un colpo breve e una pausa lunga, alternati
        GestiPilota g = severo();
        CHECK(lampeggia(g, {7.0, 0.4, 1.5, 0.3, 2.0, 0.5, 1.2, 0.4}) == Gesto::luci_irregolari);
    }
    {
        // due inciampi su sette: non si sa che cosa voglia dire, e il gioco lo dice invece di scegliere
        GestiPilota g = severo();
        CHECK(lampeggia(g, {7.0, 1.0, 2.6, 1.0, 1.0, 2.8, 1.0, 1.0}) == Gesto::luci_confuse);
        CHECK(std::string(nome_segnale_cabina(Gesto::luci_confuse)).find("NON CHIARO") != std::string::npos);
    }
    {
        // tre cicli non bastano; una pausa di più di sei secondi spezza la serie
        GestiPilota g = severo();
        CHECK(lampeggia(g, {7.0, 1.0, 1.0, 1.0, 1.0, 1.0}) == Gesto::nessuno);
        GestiPilota h = severo();
        CHECK(lampeggia(h, {7.0, 1.0, 1.0, 1.0, 8.0, 1.0, 1.0, 1.0}) == Gesto::nessuno);
    }
    {
        // «tutte le luci»: di notte, con le luci di navigazione accese fisse, lampeggiare quelle di formazione è un segnale (alla 0.84.1 no:
        // contava solo «una luce qualunque accesa», e con la navigazione accesa non cambiava niente)
        GestiPilota g = severo();
        CHECK(lampeggia(g, {7.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0}, 2u, 1u) == Gesto::luci_regolari);
        GestiPilota h = severo();
        CHECK(lampeggia(h, {7.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0}, 1u, 0u) == Gesto::luci_regolari);   // e con la manopola NAVIG.
    }
    // la riga in cabina
    CHECK(std::string(nome_segnale_cabina(Gesto::luci_regolari)).find("NON POSSO ESEGUIRE") != std::string::npos);
    CHECK(std::string(nome_segnale_cabina(Gesto::luci_irregolari)).find("EMERGENZA") != std::string::npos);
    CHECK(std::string(nome_segnale_cabina(Gesto::dondolio)).find("DONDOLIO") != std::string::npos);
    CHECK(std::string(nome_segnale_cabina(Gesto::carrello_giu)).empty());
}

TEST_CASE("segnali 0.84.2, le luci a mano: col modello dichiarato d'una mano che intanto vola, il ritmo regolare passa quattro volte su cinque, e quasi mai è preso per un altro") {
    // Il modello è STIMA dichiarata, non una misura su persone: ogni intervallo è il periodo voluto per un fattore lognormale (σ 0,22), e una
    // volta su otto c'è un inciampo di 0,6–2 s in più (uno sguardo fuori, una correzione). Generatore fisso: la prova è deterministica
    std::uint64_t stato = 1986;
    const auto caso = [&stato] {
        stato = stato * 6364136223846793005ull + 1442695040888963407ull;
        return static_cast<double>(stato >> 11) * 0x1.0p-53;
    };
    const auto gauss = [&caso] { return std::sqrt(-2.0 * std::log(std::max(caso(), 1e-12))) * std::cos(2.0 * PI * caso()); };
    int regolari = 0, sbagliati = 0, irregolari = 0, regolari_prima = 0, sbagliati_prima = 0;
    const int N = 400;
    for (int i = 0; i < N; ++i) {
        std::vector<double> v = {7.0};
        for (int k = 0; k < 7; ++k) v.push_back(1.0 * std::exp(0.22 * gauss()) + (caso() < 0.12 ? 0.6 + 1.4 * caso() : 0.0));
        GestiPilota g = severo();
        const Gesto q = lampeggia(g, v);
        regolari += q == Gesto::luci_regolari ? 1 : 0, sbagliati += q == Gesto::luci_irregolari ? 1 : 0;
        // la regola di prima: il più lungo su il più corto
        double lungo = 0.0, breve = 1e9;
        for (std::size_t k = 1; k < v.size(); ++k) lungo = std::max(lungo, v[k]), breve = std::min(breve, v[k]);
        regolari_prima += lungo / breve <= LUCI_REGOLARE ? 1 : 0, sbagliati_prima += lungo / breve >= LUCI_IRREGOLARE ? 1 : 0;
        // irregolare a mano: un colpo breve (0,2–0,5 s) e una pausa lunga (1,2–2,5 s), alternati
        std::vector<double> w = {7.0};
        for (int k = 0; k < 7; ++k) w.push_back(k % 2 == 0 ? 0.2 + 0.3 * caso() : 1.2 + 1.3 * caso());
        GestiPilota h = severo();
        irregolari += lampeggia(h, w) == Gesto::luci_irregolari ? 1 : 0;
    }
    MESSAGE("ritmo regolare a mano, su " << N << ": riconosciuto " << regolari << " (prima " << regolari_prima << "), preso per emergenza " << sbagliati << " (prima " << sbagliati_prima << "); irregolare alternato riconosciuto "
                                         << irregolari);
    CHECK(regolari > N * 3 / 4);
    CHECK(sbagliati < N / 20);
    CHECK(irregolari > N * 19 / 20);
    CHECK(regolari_prima < N / 4);    // com'era: una volta su nove, o poco più
    CHECK(sbagliati_prima > N / 3);   // e spesso «emergenza» senza volerlo
}

TEST_CASE("segnali 0.84.2, il verbale: una frase per radio è «sentita», non «vista»") {
    RigaVerbale r;
    r.del_caccia = false, r.per_radio = true, r.chi = "EAGLE 01", r.gesto = "risponde per radio su 121,5: «WILCO, WILCO»";
    CHECK(r.testo().find("Prizrak: risponde per radio su 121,5: «WILCO, WILCO». EAGLE 01 l'ha sentito") != std::string::npos);
    r.visto = false, r.perche = "i caccia del Patto non ascoltano 121,5";
    CHECK(r.testo().find("non l'ha sentito: i caccia del Patto non ascoltano 121,5") != std::string::npos);
}
