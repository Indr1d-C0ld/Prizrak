#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include <cstdlib>

#include "caccia.hpp"
#include "conflitto.hpp"
#include "doctest.h"
#include "orologio_cpu.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "tavolo.hpp"
#include "missione.hpp"
#include "nato.hpp"
#include "nucleo/terreno.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 93 (regola zona_093; docs/10_progetto_missioni_traffico_conflitto.md §3.3, §3.5, §4.3, §8.1 riga 93): la zona delle operazioni della guerra
// limitata, il cielo civile per gradino, le Alarmrotten della Luftwaffe in pace. Le prove: lo schema NATO con la zona; un volo che entra ed esce
// dalla zona col permesso che cambia e il perché giusto; in guerra convenzionale e senza zona tutto come prima; il calendario civile di un giorno
// per gradino; NEUBURG e WITTMUND che in pace non decollano per una traccia sopra la RFT.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;

const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
std::array<double, 2> punto(double lat, double lon) {
    std::array<double, 2> p{};
    terreno().metri(lat, lon, p[0], p[1]);
    return p;
}
// la zona dei fogli di guerra limitata (il settore di Fulda), nel piano locale
const std::vector<std::array<double, 2>>& zona_fulda() {
    static const std::vector<std::array<double, 2>> z = DatiMissione::carica(DATI + "/missioni/cintura_nord.toml", terreno()).conflitto.zona;
    return z;
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
bool fra_i_fatti(const VoloProva& v, const std::string& s) {
    return std::any_of(v.fatti_nato().begin(), v.fatti_nato().end(), [&s](const auto& r) { return r.second.find(s) != std::string::npos; });
}

// Un volo di prova in guerra limitata con la zona del settore di Fulda (o senza), a 1500 m: i danni non lo toccano, il resto è il mondo vero
std::unique_ptr<VoloProva> in_volo(double lat, double lon, double prua, bool zona, bool regola = true, G gradino = G::guerra_limitata) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.zona_093 = regola;
    r.avversario_097 = regola;   // 0.97: in crisi la regola del nodo 97 aggiunge i suoi voli; «spenta» qui vuol dire il calendario della 0.92
    r.danni = 2;
    r.guasti_avionica = false;
    v->imposta_regole(r);
    StatoTeatro s;
    s.tensione = gradino == G::guerra_limitata ? 2.0 : 0.0;   // il pavimento della guerra limitata (nodo 85)
    v->imposta_stato(s);
    v->gradino(gradino);
    v->zona_operazioni(zona ? zona_fulda() : std::vector<std::array<double, 2>>{});
    v->armi_ferme(gradino != G::guerra_convenzionale);
    v->guerra_aperta(gradino == G::guerra_convenzionale);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(lat, lon, 1500.0, prua);
    v->imposta_sole(290, 11.0, lat, lon);
    v->prova_esercitazione(0);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    v->passo({}, DT);
    return v;
}

// il permesso di un SAM lontano (non attaccato) contro il Prizrak dov'è adesso
Permesso permesso_sam(const VoloProva& v) {
    const std::array<double, 2> qui{v.aereo().stato().x, v.aereo().stato().y};
    const auto lontano = punto(49.0, 7.0);
    return v.nato()->schema().puo_sparare(CategoriaNato::sam, v.tempo(), lontano[0], lontano[1], false, 0, &qui);
}

CalendarioAereo giorno(const EventiCalendario& ev) {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.eventi(ev);
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    return c;
}
using Chiave = std::tuple<int, long long, std::string>;
Chiave chiave(const VoloCalendario& v) { return {v.coda, std::llround(v.t_partenza * 1000.0), v.nominativo}; }
bool stessi_punti(const VoloCalendario& a, const VoloCalendario& b, bool anche_z) {
    if (a.punti.size() != b.punti.size()) return false;
    for (std::size_t i = 0; i < a.punti.size(); ++i)
        if (a.punti[i].t != b.punti[i].t || a.punti[i].x != b.punti[i].x || a.punti[i].y != b.punti[i].y || (anche_z && a.punti[i].z != b.punti[i].z)) return false;
    return a.t_arrivo == b.t_arrivo && a.codice_ssr == b.codice_ssr && a.tipo == b.tipo;
}
template <class F>
bool passa(const VoloCalendario& v, F prova) {
    for (std::size_t i = 0; i < v.punti.size(); ++i) {
        const auto& p = v.punti[i];
        if (prova(p.x, p.y, p.z)) return true;
        if (i + 1 < v.punti.size())
            for (int k = 1; k < 8; ++k) {
                const auto& q = v.punti[i + 1];
                const double f = k / 8.0;
                if (prova(p.x + (q.x - p.x) * f, p.y + (q.y - p.y) * f, p.z + (q.z - p.z) * f)) return true;
            }
    }
    return false;
}
}  // namespace

