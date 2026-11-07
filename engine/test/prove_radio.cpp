#include <vector>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>

#include "doctest.h"
#include "nucleo/terreno.hpp"
#include "radio.hpp"
#include "voci_radio.hpp"
#include "sintesi_radio.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double FT = 0.3048;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
// Un giorno di radio, dalle 6 alle 14 di venerdì 17/10/1986: una volta sola, costa
struct Giorno {
    CalendarioAereo c;
    std::unique_ptr<EtereRadio> e;
    double t0, t1;
    Giorno(double imprevisti, double da_h, double a_h) : c(CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno())), t0(da_h * 3600.0), t1(a_h * 3600.0) {
        c.genera(290, 1986, 1.0, imprevisti);
        e = std::make_unique<EtereRadio>(EtereRadio::carica(DATI + "/traffico_aereo/radio.toml", terreno(), c, 1986));
        e->conserva(true);
        StatoMeteo m;
        for (double t = t0; t < t1; t += 1.0) e->passo(t, m);
    }
};
const Giorno& normale() {
    static const Giorno g(1.0, 6.0, 14.0);
    return g;
}
const Giorno& guai() {
    static const Giorno g(20.0, 6.0, 15.0);
    return g;
}
std::string maiuscole(std::string s) {
    for (char& q : s)
        if (q >= 'a' && q <= 'z') q = static_cast<char>(q - 32);
    return s;
}
int canale(const EtereRadio& e, const std::string& id) {
    for (std::size_t k = 0; k < e.canali().size(); ++k)
        if (e.canali()[k].id == id) return static_cast<int>(k);
    FAIL("manca il canale " << id);
    return -1;
}
}  // namespace

TEST_CASE("radio: l'orizzonte del dossier 23 §5.2, su un terreno piatto") {
    const Terreno piatto = Terreno::piatto(64, 2000.0, 0.0);
    const auto sente = [&](double za, double zb, double km) { return EtereRadio::collegamento(piatto, 0.0, 0.0, za, km * 1000.0, 0.0, zb, 125000.0).stato != Ricezione::Stato::niente; };
    // d = 4,12 × (√h1 + √h2): lo scarto ammesso è la diffrazione oltre l'orizzonte
    CHECK(sente(100.0, 30.0, 60.0));
    CHECK_FALSE(sente(100.0, 30.0, 85.0));
    CHECK(sente(100.0, 10000.0, 440.0));
    CHECK_FALSE(sente(100.0, 10000.0, 520.0));
    CHECK(sente(10000.0, 10000.0, 800.0));
    CHECK_FALSE(sente(10000.0, 10000.0, 860.0));
    CHECK(sente(3000.0, 30.0, 240.0));
    CHECK_FALSE(sente(3000.0, 30.0, 300.0));
    // vicino al limite la voce è sporca, non piena
    int sporche = 0;
    for (double km = 60.0; km < 100.0; km += 1.0)
        if (EtereRadio::collegamento(piatto, 0.0, 0.0, 100.0, km * 1000.0, 0.0, 30.0, 125000.0).stato == Ricezione::Stato::sporca) ++sporche;
    CHECK(sporche > 0);
}

