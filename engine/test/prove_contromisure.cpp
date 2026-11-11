#include "doctest.h"
#include "contromisure.hpp"
#include "nato_prova.hpp"

using namespace prizrak;
using namespace np;

// Le contromisure (nodo 83) provate da sole: i dati; il bengala nel mondo; il cercatore infrarosso di ogni classe contro il bengala lanciato
// presto, giusto e tardi, di fronte, di fianco e in coda, con e senza postbruciatore (decide la geometria); il rifiuto della classe III; la
// nube di chaff contro radar a impulsi, Doppler e a onda continua, dentro e fuori dal notch; il disturbatore: aggancio rotto, burn-through,
// fuori banda, il missile che punta il disturbo; l'avvisatore di lancio; il soffio con la durata e la velocità minima di guida (D56).
namespace {
using V3 = std::array<double, 3>;

const DatiContromisure& dati() {
    static const DatiContromisure d = DatiContromisure::carica(DATI + "/sensori/contromisure.toml");
    return d;
}

struct Tiro {
    double d_min = 1e18;
    bool sedotto = false, perso = false, scoppio = false, abbattuto = false, danneggiato = false;
    double t_fine = 0.0;
};
// Il Prizrak a 3000 m verso nord a 250 m/s; un missile lanciato da `da` (relativo al Prizrak) verso di lui; i bengala lanciati a quei secondi
// dal lancio, verso l'alto. `regime`: 1 militare, 2 postbruciatore. `vira_g`: dal primo bengala il Prizrak vira a destra a tanto
Tiro tiro(const char* arma, V3 da, const std::vector<double>& bengala, double regime = 1.0, std::uint64_t seme = 1986, bool con_cm = true, double vira_g = 0.0, const char* tipo = "ppi26") {
    auto n = solo(LivelloNato::guerra, seme);
    MondoNato m = mondo(0.0, 0.0, 3000.0, 0.0, 250.0);
    m.ir.regime = regime;
    m.postbruciatore = regime > 1.5;
    Contromisure cm;
    cm.imposta(dati(), seme);
    if (con_cm) m.cm = &cm, m.regola_083 = true;
    const double r = std::sqrt(da[0] * da[0] + da[1] * da[1] + da[2] * da[2]);
    const double v0 = 300.0;
    // un bengala con un tempo negativo esce prima del lancio del missile: il mondo parte da lì
    const double prima = bengala.empty() ? 0.0 : std::max(-bengala.front(), 0.0);
    bool lanciato = false;
    Tiro e;
    std::size_t prossimo = 0;
    double prua = 0.0;
    for (int i = 0; i < 60 * 50; ++i) {
        const double t = i * DT - prima;
        if (!lanciato && t >= 0.0) {
            lanciato = true;
            n->prova_lancio(arma, {m.prizrak.x + da[0], m.prizrak.y + da[1], 3000.0 + da[2]}, {-da[0] / r * v0, -da[1] / r * v0, -da[2] / r * v0});
        }
        if (vira_g > 0.0 && !bengala.empty() && t >= bengala.front()) {
            prua += 9.80665 * std::sqrt(vira_g * vira_g - 1.0) / 250.0 * DT;
            rotta(m, 250.0 * std::sin(prua), 250.0 * std::cos(prua));
        }
        avanti(m);
        while (prossimo < bengala.size() && t >= bengala[prossimo]) {
            cm.lancia_bengala(dati().tipo_bengala(tipo), 1, {m.prizrak.x, m.prizrak.y, m.prizrak.z}, {m.prizrak.vx, m.prizrak.vy, m.prizrak.vz}, {0.0, 0.0, 1.0}, 3000.0);
            ++prossimo;
        }
        cm.passo(DT, &suolo(), {});
        cm.eventi().clear();
        n->passo(m);
        for (const auto& q : n->missili()) e.d_min = std::min(e.d_min, std::sqrt((q.o.x - m.prizrak.x) * (q.o.x - m.prizrak.x) + (q.o.y - m.prizrak.y) * (q.o.y - m.prizrak.y) + (q.o.z - m.prizrak.z) * (q.o.z - m.prizrak.z)));
        for (const auto& ev : n->eventi()) {
            if (ev.tipo == TipoEventoNato::sedotto) e.sedotto = true;
            if (ev.tipo == TipoEventoNato::guida_persa) e.perso = true;
            if (ev.tipo == TipoEventoNato::scoppio) e.scoppio = true, e.d_min = std::min(e.d_min, ev.distanza);
            if (ev.tipo == TipoEventoNato::abbattuto) e.abbattuto = true;
            if (ev.tipo == TipoEventoNato::danneggiato) e.danneggiato = true;
        }
        n->eventi().clear();
        if (lanciato && n->missili().empty()) {
            e.t_fine = t;
            break;
        }
    }
    return e;
}
std::string dice(const Tiro& e) {
    char b[160];
    std::snprintf(b, sizeof b, "minima %.0f m%s%s%s%s, %.1f s", e.d_min, e.sedotto ? ", sedotto" : "", e.perso ? ", perso" : "", e.scoppio ? ", scoppio" : "", e.abbattuto ? ", ABBATTUTO" : e.danneggiato ? ", danneggiato" : "", e.t_fine);
    return b;
}
}  // namespace

