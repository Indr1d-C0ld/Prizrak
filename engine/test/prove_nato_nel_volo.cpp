#include "doctest.h"
#include "missione.hpp"
#include "nato_prova.hpp"
#include "replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Armi e reazione NATO (nodo 82) dentro il volo: in pace la batteria lo tiene e non lancia, attaccata risponde per autodifesa e il debriefing sa
// perché; in guerra un pezzo a corto raggio spara e l'aereo prende i colpi sui sistemi; l'SPO-15 sente i radar nuovi che lo illuminano; due corse
// uguali sono uguali bit per bit, un nastro con un ingaggio rigiocato è fedele; con la regola spenta non c'è niente, e con la regola accesa un
// volo in cui nessuno spara è bit per bit quello della regola spenta.
namespace {
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
std::string coda_registro(const VoloProva& v, std::size_t quante = 10) {
    std::string s;
    const auto& r = v.registro();
    for (std::size_t i = r.size() > quante ? r.size() - quante : 0; i < r.size(); ++i) s += "\n    " + r[i].testo;
    return s;
}
// un volo basso verso est da 50,18 N 9,60 E, con un pezzo di prova messo davanti; in guerra (le armi non sono ferme)
std::unique_ptr<VoloProva> volo(bool regola, const char* pezzo, double avanti_m, double quota_m, int danni, RegistroComandi* reg = nullptr, const RegistroComandi* da = nullptr,
                                std::vector<std::uint64_t>* controlli = nullptr, int secondi = 70, bool pace = false) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.guasti_avionica = false;
    r.danni = danni;
    r.nato_082 = regola;
    v->imposta_regole(r);
    if (pace) v->armi_ferme(true);
    else v->guerra_aperta(true);   // una missione di guerra, come «Porta aperta»
    v->imposta_partenza(50.18, 9.60, quota_m, 90.0);
    for (int i = 0; i < 60 * secondi; ++i) {
        ComandiBanco k;
        if (da) k = da->al_passo(i);
        else k.volo.quota = i == 0;
        if (i == 1 && pezzo && regola) {
            const auto& s = v->aereo().stato();
            v->nato_per_prova()->aggiungi_pezzo(pezzo, s.x + avanti_m, s.y + 300.0, "pezzo di prova", 270.0);   // rivolto a ovest: da dove arriva
        }
        v->passo(k, DT);
        if (reg) {
            reg->aggiungi(k, v->ultimo_brandeggio());
            if (reg->passi() % RegistroComandi::PASSI_CONTROLLO == 0) reg->controllo(v->impronta());
        }
        if (controlli && (i + 1) % RegistroComandi::PASSI_CONTROLLO == 0) controlli->push_back(v->impronta());
    }
    return v;
}
}  // namespace