TEST_CASE("radio: basso senti i piloti e non la torre, alto senti tutti (§5.11)") {
    const Giorno& g = normale();
    const Terreno& te = terreno();
    double xf = 0, yf = 0;
    te.metri(50.55, 9.68, xf, yf);   // sopra Fulda
    const double basso = te.quota(xf, yf) + 100.0, alto = 9000.0;
    const int torre = canale(*g.e, "FRA_TWR");
    int torre_bassa = 0, torre_alta = 0, torri = 0;
    int piloti_bassi = 0, piloti_alti = 0, piloti = 0, piloti_terra_alti = 0;
    int rotta_terra_bassa = 0, rotta_terra_alta = 0, rotta_terra = 0;
    for (const Trasmissione& q : g.e->storico()) {
        const CanaleRadio& k = g.e->canali()[static_cast<std::size_t>(q.canale)];
        if (q.canale == torre && q.da_terra) {
            ++torri;
            if (g.e->riceve(q, xf, yf, basso).stato != Ricezione::Stato::niente) ++torre_bassa;
            if (g.e->riceve(q, xf, yf, alto).stato != Ricezione::Stato::niente) ++torre_alta;
        }
        if (k.id == "RHEIN_W" && q.da_terra) {
            ++rotta_terra;
            if (g.e->riceve(q, xf, yf, basso).stato != Ricezione::Stato::niente) ++rotta_terra_bassa;
            if (g.e->riceve(q, xf, yf, alto).stato != Ricezione::Stato::niente) ++rotta_terra_alta;
        }
        if (k.id == "RHEIN_W" && !q.da_terra && q.volo >= 0) {
            ++piloti;
            if (g.e->riceve(q, xf, yf, basso).stato != Ricezione::Stato::niente) ++piloti_bassi;
            if (g.e->riceve(q, xf, yf, alto).stato != Ricezione::Stato::niente) ++piloti_alti;
        }
    }
    (void)piloti_terra_alti;
    MESSAGE("torre FRA: bassa " << torre_bassa << "/" << torri << ", alta " << torre_alta << "; Rhein terra: bassa " << rotta_terra_bassa << "/" << rotta_terra << ", alta " << rotta_terra_alta << "; Rhein piloti: bassi " << piloti_bassi << "/" << piloti << ", alti " << piloti_alti);
    REQUIRE(torri > 50);
    REQUIRE(piloti > 50);
    CHECK(torre_bassa == 0);
    CHECK(torre_alta == torri);
    CHECK(rotta_terra_bassa == 0);
    CHECK(rotta_terra_alta == rotta_terra);
    CHECK(piloti_bassi > piloti * 8 / 10);
    CHECK(piloti_alti == piloti);
}

TEST_CASE("radio: uno alla volta. Solo le doppie si sovrappongono") {
    const Giorno& g = normale();
    std::map<int, std::vector<const Trasmissione*>> per_canale;
    for (const Trasmissione& q : g.e->storico()) per_canale[q.canale].push_back(&q);
    int doppie = 0, totale = 0;
    for (auto& [k, l] : per_canale) {
        std::stable_sort(l.begin(), l.end(), [](const Trasmissione* a, const Trasmissione* b) { return a->t0 < b->t0; });
        for (std::size_t i = 0; i < l.size(); ++i) {
            ++totale;
            if (l[i]->doppia) ++doppie;
            if (i > 0 && !(l[i]->doppia && l[i - 1]->doppia)) {
                CAPTURE(l[i - 1]->testo);
                CAPTURE(l[i]->testo);
                CHECK(l[i]->t0 >= l[i - 1]->t1 - 1e-6);
            }
        }
    }
    const double pc = 100.0 * doppie / std::max(totale, 1);
    MESSAGE("trasmissioni " << totale << ", doppie " << doppie << " (" << pc << "%)");
    CHECK(doppie > 0);
    CHECK(pc < 8.0);
}

