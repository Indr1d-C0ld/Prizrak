#include <cstdio>
#include <cstdlib>

#include "caccia.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nato_prova.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Correzione 0.82.1 (D52): i caccia della reazione dentro il volo vero, sempre (non solo con una variabile d'ambiente). La coppia d'allarme di
// Bitburg parte per una traccia sconosciuta, la guida da terra la porta sul Prizrak, lo vede, lo identifica e lo scorta: in pace non spara. Il
// cannone del Prizrak su uno dei due è un attacco: quello cade o rientra, l'altro risponde con le armi vere, per autodifesa. Poi lo schema in
// allerta dentro il volo: l'E-3 in orbita colpito, e il passaggio WEAPONS TIGHT → WEAPONS FREE dopo un attacco.
// Lo scenario: il Prizrak in cerchio a 3500 m sull'Hunsrück, una settantina di chilometri a est di Bitburg, con la firma ×1000 perché lo vedano
// tutti (qui si prova la catena, non la firma). La coppia arriva in un quarto d'ora simulato.
namespace {
std::string storia(const VoloProva& v) {
    std::string s;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == 1) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
// PRIZRAK_FOTO_0821=cartella: le istantanee della consegna, dalla vista di prova che guarda il soggetto (solo disegno)
void foto(VoloProva& v, const std::string& nome, std::array<double, 3> soggetto, double distanza_m) {
    const char* c = std::getenv("PRIZRAK_FOTO_0821");
    if (!c) return;
    v.prova_vista_soggetto(soggetto, distanza_m);
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
    v.prova_vista_soggetto({}, 0.0);
}
void foto_da(VoloProva& v, const std::string& nome, std::array<double, 3> da, std::array<double, 3> verso) {
    const char* c = std::getenv("PRIZRAK_FOTO_0821");
    if (!c) return;
    v.prova_vista_da(da, verso);
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
    v.prova_vista_soggetto({}, 0.0);
}
// il Prizrak in cerchio sull'Hunsrück, di giorno, col cannone pronto
std::unique_ptr<VoloProva> in_cerchio(double tensione, bool pace, int danni) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.firma = 1000.0;
    r.danni = danni;
    r.guasti_avionica = false;
    v->imposta_regole(r);
    if (tensione > 0.0) {
        StatoTeatro s;
        s.tensione = tensione;
        v->imposta_stato(s);
    }
    if (pace) v->armi_ferme(true);
    CaricoMissione carico;
    carico.colpi = 150;
    carico.nastro = "misto";
    v->imposta_carico(carico);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(50.0, 7.6, 3500.0, 0.0);
    v->imposta_sole(290, 11.0, 50.0, 7.6);
    v->prova_vpu();
    v->prova_sportello(2);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    v->passo({}, DT);
    v->aereo_prova().sau_circuito(v->aereo().stato().x + 8000.0, v->aereo().stato().y, 8000.0, 1);
    return v;
}
// i caccia NATO in aria per il Prizrak
std::vector<ReazioneAerea::Caccia*> coppia(const VoloProva& v) {
    std::vector<ReazioneAerea::Caccia*> r;
    if (const ReazioneAerea* re = v.reazione())
        for (const auto& c : re->caccia())
            if (!c->patto && c->pratica >= 0 && re->per_il_prizrak(c->pratica) && c->fase != ReazioneAerea::Fase::in_attesa) r.push_back(c.get());
    return r;
}
// Come un pilota che tiene la croce su quel caccia: per la prova il caccia è messo dove la croce del cannone è adesso, a quella distanza, e va
// col Prizrak; il grilletto è tenuto. Il cannone, i proietti e l'urto sono quelli veri. Vero se il registro dice che l'ha preso
bool cannonate_su(VoloProva& v, int id, double dist_m, int passi) {
    for (int i = 0; i < passi; ++i) {
        ReazioneAerea::Caccia* g = nullptr;
        for (ReazioneAerea::Caccia* c : coppia(v))
            if (c->id == id) g = c;
        if (!g || g->fase == ReazioneAerea::Fase::rientro) break;
        const auto croce = v.previsione_cannone(dist_m, true);
        const auto& s = v.aereo().stato();
        const double ce = std::cos(croce.el * G);
        const auto d = v.aereo().verso_mondo({ce * std::cos(croce.az * G), ce * std::sin(croce.az * G), -std::sin(croce.el * G)});
        const auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
        g->x = s.x + d[0] * dist_m + vel[0] * DT, g->y = s.y + d[1] * dist_m + vel[1] * DT, g->z = s.z + d[2] * dist_m + vel[2] * DT;
        g->prua = std::atan2(vel[0], vel[1]) / G, g->v = std::hypot(vel[0], vel[1]), g->vz = vel[2], g->rollio = 0.0;
        ComandiBanco k;
        k.grilletto = true;
        v.passo(k, DT);
    }
    return nel_registro(v, "CANNONE: DANNEGGIATO") || nel_registro(v, "ABBATTUTO A CANNONATE");
}
}  // namespace