TEST_CASE("zona: lo schema NATO. Dentro la zona le regole di guerra, fuori quelle dell'allerta, l'autodifesa prima; senza zona come prima") {
    const auto& z = zona_fulda();
    REQUIRE(z.size() == 6);
    DatiSchema d;
    SchemaNato con, senza, guerra;
    con.imposta(d, LivelloNato::allerta, 1986);
    con.zona(z);
    senza.imposta(d, LivelloNato::allerta, 1986);
    guerra.imposta(d, LivelloNato::guerra, 1986);
    guerra.zona(z);
    CHECK(con.con_zona());
    CHECK_FALSE(senza.con_zona());
    CHECK_FALSE(guerra.con_zona());   // in guerra convenzionale la zona è tutto il teatro
    const auto fulda = punto(50.55, 9.68), francoforte = punto(50.11, 8.68), sito = punto(50.30, 9.40);
    for (const CategoriaNato c : {CategoriaNato::sam, CategoriaNato::shorad, CategoriaNato::caccia}) {
        CAPTURE(nome_categoria(c));
        const Permesso dentro = con.puo_sparare(c, 100.0, sito[0], sito[1], true, 7, &fulda);
        CHECK(dentro.si);
        CHECK(dentro.stato == StatoArmi::free);
        CHECK(dentro.perche.rfind("guerra nella zona delle operazioni", 0) == 0);
        const Permesso fuori = con.puo_sparare(c, 100.0, sito[0], sito[1], true, 7, &francoforte);
        CHECK_FALSE(fuori.si);   // in allerta, senza attacco né identificazione: si segue e non si spara
        CHECK(fuori.perche.rfind("fuori dalla zona, allerta: ", 0) == 0);
        // il perché di fuori è quello dell'allerta di prima, col luogo davanti
        const Permesso prima = senza.puo_sparare(c, 100.0, sito[0], sito[1], true, 7);
        CHECK(fuori.perche == "fuori dalla zona, allerta: " + prima.perche);
        CHECK(fuori.si == prima.si);
        // senza zona il bersaglio non conta: identico, perché compreso
        const Permesso senza_b = senza.puo_sparare(c, 100.0, sito[0], sito[1], true, 7, &fulda);
        CHECK(senza_b.si == prima.si);
        CHECK(senza_b.perche == prima.perche);
        // in guerra, con o senza zona, è la guerra di prima
        const Permesso g = guerra.puo_sparare(c, 100.0, sito[0], sito[1], true, 7, &francoforte);
        CHECK(g.si);
        CHECK(g.perche.find("zona") == std::string::npos);
    }
    // le armi di reparto: solo se attaccate, dentro e fuori
    CHECK_FALSE(con.puo_sparare(CategoriaNato::leggere, 100.0, sito[0], sito[1], true, 0, &fulda).si);
    // l'autodifesa viene prima del luogo: un sito attaccato risponde anche a un bersaglio fuori dalla zona
    con.attacco(50.0, sito[0], sito[1]);
    const Permesso auto_d = con.puo_sparare(CategoriaNato::sam, 60.0, sito[0], sito[1], false, 0, &francoforte);
    CHECK(auto_d.si);
    CHECK(auto_d.perche == "autodifesa: il reparto è stato attaccato");
}

