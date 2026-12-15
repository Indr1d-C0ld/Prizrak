#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "caccia.hpp"
#include "doctest.h"
#include "grafica/palette.hpp"
#include "grafica/tela.hpp"
#include "radio.hpp"
#include "nucleo/terreno.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
const Terreno& terreno() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
CalendarioAereo calendario(int giorno = 290, double militari = 1.0) {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(giorno, 1986, 0.0, 0.0, {}, militari);
    return c;
}
struct Riquadro {
    double x0, y0, x1, y1;
    bool dentro(double x, double y) const { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
};
Riquadro fulda() {
    double cx = 0, cy = 0;
    terreno().metri(50.55, 9.68, cx, cy);
    return {cx - 50000.0, cy - 50000.0, cx + 50000.0, cy + 50000.0};
}
// Una catena provata da sola: un bersaglio vero che si muove, il quadro che lo vede con 2 s di ritardo, e chi reagisce
struct Prova {
    const CalendarioAereo c;
    ReazioneAerea r;
    double t = 0.0, x, y, z, vx, vy;
    int numero = 7, id;
    bool visto = true, a_est;
    double visibilita = 30000.0;
    bool notte = false, acceso = false;
    FirmaRadar firma = FirmaRadar::costante(5.0);
    std::vector<FattoCaccia> fatti;
    std::vector<FraseCaccia> frasi;
    int colpi = 0;
    Prova(double lat, double lon, double quota, double velocita, double prua_gradi, bool est, int id_vero = 1)
        : c(calendario(290, 0.0)), r(ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", terreno(), c, 1986)), id(id_vero), a_est(est) {
        terreno().metri(lat, lon, x, y);
        z = quota;
        vx = std::sin(prua_gradi * 3.14159265 / 180.0) * velocita, vy = std::cos(prua_gradi * 3.14159265 / 180.0) * velocita;
    }
    void gira(double secondi) {
        constexpr double DT = 1.0 / 60.0;
        const int n = static_cast<int>(secondi / DT);
        for (int i = 0; i < n; ++i) {
            x += vx * DT, y += vy * DT;
            t += DT;
            std::vector<BersaglioRadar> tutti;
            if (id > 0) {
                BersaglioRadar b;
                b.id = id, b.x = x, b.y = y, b.z = z, b.vx = vx, b.vy = vy;
                b.firma = &firma;
                tutti.push_back(b);
            }
            if (i % 60 == 0) {
                std::vector<Sospetto> lista;
                if (visto) lista.push_back({numero, id, x, y, z, vx, vy, -300.0, true});
                r.sospetti(t, a_est ? std::vector<Sospetto>{} : lista, a_est ? lista : std::vector<Sospetto>{}, notte);
            }
            r.passo(t, DT, tutti, firma, visibilita, notte, acceso);
            for (const auto& f : r.fatti()) fatti.push_back(f);
            r.fatti().clear();
            for (const auto& f : r.frasi()) frasi.push_back(f);
            r.frasi().clear();
            colpi += r.colpi();
        }
    }
    double quando(FattoCaccia::Tipo tipo) const {
        for (const auto& f : fatti)
            if (f.tipo == tipo) return f.t;
        return -1.0;
    }
    std::string chi_ha_ordinato() const {
        for (const auto& f : fatti)
            if (f.tipo == FattoCaccia::Tipo::ordine) return f.testo;
        return "";
    }
};
}  // namespace

TEST_CASE("militari: il calendario. Feriali sì, domenica quasi niente, il confine sempre") {
    const auto feriale = calendario(290), domenica = calendario(292);   // 17/10/1986 è venerdì, il 19 è domenica
    std::map<std::string, int> f, d;
    for (const auto& v : feriale.voli()) {
        REQUIRE(v.genere == GenereVolo::militare);
        if (v.oggi) ++f[v.missione];
    }
    for (const auto& v : domenica.voli())
        if (v.oggi) ++d[v.missione];
    std::string riga;
    for (const auto& [k, n] : f) riga += k + " " + std::to_string(n) + "  ";
    MESSAGE("venerdì: " << riga);
    CHECK(f["BASSO_F16"] > 0);
    CHECK(f["CONFINE_USA"] > 10);
    CHECK(f["REGG_MIG23"] + f["REGG_MIG27"] + f["ELI_SOV"] > 0);
    CHECK(d["BASSO_F16"] == 0);
    CHECK(d["BASSO_TORNADO"] == 0);
    CHECK(d["CONFINE_USA"] == f["CONFINE_USA"]);
    CHECK(d["REGG_MIG23"] == 0);
    // e la notte il cielo basso NATO è vuoto
    for (const auto& v : feriale.voli())
        if (v.missione.rfind("BASSO", 0) == 0 && v.oggi) {
            CHECK(v.t_partenza >= 9.0 * 3600.0);
            CHECK(v.t_partenza <= 17.0 * 3600.0);
        }
    CHECK(calendario(290, 0.0).voli().empty());
}