TEST_CASE("contromisure: i dati si leggono; classi dei cercatori, bengala, chaff, disturbatore, programmi") {
    const DatiContromisure& d = dati();
    REQUIRE(d.tipo_bengala("ppi26") >= 0);
    REQUIRE(d.tipo_chaff("ppr26") >= 0);
    CHECK(d.bengala[static_cast<std::size_t>(d.tipo_bengala("ppi26"))].composizione_g == doctest::Approx(50.0));
    REQUIRE(d.cercatore("fim43c"));
    CHECK(d.cercatore("fim43c")->classe == 1);
    CHECK(d.cercatore("aim9l")->classe == 2);
    CHECK(d.cercatore("aim9m")->classe == 3);
    CHECK(d.cercatore("aim9m")->p_rifiuto == doctest::Approx(0.8));
    CHECK(d.cercatore("r73")->classe == 2);
    CHECK(d.programmi.size() == 4);
    CHECK(d.disturbatore.hoj("aim7m"));
    CHECK_FALSE(d.disturbatore.hoj("skyflash"));
    // ogni cercatore infrarosso che il gioco ha, nostro e loro, ha la sua classe
    for (const char* a : {"aim9l", "aim9m", "mim72c", "fim92a", "fim43c", "r73", "r60m"}) CHECK_MESSAGE(d.cercatore(a) != nullptr, a);
}

TEST_CASE("contromisure: il bengala perde la velocità dell'aereo in un secondo o due, cade a 30–50 m/s, brucia per la sua durata; basso arriva a terra acceso") {
    Contromisure cm;
    cm.imposta(dati(), 1);
    const int tipo = dati().tipo_bengala("ppi26");
    cm.lancia_bengala(tipo, 1, {0, 0, 3000}, {0, 250, 0}, {0, 0, 1}, 3000.0);
    double v_1s = 0.0, v_2s = 0.0, i_max = 0.0, i_presto = 0.0;
    for (int i = 0; i < 60 * 5; ++i) {
        cm.passo(DT, &suolo(), {});
        if (cm.bengala().empty()) break;
        const BengalaCM& b = cm.bengala().front();
        if (i == 2) i_presto = cm.intensita(b);
        if (i == 59) v_1s = std::hypot(b.vx, b.vy);
        if (i == 119) v_2s = std::hypot(b.vx, b.vy);
        i_max = std::max(i_max, cm.intensita(b));
    }
    MESSAGE("PPI-26 da 250 m/s: a 1 s va a " << v_1s << " m/s in avanti, a 2 s a " << v_2s << "; intensità massima " << i_max << " W/sr a 3000 m");
    CHECK(v_1s < 150.0);
    CHECK(v_2s < 100.0);
    CHECK(i_presto < i_max);   // la salita
    CHECK(i_max == doctest::Approx(2500.0 * (1.0 - 0.4 * 0.25)).epsilon(0.01));
    CHECK(cm.bengala().empty());   // dopo la sua durata è spento
    REQUIRE(cm.eventi().size() == 1);
    CHECK(cm.eventi().front().tipo == TipoEventoCM::bengala_spento);
    // la caduta d'un corpo tozzo che ha finito di bruciare: fra 30 e 50 m/s (31 §6.2)
    const DatiBengala& d = dati().bengala[static_cast<std::size_t>(tipo)];
    const double v_caduta = std::sqrt(2.0 * (d.massa_g - d.composizione_g) / 1000.0 * 9.80665 / (1.225 * d.cd_area_m2));
    CHECK(v_caduta > 28.0);
    CHECK(v_caduta < 50.0);
    // lanciato basso arriva a terra acceso; alto si spegne in aria. Dove sta il confine lo dice la caduta vera
    // I lanciatori del Prizrak sono sul dorso: in volo livellato il PPI-26 sale, e in 3,5 s non torna nemmeno alla quota del lancio. Arriva a
    // terra acceso solo se esce verso il basso (l'aereo inclinato o rovescio, o che scende): il confine lo dice la caduta vera
    const auto confine_di = [&](int quale, V3 lato, double vz) {
        double confine = 0.0;
        for (double h = 5.0; h <= 600.0; h += 5.0) {
            Contromisure c2;
            c2.imposta(dati(), 1);
            c2.lancia_bengala(quale, 1, {0, 0, h}, {0, 200, vz}, lato, h);
            for (int i = 0; i < 60 * 8 && c2.eventi().empty(); ++i) c2.passo(DT, &suolo(), {});
            REQUIRE(c2.eventi().size() == 1);
            if (c2.eventi().front().tipo == TipoEventoCM::bengala_a_terra) confine = h;
        }
        return confine;
    };
    const double su = confine_di(tipo, {0, 0, 1}, 0.0), giu = confine_di(tipo, {0, 0, -1}, 0.0), scende = confine_di(tipo, {0, 0, 1}, -40.0);
    const double mju = confine_di(dati().tipo_bengala("mju7"), {0, 0, -1}, 0.0);
    MESSAGE("arriva a terra acceso se lanciato sotto: PPI-26 verso l'alto in volo livellato " << su << " m; verso il basso " << giu << " m; verso l'alto scendendo a 40 m/s " << scende << " m; MJU-7 verso il basso " << mju << " m");
    CHECK(su == 0.0);
    CHECK(giu >= 20.0);
    CHECK(scende > su);
    CHECK(mju > giu);
    CHECK(mju < dati().quota_incendio_m);   // i 450 m del dossier valgono per un bengala da 10 s: questi bruciano 3,5 e 5 s
    // sopra la sua quota non si accende
    Contromisure c3;
    c3.imposta(dati(), 1);
    CHECK(c3.lancia_bengala(tipo, 1, {0, 0, 13000}, {0, 250, 0}, {0, 0, 1}, 13000.0) == 0);
    CHECK(c3.bengala().empty());
}