TEST_CASE("zona nel volo: entrando nella zona il permesso di sparare diventa di guerra, uscendo torna di crisi, col perché nel registro") {
    // da est, sopra la Turingia, verso ovest: la zona finisce a 10,90 E
    auto vp = in_volo(50.95, 11.12, 270.0, true);
    VoloProva& v = *vp;
    REQUIRE(v.zona_attiva());
    REQUIRE(v.nato());
    REQUIRE(v.nato()->schema().con_zona());
    CHECK(v.livello_nato() == LivelloNato::allerta);
    // fuori: crisi per tutti
    CHECK(v.protezione_patto().livello == LivelloNato::allerta);
    CHECK(v.protezione_patto().zona == 2);
    CHECK(permesso_sam(v).perche.rfind("fuori dalla zona, allerta: ", 0) == 0);
    CHECK_FALSE(permesso_sam(v).si);
    for (int n = 0; n < 60 * 240 && v.passaggi_zona().empty(); ++n) v.passo({}, DT);
    REQUIRE(v.passaggi_zona().size() == 1);
    CHECK(v.passaggi_zona()[0].second);   // un ingresso
    v.passo({}, DT);
    CHECK(dentro_zona(zona_fulda(), v.aereo().stato().x, v.aereo().stato().y));
    CHECK(v.livello_nato() == LivelloNato::allerta);   // il livello del volo non cambia: cambia quello del luogo
    CHECK(v.livello_nato_qui(v.aereo().stato().x, v.aereo().stato().y) == LivelloNato::guerra);
    CHECK(v.protezione_patto().livello == LivelloNato::guerra);
    CHECK(v.protezione_patto().zona == 1);
    const Permesso dentro = permesso_sam(v);
    CHECK(dentro.si);
    CHECK(dentro.perche.rfind("guerra nella zona delle operazioni", 0) == 0);
    CHECK(nel_registro(v, "ZONA DELLE OPERAZIONI: DENTRO, REGOLE DI GUERRA"));
    CHECK(fra_i_fatti(v, "entrato nella zona delle operazioni"));

    // da dentro, verso est: esce
    auto up = in_volo(50.95, 10.70, 90.0, true);
    VoloProva& u = *up;
    CHECK(u.protezione_patto().zona == 1);
    for (int n = 0; n < 60 * 240 && u.passaggi_zona().empty(); ++n) u.passo({}, DT);
    REQUIRE(u.passaggi_zona().size() == 1);
    CHECK_FALSE(u.passaggi_zona()[0].second);   // un'uscita
    u.passo({}, DT);
    CHECK(u.protezione_patto().livello == LivelloNato::allerta);
    CHECK(u.protezione_patto().zona == 2);
    CHECK(permesso_sam(u).perche.rfind("fuori dalla zona, allerta: ", 0) == 0);
    CHECK(nel_registro(u, "ZONA DELLE OPERAZIONI: FUORI, REGOLE DI CRISI"));
    CHECK(fra_i_fatti(u, "uscito dalla zona delle operazioni"));
}

TEST_CASE("zona nel volo: senza zona, a regola spenta e in guerra convenzionale il volo è quello di prima bit per bit") {
    const auto impronta = [](bool zona, bool regola, G g) {
        auto v = in_volo(50.95, 11.12, 270.0, zona, regola, g);
        for (int n = 0; n < 60 * 150; ++n) v->passo({}, DT);
        return std::tuple{v->impronta(), v->passaggi_zona().size(), v->protezione_patto().livello};
    };
    // guerra limitata senza zona: le armi come alla 0.92 (allerta dappertutto, nessun passaggio). Il volo non è identico bit per bit perché il cielo
    // civile della guerra limitata è un altro anche senza zona (meno voli); con la zona a regola spenta è la 0.92
    const auto senza = impronta(false, true, G::guerra_limitata);
    const auto spenta = impronta(true, false, G::guerra_limitata);
    CHECK(std::get<1>(senza) == 0u);
    CHECK(std::get<1>(spenta) == 0u);
    CHECK(std::get<2>(senza) == LivelloNato::allerta);
    // con la zona è un altro mondo
    const auto con = impronta(true, true, G::guerra_limitata);
    CHECK(std::get<1>(con) == 1u);
    CHECK(std::get<2>(con) == LivelloNato::guerra);
    // in guerra convenzionale la zona è tutto il teatro: accesa, spenta, con o senza poligono, lo stesso volo
    const auto g1 = impronta(true, true, G::guerra_convenzionale), g2 = impronta(false, false, G::guerra_convenzionale);
    CHECK(std::get<0>(g1) == std::get<0>(g2));
    CHECK(std::get<1>(g1) == 0u);
    CHECK(std::get<2>(g1) == LivelloNato::guerra);
}