TEST_CASE("militari: ognuno sta dalla sua parte, alla sua quota, e ai suoi tempi") {
    const auto c = calendario(290);
    const Riquadro box = fulda();
    int bassi = 0, sotto_500 = 0, fuori_parte = 0, campioni = 0;
    std::map<std::string, int> fuori, bassi_troppo;
    for (const auto& v : c.voli()) {
        if (!v.oggi) continue;
        CAPTURE(v.nominativo);
        CAPTURE(v.missione);
        REQUIRE(v.punti.size() >= 3);
        REQUIRE(v.t_arrivo > v.t_partenza);
        for (std::size_t i = 1; i < v.punti.size(); ++i) CHECK(v.punti[i].t >= v.punti[i - 1].t);
        const TipoAereo& k = c.tipi()[static_cast<std::size_t>(v.tipo)];
        for (double t = v.t_partenza + 120.0; t < v.t_arrivo - 240.0; t += 60.0) {
            const PosaVolo p = v.posa(t);
            ++campioni;
            if (p.z < terreno().quota(p.x, p.y) + 20.0) ++bassi_troppo[v.missione];
            if (c.a_est(p.x, p.y) != v.patto) {
                ++fuori_parte;
                ++fuori[v.missione];
            }
            CHECK(p.velocita < k.tas_ms * 1.4);
            if (v.missione.rfind("BASSO", 0) == 0 && box.dentro(p.x, p.y)) {
                ++bassi;
                if (p.z - terreno().quota(p.x, p.y) < 500.0) ++sotto_500;
            }
        }
    }
    for (const auto& [k, n] : fuori) MESSAGE(k << " dall'altra parte: " << n);
    for (const auto& [k, n] : bassi_troppo) MESSAGE(k << " sotto i 20 m dal suolo: " << n);
    MESSAGE("campioni " << campioni << ", dall'altra parte " << fuori_parte << "; jet NATO sul riquadro di Fulda: " << bassi << ", bassi " << sotto_500);
    CHECK(fuori_parte < campioni / 100);   // il confine non è una riga dritta, e gli sconfinamenti di poco esistono: §3.7
}

TEST_CASE("militari: quanti ce n'è nel riquadro di Fulda, contro il §3.17") {
    const auto c = calendario(290);
    const Riquadro box = fulda();
    std::map<std::string, double> quanti;
    int campioni = 0;
    for (double t = 9.0 * 3600.0; t < 17.0 * 3600.0; t += 120.0) {
        ++campioni;
        for (const auto& v : c.voli())
            if (v.attivo(t)) {
                const PosaVolo p = v.posa(t);
                if (box.dentro(p.x, p.y)) quanti[v.missione] += 1.0;
            }
    }
    std::string riga;
    for (auto& [k, n] : quanti) {
        n /= campioni;
        riga += k + " " + std::to_string(n).substr(0, 4) + "  ";
    }
    MESSAGE("in volo in media, 9–17 di venerdì: " << riga);
    const double jet_bassi = quanti["BASSO_F16"] + quanti["BASSO_TORNADO"] + quanti["BASSO_F4"] + quanti["A10"];
    CHECK(jet_bassi > 0.2);
    CHECK(jet_bassi < 6.0);
    CHECK(quanti["CONFINE_USA"] > 1.0);
    CHECK(quanti["CONFINE_USA"] < 5.0);
}