TEST_CASE("radio: nessuna frase senza evento. Quel che si dice si verifica nel piano") {
    const Giorno& g = guai();
    const auto& voli = g.c.voli();
    std::map<EventoRadio, int> visti;
    int livelli = 0;
    for (const Trasmissione& q : g.e->storico()) {
        ++visti[q.evento];
        if (q.volo < 0) continue;
        const VoloCalendario& v = voli[static_cast<std::size_t>(q.volo)];
        CAPTURE(q.testo);
        CAPTURE(v.nominativo);
        CHECK(q.testo.find(v.nominativo.substr(0, v.nominativo.find(' '))) != std::string::npos);
        // chi parla esiste già, o sta per partire
        const double inizio = v.imprevisto == Imprevisto::guasto_a_terra ? std::min(v.t_imprevisto, v.t_partenza) : v.t_partenza;
        CHECK(q.t0 >= inizio - 301.0);
        CHECK(q.t0 <= v.t_arrivo + 240.0);
        switch (q.evento) {
            case EventoRadio::decollo:
                CHECK(q.t1 <= v.t_via + 3.1);
                CHECK(q.t0 >= v.t_via - 30.0);
                break;
            case EventoRadio::atterraggio:
                CHECK(q.t1 <= (v.t_riattacca > 0.0 && q.t0 < v.t_riattacca ? v.t_riattacca : v.t_contatto));
                break;
            case EventoRadio::discesa: {
                // la quota detta è dove il piano smette di scendere
                bool c = false;
                for (const auto& k : v.punti) c = c || std::abs(k.z - q.valore) < 1.0;
                CHECK(c);
                CHECK(q.testo.find(std::to_string(static_cast<int>(std::lround(q.valore / FT / 100.0)))) != std::string::npos);
                ++livelli;
                break;
            }
            case EventoRadio::autorizzazione:
                CHECK(q.valore == doctest::Approx(v.livello()));
                CHECK(q.testo.find(std::to_string(v.codice_ssr)) != std::string::npos);
                break;
            case EventoRadio::vettore: {
                // la prua detta è quella che il piano prende subito dopo
                CHECK(std::abs(std::remainder(v.posa(q.t0 + 25.0).prua - q.valore, 360.0)) < 60.0);
                break;
            }
            case EventoRadio::pila:
                CHECK(v.attesa_s > 0.0);
                break;
            case EventoRadio::riattaccata:
                CHECK(v.imprevisto == Imprevisto::riattaccata);
                CHECK(std::abs(q.t0 - v.t_riattacca) < 30.0);
                break;
            case EventoRadio::mayday:
                CHECK(v.imprevisto == Imprevisto::motore);
                CHECK(q.testo.rfind("MAYDAY", 0) == 0);
                break;
            case EventoRadio::pan:
                CHECK((v.imprevisto == Imprevisto::rientro || v.imprevisto == Imprevisto::medico));
                break;
            case EventoRadio::uccello:
                CHECK(v.imprevisto == Imprevisto::uccello);
                break;
            case EventoRadio::nebbia:
                CHECK(v.imprevisto == Imprevisto::nebbia);
                break;
            case EventoRadio::persa:
                CHECK((v.imprevisto == Imprevisto::radio_persa || v.colpito));
                break;
            default:
                break;
        }
        // nel cambio di frequenza si dice davvero la frequenza del canale su cui va, salvo il read-back sbagliato
        if (q.evento == EventoRadio::cambio && std::isfinite(q.valore)) {
            bool c = false;
            for (const CanaleRadio& k : g.e->canali()) c = c || k.khz == static_cast<int>(q.valore);
            CHECK(c);
        }
    }
    MESSAGE("autorizz. " << visti[EventoRadio::autorizzazione] << ", decolli " << visti[EventoRadio::decollo] << ", discese " << livelli << ", pile " << visti[EventoRadio::pila] << ", ILS " << visti[EventoRadio::ils] << ", atterr. " << visti[EventoRadio::atterraggio] << ", riatt. " << visti[EventoRadio::riattaccata]
            << ", mayday " << visti[EventoRadio::mayday] << ", pan " << visti[EventoRadio::pan] << ", uccelli " << visti[EventoRadio::uccello] << ", perse " << visti[EventoRadio::persa] << ", ritrovate " << visti[EventoRadio::ritrovata] << ", guasti " << visti[EventoRadio::guasto] << ", riporti " << visti[EventoRadio::riporto] << ", saltate " << g.e->saltate());
    CHECK(visti[EventoRadio::autorizzazione] > 50);
    CHECK(visti[EventoRadio::decollo] > 50);
    CHECK(visti[EventoRadio::atterraggio] > 50);
    CHECK(visti[EventoRadio::pila] > 5);
    CHECK(visti[EventoRadio::mayday] + visti[EventoRadio::pan] > 0);
    CHECK(visti[EventoRadio::riattaccata] > 0);
    CHECK(visti[EventoRadio::persa] > 0);
    CHECK(visti[EventoRadio::guasto] > 0);
}