TEST_CASE("contromisure: bengala contro ogni classe di cercatore, di fianco, in coda e di fronte, con e senza postbruciatore: decide la geometria") {
    // senza bengala i missili arrivano: è il confronto
    const V3 fianco{3500.0, 0.0, 0.0}, coda{0.0, -3500.0, 0.0}, fronte{0.0, 5000.0, 0.0};
    for (const char* arma : {"aim9l", "aim9m", "fim92a", "mim72c"}) {
        const Tiro senza = tiro(arma, fianco, {});
        INFO(arma << " di fianco senza bengala: " << dice(senza));
        CHECK(senza.scoppio);
        CHECK_FALSE(senza.sedotto);
    }
    // classe II (AIM-9L), di fianco, a regime militare: il bengala pesa più del Prizrak e si stacca di lato → portato via
    const Tiro l_fianco = tiro("aim9l", fianco, {2.0, 2.5, 3.0});
    MESSAGE("AIM-9L di fianco, tre PPI-26 a 2 s: " << dice(l_fianco));
    CHECK(l_fianco.sedotto);
    CHECK_FALSE(l_fianco.abbattuto);
    CHECK(l_fianco.d_min > 30.0);
    // col postbruciatore il pennacchio vale più del bengala: resta sull'aereo
    const Tiro l_pb = tiro("aim9l", fianco, {2.0, 2.5, 3.0}, 2.0);
    MESSAGE("AIM-9L di fianco, col postbruciatore: " << dice(l_pb));
    CHECK_FALSE(l_pb.sedotto);
    CHECK(l_pb.scoppio);
    // classe I (Redeye, solo di coda): il punto più caldo
    const Tiro r_coda = tiro("fim43c", {600.0, -1500.0, -1500.0}, {1.0, 1.5, 2.0});
    const Tiro r_senza = tiro("fim43c", {600.0, -1500.0, -1500.0}, {});
    const bool r_senza_ok = r_senza.scoppio && !r_senza.sedotto;
    // in coda il bengala resta sulla linea fra il missile e l'aereo: senza manovra non lo porta via; virando sì
    const Tiro l_coda = tiro("aim9l", coda, {2.0, 2.5, 3.0});
    const Tiro l_coda_vira = tiro("aim9l", coda, {2.0, 2.5, 3.0, 3.5, 4.0}, 1.0, 1986, true, 5.0);
    MESSAGE("AIM-9L in coda, dritto: " << dice(l_coda) << " | virando a 5 g: " << dice(l_coda_vira));
    // di fronte il Prizrak a secco quasi non si vede: senza postbruciatore il cercatore non aggancia nemmeno; col postbruciatore sì, e il bengala non basta
    // di fronte il Prizrak a secco quasi non si vede e il cercatore non aggancia nemmeno; col postbruciatore sì (700 W/sr), ma lì un PPI-26
    // vale ancora di più (2,5 kW/sr, diviso il vantaggio della classe II: 1000): lo porta via
    const Tiro l_fronte = tiro("aim9l", fronte, {3.0, 3.5, 4.0}, 2.0), l_fronte_senza = tiro("aim9l", fronte, {}, 2.0);
    MESSAGE("AIM-9L di fronte, col postbruciatore: senza bengala " << dice(l_fronte_senza) << " | con tre PPI-26 " << dice(l_fronte));
    CHECK(l_fronte_senza.scoppio);
    CHECK(l_fronte.sedotto);
    CHECK_FALSE(l_coda.sedotto);
    CHECK(l_coda.scoppio);
    CHECK(l_coda_vira.sedotto);
    CHECK(r_senza_ok);
    // classe I (Redeye, solo di coda): il punto più caldo
    MESSAGE("Redeye da sotto e dietro: senza bengala " << dice(r_senza) << " | con tre PPI-26 " << dice(r_coda));
    CHECK(r_coda.sedotto);
    CHECK(r_coda.d_min > 100.0);
    // classe III (AIM-9M): rifiuta quasi tutti i bengala
    int portati_via = 0;
    for (std::uint64_t s = 1; s <= 40; ++s) portati_via += tiro("aim9m", fianco, {2.0}, 1.0, s).sedotto ? 1 : 0;
    MESSAGE("AIM-9M di fianco, un PPI-26: portato via " << portati_via << " volte su 40 (rifiuto 0,8)");
    CHECK(portati_via >= 2);
    CHECK(portati_via <= 16);
    int l_via = 0;
    for (std::uint64_t s = 1; s <= 10; ++s) l_via += tiro("aim9l", fianco, {2.0}, 1.0, s).sedotto ? 1 : 0;
    CHECK(l_via == 10);   // la classe II non ha dadi: sempre uguale
}