TEST_CASE("militari: lo scramble NATO: Alpha, 5 minuti, decollo a coppie, in zona in 22–30 minuti (§3.10)") {
    Prova q(50.55, 9.68, 3000.0, 60.0, 270.0, false);
    q.gira(2100.0);
    const double ordine = q.quando(FattoCaccia::Tipo::ordine), decollo = q.quando(FattoCaccia::Tipo::decollo), vista = q.quando(FattoCaccia::Tipo::in_vista);
    MESSAGE(q.chi_ha_ordinato() << "; ordine a " << ordine << " s, decollo a " << decollo << " s, in vista a " << vista << " s, identificato a " << q.quando(FattoCaccia::Tipo::identificato));
    REQUIRE(ordine > 0.0);
    CHECK(ordine >= 60.0);
    CHECK(ordine <= 121.0);
    CHECK(q.chi_ha_ordinato().find("Alpha") != std::string::npos);
    // in aria: 1–2 min di ordine, 5 di pronto. Il dossier dà 7–10 min con i 1–3 di correlazione, che qui stanno prima
    CHECK(decollo - ordine == doctest::Approx(300.0).epsilon(0.02));
    // il secondo a 15 s
    int decolli = 0;
    double primo = -1, secondo = -1;
    for (const auto& f : q.fatti)
        if (f.tipo == FattoCaccia::Tipo::decollo) {
            (++decolli == 1 ? primo : secondo) = f.t;
        }
    CHECK(decolli == 2);
    CHECK(secondo - primo == doctest::Approx(15.0).epsilon(0.05));
    REQUIRE(vista > 0.0);
    CHECK(vista > 15.0 * 60.0);
    CHECK(vista < 30.0 * 60.0);
    // Mai un colpo: weapons hold
    CHECK(q.colpi == 0);
    CHECK(q.quando(FattoCaccia::Tipo::razzi) < 0.0);
    CHECK(q.quando(FattoCaccia::Tipo::fuoco) < 0.0);
    // si sente: il GCI, poi la chiamata su 121,5
    bool gci = false, airborne = false, tally = false, guardia = false;
    for (const auto& f : q.frasi) {
        if (f.canale == "GCI_NATO" && f.testo.find("BOGEY") != std::string::npos) gci = true;
        if (f.testo.find("AIRBORNE") != std::string::npos) airborne = true;
        if (f.testo.find("TALLY") != std::string::npos) tally = true;
        if (f.canale == "SOCCORSO" && f.testo.find("CALL SIGN") != std::string::npos) guardia = true;
    }
    CHECK(gci);
    CHECK(airborne);
    CHECK(tally);
    CHECK(guardia);
}

TEST_CASE("militari: il MiG-23 del 1989: il più vicino, a nord Soesterberg; scorta senza sparare, fino al carburante") {
    Prova q(52.4, 7.0, 10700.0, 120.0, 225.0, false);   // 35 000 ft, ~170 kt indicati, verso sud-ovest: §4.6
    q.gira(1800.0);
    MESSAGE(q.chi_ha_ordinato() << ", in vista a " << q.quando(FattoCaccia::Tipo::in_vista));
    CHECK(q.chi_ha_ordinato().find("Soesterberg") != std::string::npos);
    CHECK(q.quando(FattoCaccia::Tipo::in_vista) > 0.0);
    CHECK(q.quando(FattoCaccia::Tipo::identificato) > 0.0);
    CHECK(q.colpi == 0);
    // il capo gli sta di fianco, il gregario dietro
    const ReazioneAerea::Caccia* capo = nullptr;
    const ReazioneAerea::Caccia* gregario = nullptr;
    for (const auto& c : q.r.caccia()) (c->capo ? capo : gregario) = c.get();
    REQUIRE(capo != nullptr);
    REQUIRE(gregario != nullptr);
    CHECK(std::hypot(capo->x - q.x, capo->y - q.y) < 800.0);
    CHECK(std::hypot(gregario->x - q.x, gregario->y - q.y) > 800.0);
    CHECK(std::hypot(gregario->x - q.x, gregario->y - q.y) < 4000.0);
    // e dopo l'autonomia torna a casa
    q.gira(4500.0);
    CHECK(q.quando(FattoCaccia::Tipo::rientro) > 0.0);
}

TEST_CASE("militari: il Piper del 1983: lento, basso, di giorno: elicotteri; razzi, raffica, poi fuoco, in quest'ordine, e non oltre il confine") {
    Prova q(50.95, 10.9, 500.0, 45.0, 90.0, true);   // dentro la RDT, vicino a Nohra, verso est
    q.gira(1500.0);
    const double razzi = q.quando(FattoCaccia::Tipo::razzi), raffica = q.quando(FattoCaccia::Tipo::raffica), fuoco = std::max(q.quando(FattoCaccia::Tipo::fuoco), q.quando(FattoCaccia::Tipo::colpito));
    MESSAGE(q.chi_ha_ordinato() << "; in vista a " << q.quando(FattoCaccia::Tipo::in_vista) << ", razzi " << razzi << ", raffica " << raffica << ", fuoco " << fuoco << ", colpi " << q.colpi);
    CHECK(q.chi_ha_ordinato().find("Nohra") != std::string::npos);
    bool elicottero = false;
    for (const auto& c : q.r.caccia()) elicottero = elicottero || q.c.tipi()[static_cast<std::size_t>(c->tipo)].elicottero;
    CHECK(elicottero);
    REQUIRE(razzi > 0.0);
    REQUIRE(raffica > razzi);
    REQUIRE(fuoco > raffica);
    // nel 1983 fra i primi razzi e la fine sei minuti
    CHECK(fuoco - razzi < 360.0);
    // in metri, e secco
    bool metri = false;
    for (const auto& f : q.frasi)
        if (f.canale == "GCI_PATTO" && f.testo.find("QUOTA") != std::string::npos) metri = true;
    CHECK(metri);
}