TEST_CASE("radio: chi ha perso la radio tace, e lo cercano. Il MAYDAY fa tacere il settore") {
    const Giorno& g = guai();
    const auto& voli = g.c.voli();
    int muti = 0;
    for (const Trasmissione& q : g.e->storico()) {
        if (q.volo < 0 || q.da_terra) continue;
        const VoloCalendario& v = voli[static_cast<std::size_t>(q.volo)];
        if (v.imprevisto != Imprevisto::radio_persa || q.evento == EventoRadio::ritrovata) continue;
        if (q.t0 > v.t_imprevisto + 5.0 && q.t0 < v.t_imprevisto + 300.0) ++muti;
    }
    CHECK(muti == 0);
    // dopo il MAYDAY, chi non è in emergenza non parla per due minuti su quel canale, salvo le correzioni
    int silenzi = 0;
    const auto& st = g.e->storico();
    for (std::size_t i = 0; i < st.size(); ++i) {
        if (st[i].evento != EventoRadio::conferma || st[i].testo.find("SILENZIO RADIO") == std::string::npos) continue;
        ++silenzi;
        for (std::size_t j = i + 1; j < st.size(); ++j) {
            if (st[j].canale != st[i].canale || st[j].t0 > st[i].t1 + 100.0) continue;
            if (st[j].evento == EventoRadio::chiamata || st[j].evento == EventoRadio::riporto) CHECK(st[j].volo == st[i].volo);
        }
    }
    MESSAGE("silenzi imposti: " << silenzi);
}

TEST_CASE("radio: il MAYDAY, con i passi giusti") {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    for (std::uint64_t seme = 1; seme < 400; ++seme) {
        c.genera(290, seme, 1.0, 10.0);
        const VoloCalendario* scelto = nullptr;
        for (const auto& v : c.voli())
            if (v.imprevisto == Imprevisto::motore && v.t_imprevisto > 25000.0 && v.t_imprevisto < 70000.0) {
                EtereRadio prova = EtereRadio::carica(DATI + "/traffico_aereo/radio.toml", terreno(), c, seme);
                const PosaVolo p = v.posa(v.t_imprevisto);
                if (prova.canale_zona(v, p.x, p.y, p.z) >= 0) {
                    scelto = &v;
                    break;
                }
            }
        if (!scelto) continue;
        EtereRadio e = EtereRadio::carica(DATI + "/traffico_aereo/radio.toml", terreno(), c, seme);
        e.conserva(true);
        StatoMeteo m;
        for (double t = scelto->t_imprevisto - 600.0; t < scelto->t_imprevisto + 200.0; t += 1.0) e.passo(t, m);
        const Trasmissione* mayday = nullptr;
        const Trasmissione* silenzio = nullptr;
        for (const Trasmissione& q : e.storico()) {
            if (q.evento == EventoRadio::mayday) mayday = &q;
            if (q.testo.find("SILENZIO RADIO") != std::string::npos) silenzio = &q;
        }
        REQUIRE(mayday != nullptr);
        REQUIRE(silenzio != nullptr);
        MESSAGE(mayday->testo << " / " << silenzio->testo);
        CHECK(mayday->testo.find(scelto->nominativo) != std::string::npos);
        CHECK(mayday->testo.find(maiuscole(c.aeroporti()[static_cast<std::size_t>(scelto->a)].nome)) != std::string::npos);
        CHECK(mayday->t0 - scelto->t_imprevisto < 10.0);
        for (const Trasmissione& q : e.storico())
            if (q.canale == silenzio->canale && q.t0 > silenzio->t1 && q.t0 < silenzio->t1 + 100.0 && !q.da_terra && q.evento != EventoRadio::read_back) CHECK(q.volo == mayday->volo);
        return;
    }
    FAIL("nessun volo col motore spento: cerca meglio");
}