TEST_CASE("contromisure: il bengala lanciato presto, giusto e tardi") {
    const V3 fianco{4500.0, 0.0, 0.0};
    const Tiro senza = tiro("aim9l", fianco, {});
    REQUIRE(senza.scoppio);
    std::string righe;
    double primo_salvo = -1.0, ultimo_salvo = -1.0;
    for (double t = 0.0; t <= senza.t_fine + 0.01; t += 0.5) {
        const Tiro e = tiro("aim9l", fianco, {t});
        char b[96];
        std::snprintf(b, sizeof b, "\n    bengala a %.1f s (missile a segno a %.1f s): ", t, senza.t_fine);
        righe += b + dice(e);
        const bool salvo = !e.abbattuto && !e.danneggiato;
        if (salvo && primo_salvo < 0.0) primo_salvo = t;
        if (salvo) ultimo_salvo = t;
    }
    MESSAGE("AIM-9L di fianco da 4,5 km, un solo PPI-26:" << righe);
    // tardi: nell'ultimo mezzo secondo il missile non ha più il tempo di andarsene
    const Tiro tardi = tiro("aim9l", fianco, {senza.t_fine - 0.3});
    CHECK(tardi.scoppio);
    CHECK(tardi.d_min < 15.0);
    CHECK(ultimo_salvo >= 0.0);
    CHECK(ultimo_salvo < senza.t_fine - 0.3);
    // presto: bruciato prima che il missile parta non serve a niente
    const Tiro presto = tiro("aim9l", fianco, {-5.0});
    CHECK(presto.scoppio);
    CHECK_FALSE(presto.sedotto);
}