TEST_CASE("zona: «Porta aperta» e «Cintura nord» in guerra convenzionale sono identiche a regola accesa e spenta; in guerra limitata la carta e il volo sanno la zona") {
    const auto vola = [](const std::string& missione, int passi, const G* g, bool regola) {
        auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + missione + ".toml");
        PilotaProva::regole(m->opzioni_gioco().regole);
        m->opzioni_gioco().regole.zona_093 = regola;
        if (g) m->imposta_gradino(*g);
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT);
        PilotaProva pilota;
        for (int i = 0; i < passi && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo()), DT);
        return m;
    };
    {
        const auto a = vola("porta_aperta", 1500, nullptr, true), b = vola("porta_aperta", 1500, nullptr, false);
        CHECK(a->impronta() == b->impronta());
        CHECK(a->registro().controlli() == b->registro().controlli());
        CHECK_FALSE(a->volo().zona_attiva());
    }
    const G conv = G::guerra_convenzionale, lim = G::guerra_limitata;
    {
        const auto a = vola("cintura_nord", 900, &conv, true), b = vola("cintura_nord", 900, &conv, false);
        CHECK(a->impronta() == b->impronta());
        CHECK_FALSE(a->volo().zona_attiva());
        CHECK_FALSE(a->zona_sulla_carta());
    }
    {
        const auto a = vola("cintura_nord", 300, &lim, true), b = vola("cintura_nord", 300, &lim, false);
        CHECK(a->volo().zona_attiva());
        CHECK(a->zona_sulla_carta());
        CHECK_FALSE(b->volo().zona_attiva());
        CHECK_FALSE(b->zona_sulla_carta());
        CHECK(a->volo().zona_operazioni().size() == 6u);
        // la Sosna sta dentro il settore di Fulda (la zona arriva a 10,90 E): si decolla già nella zona, dentro il piano della sortita
        CHECK(a->volo().protezione_patto().zona == 1);
        CHECK(a->volo().protezione_patto().nel_piano());
    }
}