TEST_CASE("nato nel volo: la coppia d'allarme arriva, identifica e scorta in pace senza sparare; presa a cannonate, uno cade o rientra e l'altro risponde con le armi vere") {
    auto vp = in_cerchio(0.0, true, 1);
    VoloProva& v = *vp;
    // --- la coppia arriva: entro venti minuti simulati, o la prova fallisce ---
    int scorta_da = -1, decollo = -1;
    for (int n = 0; n < 60 * 60 * 20 && scorta_da < 0 && !v.schiantato(); ++n) {
        v.passo({}, DT);
        for (const ReazioneAerea::Caccia* c : coppia(v)) {
            if (decollo < 0) decollo = n;
            if (c->capo && c->fase == ReazioneAerea::Fase::scorta) scorta_da = n;
        }
    }
    INFO("la storia dei caccia:" << storia(v));
    REQUIRE_FALSE(v.schiantato());
    REQUIRE_MESSAGE(scorta_da >= 0, "la coppia d'allarme non è arrivata a vedere il Prizrak in venti minuti");
    REQUIRE(v.nato());
    CHECK(v.livello_nato() == LivelloNato::pace);
    // --- in pace: identifica e scorta, e nessuno spara ---
    bool identificato = false;
    std::size_t missili_in_pace = 0;
    for (int n = 0; n < 60 * 150 && !identificato; ++n) {
        v.passo({}, DT);
        missili_in_pace = std::max(missili_in_pace, v.nato()->missili().size());
        for (const ReazioneAerea::Caccia* c : coppia(v)) identificato = identificato || c->identificato;
    }
    CHECK(identificato);
    for (int n = 0; n < 60 * 60; ++n) {
        v.passo({}, DT);
        missili_in_pace = std::max(missili_in_pace, v.nato()->missili().size());
    }
    const auto in_pace = coppia(v);
    REQUIRE(in_pace.size() == 2);
    const ReazioneAerea::Caccia* capo = in_pace[0]->capo ? in_pace[0] : in_pace[1];
    const ReazioneAerea::Caccia* gregario = in_pace[0]->capo ? in_pace[1] : in_pace[0];
    const std::string nome_capo = capo->nominativo, nome_gregario = gregario->nominativo;
    const int id_capo = capo->id, id_gregario = gregario->id;
    const auto& s0 = v.aereo().stato();
    const double d_capo = std::hypot(std::hypot(capo->x - s0.x, capo->y - s0.y), capo->z - s0.z);
    MESSAGE(nome_capo << " in scorta dopo " << scorta_da / 60 << " s (" << (scorta_da - decollo) / 60 << " s dal decollo), a " << d_capo << " m dopo un minuto e mezzo; in pace: " << v.fuoco_nato().size() << " colpi, " << missili_in_pace << " missili");
    CHECK(capo->fase == ReazioneAerea::Fase::scorta);
    CHECK(d_capo < 1500.0);                    // di fianco, vicino
    CHECK(v.fuoco_nato().empty());             // WEAPONS HOLD: nessuno ha sparato
    CHECK(missili_in_pace == 0);
    CHECK(v.danni() == 0);
    // 0.84.2: «UN CACCIA CI HA VISTO» compare solo se quel caccia il pilota lo vede (qui lo avvista da cinque chilometri, da dietro: no). Che c'è
    // un caccia lo sa quando gli si mette accanto, dove la cabina lo lascia vedere
    CHECK((nel_registro(v, "UN CACCIA CI HA VISTO") || nel_registro(v, "UN CACCIA A SINISTRA, A 300 METRI")));
    bool foto_fatta = false;
    for (const auto& f : v.fatti_cielo()) foto_fatta = foto_fatta || (f.chi == nome_capo && f.testo.find("lo fotografa") != std::string::npos);
    CHECK(foto_fatta);                         // identificato: un tipo che non è in nessun libro, e la foto
    foto(v, "caccia_in_scorta_in_pace", {capo->x, capo->y, capo->z}, 60.0);
    // --- il cannone del Prizrak sul gregario: i proietti veri, l'urto vero (volo_cannone.cpp, D49) ---
    const int colpi_prima = v.cannone().colpi();
    const bool preso = cannonate_su(v, id_gregario, 450.0, 180);
    INFO("la storia dei caccia:" << storia(v));
    REQUIRE(preso);
    CHECK(v.cannone().colpi() < colpi_prima);
    CHECK(v.colpi_su_aereo(id_gregario) >= 1);
    const bool caduto = nel_registro(v, "ABBATTUTO A CANNONATE: " + nome_gregario), danneggiato = nel_registro(v, "CANNONE: DANNEGGIATO " + nome_gregario);
    CHECK((caduto || danneggiato));
    const ReazioneAerea::Caccia* g_dopo = v.reazione()->trova(id_gregario);
    if (caduto) {
        CHECK(g_dopo == nullptr);   // caduto: non c'è più
    } else {
        REQUIRE(g_dopo);
        CHECK(g_dopo->danneggiato);
        CHECK(g_dopo->fase == ReazioneAerea::Fase::rientro);   // o rientra danneggiato
    }
    CHECK(v.nato()->schema().caccia_attaccato(id_capo));       // lui e il gregario hanno il diritto di rispondere (30 §8.1)
    // --- l'altro risponde con le armi vere, per autodifesa ---
    bool risposta = false, lancio_fotografato = false;
    for (int n = 0; n < 60 * 150 && !v.schiantato(); ++n) {
        v.passo({}, DT);
        if (!lancio_fotografato && !v.nato()->missili().empty() && v.nato()->missili().front().o.t > 0.7) {
            lancio_fotografato = true;
            if (const ReazioneAerea::Caccia* c = v.reazione()->trova(id_capo)) foto(v, "caccia_che_lancia_visto_da_fuori", {c->x, c->y, c->z}, 55.0);
        }
        for (const auto& f : v.fuoco_nato()) risposta = risposta || (f.chi == nome_capo && f.perche.find("autodifesa") != std::string::npos);
        if (risposta && n > 60 * 20 && v.nato()->missili().empty()) break;
    }
    std::string elenco;
    int del_capo = 0, missili = 0, raffiche = 0;
    for (const auto& f : v.fuoco_nato()) {
        elenco += "\n    " + f.chi + " con " + f.arma + " da " + std::to_string(static_cast<int>(f.distanza_m)) + " m (" + f.perche + "): " + f.esito;
        if (f.chi != nome_capo) continue;
        ++del_capo;
        missili += f.numero > 0, raffiche += f.numero == 0;
        CHECK(f.perche.find("autodifesa") != std::string::npos);
        CHECK((f.arma.find("AIM-9") != std::string::npos || f.arma.find("AIM-7") != std::string::npos || f.arma.find("M61") != std::string::npos));   // l'F-15C di Bitburg
    }
    MESSAGE("il gregario " << nome_gregario << std::string(caduto ? " è caduto" : " rientra danneggiato") << "; " << nome_capo << " risponde: " << missili << " missili, " << raffiche << " raffiche; danni al Prizrak " << v.danni() << elenco);
    CHECK(risposta);
    CHECK(del_capo >= 1);
    bool fatto = false;
    for (const auto& f : v.fatti_nato()) fatto = fatto || (f.second.find(nome_capo) != std::string::npos && f.second.find("autodifesa") != std::string::npos);
    CHECK(fatto);   // il debriefing sa chi ha sparato e perché poteva
}