TEST_CASE("contromisure: la nube di chaff contro radar a impulsi, Doppler e a onda continua, dentro e fuori dal notch") {
    Contromisure cm;
    cm.imposta(dati(), 1);
    const FirmaRadar grosso = FirmaRadar::costante(5.0);
    // un bersaglio che va verso il radar a 250 m/s, a 30 km; lancia una nube e continua
    const auto prova = [&](const char* file, bool traverso, bool chaff) {
        Radar r(DatiRadar::carica(DATI + "/radar/" + std::string(file) + ".toml"), 7, 0.0, 0.0, 0.0);
        r.celle_inseguimento(300, 399);
        Contromisure c2;
        c2.imposta(dati(), 1);
        BersaglioRadar b;
        b.id = 1;
        b.x = 0.0, b.y = traverso ? 60000.0 : 30000.0, b.z = 3000.0;
        b.vx = traverso ? 250.0 : 0.0, b.vy = traverso ? 0.0 : -250.0;
        b.avanti = traverso ? V3{1, 0, 0} : V3{0, -1, 0};
        b.destra = traverso ? V3{0, -1, 0} : V3{-1, 0, 0};
        r.insegui(1);
        int tenuto = 0, passi = 0, nube_vista = 0;
        for (int i = 0; i < 60 * 12; ++i) {
            const double t = i * DT;
            b.x += b.vx * DT, b.y += b.vy * DT;
            if (chaff && i >= 60 * 4 && i % 30 == 0 && i < 60 * 8) c2.lancia_chaff(dati().tipo_chaff("ppr26"), 1, {b.x, b.y, b.z}, {b.vx, b.vy, 0.0});
            c2.passo(DT, &suolo(), {});
            std::vector<BersaglioRadar> tutti{b};
            for (const NubeCM& n : c2.nubi()) {
                BersaglioRadar q;
                q.id = 300 + n.id;
                q.x = n.x, q.y = n.y, q.z = n.z, q.vx = n.vx, q.vy = n.vy, q.vz = n.vz;
                q.firma = &c2.firma(n);
                q.moltiplica_sigma = c2.frazione_eco(n);
                q.con_storia = false;
                tutti.push_back(q);
            }
            r.passo(t, DT, tutti, grosso, suolo(), 1986);
            if (i >= 60 * 5) {
                ++passi;
                tenuto += r.traccia(1) ? 1 : 0;
                for (const auto& q : tutti)
                    if (q.id >= 300 && r.stima(q, grosso, suolo()).pd > 0.5) ++nube_vista;
            }
        }
        return std::array<double, 2>{static_cast<double>(tenuto) / passi, static_cast<double>(nube_vista)};
    };
    const auto ttr = prova("nike_ttr", false, false), ttr_c = prova("nike_ttr", false, true);
    const auto pd = prova("an_mpq53_guida", false, false), pd_c = prova("an_mpq53_guida", false, true);
    const auto cw = prova("an_mpq57_hpi", false, false), cw_c = prova("an_mpq57_hpi", false, true);
    const auto pd_n = prova("an_mpq53_guida", true, false);
    MESSAGE("traccia tenuta (frazione del tempo), senza e con chaff: impulsi (TTR Nike) " << ttr[0] << " → " << ttr_c[0] << "; Doppler (Patriot) " << pd[0] << " → " << pd_c[0] << "; onda continua (HPI) " << cw[0] << " → "
                                                                                          << cw_c[0] << "; Doppler col bersaglio al traverso (nel notch), senza chaff: " << pd_n[0]);
    // a impulsi: la nube nella cella vale cento volte il bersaglio, e la traccia cade
    CHECK(ttr[0] > 0.95);
    CHECK(ttr_c[0] < 0.6);
    CHECK(ttr_c[1] > 0.0);   // e la nube il radar la vede: un'eco nuova
    // Doppler e onda continua: la nube ferma nell'aria sta nel notch, non la vedono e non li inganna
    CHECK(pd[0] > 0.95);
    CHECK(cw[0] > 0.95);
    CHECK(pd_c[0] > 0.9);
    CHECK(cw_c[0] > 0.9);
    CHECK(pd_c[1] < ttr_c[1] * 0.1);   // la vede solo nel primo istante, finché ha ancora la velocità dell'aereo
    // nel notch il bersaglio è perso comunque: il chaff lì serve solo a chi guarda in distanza
    CHECK(pd_n[0] < 0.1);
    // la nube: fiorisce, perde la velocità dell'aereo, scende a 0,3 m/s e va col vento
    cm.lancia_chaff(dati().tipo_chaff("ppr26"), 1, {0, 0, 3000}, {0, 250, 0});
    for (int i = 0; i < 6; ++i) cm.passo(DT, &suolo(), [](double, double, double) { return std::array<double, 2>{8.0, 0.0}; });
    CHECK(cm.frazione_eco(cm.nubi().front()) < 0.5);   // a un decimo di secondo non è ancora fiorita
    for (int i = 0; i < 60 * 3; ++i) cm.passo(DT, &suolo(), [](double, double, double) { return std::array<double, 2>{8.0, 0.0}; });
    const NubeCM& n = cm.nubi().front();
    CHECK(n.vx == doctest::Approx(8.0).epsilon(0.01));
    CHECK(std::abs(n.vy) < 0.1);
    CHECK(n.vz == doctest::Approx(-0.3).epsilon(0.01));
    CHECK(cm.frazione_eco(n) > 0.95);
    // l'eco per banda: di più in banda S che in banda X (31 §6.4)
    CHECK(cm.firma(n).sigma(3.0, 0.0, 0.0) == doctest::Approx(500.0).epsilon(0.01));
    CHECK(cm.firma(n).sigma(10.0, 0.0, 0.0) == doctest::Approx(50.0).epsilon(0.01));
}