TEST_CASE("militari: veloce e alto: lo zveno, non gli elicotteri. Oltre il confine non lo segue") {
    double xm = 0, ym = 0;
    terreno().metri(51.0, 11.4, xm, ym);
    Prova q(51.0, 11.2, 8000.0, 250.0, 90.0, true);
    q.gira(600.0);
    MESSAGE(q.chi_ha_ordinato());
    CHECK(q.chi_ha_ordinato().find("Nohra") == std::string::npos);
    CHECK_FALSE(q.chi_ha_ordinato().empty());
    for (const auto& c : q.r.caccia()) CHECK_FALSE(q.c.tipi()[static_cast<std::size_t>(c->tipo)].elicottero);
    // ora se ne va verso ovest, e passa il confine: dal Patto non si insegue
    Prova w(50.75, 10.3, 800.0, 200.0, 270.0, true);
    w.gira(900.0);
    w.a_est = false;
    w.gira(600.0);
    for (const auto& c : w.r.caccia()) {
        if (c->fase == ReazioneAerea::Fase::in_attesa || !c->patto) continue;   // di qua, ora, arrivano i NATO: giusto
        // il confine fa dei gomiti: conta quanto è lontano, non da che parte è il punto. Una virata per tornare ci sta
        bool vicino = false;
        for (int a = 0; a < 16; ++a) vicino = vicino || w.c.a_est(c->x + 15000.0 * std::sin(a * 0.3927), c->y + 15000.0 * std::cos(a * 0.3927));
        CHECK(vicino);
    }
}

TEST_CASE("militari: un eco falso: si decolla, si arriva, non c'è niente, si torna. Di notte a luci spente non ti vede da lontano") {
    Prova q(50.55, 9.68, 3000.0, 50.0, 180.0, false, -5);
    q.gira(2400.0);
    CHECK(q.quando(FattoCaccia::Tipo::decollo) > 0.0);
    CHECK(q.quando(FattoCaccia::Tipo::in_vista) < 0.0);
    MESSAGE("eco falso: niente in vista a " << q.quando(FattoCaccia::Tipo::niente));
    CHECK(q.quando(FattoCaccia::Tipo::niente) > 0.0);
    // sparisce dai quadri: la pratica si chiude, e chi non è ancora partito non parte
    Prova sparita(50.55, 9.68, 3000.0, 60.0, 180.0, false);
    sparita.gira(30.0);
    sparita.visto = false;
    sparita.gira(1200.0);
    CHECK(sparita.quando(FattoCaccia::Tipo::ordine) < 0.0);
    // di notte spento: lo vede solo da vicino
    Prova notte(50.55, 9.68, 3000.0, 200.0, 180.0, false);
    notte.notte = true;
    notte.gira(2000.0);
    if (notte.quando(FattoCaccia::Tipo::in_vista) > 0.0)
        for (const auto& f : notte.fatti)
            if (f.tipo == FattoCaccia::Tipo::in_vista) {
                MESSAGE("di notte: " << f.testo);
                CHECK(f.testo.find(" m") != std::string::npos);
            }
}

TEST_CASE("militari: il corridoio concordato: l'est lascia passare") {
    Prova q(50.95, 10.9, 500.0, 45.0, 90.0, true);
    q.r.corridoio(true);
    q.gira(900.0);
    CHECK(q.quando(FattoCaccia::Tipo::ordine) < 0.0);
    CHECK(q.colpi == 0);
}