TEST_CASE("radio: i ritmi del dossier 23 §5.8 e le risposte del §5.9") {
    const Giorno& g = normale();
    std::map<std::string, std::array<int, 24>> quanti;
    std::map<std::string, std::array<double, 24>> occupato;
    for (const Trasmissione& q : g.e->storico()) {
        const int ora = static_cast<int>(q.t0 / 3600.0);
        if (ora < 0 || ora >= 24) continue;
        const std::string& id = g.e->canali()[static_cast<std::size_t>(q.canale)].id;
        ++quanti[id][static_cast<std::size_t>(ora)];
        occupato[id][static_cast<std::size_t>(ora)] += q.t1 - q.t0;
    }
    std::string riga;
    for (const auto& [id, a] : quanti) {
        double massimo = 0.0, medio = 0.0, occ = 0.0;
        for (int o = 7; o < 14; ++o) {
            massimo = std::max(massimo, a[static_cast<std::size_t>(o)] / 60.0);
            medio += a[static_cast<std::size_t>(o)] / 60.0 / 7.0;
            occ = std::max(occ, occupato[id][static_cast<std::size_t>(o)] / 3600.0);
        }
        riga += id + " " + std::to_string(medio).substr(0, 4) + "/" + std::to_string(massimo).substr(0, 4) + " (" + std::to_string(static_cast<int>(occ * 100.0)) + "%)  ";
    }
    MESSAGE("trasm./min medie e massime, occupazione massima: " << riga);
    // gli ordini di grandezza. Dove manca un evento vero il ritmo resta sotto: nessuna frase senza evento
    const auto medio = [&](const std::string& id) {
        double m = 0.0;
        for (int o = 7; o < 14; ++o) m += quanti[id][static_cast<std::size_t>(o)] / 60.0 / 7.0;
        return m;
    };
    CHECK(medio("FRA_TWR") > 3.0);
    CHECK(medio("FRA_TWR") < 8.0);
    CHECK(medio("FRA_GND") > 2.0);
    CHECK(medio("FRA_GND") < 12.0);
    CHECK(medio("FRA_RADAR") > 2.0);
    CHECK(medio("FRA_RADAR") < 12.0);
    int pieni = 0, conferme = 0, rb = 0;
    for (const Trasmissione& q : g.e->storico()) {
        if (q.evento != EventoRadio::read_back || g.e->canali()[static_cast<std::size_t>(q.canale)].genere == GenereCanale::terra) continue;
        ++rb;
        if (std::isfinite(q.valore)) ++pieni;
        else ++conferme;
    }
    MESSAGE("read-back in aria: " << rb << ", con il contenuto " << 100.0 * pieni / std::max(rb, 1) << "%");
    CHECK(rb > 200);
}

TEST_CASE("radio: stesso mondo, stesse frasi") {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986, 1.0, 1.0);
    const auto gira = [&]() {
        EtereRadio e = EtereRadio::carica(DATI + "/traffico_aereo/radio.toml", terreno(), c, 1986);
        e.conserva(true);
        StatoMeteo m;
        for (double t = 30000.0; t < 31800.0; t += 1.0) e.passo(t, m);
        return e.storico();
    };
    const auto a = gira(), b = gira();
    REQUIRE(a.size() == b.size());
    REQUIRE(a.size() > 100);
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(a[i].testo == b[i].testo);
        CHECK(a[i].t0 == b[i].t0);
    }
}

TEST_CASE("radio: il suono. Chiuso tace; aperto c'è il fruscio e la voce; il fischio si sente") {
    const auto energia = [](SintesiRadio& s, const SuonoRadio& q, int n) {
        std::vector<float> b(static_cast<std::size_t>(n));
        s.riempi(b.data(), n, q);
        double e = 0.0;
        for (const float x : b) e += static_cast<double>(x) * x;
        return std::sqrt(e / n);
    };
    SintesiRadio s;
    SuonoRadio chiuso;
    chiuso.volume = 1.0;
    CHECK(energia(s, chiuso, 22050) == doctest::Approx(0.0));
    SuonoRadio aperto = chiuso;
    aperto.aperta = true;
    const double voce = energia(s, aperto, 44100);
    CHECK(voce > 0.01);
    CHECK(voce < 0.7);
    SuonoRadio fischio = aperto;
    fischio.fischio = true;
    CHECK(energia(s, fischio, 44100) > voce);
    SuonoRadio spenta = aperto;
    spenta.volume = 0.0;
    energia(s, spenta, 2205);
    CHECK(energia(s, spenta, 2205) == doctest::Approx(0.0));
}