TEST_CASE("contromisure: il disturbatore rompe l'aggancio d'un radar di tiro in banda; fuori banda niente; burn-through; chi punta il disturbo tiene") {
    const DatiRadar apq = DatiRadar::carica(DATI + "/radar/apq120.toml"), patriot = DatiRadar::carica(DATI + "/radar/an_mpq53_guida.toml");
    Radar caccia(apq, 1, 0.0, 0.0, 5000.0), sam(patriot, 2, 0.0, 0.0, 0.0);
    Contromisure cm;
    cm.imposta(dati(), 1986);
    const auto gira_cm = [&](Contromisure& c, double da_t, double secondi, double distanza, double sigma, const Radar* r) {
        for (int i = 0; i < static_cast<int>(secondi * 60); ++i) c.passo_disturbo(da_t + i * DT, DT, 0.0, distanza, 5000.0, {{r, sigma}});
    };
    // spento: niente
    gira_cm(cm, 0.0, 20.0, 20000.0, 0.05, &caccia);
    CHECK(cm.stato_disturbo() == StatoDisturbo::spento);
    CHECK(cm.rotture() == 0);
    CHECK(cm.tiene(&caccia, "skyflash"));
    // in attesa si scalda e non emette
    cm.comando_disturbo(1);
    gira_cm(cm, 20.0, 30.0, 20000.0, 0.05, &caccia);
    CHECK(cm.stato_disturbo() == StatoDisturbo::riscalda);
    gira_cm(cm, 50.0, 40.0, 20000.0, 0.05, &caccia);
    CHECK(cm.stato_disturbo() == StatoDisturbo::attesa);
    CHECK_FALSE(cm.emette());
    CHECK(cm.emesso_s() == 0.0);
    // inganno: il radar del Phantom in banda X viene ripetuto, e l'aggancio cade a tratti
    cm.comando_disturbo(2);
    int rotto = 0, hoj = 0, passi = 0;
    for (int i = 0; i < 60 * 60; ++i) {
        cm.passo_disturbo(90.0 + i * DT, DT, 0.0, 20000.0, 5000.0, {{&caccia, 0.05}});
        ++passi;
        rotto += cm.tiene(&caccia, "skyflash") ? 0 : 1;
        hoj += cm.tiene(&caccia, "aim7m") ? 0 : 1;
    }
    MESSAGE("APQ-120 a 20 km sul Prizrak (0,05 m²): J/S " << cm.js_db(apq, 20000.0, 0.05) << " dB; aggancio rotto per " << 100.0 * rotto / passi << "% del tempo, " << cm.rotture() << " volte in un minuto");
    CHECK(cm.emette());
    CHECK(cm.rotture() >= 3);
    CHECK(rotto > passi / 4);
    CHECK(hoj == 0);   // l'AIM-7M punta la sorgente del disturbo: per lui il bersaglio c'è sempre
    // spento a metà d'una rottura: anche chi puntava il disturbo resta senza niente finché il radar non riaggancia
    Contromisure lampo;
    lampo.imposta(dati(), 3);
    lampo.comando_disturbo(2);
    gira_cm(lampo, 0.0, 61.0, 20000.0, 0.05, &caccia);   // scaldato
    double t = 61.0;
    while (lampo.tiene(&caccia, "skyflash") && t < 200.0) lampo.passo_disturbo(t, DT, 0.0, 20000.0, 5000.0, {{&caccia, 0.05}}), t += DT;
    REQUIRE(t < 200.0);
    CHECK(lampo.tiene(&caccia, "aim7m"));
    lampo.comando_disturbo(0);
    lampo.passo_disturbo(t, DT, 0.0, 20000.0, 5000.0, {{&caccia, 0.05}});
    CHECK_FALSE(lampo.tiene(&caccia, "aim7m"));
    for (int i = 0; i < 60 * 12; ++i) lampo.passo_disturbo(t + i * DT, DT, 0.0, 20000.0, 5000.0, {{&caccia, 0.05}});
    CHECK(lampo.tiene(&caccia, "aim7m"));   // riagganciato
    // fuori banda: il Patriot a 5,5 GHz non lo sente e non viene ripetuto
    Contromisure c2;
    c2.imposta(dati(), 1986);
    c2.comando_disturbo(2);
    gira_cm(c2, 0.0, 120.0, 20000.0, 0.05, &sam);
    CHECK_FALSE(c2.emette());
    CHECK(c2.rotture() == 0);
    CHECK(c2.emesso_s() == 0.0);
    // burn-through: R ∝ √σ. Vicino e con una firma grande il segnale vince e l'aggancio regge
    const double bt_stealth = cm.burn_through_m(apq, 0.05), bt_grosso = cm.burn_through_m(apq, 50.0);
    MESSAGE("burn-through dell'APQ-120: " << bt_stealth << " m con 0,05 m², " << bt_grosso << " m con 50 m²");
    CHECK(bt_grosso == doctest::Approx(bt_stealth * std::sqrt(1000.0)).epsilon(0.001));
    CHECK(cm.js_db(apq, bt_grosso, 50.0) == doctest::Approx(0.0).epsilon(0.01));
    Contromisure c3;
    c3.imposta(dati(), 1986);
    c3.comando_disturbo(2);
    gira_cm(c3, 0.0, 180.0, bt_grosso * 0.2, 50.0, &caccia);   // dentro il burn-through: 14 dB sotto la soglia
    CHECK(c3.emette());
    CHECK(c3.rotture() == 0);
    // due corse uguali
    Contromisure a, b;
    for (Contromisure* c : {&a, &b}) {
        c->imposta(dati(), 77);
        c->comando_disturbo(2);
        gira_cm(*c, 0.0, 150.0, 20000.0, 0.05, &caccia);
    }
    CHECK(a.impronta() == b.impronta());
    CHECK(a.impronta() != 0);
    CHECK(a.rotture() == b.rotture());
}