TEST_CASE("militari: in volo. Un Prizrak visibile fa decollare i caccia veri, si sente la guida e la Beryoza li sente, anche come minaccia principale") {
    const auto vola = [] {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.firma = 1000.0;   // cosi' lo vedono tutti: qui si prova la catena
        r.danni = 2;
        r.nato_082 = false;   // 0.82: con una firma così il Patriot di Giessen lo insegue e diventa lui la minaccia principale dell'SPO-15; qui si provano i caccia
        r.zona_093 = false;   // 0.93: questo volo è in pace, e in pace la coppia di Neuburg (F-4F, APQ-120) non decolla più per una traccia sopra la RFT
                              // (dossier 30 §1.2 n. 1): era lei che l'SPO-15 sentiva. Qui si prova la catena dei caccia e l'SPO col mondo della 0.92
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.75, 9.2, 3500.0, 180.0);
        v->imposta_sole(290, 11.0, 50.75, 9.2);
        v->radio_sintonia(18);   // GCI_NATO
        v->radio_leve(true, true, 3);
        return v;
    };
    auto v = vola();
    bool in_quadro = false, sentita = false, spo = false, caccia_principale = false;
    double piu_vicino = 1e12;
    int picco = 0;
    for (int n = 0; n < 60 * 2100 && !v->schiantato(); ++n) {
        ComandiBanco comandi;
        comandi.volo.quota = n == 0;   // la quota col SAU, poi in cerchio: resta lì
        v->passo(comandi, 1.0 / 60.0);
        if (n == 2) v->comando_circuito();
        if (const ReazioneAerea* r = v->reazione()) {
            for (const auto& c : r->caccia())
                if (c->radar && c->radar->acceso()) piu_vicino = std::min(piu_vicino, std::hypot(c->x - v->aereo().stato().x, c->y - v->aereo().stato().y));
            picco = std::max(picco, static_cast<int>(r->caccia().size()));
            for (const auto& c : r->caccia())
                if (c->fase != ReazioneAerea::Fase::in_attesa)
                    for (const auto& b : v->bersagli_cielo()) in_quadro = in_quadro || b.id == c->id;
        }
        for (const auto& s : v->sentite()) sentita = sentita || s.testo.find("BOGEY") != std::string::npos;
        if (v->difesa())
            for (const auto& c : v->difesa()->beryoza()) spo = spo || c.radar == -1;
        // 0.72.7: il caccia è la minaccia principale dell'SPO-15. Non è in radar(): il tipo viene dal contatto, coi dati del suo radar
        if (v->difesa() && !caccia_principale) {
            const Contatto* p = nullptr;
            for (const auto& c : v->difesa()->beryoza())
                if (!p || (c.aggancio && !p->aggancio) || (c.aggancio == p->aggancio && c.livello_db > p->livello_db)) p = &c;
            if (p && p->radar == -1) {
                caccia_principale = true;
                CHECK(p->genere == TipoRadar::settore);   // APQ-120, AWG-12, APG-63, RP-21, Sapfir-23: radar di caccia, a settore
                // 0.104.1 (regola d93_01041, D93): il radar d'un caccia accende CAC, dalla cartuccia; fino alla 0.104.0 accendeva SCO
                CHECK(v->strumenti().spo_tipo == "CAC");
                Tela t;
                v->disegna(t, 1.0, {});
                bool zona = false;
                for (const auto& z : v->cockpit().zone_dinamiche(v->vista()))
                    if (z.id == "spo15") {
                        zona = true;
                        CHECK(t.at(z.r.x + 101, z.r.y + 6 + 0 * 14 + 1) == blocco::SPIE + 1 * 4 + 2);   // la spia CAC accesa (gialla)
                        CHECK(t.at(z.r.x + 101, z.r.y + 6 + 2 * 14 + 1) == blocco::SPIE + 1 * 4 + 0);   // la SCO spenta
                        CHECK(t.at(z.r.x + 101, z.r.y + 6 + 1 * 14 + 1) == blocco::SPIE + 1 * 4 + 0);   // la MED spenta
                    }
                CHECK(zona);
            }
        }
    }
    std::string storia;
    for (const auto& f : v->fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia) storia += f.chi + ": " + f.testo + " id" + std::to_string(f.id_vero) + " (" + std::to_string(static_cast<int>(f.t)) + " s); ";
    MESSAGE(storia.substr(storia.size() > 900 ? storia.size() - 900 : 0));
    MESSAGE("radar acceso a " << piu_vicino << " m; caccia " << picco << ", nei radar " << in_quadro << ", sentita " << sentita << ", Beryoza " << spo << ", schianto " << v->schiantato());
    CHECK(picco > 0);
    CHECK(in_quadro);
    CHECK(sentita);
    CHECK(spo);
    CHECK(caccia_principale);
    // stessa storia, stessa impronta
    auto w = vola();
    for (int n = 0; n < 60 * 200; ++n) w->passo({}, 1.0 / 60.0);
    auto u = vola();
    for (int n = 0; n < 60 * 200; ++n) u->passo({}, 1.0 / 60.0);
    CHECK(w->impronta() == u->impronta());
}

TEST_CASE("militari: un'ora di pace, col Prizrak che non si vede: nessuno scramble") {
    // dossier 23 §3.9, §3.17: ~15 reali l'anno per sito, DHS 1 ogni 1–2 settimane. In un'ora non deve succedere quasi mai
    int scramble = 0;
    std::string chi;
    for (const double ora : {9.0, 14.0}) {
        auto v = std::make_unique<VoloProva>(DATI);
        v->imposta_ora(ora * 3600.0);
        v->imposta_partenza(50.0, 9.0, 300.0, 90.0);
        v->imposta_sole(290, ora, 50.0, 9.0);
        for (int n = 0; n < 60 * 3600 && !v->schiantato(); ++n) {
            ComandiBanco c;
            c.volo.quota = n == 0;
            v->passo(c, 1.0 / 60.0);
        }
        for (const auto& f : v->fatti_cielo())
            if (f.tipo == FattoCielo::Tipo::caccia && f.testo.find("decollano") != std::string::npos) {
                ++scramble;
                chi += f.chi + " " + f.testo + " id " + std::to_string(f.id_vero) + " a " + std::to_string(static_cast<int>(f.t)) + "; ";
            }
    }
    MESSAGE("scramble in due ore: " << scramble << " " << chi);
    CHECK(scramble <= 1);
}