TEST_CASE("nato nel volo: in allerta un E-3 in orbita colpito lascia l'orbita o cade; dopo un attacco i SAM passano da WEAPONS TIGHT a WEAPONS FREE, e lanciano col loro perché") {
    auto vp = std::make_unique<VoloProva>(DATI);
    VoloProva& v = *vp;
    RegoleVolo r = v.regole();
    r.firma = 1000.0;   // lo vedono tutti: qui si prova lo schema
    r.danni = 2;
    r.guasti_avionica = false;
    r.caccia = false;   // senza la reazione dei caccia: in allerta un caccia che lo identifica lo rende ostile anche per i SAM, e qui si guarda l'attacco
    v.imposta_regole(r);
    StatoTeatro st;
    st.tensione = 1.0;   // allerta (app/prove.cpp: da 1 il nome è «allerta»)
    v.imposta_stato(st);
    v.armi_ferme(true);
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.18, 9.60, 4000.0, 90.0);
    v.imposta_sole(290, 11.0, 50.18, 9.60);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    v.passo({}, DT);
    v.aereo_prova().sau_circuito(v.aereo().stato().x, v.aereo().stato().y - 8000.0, 8000.0, 1);
    const double cx = v.aereo().stato().x, cy = v.aereo().stato().y - 8000.0;
    REQUIRE(v.nato_per_prova());
    CHECK(v.livello_nato() == LivelloNato::allerta);
    const SchemaNato& schema = v.nato()->schema();
    // in allerta il corto raggio è in posizione, e tutti sono a WEAPONS TIGHT
    int corto = 0;
    for (const auto& p : v.nato()->pezzi())
        corto += p.stato == StatoPezzo::in_posizione && v.nato()->dati().sistemi[static_cast<std::size_t>(p.sistema)].categoria == CategoriaNato::shorad;
    CHECK(corto > 0);
    CHECK(schema.stato(CategoriaNato::sam, v.tempo()) == StatoArmi::tight);
    CHECK(schema.stato(CategoriaNato::shorad, v.tempo()) == StatoArmi::tight);
    // --- l'E-3: in allerta è in orbita. Colpito senza cadere lascia l'orbita e spegne il radar; non torna ---
    int e3 = -1;
    for (int n = 0; n < 60 * 240 && e3 < 0; ++n) {
        v.passo({}, DT);
        for (std::size_t i = 0; i < v.awacs().size(); ++i)
            if (v.awacs()[i].in_orbita && v.awacs()[i].volo < 0 && e3 < 0) e3 = static_cast<int>(i);
    }
    REQUIRE_MESSAGE(e3 >= 0, "in allerta nessun E-3 è in orbita");
    const std::string nome_e3 = v.awacs()[static_cast<std::size_t>(e3)].nome;
    CHECK(v.awacs()[static_cast<std::size_t>(e3)].radar->acceso());
    CHECK(v.prova_aereo_colpito(600 + e3, false));
    CHECK(v.awacs()[static_cast<std::size_t>(e3)].fuori);
    CHECK_FALSE(v.awacs()[static_cast<std::size_t>(e3)].in_orbita);
    CHECK_FALSE(v.awacs()[static_cast<std::size_t>(e3)].radar->acceso());
    bool detto = false;
    for (const auto& f : v.fatti_cielo()) detto = detto || (f.chi == "E-3 " + nome_e3 && f.testo.find("lascia l'orbita") != std::string::npos);
    CHECK(detto);
    for (int n = 0; n < 60 * 60; ++n) v.passo({}, DT);
    CHECK(v.awacs()[static_cast<std::size_t>(e3)].fuori);
    CHECK_FALSE(v.awacs()[static_cast<std::size_t>(e3)].in_orbita);          // non torna in orbita
    CHECK_FALSE(v.awacs()[static_cast<std::size_t>(e3)].radar->acceso());    // e il radar resta spento
    CHECK(v.awacs_vicino() != &v.awacs()[static_cast<std::size_t>(e3)]);
    CHECK_FALSE(v.prova_aereo_colpito(600 + e3, true));                      // non è più in orbita: non è più un bersaglio di questa regola
    // un altro in orbita, se c'è, abbattuto: cade
    int altro = -1;
    for (std::size_t i = 0; i < v.awacs().size(); ++i)
        if (v.awacs()[i].in_orbita && v.awacs()[i].volo < 0) altro = static_cast<int>(i);
    if (altro >= 0) {
        CHECK(v.prova_aereo_colpito(600 + altro, true));
        bool cade = false;
        for (const auto& f : v.fatti_cielo()) cade = cade || (f.chi == "E-3 " + v.awacs()[static_cast<std::size_t>(altro)].nome && f.testo.find("cade") != std::string::npos);
        CHECK(cade);
        CHECK(v.awacs()[static_cast<std::size_t>(altro)].fuori);
    }
    MESSAGE("E-3 " << nome_e3 << " colpito: lascia l'orbita, radar spento; un secondo E-3 in orbita " << std::string(altro >= 0 ? "c'era, ed è caduto" : "non c'era"));
    // --- TIGHT → FREE: una batteria Patriot di prova a 35 km, il Prizrak in cerchio. Prima dell'attacco lo tiene e non spara ---
    v.nato_per_prova()->aggiungi_pezzo("patriot", cx + 35000.0, cy, "Patriot di prova", 270.0);
    for (int n = 0; n < 60 * 45; ++n) v.passo({}, DT);
    const auto dei_sam = [&v] {
        std::vector<FuocoNato> s;
        for (const auto& f : v.fuoco_nato())
            if (f.arma.find("MIM-") != std::string::npos) s.push_back(f);
        return s;
    };
    CHECK(dei_sam().empty());   // TIGHT, e non ha attaccato nessuno: lo si segue e non si spara
    bool riferito = false;
    for (const auto& f : v.fatti_nato()) riferito = riferito || (f.second.find("non spara") != std::string::npos && f.second.find("TIGHT") != std::string::npos);
    CHECK(riferito);
    // l'attacco: uno scoppio a terra a ovest del confine, lontano dalla batteria di prova (fuori dai 3 km dell'autodifesa)
    const double t_att = v.tempo();
    v.prova_colpo_nato(cx - 20000.0, cy, v.terreno().quota(cx - 20000.0, cy), 50.0);
    REQUIRE(schema.c_e_stato_un_attacco());
    const double t_tight = schema.t_altri_tight();
    CHECK(t_tight - t_att >= 60.0);     // gli altri lo trattano da ostile dopo 1–3 minuti (30 §8.2, PROPOSTA DI GIOCO)
    CHECK(t_tight - t_att <= 180.0);
    double t_free = -1.0;
    bool secondo = false;
    for (int n = 0; n < 60 * 660 && (t_free < 0.0 || v.tempo() < t_free + 60.0); ++n) {
        v.passo({}, DT);
        if (t_free < 0.0 && schema.stato(CategoriaNato::sam, v.tempo()) == StatoArmi::free) t_free = v.tempo();
        // a WEAPONS FREE una seconda batteria di prova, con le rampe piene: la prima può aver finito i missili
        if (t_free >= 0.0 && !secondo) secondo = true, v.nato_per_prova()->aggiungi_pezzo("patriot", cx, cy + 35000.0, "Patriot di prova 2", 180.0);
    }
    REQUIRE(t_free >= 0.0);
    CHECK(t_free - t_att >= 120.0);     // il RADC allenta dopo 2–10 minuti
    CHECK(t_free - t_att <= 600.5);
    CHECK(t_free > t_tight);
    int prima = 0, in_tight = 0, in_free = 0;
    std::string elenco;
    for (const auto& f : dei_sam()) {
        elenco += "\n    " + std::to_string(static_cast<int>(f.t - t_att)) + " s dall'attacco  " + f.chi + " con " + f.arma + ": " + f.perche;
        if (f.t < t_tight) ++prima;
        else if (f.t < t_free) {
            ++in_tight;
            CHECK(f.perche.find("WEAPONS TIGHT: ostile, ha attaccato") != std::string::npos);
        } else {
            ++in_free;
            CHECK(f.perche.find("WEAPONS FREE") != std::string::npos);
        }
    }
    MESSAGE("attacco, poi TIGHT dopo " << t_tight - t_att << " s e FREE dopo " << t_free - t_att << " s; lanci dei SAM: " << prima << " prima, " << in_tight << " in TIGHT, " << in_free << " in FREE" << elenco);
    CHECK(prima == 0);        // fra l'attacco e il TIGHT degli altri nessuno lancia: la batteria di prova non è stata attaccata
    CHECK(in_tight >= 1);
    CHECK(in_free >= 1);
}