TEST_CASE("cielo civile per gradino: un giorno per ciascun gradino, coerente; chi vola non cambia, i militari non si toccano") {
    EventiCalendario e0, e1, e2, e2s;
    e1.cielo = 1;
    e2.cielo = 2, e2.zona = zona_fulda();
    e2s.cielo = 2;   // guerra limitata senza zona
    const auto t0 = prizrak::OrologioCpu::now();
    const CalendarioAereo base = giorno(e0);
    const auto t1 = prizrak::OrologioCpu::now();
    const CalendarioAereo crisi = giorno(e1);
    const auto t2 = prizrak::OrologioCpu::now();
    const CalendarioAereo limitata = giorno(e2);
    const auto t3 = prizrak::OrologioCpu::now();
    const CalendarioAereo senza_zona = giorno(e2s);
    const auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    MESSAGE("genera: di prima " << ms(t0, t1) << " ms, crisi " << ms(t1, t2) << " ms, guerra limitata " << ms(t2, t3) << " ms");
    REQUIRE(base.dati_cielo().ci_sono);
    // guerra fredda e guerra convenzionale (cielo −1): il calendario di prima, bit per bit
    {
        CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
        c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
        CHECK(c.impronta() == base.impronta());
        CHECK(base.effetto_cielo().a_terra == 0);
    }
    std::map<Chiave, const VoloCalendario*> prima;
    int civili0 = 0, generale0 = 0, charter0 = 0, corridoi0 = 0;
    for (const auto& v : base.voli()) {
        prima[chiave(v)] = &v;
        if (v.genere == GenereVolo::militare) continue;
        ++civili0;
        generale0 += v.genere == GenereVolo::generale;
        charter0 += v.genere == GenereVolo::charter;
        corridoi0 += v.noto_est && !v.patto;
    }
    REQUIRE(generale0 > 0);
    REQUIRE(charter0 > 0);
    REQUIRE(corridoi0 > 0);
    const auto conta = [&](const CalendarioAereo& c, bool solo_z_diverse, int& civili, int& militari, int& alzati) {
        civili = militari = alzati = 0;
        for (const auto& v : c.voli()) {
            const auto p = prima.find(chiave(v));
            REQUIRE(p != prima.end());   // nessun volo nuovo
            if (v.genere == GenereVolo::militare) {
                ++militari;
                CHECK(stessi_punti(v, *p->second, true));
                continue;
            }
            ++civili;
            if (stessi_punti(v, *p->second, true)) continue;
            CHECK(solo_z_diverse);   // in guerra limitata nessuno cambia; in crisi solo la quota di chi sale
            CHECK(stessi_punti(v, *p->second, false));
            CHECK(v.livello() > p->second->livello());
            ++alzati;
        }
    };
    int militari0 = 0;
    for (const auto& v : base.voli()) militari0 += v.genere == GenereVolo::militare;
    // crisi
    {
        int civili = 0, militari = 0, alzati = 0;
        conta(crisi, true, civili, militari, alzati);
        MESSAGE("crisi: civili " << civili << " di " << civili0 << ", alzati " << alzati << ", a terra " << crisi.effetto_cielo().a_terra);
        CHECK(militari == militari0);
        CHECK(alzati == crisi.effetto_cielo().alzati);
        // il 17 ottobre le sole linee in crociera sotto FL245 a ridosso del confine sono quelle regionali (FL160–FL210) con tipi che a FL245 non
        // arrivano: restano a terra («chiuse»), nessuno è alzato. Gli altri occidentali vicino al confine volano già sopra, o nei corridoi
        CHECK(crisi.effetto_cielo().confine > 0);
        MESSAGE("crisi: chiuse al confine " << crisi.effetto_cielo().confine);
        CHECK(civili < civili0);
        CHECK(civili + crisi.effetto_cielo().a_terra == civili0);
        const double confine = crisi.dati_cielo().crisi_confine_km * 1000.0, quota = crisi.dati_cielo().crisi_quota_min_m;
        int generale = 0, charter = 0, corridoi = 0;
        for (const auto& v : crisi.voli()) {
            if (v.genere == GenereVolo::militare) continue;
            generale += v.genere == GenereVolo::generale;
            charter += v.genere == GenereVolo::charter;
            const bool corridoio = v.noto_est && !v.patto;
            corridoi += corridoio;
            // le aerovie occidentali a ridosso del confine: nessuno in crociera sotto la quota minima (salite e discese degli aeroporti restano)
            const double crociera = v.livello();
            if (!v.patto && !corridoio)
                CHECK_FALSE(passa(v, [&](double x, double y, double zz) { return std::abs(zz - crociera) < 1.0 && zz < quota - 1.0 && crisi.dal_confine(x, y) < confine; }));
        }
        CHECK(generale < generale0);
        CHECK(charter < charter0);
        CHECK(corridoi == corridoi0);   // i corridoi di Berlino restano aperti
    }
    // guerra limitata con la zona
    {
        int civili = 0, militari = 0, alzati = 0;
        conta(limitata, false, civili, militari, alzati);
        MESSAGE("guerra limitata: civili " << civili << " di " << civili0 << ", a terra " << limitata.effetto_cielo().a_terra << " (" << limitata.effetto_cielo().zona
                                          << " per la zona, " << limitata.effetto_cielo().corridoi << " nei corridoi)");
        CHECK(militari == militari0);
        CHECK(alzati == 0);
        CHECK(civili + limitata.effetto_cielo().a_terra == civili0);
        CHECK(limitata.effetto_cielo().corridoi > 0);   // il corridoio sud passa per Fulda: chiuso
        int corridoi = 0;
        for (const auto& v : limitata.voli()) {
            if (v.genere == GenereVolo::militare) continue;
            CHECK(v.genere != GenereVolo::generale);
            CHECK(v.genere != GenereVolo::charter);
            CHECK_FALSE(passa(v, [&](double x, double y, double) { return dentro_zona(zona_fulda(), x, y); }));
            corridoi += v.noto_est && !v.patto;
        }
        CHECK(corridoi > 0);   // i corridoi che non toccano la zona restano
        CHECK(corridoi < corridoi0);
        CHECK(civili < civili0 / 2);
    }
    // senza zona: il gradino toglie charter e aviazione generale e dirada la linea, ma non chiude niente per luogo
    CHECK(senza_zona.effetto_cielo().zona == 0);
    CHECK(senza_zona.effetto_cielo().a_terra > 0);
    // dallo stesso seme lo stesso giorno
    CHECK(giorno(e1).impronta() == crisi.impronta());
    CHECK(giorno(e2).impronta() == limitata.impronta());
}