TEST_CASE("contromisure: l'avvisatore di lancio vede la fiamma in coda e dentro la portata; davanti, sotto la pancia o lontano no") {
    Contromisure cm;
    cm.imposta(dati(), 1);
    const V3 pos{0, 0, 3000}, avanti{0, 1, 0}, giu{0, 0, -1};
    double settore = 0.0;
    CHECK(cm.avvisatore_vede(pos, avanti, giu, {0, -5000, 3000}, &settore));
    CHECK(std::abs(settore) == doctest::Approx(180.0));
    CHECK(cm.avvisatore_vede(pos, avanti, giu, {4000, -1000, 3500}, &settore));
    CHECK(settore > 90.0);                                                // dietro a destra
    CHECK(cm.avvisatore_vede(pos, avanti, giu, {-4000, -1000, 3500}, &settore));
    CHECK(settore < -90.0);
    CHECK_FALSE(cm.avvisatore_vede(pos, avanti, giu, {0, 5000, 3000}));    // davanti
    CHECK_FALSE(cm.avvisatore_vede(pos, avanti, giu, {0, -12000, 3000}));  // oltre la portata
    CHECK_FALSE(cm.avvisatore_vede(pos, avanti, giu, {0, -2000, 500}));    // sotto la pancia
}

TEST_CASE("contromisure, D56: il soffio d'una carica piccola non rompe più l'aereo a pochi metri; una grossa sì. La velocità minima di guida") {
    // AIM-9: pochi chili. A 4 m il picco passa i 40 kPa, ma dura troppo poco: con Jarrett la distanza vale dieci volte tanto
    const double d9 = distanza_soffio_jarrett(4.0, 4.0, dati().jarrett_kg);
    CHECK(d9 > 35.0);
    CHECK(sovrappressione_kpa(4.0, 4.0) > 40.0);
    CHECK(sovrappressione_kpa(4.0, d9) < 12.0);
    // Nike Hercules: centinaia di chili. A 15 m il soffio resta sopra la soglia
    const double dn = distanza_soffio_jarrett(10.0, 270.0, dati().jarrett_kg);
    CHECK(dn < 25.0);
    CHECK(sovrappressione_kpa(270.0, dn) > 40.0);
    // nel gioco: un AIM-9L che scoppia vicino non «abbatte col soffio» con la regola; senza la regola sì (com'era alla 0.82.1)
    int rotti_con = 0, rotti_senza = 0, scoppi = 0;
    for (std::uint64_t s = 1; s <= 12; ++s) {
        const Tiro con = tiro("aim9l", {3500.0, 0.0, 0.0}, {}, 1.0, s, true), senza = tiro("aim9l", {3500.0, 0.0, 0.0}, {}, 1.0, s, false);
        scoppi += con.scoppio ? 1 : 0;
        rotti_con += con.abbattuto ? 1 : 0;
        rotti_senza += senza.abbattuto ? 1 : 0;
    }
    MESSAGE("AIM-9L a segno di fianco, 12 semi: abbattuto " << rotti_senza << " volte alla 0.82.1, " << rotti_con << " con la regola (" << scoppi << " scoppi)");
    CHECK(scoppi == 12);
    CHECK(rotti_con <= rotti_senza);
    // la velocità minima: un Sidewinder lanciato in coda da lontano finisce il motore, rallenta sotto Mach 1 e da lì non guida più
    const Tiro lento = tiro("aim9l", {0.0, -9000.0, 0.0}, {});
    const Tiro lento_prima = tiro("aim9l", {0.0, -9000.0, 0.0}, {}, 1.0, 1986, false);
    MESSAGE("AIM-9L in coda da 9 km a 3000 m: con la regola " << dice(lento) << " | alla 0.82.1 " << dice(lento_prima));
    CHECK(lento.perso);
    CHECK(lento.d_min > 500.0);
    CHECK_FALSE(lento.danneggiato);
}