TEST_CASE("nato nel volo: in guerra un Gepard davanti spara; il registro, il fuoco col suo perché, i colpi sui sistemi; due corse uguali; il nastro rigiocato è fedele") {
    RegistroComandi reg;
    reg.testa.versione = PRIZRAK_VERSIONE;
    reg.testa.missione = "porta_aperta";
    const auto a = volo(true, "gepard", 9000.0, 900.0, 1, &reg);
    REQUIRE(a->nato());
    CHECK(a->livello_nato() == LivelloNato::guerra);
    const std::vector<FuocoNato> fuoco = a->fuoco_nato();
    INFO("registro:" << coda_registro(*a, 14));
    REQUIRE_FALSE(fuoco.empty());
    int raffiche = 0, a_segno = 0;
    for (const auto& f : fuoco) {
        if (f.chi != "pezzo di prova") continue;
        ++raffiche;
        a_segno += f.a_segno;
        CHECK(f.arma.find("35 mm") != std::string::npos);
        CHECK(f.perche.find("WEAPONS FREE") != std::string::npos);
        CHECK(f.distanza_m < 4200.0);   // dentro la portata utile del Gepard (3500 m, più il margine)
    }
    MESSAGE("Gepard nel volo: " << raffiche << " raffiche, " << a_segno << " colpi sui sistemi; danni al Prizrak " << a->danni() << "; sistemi colpiti " << a->sistemi().colpi());
    CHECK(raffiche >= 1);
    CHECK(nel_registro(*a, "FUOCO DA pezzo di prova"));
    CHECK(a->impronta_nato() != 0);
    if (a_segno > 0) {
        CHECK(nel_registro(*a, "COLPITI"));
        CHECK(a->danni() > 0);
        CHECK(a->sistemi().colpi() > 0);
    }
    // il debriefing lo sa: i fatti raccontano chi ha aperto il fuoco e perché
    bool fatto = false;
    for (const auto& f : a->fatti_nato()) fatto = fatto || (f.second.find("pezzo di prova apre il fuoco") != std::string::npos && f.second.find("WEAPONS FREE") != std::string::npos);
    CHECK(fatto);
    // due corse uguali, bit per bit
    const auto b = volo(true, "gepard", 9000.0, 900.0, 1);
    CHECK(a->impronta() == b->impronta());
    CHECK(a->impronta_nato() == b->impronta_nato());
    CHECK(a->fuoco_nato().size() == b->fuoco_nato().size());
    // il nastro: nessun bit nuovo; passato per i byte del file e rigiocato dà lo stesso volo, a ogni punto di controllo
    const RegistroComandi letto = RegistroComandi::da_byte(reg.in_byte());
    std::vector<std::uint64_t> rivisti;
    const auto c = volo(true, "gepard", 9000.0, 900.0, 1, nullptr, &letto, &rivisti);
    REQUIRE(letto.controlli().size() == rivisti.size());
    CHECK(rivisti.size() >= 6);
    CHECK(letto.controlli() == rivisti);
    CHECK(c->impronta() == a->impronta());
    CHECK(c->fuoco_nato().size() == a->fuoco_nato().size());
    MESSAGE("ingaggio rigiocato dal nastro: " << c->fuoco_nato().size() << " raffiche, impronta " << c->impronta());
}

TEST_CASE("nato nel volo: con la regola spenta non c'è niente; con la regola accesa e nessuno che spara il volo è bit per bit quello della regola spenta") {
    // un volo di pace di un minuto: le batterie pronte lo tengono e lo riferiscono, nessuno spara
    const auto spenta = volo(false, nullptr, 0.0, 900.0, 1, nullptr, nullptr, nullptr, 60, true);
    CHECK_FALSE(spenta->nato());
    CHECK(spenta->fuoco_nato().empty());
    CHECK(spenta->fatti_nato().empty());
    CHECK(spenta->impronta_nato() == 0);
    const auto accesa = volo(true, nullptr, 0.0, 900.0, 1, nullptr, nullptr, nullptr, 60, true);
    REQUIRE(accesa->nato());
    CHECK(accesa->livello_nato() == LivelloNato::pace);
    CHECK(accesa->fuoco_nato().empty());
    CHECK(accesa->impronta_nato() == 0);
    CHECK(accesa->impronta() == spenta->impronta());
    // e con la regola spenta il pezzo di prova non esiste: lo stesso volo del Gepard non prende un colpo
    const auto senza = volo(false, "gepard", 9000.0, 900.0, 1);
    CHECK_FALSE(nel_registro(*senza, "FUOCO DA"));
    CHECK(senza->fuoco_nato().empty());
}

TEST_CASE("nato nel volo: una batteria Patriot lo illumina e l'SPO-15 la sente; in guerra lancia, e il registro lo dice") {
    const auto v = volo(true, "patriot", 45000.0, 4000.0, 2, nullptr, nullptr, nullptr, 110);
    REQUIRE(v->nato());
    INFO("registro:" << coda_registro(*v, 14));
    // il radar del Patriot è in banda G, dentro il campo della Beryoza: un contatto che non è dei siti dell'HAWK, in aggancio
    bool sentito = false;
    for (const auto& c : v->difesa()->beryoza()) sentito = sentito || c.radar < 0;
    const PezzoNato& p = v->nato()->pezzi().back();
    MESSAGE("Patriot: fase " << std::string(nome_fase(p.fase)) << ", lanciati " << p.lanciati << ", pronti " << p.pronti << "; contatti sull'SPO-15: " << v->difesa()->beryoza().size());
    CHECK(p.lanciati >= 1);
    CHECK(nel_registro(*v, "LANCIO MIM-104A Patriot DA pezzo di prova"));
    CHECK(sentito);
    bool detto = false;
    for (const auto& f : v->fuoco_nato()) detto = detto || (f.chi == "pezzo di prova" && f.arma == "MIM-104A Patriot" && f.perche.find("FREE") != std::string::npos && f.numero > 0);
    CHECK(detto);
}