TEST_CASE("nato: un colpo delle armi individuali fa danno ai sistemi, e il debriefing sa di chi è") {
    // la «nuvola» di una colonna attaccata (30 §6.2, PROPOSTA DI GIOCO): il Prizrak le passa sopra basso e lento, più volte. Ogni raffica ha una
    // probabilità piccola di mettere una palla sull'aereo, e la palla fa danno solo se trova un componente: si contano le corse in cui succede
    int corse = 0, con_danno = 0, raffiche = 0, colpi_ai_sistemi = 0;
    std::string esempio;
    for (std::uint64_t seme = 1; seme <= 24; ++seme) {
        auto n = solo(LivelloNato::pace, seme);
        for (int i = 0; i < 12; ++i) n->aggiungi_pezzo("mg3", -200.0 + 40.0 * i, 0.0, "fucilieri della colonna");
        MondoNato m = mondo(-3000.0, 40.0, 60.0, 80.0, 0.0);
        m.danni = 0;
        n->colpo_a_terra(0.0, 0.0, 30.0, 0.0, 0.0);   // la colonna è stata attaccata: risponde per autodifesa
        std::vector<EventoNato> ev;
        gira(*n, m, 75.0, ev);
        ++corse;
        raffiche += static_cast<int>(n->fuoco().size());
        int danni = 0;
        for (const auto& e : ev) danni += e.tipo == TipoEventoNato::danneggiato && e.arma == "MG3 e armi individuali";
        if (danni == 0) continue;
        ++con_danno;
        colpi_ai_sistemi += danni;
        REQUIRE_FALSE(n->colpi_prizrak().empty());
        CHECK(n->colpi_prizrak().front().totale > 0);   // un componente della sagoma è stato colpito (nodo 74)
        bool suo = false;
        for (const auto& f : n->fuoco())
            if (f.a_segno > 0) {
                suo = true;
                CHECK(f.chi == "fucilieri della colonna");
                CHECK(f.arma == "MG3 e armi individuali");
                CHECK(f.perche.find("autodifesa") != std::string::npos);
                CHECK(f.esito.find("sui sistemi") != std::string::npos);
                if (esempio.empty()) esempio = f.chi + " con " + f.arma + " da " + std::to_string(static_cast<int>(f.distanza_m)) + " m (" + f.perche + "): " + f.esito;
            }
        CHECK(suo);
        // la stessa corsa rifatta è uguale bit per bit
        auto b = solo(LivelloNato::pace, seme);
        for (int i = 0; i < 12; ++i) b->aggiungi_pezzo("mg3", -200.0 + 40.0 * i, 0.0, "fucilieri della colonna");
        MondoNato mb = mondo(-3000.0, 40.0, 60.0, 80.0, 0.0);
        mb.danni = 0;
        b->colpo_a_terra(0.0, 0.0, 30.0, 0.0, 0.0);
        std::vector<EventoNato> evb;
        gira(*b, mb, 75.0, evb);
        CHECK(b->impronta() == n->impronta());
        CHECK(b->colpi_prizrak().size() == n->colpi_prizrak().size());
    }
    MESSAGE("armi individuali, un passaggio a 60 m e 80 m/s sopra 12 gruppi: " << raffiche << " raffiche in " << corse << " corse; in " << con_danno << " corse almeno un colpo ai sistemi (" << colpi_ai_sistemi << " in tutto). Esempio: " << esempio);
    CHECK(raffiche > 0);
    CHECK(con_danno >= 1);       // succede
    CHECK(con_danno < corse);    // e non sempre: è un rischio, non una sentenza
}