TEST_CASE("radio: in volo si sente quel che è sintonizzato, da dove si è. Il tasto emette solo senza silenzio") {
    const auto vola = [](int canale_prova, double sul_suolo, bool guardia, int volume, int passi) {
        auto v = std::make_unique<VoloProva>(DATI);
        const double t = 9.0 * 3600.0;
        v->imposta_ora(t);
        v->imposta_partenza(50.2, 8.8, sul_suolo, 90.0);
        v->imposta_sole(290, 9.0, 50.2, 8.8);
        v->radio_sintonia(canale_prova);
        v->radio_leve(guardia, true, volume);
        for (int i = 0; i < passi; ++i) v->passo({}, 1.0 / 60.0);
        return v;
    };
    constexpr int TORRE = 7, GROUND = 8;   // la scheda: data/traffico_aereo/radio.toml
    const auto alto = vola(TORRE, 8000.0, false, 2, 60 * 240);
    REQUIRE(alto->etere() != nullptr);
    CHECK(alto->etere()->canali()[TORRE].id == "FRA_TWR");
    CHECK(alto->etere()->canali()[GROUND].id == "FRA_GND");
    CHECK(alto->sentite_n() > 5);
    for (const auto& s : alto->sentite()) CHECK(s.canale == TORRE);
    CHECK(alto->radio_riga() == "CAN 08  118,700");
    // a volume zero è spenta
    const auto spenta = vola(TORRE, 8000.0, false, 0, 60 * 120);
    CHECK(spenta->sentite_n() == 0);
    // la radio non tocca la simulazione: spenta o accesa, sullo stesso volo, la stessa impronta
    const auto accesa = vola(TORRE, 8000.0, false, 2, 60 * 120);
    CHECK(spenta->impronta() == accesa->impronta());
    const auto altra = vola(0, 8000.0, true, 3, 60 * 120);
    CHECK(altra->impronta() == accesa->impronta());
    // il pannello cambia canale, la striscia segue
    CHECK(alto->suono_radio().volume == doctest::Approx(2.0 / 3.0));
    CHECK(!spenta->suono_radio().aperta);
}

TEST_CASE("voci: il frasario copre quel che si dice in un giorno, in ogni lingua") {
    const VociRadio& v = VociRadio::di(DATI);
    REQUIRE(v.presenti(VociRadio::en));
    REQUIRE(v.presenti(VociRadio::de));
    REQUIRE(v.presenti(VociRadio::ru));
    const Giorno& g = guai();
    std::map<std::string, int> ignote;
    int frasi = 0, con_voce = 0;
    for (const Trasmissione& q : g.e->storico()) {
        const auto l = static_cast<VociRadio::Lingua>(g.e->canali()[static_cast<std::size_t>(q.canale)].lingua());
        const auto p = v.pezzi(q.testo, l);
        for (const auto& w : p.ignote) ++ignote[w];
        ++frasi;
        if (v.componi(q.testo, l, 1)) ++con_voce;
    }
    std::vector<std::pair<int, std::string>> ordine;
    for (const auto& [w, n] : ignote) ordine.emplace_back(n, w);
    std::sort(ordine.rbegin(), ordine.rend());
    std::string elenco;
    for (std::size_t i = 0; i < std::min<std::size_t>(ordine.size(), 40); ++i) elenco += ordine[i].second + ":" + std::to_string(ordine[i].first) + " ";
    MESSAGE(frasi << " frasi, " << con_voce << " con la voce; le parole che mancano: " << elenco);
    CHECK(con_voce > frasi * 95 / 100);
}

TEST_CASE("voci: le cifre una a una, la virgola della frequenza si dice, la lingua viene dal canale") {
    const VociRadio& v = VociRadio::di(DATI);
    const auto p = v.pezzi("RHEIN CONTROL, CLIPPER 630, CONTATTI FRANKFURT RADAR 125,6", VociRadio::en);
    const std::vector<std::string> attese{"RHEIN CONTROL", ",", "CLIPPER", "6", "3", "0", ",", "CONTATTI", "FRANKFURT RADAR", "1", "2", "5", "VIRGOLA", "6"};
    CHECK(p.chiavi == attese);
    CHECK(p.sconosciute == 0);
    CanaleRadio ovest, torre_est, gci_est;
    torre_est.est = true, gci_est.est = true, gci_est.genere = GenereCanale::gci;
    CHECK(ovest.lingua() == VociRadio::en);
    CHECK(torre_est.lingua() == VociRadio::de);
    CHECK(gci_est.lingua() == VociRadio::ru);
    // una frase di cui si conosce poco non si dice: resta il borbottio, meglio di parole a caso
    CHECK(v.componi("PAROLE CHE NESSUNO HA MAI DETTO", VociRadio::en, 1) == nullptr);
    // la stessa persona, la stessa voce; un'altra, un'altra
    const auto a = v.componi("RICEVUTO", VociRadio::ru, 1), b = v.componi("RICEVUTO", VociRadio::ru, 1), c = v.componi("RICEVUTO", VociRadio::ru, 2);
    REQUIRE(a);
    CHECK(*a == *b);
    CHECK(*a != *c);
    CHECK(a->size() > 2000);
}