TEST_CASE("militari: l'esercizio Tango e il flush: rari, come nel dossier") {
    int tango = 0, flush_giorni = 0, feriali = 0, massimo = 0;
    double in_quanti_s = 0.0;
    for (int g = 1; g <= 365; g += 1) {
        const auto c = calendario(g);
        std::map<std::string, std::vector<const VoloCalendario*>> stormi;
        bool t = false;
        for (const auto& v : c.voli()) {
            if (!v.oggi) continue;
            if (v.missione == "TANGO") t = true;
            if (v.missione == "FLUSH") stormi[v.nominativo.substr(0, 1) + std::to_string(v.base)].push_back(&v);
        }
        if (t) ++tango;
        const int s = ((g + 2) % 7 + 7) % 7;
        if (s != 0 && s != 6) ++feriali;
        std::map<int, std::vector<const VoloCalendario*>> per_base;
        for (const auto& v : c.voli())
            if (v.oggi && v.missione == "FLUSH") per_base[v.base].push_back(&v);
        if (!per_base.empty()) ++flush_giorni;
        for (const auto& [b, l] : per_base) {
            massimo = std::max(massimo, static_cast<int>(l.size()));
            double t0 = 1e30, t1 = -1e30;
            for (const auto* v : l) t0 = std::min(t0, v->t_partenza), t1 = std::max(t1, v->t_partenza);
            if (static_cast<int>(l.size()) >= 15) in_quanti_s = std::max(in_quanti_s, t1 - t0);
        }
    }
    MESSAGE("in un anno: Tango in " << tango << " giorni su " << feriali << " feriali; flush in " << flush_giorni << " giorni, fino a " << massimo << " aerei in " << in_quanti_s << " s");
    CHECK(tango >= 6);    // 1–2 al mese: §3.17
    CHECK(tango <= 26);
    CHECK(flush_giorni >= 2);
    CHECK(flush_giorni <= 14);   // 1–2 l'anno a reggimento, quattro reggimenti
    CHECK(massimo >= 15);
    CHECK(massimo <= 40);
    CHECK(in_quanti_s <= 15.0 * 60.0);   // 15–40 aerei in 11–15 minuti
}

TEST_CASE("militari: chi ha un guasto torna, il gregario gli sta dietro, e lo dice sul soccorso") {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    c.genera(290, 1986, 0.0, 10.0, {}, 1.0);
    const VoloCalendario* capo = nullptr;
    const VoloCalendario* gregario = nullptr;
    int abort = 0, sortite = 0;
    for (std::size_t i = 0; i < c.voli().size(); ++i) {
        const auto& v = c.voli()[i];
        if (!v.oggi) continue;
        ++sortite;
        if (v.imprevisto != Imprevisto::rientro) continue;
        ++abort;
        if (capo) continue;
        for (const auto& w : c.voli())
            if (w.missione == v.missione && w.base == v.base && w.coda == v.coda + 1 && w.imprevisto == Imprevisto::niente && w.t_arrivo > v.t_arrivo - 200.0 && w.t_arrivo < v.t_arrivo + 200.0) {
                capo = &v, gregario = &w;
                break;
            }
    }
    MESSAGE("con gli imprevisti x10: " << abort << " abort su " << sortite);
    REQUIRE(capo != nullptr);
    const auto& b = c.basi()[static_cast<std::size_t>(capo->base)];
    CHECK(std::hypot(capo->punti.back().x - b.x, capo->punti.back().y - b.y) < 2000.0);
    CHECK(capo->codice_a(capo->t_imprevisto + 10.0) == 7700);
    // il gregario lo segue da vicino, fino a casa
    const double t = 0.5 * (capo->t_imprevisto + capo->t_contatto);
    CHECK(std::hypot(capo->posa(t).x - gregario->posa(t).x, capo->posa(t).y - gregario->posa(t).y) < 15000.0);
    EtereRadio e = EtereRadio::carica(DATI + "/traffico_aereo/radio.toml", terreno(), c, 1986);
    e.conserva(true);
    StatoMeteo m;
    for (double q = capo->t_imprevisto - 10.0; q < capo->t_imprevisto + 40.0; q += 1.0) e.passo(q, m);
    bool detto = false;
    for (const auto& q : e.storico()) detto = detto || (q.canale == e.canale_soccorso() && q.testo.find(capo->nominativo) != std::string::npos && q.testo.find("PAN PAN") != std::string::npos);
    CHECK(detto);
}