TEST_CASE("nato foto: il Gepard che spara coi traccianti e un Patriot in volo, dalla vista di prova che guarda il soggetto (solo con PRIZRAK_FOTO_0821)") {
    if (!std::getenv("PRIZRAK_FOTO_0821")) return;
    const auto volo = [](double quota) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r = v->regole();
        r.guasti_avionica = false;
        r.danni = 2;
        v->imposta_regole(r);
        v->guerra_aperta(true);
        v->imposta_partenza(50.18, 9.60, quota, 90.0);
        ComandiBanco k;
        k.volo.quota = true;
        v->passo(k, DT);
        return v;
    };
    {
        auto v = volo(700.0);
        const auto& s = v->aereo().stato();
        const int pezzo = v->nato_per_prova()->aggiungi_pezzo("gepard", s.x + 9000.0, s.y + 250.0, "Gepard", 270.0);
        bool fatta = false;
        for (int i = 0; i < 60 * 70 && !fatta; ++i) {
            v->passo({}, DT);
            const PezzoNato& p = v->nato()->pezzi()[static_cast<std::size_t>(pezzo)];
            int vicini = 0;   // i colpi appena usciti dalle canne: il momento in cui la raffica si vede
            for (const auto& c : v->nato()->proietti().colpi()) vicini += std::hypot(c.x - p.x, c.y - p.y) < 450.0;
            if (v->nato()->proietti().in_volo() >= 24 && vicini >= 8) {
                fatta = true;
                // da dietro il pezzo, bassi, lungo la linea di tiro: il Gepard in primo piano, i traccianti che salgono verso il Prizrak
                const auto& a = v->aereo().stato();
                const double ux = (a.x - p.x) / std::hypot(a.x - p.x, a.y - p.y), uy = (a.y - p.y) / std::hypot(a.x - p.x, a.y - p.y);
                foto_da(*v, "pezzo_corto_raggio_che_spara_coi_traccianti", {p.x - ux * 22.0 + uy * 7.0, p.y - uy * 22.0 - ux * 7.0, p.z + 5.0}, {p.x + ux * 60.0, p.y + uy * 60.0, p.z + 16.0});
                foto(*v, "pezzo_corto_raggio_da_sopra", {p.x, p.y, p.z + 2.0}, 28.0);
            }
        }
        CHECK(fatta);
    }
    {
        auto v = volo(4000.0);
        const auto& s = v->aereo().stato();
        v->nato_per_prova()->aggiungi_pezzo("patriot", s.x + 45000.0, s.y + 300.0, "Patriot", 270.0);
        bool partenza = false, in_volo = false;
        for (int i = 0; i < 60 * 120 && !in_volo; ++i) {
            v->passo({}, DT);
            if (v->nato()->missili().empty()) continue;
            const auto& q = v->nato()->missili().front();
            if (!partenza && q.o.t > 1.2) partenza = true, foto(*v, "sam_nuovo_alla_partenza", {q.o.x, q.o.y, q.o.z}, 60.0);
            if (q.o.t > 6.0) in_volo = true, foto(*v, "sam_nuovo_in_volo", {q.o.x, q.o.y, q.o.z}, 45.0);
        }
        CHECK(partenza);
        CHECK(in_volo);
    }
}