TEST_CASE("contromisure: i bengala d'un caccia contro i nostri R-73 e R-60M (classe II): di fianco li portano via, col postbruciatore di meno") {
    const DatiAriaAria aa = DatiAriaAria::carica(DATI + "/sensori/aria_aria.toml");
    const int caccia = firme().classe("caccia");
    REQUIRE(caccia >= 0);
    // un caccia a 5000 m verso nord a 250 m/s; il missile lanciato da `da` (relativo), a 300 m/s verso di lui; un MJU-7 al secondo da t0
    const auto volo_aa = [&](const char* id, V3 da, double regime, bool bengala, bool* sedotto) {
        const DatiArma d = arma(id);
        const DatiMissileAA* m = aa.trova(id);
        REQUIRE(m);
        Contromisure cm;
        cm.imposta(dati(), 5);
        SorgenteIR s;
        s.id = 700, s.x = 0, s.y = 0, s.z = 5000, s.vx = 0, s.vy = 250, s.vz = 0, s.avanti = {0, 1, 0}, s.classe = caccia, s.regime = regime;
        Ordigno o;
        o.d = &d, o.massa = d.massa, o.id = 11;
        const double r = std::sqrt(da[0] * da[0] + da[1] * da[1] + da[2] * da[2]);
        o.x = da[0], o.y = da[1], o.z = 5000 + da[2], o.vx = -da[0] / r * 300.0, o.vy = -da[1] / r * 300.0 + 0.0, o.vz = -da[2] / r * 300.0;
        Ambito amb;
        amb.terreno = &suolo();
        AmbienteIrst aria;
        aria.visibilita_m = 30000.0;
        StatoCercatoreCM st;
        double d_min = 1e18, buio = 0.0;
        *sedotto = false;
        for (int i = 0; i < 60 * 30 && o.esito == EsitoOrdigno::in_volo; ++i) {
            s.y += s.vy * DT;
            if (bengala && i >= 60 && i % 60 == 0 && i <= 60 * 6) cm.lancia_bengala(dati().tipo_bengala("mju7"), 700, {s.x, s.y, s.z - 1.0}, {0, 250, 0}, {0, 0, -1}, 5000.0);
            cm.passo(DT, &suolo(), {});
            const Riferimento vero{true, s.x, s.y, s.z, s.vx, s.vy, s.vz};
            const double v = std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz);
            const VistaCercatore vista = vede_ir(*m, firme(), irst(), {o.x, o.y, o.z}, {o.vx / v, o.vy / v, o.vz / v}, m->giroscopio_deg, s, aria);
            const VistaCM c = cm.cercatore(id, *m, irst(), {o.x, o.y, o.z}, st, vista, vero, aria, 11);
            *sedotto = *sedotto || c.sedotto;
            buio = c.vede ? 0.0 : buio + DT;
            Riferimento rif = c.vede ? c.rif : vero;
            rif.valido = c.vede && buio < 1.0;
            Balistica::avanza(o, DT, rif, vero, amb);
            d_min = std::min(d_min, std::sqrt((o.x - s.x) * (o.x - s.x) + (o.y - s.y) * (o.y - s.y) + (o.z - s.z) * (o.z - s.z)));
        }
        if (o.esito == EsitoOrdigno::esploso_prossimita) d_min = std::min(d_min, o.distanza_minima);
        return d_min;
    };
    for (const char* id : {"r73", "r60m"}) {
        bool s0 = false, s1 = false, s2 = false;
        const V3 fianco{2500.0, 600.0, 0.0};
        const double senza = volo_aa(id, fianco, 1.0, false, &s0), con = volo_aa(id, fianco, 1.0, true, &s1), pb = volo_aa(id, fianco, 2.0, true, &s2);
        MESSAGE(std::string(id) << " di fianco a un caccia da 2,5 km: senza bengala passa a " << senza << " m; con gli MJU-7 a " << con << " m" << std::string(s1 ? " (portato via)" : "") << "; col postbruciatore a " << pb << " m"
                                << std::string(s2 ? " (portato via)" : ""));
        CHECK(senza < 10.0);
        CHECK_FALSE(s0);
        CHECK(s1);
        CHECK(con > 50.0);
        // col postbruciatore il caccia di fianco vale 3500 W/sr, un MJU-7 diviso il vantaggio della classe II 5000: lo porta via lo stesso, ma
        // il baricentro resta più vicino all'aereo e il missile passa meno lontano
        CHECK(pb < con);
    }
}