TEST_CASE("militari: la NATO accompagna chi ha un guasto, invece di lasciarlo") {
    CalendarioAereo k = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", terreno());
    k.genera(290, 1986, 1.0, 0.0);
    // un volo noto che non risponde: basta come prova: senza guasto si torna a casa
    Prova q(50.55, 9.68, 3000.0, 150.0, 270.0, false, 1000 + 12345);
    q.gira(1500.0);
    MESSAGE("sconosciuto ma noto: identificato a " << q.quando(FattoCaccia::Tipo::identificato));
    CHECK(q.quando(FattoCaccia::Tipo::identificato) > 0.0);
    CHECK(q.quando(FattoCaccia::Tipo::scorta) < 0.0);
    CHECK(q.quando(FattoCaccia::Tipo::razzi) < 0.0);
}

TEST_CASE("militari: gli sconfinamenti di pochi km si contano e basta; chi entra davvero fa alzare") {
    // un elicottero del BGS che passa di poco: 2 km oltre, a Vacha
    Prova poco(50.82, 10.0, 200.0, 45.0, 0.0, true, 1000);
    poco.vx = 0.0, poco.vy = 0.0;
    poco.vx = 26.0;
    poco.x -= 1000.0;
    // lo teniamo lì: la traccia è a pochi km dal confine
    int alzati = 0;
    for (int i = 0; i < 40; ++i) {
        poco.x -= 26.0 * 30.0;   // avanti e indietro
        poco.gira(30.0);
        alzati += poco.quando(FattoCaccia::Tipo::ordine) > 0.0;
    }
    MESSAGE("avvicinamenti " << poco.r.avvicinamenti() << ", ordini " << alzati);
    CHECK(poco.r.avvicinamenti() >= 1);
    CHECK(alzati == 0);
    // Fra le pattuglie del calendario, un giorno: quanti campioni sono più di 5 km dentro?
    const auto c = calendario(290);
    int campioni = 0, fondi = 0;
    for (const auto& v : c.voli()) {
        if (v.missione != "CONFINE_USA" && v.missione != "BGS") continue;
        for (double t = v.t_partenza; t < v.t_arrivo; t += 30.0) {
            const PosaVolo p = v.posa(t);
            ++campioni;
            bool tutti = true;
            for (int a = 0; a < 8; ++a)
                if (!c.a_est(p.x + std::sin(a * 0.7854) * 5000.0, p.y + std::cos(a * 0.7854) * 5000.0)) tutti = false;
            if (tutti) ++fondi;
        }
    }
    MESSAGE("pattuglie: " << campioni << " campioni, oltre 5 km dentro: " << fondi);
    CHECK(fondi * 200 < campioni);   // il tragitto dalla base può tagliare un gomito: pochi minuti in un giorno, e sono veri (§3.7)
}

TEST_CASE("militari: i SAM: in pace tracciano e non lanciano finché il caccia non ha sparato; in guerra sì") {
    // sopra Ohrdruf, dentro il Kub, a 3000 m, in linea retta piano
    Prova pace(50.82, 10.95, 3000.0, 100.0, 90.0, true);
    pace.firma = FirmaRadar::costante(5.0);
    pace.gira(420.0);
    MESSAGE("pace: radar acceso a " << pace.quando(FattoCaccia::Tipo::sam_radar) << ", lancio a " << pace.quando(FattoCaccia::Tipo::sam_lancio) << ", razzi " << pace.quando(FattoCaccia::Tipo::razzi));
    CHECK(pace.quando(FattoCaccia::Tipo::sam_radar) > 0.0);
    CHECK(pace.r.radar_accesi().size() >= 1);
    if (pace.quando(FattoCaccia::Tipo::fuoco) < 0.0 && pace.quando(FattoCaccia::Tipo::colpito) < 0.0) CHECK(pace.quando(FattoCaccia::Tipo::sam_lancio) < 0.0);
    Prova guerra(50.82, 10.75, 3000.0, 100.0, 90.0, true);
    guerra.r.guerra(true);
    guerra.gira(420.0);
    MESSAGE("guerra: radar a " << guerra.quando(FattoCaccia::Tipo::sam_radar) << ", lancio a " << guerra.quando(FattoCaccia::Tipo::sam_lancio) << ", colpi " << guerra.colpi);
    REQUIRE(guerra.quando(FattoCaccia::Tipo::sam_lancio) > 0.0);
    CHECK(guerra.quando(FattoCaccia::Tipo::sam_lancio) > guerra.quando(FattoCaccia::Tipo::sam_radar));
    CHECK(guerra.quando(FattoCaccia::Tipo::sam_lancio) - guerra.quando(FattoCaccia::Tipo::sam_radar) < 120.0);
    // il missile è un esito: arriva, o passa
    CHECK((guerra.quando(FattoCaccia::Tipo::sam_mancato) > 0.0 || guerra.quando(FattoCaccia::Tipo::sam_colpito) > 0.0));
    // un bersaglio invisibile al suo radar non si aggancia: la fisica è quella
    Prova nascosto(50.82, 10.75, 3000.0, 100.0, 90.0, true);
    nascosto.r.guerra(true);
    nascosto.firma = FirmaRadar::costante(0.00001);
    nascosto.gira(420.0);
    MESSAGE("firma minima: lancio a " << nascosto.quando(FattoCaccia::Tipo::sam_lancio));
    CHECK(nascosto.quando(FattoCaccia::Tipo::sam_lancio) < 0.0);
}