TEST_CASE("nato nel volo: in pace l'I-HAWK lo tiene e non lancia; colpito il sito, risponde subito per autodifesa, e il debriefing dice chi, con che cosa e perché") {
    VoloProva v(DATI);
    RegoleVolo r = v.regole();
    r.guasti_avionica = false;
    r.danni = 2;
    r.firma = 1000.0;   // così lo vedono tutti: qui si prova lo schema, non la firma
    v.imposta_regole(r);
    v.armi_ferme(true);   // una missione di pace
    v.imposta_partenza(50.18, 9.80, 2500.0, 90.0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    for (int i = 0; i < 60 * 70; ++i) v.passo({}, DT);
    REQUIRE(v.nato());
    CHECK(v.livello_nato() == LivelloNato::pace);
    int sam = 0, corto = 0;
    for (const auto& p : v.nato()->pezzi()) {
        if (p.stato != StatoPezzo::in_posizione) continue;
        const CategoriaNato cat = v.nato()->dati().sistemi[static_cast<std::size_t>(p.sistema)].categoria;
        sam += cat == CategoriaNato::sam, corto += cat == CategoriaNato::shorad;
    }
    CHECK(sam == 2);     // solo le due batterie pronte
    CHECK(corto == 0);   // il corto raggio è in caserma (restano le armi di reparto sui mezzi delle colonne, che tacciono)
    INFO("registro:" << coda_registro(v, 14));
    // la batteria lo ha agganciato, ma l'ordine non arriva: WEAPONS HOLD
    CHECK(v.difesa()->missili_lanciati() == 0);
    CHECK(v.fuoco_nato().empty());
    CHECK(v.difesa()->perche_libera(0).find("HOLD") != std::string::npos);
    const StatoBatteria prima = v.difesa()->stato_batteria(0);
    CHECK((prima == StatoBatteria::lancio || prima == StatoBatteria::aggancio));
    // un colpo sul sito
    const auto c = v.difesa()->centro_batteria(0);
    v.prova_colpo_nato(c[0] + 200.0, c[1], v.terreno().quota(c[0], c[1]), 0.0);
    int passi_al_lancio = -1;
    for (int i = 0; i < 60 * 20 && passi_al_lancio < 0; ++i) {
        v.passo({}, DT);
        if (v.difesa()->missili_lanciati() > 0) passi_al_lancio = i;
    }
    MESSAGE("in pace, colpito il sito: l'I-HAWK lancia dopo " << passi_al_lancio / 60.0 << " s; gli altri siti a WEAPONS TIGHT fra " << v.nato()->schema().t_altri_tight() - v.tempo() << " s");
    REQUIRE(passi_al_lancio >= 0);
    CHECK(passi_al_lancio < 60 * 6);   // subito: lo teneva già (alla 0.81 l'allarme faceva il giro in 20 s, per tutte)
    for (int i = 0; i < 60 * 3; ++i) v.passo({}, DT);
    const std::vector<FuocoNato> fuoco = v.fuoco_nato();
    REQUIRE_FALSE(fuoco.empty());
    CHECK(fuoco.front().arma == "MIM-23B");
    CHECK(fuoco.front().chi.find("I-HAWK") != std::string::npos);
    CHECK(fuoco.front().perche.find("autodifesa") != std::string::npos);
    CHECK(fuoco.front().distanza_m > 1000.0);
    bool attacco = false, lancio = false;
    for (const auto& f : v.fatti_nato()) {
        attacco = attacco || f.second.find("attacco su forze NATO") != std::string::npos;
        lancio = lancio || (f.second.find("lancia un MIM-23B") != std::string::npos && f.second.find("autodifesa") != std::string::npos);
    }
    CHECK(attacco);
    CHECK(lancio);
    // la missione lo racconta nel debriefing
    DatiMissione dm;
    Missione mis(dm);
    mis.passo(v, DT, false);
    bool riga = false;
    for (const auto& o : mis.osservazioni()) riga = riga || (o.find("Ti ha sparato") != std::string::npos && o.find("MIM-23B") != std::string::npos && o.find("autodifesa") != std::string::npos);
    CHECK(riga);
}