TEST_CASE("cielo civile nel volo: il gradino lo sceglie, e in guerra fredda e convenzionale il calendario è quello di prima") {
    const auto calendario = [](G g, bool regola) {
        auto v = in_volo(50.55, 9.68, 270.0, true, regola, g);
        for (int n = 0; n < 120; ++n) v->passo({}, DT);
        REQUIRE(v->calendario_aereo());
        return std::pair{v->calendario_aereo()->impronta(), v->calendario_aereo()->effetto_cielo().a_terra};
    };
    const auto fredda = calendario(G::guerra_fredda, true), fredda_spenta = calendario(G::guerra_fredda, false);
    CHECK(fredda.first == fredda_spenta.first);
    CHECK(fredda.second == 0);
    const auto crisi = calendario(G::crisi, true), crisi_spenta = calendario(G::crisi, false);
    CHECK(crisi.first != crisi_spenta.first);
    CHECK(crisi_spenta.first == fredda.first);
    CHECK(crisi.second > 0);
    const auto lim = calendario(G::guerra_limitata, true), lim_spenta = calendario(G::guerra_limitata, false);
    CHECK(lim.first != lim_spenta.first);
    CHECK(lim.second > crisi.second);
}

TEST_CASE("allarmi: NEUBURG e WITTMUND in pace non decollano per una traccia sopra la RFT; dall'allerta in su sì") {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986, 0.0, 0.0, {}, 0.0);
    // i due siti hanno la chiave nuova, gli altri no
    {
        const ReazioneAerea r = ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", terreno(), c, 1986);
        int con = 0;
        for (const SitoAllarme& s : r.siti()) {
            CAPTURE(s.id);
            CHECK(s.solo_internazionale_in_pace == (s.id == "NEUBURG" || s.id == "WITTMUND"));
            con += s.solo_internazionale_in_pace;
        }
        CHECK(con == 2);
    }
    // una traccia veloce e alta sulla Baviera, vicina a Neuburg: chi decolla?
    const auto chi_decolla = [&](bool pace, double lat, double lon) {
        ReazioneAerea r = ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", terreno(), c, 1986);
        r.pace_tre_potenze(pace);
        const auto p = punto(lat, lon);
        double t = 0.0;
        for (int s = 0; s < 400 && r.caccia().empty(); ++s) {
            t += 1.0;
            r.sospetti(t, {{7, 99, p[0], p[1], 9000.0, 200.0, 0.0, -300.0, true}}, {}, false);
        }
        std::string id;
        for (const auto& k : r.caccia())
            if (!k->patto) id = r.siti()[static_cast<std::size_t>(k->sito)].id;
        return std::pair{id, r.luftwaffe_tenuta_a_terra()};
    };
    const auto oggi = chi_decolla(false, 49.0, 11.0);
    CHECK(oggi.first == "NEUBURG");   // alla 0.92: il più pronto, anche in pace
    CHECK(oggi.second == 0);
    const auto pace = chi_decolla(true, 49.0, 11.0);
    CHECK_FALSE(pace.first.empty());
    CHECK(pace.first != "NEUBURG");
    CHECK(pace.first != "WITTMUND");
    CHECK(pace.second == 1);
    // e a nord, vicino a Wittmund
    const auto nord = chi_decolla(false, 53.3, 7.9), nord_pace = chi_decolla(true, 53.3, 7.9);
    MESSAGE("Baviera: oggi " << oggi.first << ", in pace " << pace.first << "; Frisia: oggi " << nord.first << ", in pace " << nord_pace.first);
    CHECK(nord_pace.first != "WITTMUND");
    CHECK(nord_pace.first != "NEUBURG");
    // nel volo: la regola dice alla reazione se si è in pace (guerra fredda), non in crisi né in guerra
    for (const G g : {G::guerra_fredda, G::crisi, G::guerra_limitata, G::guerra_convenzionale})
        for (const bool regola : {true, false}) {
            CAPTURE(nome_gradino(g));
            CAPTURE(regola);
            auto v = in_volo(50.55, 9.68, 270.0, false, regola, g);
            if (g == G::crisi) {
                StatoTeatro s;
                s.tensione = 1.0;
                v->imposta_stato(s);
            }
            for (int n = 0; n < 120; ++n) v->passo({}, DT);
            REQUIRE(v->reazione());
            CHECK(v->reazione()->pace_tre_potenze() == (regola && g == G::guerra_fredda));
        }
}