TEST_CASE("militari: il Parol' e l'autenticazione: col codice del giorno sei un proprio; spento, si chiede; chi non risponde è un bersaglio, chi risponde no") {
    const auto vola = [](int modo, int codice, bool risponde) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.firma = 1000.0;
        r.danni = 2;
        r.traffico_aereo = 1.0;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.9, 11.2, 3000.0, 0.0);
        v->imposta_sole(290, 11.0, 50.9, 11.2);
        v->iff_prova(modo, codice);
        for (int n = 0; n < 60 * 700 && !v->schiantato(); ++n) {
            ComandiBanco c;
            c.volo.quota = n == 0;
            if (risponde && v->autenticazione().in_richiesta()) {
                v->ruote_prova(v->autenticazione().atteso(v->ora_volo()));
                c.autentica = true;
            }
            v->passo(c, 1.0 / 60.0);
        }
        int ordini = 0;
        for (const auto& f : v->fatti_cielo())
            if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == 1 && f.testo.find("decollano") != std::string::npos) ++ordini;
        return ordini;
    };
    const int spento = vola(0, 017, false), giusto = vola(1, 017, false), sbagliato = vola(1, 021, false), risposto = vola(0, 017, true);
    MESSAGE("ordini per il Prizrak nella RDT: spento senza rispondere " << spento << ", codice giusto " << giusto << ", codice sbagliato " << sbagliato << ", spento e risposto " << risposto);
    CHECK(spento >= 1);
    CHECK(giusto == 0);
    CHECK(sbagliato >= 1);
    CHECK(risposto == 0);
}

TEST_CASE("militari: è dei nostri: il caccia del Patto che lo stava raggiungendo rientra, e non fa più niente") {
    Prova q(50.82, 10.75, 3000.0, 100.0, 90.0, true);
    q.gira(900.0);
    REQUIRE(q.quando(FattoCaccia::Tipo::decollo) >= 0.0);
    REQUIRE(q.r.caccia_patto_vicino(q.x, q.y, q.z) < 1e17);
    q.r.richiama_prizrak(q.t);
    // da qui il centro non lo segnala più: per lui è dei nostri
    q.visto = false;
    q.gira(30.0);
    CHECK(q.r.caccia_patto_vicino(q.x, q.y, q.z) > 1e17);
    const double t0 = q.t;
    q.fatti.clear();
    q.gira(200.0);
    for (const auto& f : q.fatti) CHECK((f.tipo != FattoCaccia::Tipo::razzi && f.tipo != FattoCaccia::Tipo::fuoco));
    (void)t0;
}

TEST_CASE("caccia: gli F-4 d'allarme coi loro radar (0.72.6): APQ-120 senza vista in basso per la Luftwaffe, AWG-12 Doppler per la RAF; per i nastri di prima l'APG-63") {
    const CalendarioAereo c = calendario(290, 0.0);
    const auto radar_di = [](const ReazioneAerea& r, const std::string& id) {
        for (const auto& s : r.siti())
            if (s.id == id) return s.radar;
        return std::string{"?"};
    };
    const ReazioneAerea veri = ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", terreno(), c, 1986);
    CHECK(radar_di(veri, "NEUBURG") == "apq120");
    CHECK(radar_di(veri, "WITTMUND") == "apq120");
    CHECK(radar_di(veri, "WILDENRATH") == "awg12");
    CHECK(radar_di(veri, "BITBURG") == "apg63");
    const ReazioneAerea prima = ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", terreno(), c, 1986, false);
    CHECK(radar_di(prima, "NEUBURG") == "apg63");
    CHECK(radar_di(prima, "WILDENRATH") == "apg63");
    // l'APQ-120 non è Doppler e non guarda in basso; l'AWG-12 sì
    const DatiRadar q = DatiRadar::carica(DATI + "/radar/apq120.toml");
    const DatiRadar w = DatiRadar::carica(DATI + "/radar/awg12.toml");
    CHECK(q.el_min > -5.0);
    CHECK(q.elaborazione == Elaborazione::nessuna);
    CHECK(w.el_min <= -30.0);
    CHECK(w.elaborazione == Elaborazione::pd);
    CHECK(q.r_rif_km < w.r_rif_km);
}