// L'istantanea del cielo civile dello stesso giorno in due gradini, per la consegna: PRIZRAK_FOTO_ZONA=cartella. A sinistra guerra fredda, a destra
// guerra limitata con la zona del settore di Fulda: le rotte volate fra le 06 e le 22 (grafite gli occidentali, blu quelli del Patto), il
// confine (nero), la zona (rosso)
TEST_CASE("cielo civile per gradino: l'istantanea dei due gradini") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_ZONA");
    if (!cartella) return;
    EventiCalendario e0, e2;
    e2.cielo = 2, e2.zona = zona_fulda();
    const CalendarioAereo a = giorno(e0), b = giorno(e2);
    const ConfineInterno confine = ConfineInterno::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    const Carattere b7 = Carattere::carica(DATI + "/stile/caratteri/gost_b7.fnt");
    const ScenaMissione m(DATI, DATI + "/missioni/cintura_nord.toml");
    Tela t;
    for (int y = 0; y < ALTEZZA_TELA; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) t.pixel(x, y, tinta::FOGLIO + 13);
    // il riquadro: da 48,9 a 52,3 N, da 7,3 a 12,6 E
    const auto o = punto(48.9, 7.3), n = punto(52.3, 12.6);
    const double scala = std::max((n[0] - o[0]) / 310.0, (n[1] - o[1]) / 430.0);
    const auto disegna = [&](const CalendarioAereo& c, int x0, const std::string& titolo, bool con_zona) {
        const auto sch = [&](double x, double y, int& px, int& py) { px = x0 + static_cast<int>((x - o[0]) / scala), py = 460 - static_cast<int>((y - o[1]) / scala); };
        t.imposta_ritaglio({x0, 30, 312, 432});
        int voli = 0;
        for (const auto& v : c.voli()) {
            if (v.genere == GenereVolo::militare || v.t_arrivo < 6 * 3600.0 || v.t_partenza > 22 * 3600.0) continue;
            ++voli;
            for (std::size_t i = 0; i + 1 < v.punti.size(); ++i) {
                int ax, ay, bx, by;
                sch(v.punti[i].x, v.punti[i].y, ax, ay);
                sch(v.punti[i + 1].x, v.punti[i + 1].y, bx, by);
                t.linea(ax, ay, bx, by, static_cast<std::uint8_t>(v.patto ? tinta::MATITA_BLU + 1 : tinta::GRAFITE + 1));
            }
        }
        for (std::size_t i = 0; i + 1 < confine.linea.size(); ++i) {
            int ax, ay, bx, by;
            sch(confine.linea[i][0], confine.linea[i][1], ax, ay);
            sch(confine.linea[i + 1][0], confine.linea[i + 1][1], bx, by);
            t.linea(ax, ay, bx, by, tinta::S_NERO);
            t.linea(ax + 1, ay, bx + 1, by, tinta::S_NERO);
        }
        if (con_zona)
            for (std::size_t i = 0; i < zona_fulda().size(); ++i) {
                const auto& p = zona_fulda()[i];
                const auto& q = zona_fulda()[(i + 1) % zona_fulda().size()];
                int ax, ay, bx, by;
                sch(p[0], p[1], ax, ay);
                sch(q[0], q[1], bx, by);
                for (int k = -1; k <= 1; ++k) t.linea(ax + k, ay, bx + k, by, tinta::MATITA_ROSSA);
            }
        t.imposta_ritaglio(TELA);
        t.cornice(x0, 30, 312, 432, tinta::S_NERO);
        b7.disegna(t, x0 + 4, 8, titolo, tinta::S_NERO);
        b7.disegna(t, x0 + 4, 18, std::to_string(voli) + " VOLI CIVILI FRA LE 06 E LE 22 (17 OTTOBRE 1986)", tinta::GRAFITE);
    };
    disegna(a, 6, "GUERRA FREDDA: IL CIELO DI SEMPRE", false);
    disegna(b, 322, "GUERRA LIMITATA: CHIUSO SOPRA LA ZONA", true);
    t.salva_bmp(std::string(cartella) + "/cielo_due_gradini.bmp", m.palette());
}
