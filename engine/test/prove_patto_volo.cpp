#include <cstdio>
#include <cstdlib>

#include "caccia.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nato_prova.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Nodo 84 (regola patto_084): le difese del Patto dentro il volo vero, col terreno, i radar, i quadri e i caccia veri. La protezione in pace
// attorno alla base; un fuoco amico fuori corridoio, e lo stesso volo dentro il piano; un ingaggio contro un aereo della NATO oltre il confine;
// e l'identificazione a vista coi segnali fra aerei (nodo 57, richiesta dell'utente dell'11/11/2026): il caccia mandato a vedere, il rollio
// d'ala che lo fa rientrare, e senza rollio razzi, raffica e poi le armi vere, di giorno e di notte.
namespace {

enum { PACE, CRISI, GUERRA };

std::unique_ptr<VoloProva> in_volo(double lat, double lon, double sul_terreno, double prua, int livello, int danni, double firma, double ora_h = 11.0, bool segnali = true) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.segnali_0841 = segnali;
    r.firma = firma;
    r.danni = danni;
    r.guasti_avionica = false;
    v->imposta_regole(r);
    if (livello == CRISI) {
        StatoTeatro s;
        s.tensione = 1.0;
        v->imposta_stato(s);
    }
    if (livello == GUERRA) v->guerra_aperta(true);
    if (livello == PACE) v->armi_ferme(true);
    v->imposta_ora(ora_h * 3600.0);
    v->imposta_partenza(lat, lon, sul_terreno, prua);
    v->imposta_sole(290, ora_h, lat, lon);
    v->prova_esercitazione(0);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    v->passo({}, DT);
    return v;
}
void in_cerchio(VoloProva& v, double raggio) { v.aereo_prova().sau_circuito(v.aereo().stato().x + raggio, v.aereo().stato().y, raggio, 1); }
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
bool fra_i_fatti(const VoloProva& v, const std::string& s) {
    return std::any_of(v.fatti_nato().begin(), v.fatti_nato().end(), [&s](const auto& r) { return r.second.find(s) != std::string::npos; });
}
std::string fatti(const VoloProva& v) {
    std::string s;
    for (const auto& f : v.fatti_nato()) s += "\n    " + std::to_string(static_cast<int>(f.first)) + " s  " + f.second;
    return s;
}
std::string storia(const VoloProva& v) {
    std::string s;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == 1) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}
bool nella_storia(const VoloProva& v, const std::string& s) {
    return std::any_of(v.fatti_cielo().begin(), v.fatti_cielo().end(), [&s](const FattoCielo& f) { return f.id_vero == 1 && f.testo.find(s) != std::string::npos; });
}
// PRIZRAK_FOTO_084=cartella: le istantanee della consegna, dalla vista di prova che guarda il soggetto (solo disegno)
void foto(VoloProva& v, const std::string& nome, std::array<double, 3> soggetto, double distanza_m) {
    const char* c = std::getenv("PRIZRAK_FOTO_084");
    if (!c) return;
    v.prova_vista_soggetto(soggetto, distanza_m);
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
    v.prova_vista_soggetto({}, 0.0);
}
std::vector<const ReazioneAerea::Caccia*> coppia_patto(const VoloProva& v) {
    std::vector<const ReazioneAerea::Caccia*> r;
    if (const ReazioneAerea* re = v.reazione())
        for (const auto& c : re->caccia())
            if (c->patto && c->pratica >= 0 && re->per_il_prizrak(c->pratica) && c->fase != ReazioneAerea::Fase::in_attesa) r.push_back(c.get());
    return r;
}

}  // namespace

TEST_CASE("patto nel volo: la regola spenta non crea niente") {
    VoloProva v(DATI);
    RegoleVolo r = v.regole();
    r.patto_084 = false;
    v.imposta_regole(r);
    v.imposta_partenza(50.81, 10.84, 1500.0, 270.0);
    for (int i = 0; i < 120; ++i) v.passo({}, DT);
    CHECK(v.patto() == nullptr);
    CHECK(v.impronta_patto() == 0u);
}

TEST_CASE("patto nel volo, la protezione in pace: attorno alla base, con la firma vera e l'IFF spento, la RDT chiede, Wünsdorf nega e nessuno spara") {
    auto vp = in_volo(50.81, 10.84, 900.0, 0.0, PACE, 0, 1.0);
    VoloProva& v = *vp;
    in_cerchio(v, 3000.0);
    bool sempre_nel_piano = true;
    for (int n = 0; n < 60 * 60 * 9 && !v.schiantato(); ++n) {
        v.passo({}, DT);
        if (n % 60 == 0) sempre_nel_piano = sempre_nel_piano && v.nel_piano_patto();
    }
    INFO("i fatti:" << fatti(v));
    REQUIRE_FALSE(v.schiantato());
    REQUIRE(v.patto());
    CHECK(v.livello_nato() == LivelloNato::pace);
    CHECK(sempre_nel_piano);   // decollo e atterraggio: la zona della base è nel piano
    CHECK(v.patto()->armi().in_posizione() == 3);   // in pace solo il servizio di pace
    CHECK(v.patto()->catena().richieste_rdt() >= 1);
    CHECK(v.patto()->catena().negate() >= 1);
    CHECK(fra_i_fatti(v, "oggetto proprio, non ingaggiare"));
    CHECK(v.patto()->armi().fuoco().empty());
    CHECK(v.impronta_patto() == 0u);
    CHECK(coppia_patto(v).empty());   // e nessun caccia si alza per un oggetto pianificato
}

TEST_CASE("patto nel volo, fuoco amico: in guerra fuori corridoio un SAM dei nostri lancia, e il debriefing dice che cosa è mancato; lo stesso volo dentro il piano passa") {
    // a est di Erfurt, verso ovest, a 1500 m: fuori dalle vie sicure e dalla zona della base, a portata dei Kub di Weimar e di Erfurt
    for (int caso = 0; caso < 3; ++caso) {
        auto vp = in_volo(50.95, 11.50, 1500.0, 270.0, GUERRA, 1, 1000.0);
        VoloProva& v = *vp;
        const auto& s0 = v.aereo().stato();
        const std::vector<std::vector<std::array<double, 2>>> corridoio{{{s0.x + 5000.0, s0.y}, {s0.x - 80000.0, s0.y}}};
        if (caso == 1) v.imposta_corridoi(corridoio, 1e18);   // dentro il piano
        if (caso == 2) v.imposta_corridoi(corridoio, 5.0);    // lo stesso corridoio, a finestra scaduta
        std::array<double, 3> lancio{};
        bool fotografato = false;
        for (int n = 0; n < 60 * 150 && !v.schiantato(); ++n) {
            v.passo({}, DT);
            if (caso == 0 && !fotografato && !v.patto()->armi().missili().empty() && v.patto()->armi().missili().front().o.t > 1.5) {
                const auto& o = v.patto()->armi().missili().front().o;
                foto(v, "sam_del_patto_in_volo", {o.x, o.y, o.z}, 60.0);
                fotografato = true;
            }
        }
        INFO("caso " << caso << "; i fatti:" << fatti(v));
        REQUIRE(v.patto());
        CHECK(v.livello_nato() == LivelloNato::guerra);
        const auto& fuoco = v.patto()->armi().fuoco();
        if (caso == 1) {
            CHECK(fuoco.empty());
            CHECK(v.riga_patto().empty());
            CHECK(v.impronta_patto() == 0u);
            CHECK(fra_i_fatti(v, "oggetto pianificato"));
            continue;
        }
        REQUIRE_FALSE(fuoco.empty());
        CHECK(fuoco.front().perche.find(caso == 0 ? "fuori dal corridoio" : "fuori dalla finestra oraria") != std::string::npos);
        CHECK(nel_registro(v, "LANCIO"));
        CHECK(v.riga_patto().find("Fuoco amico") != std::string::npos);
        CHECK(v.riga_patto().find(caso == 0 ? "fuori dal corridoio" : "fuori dalla finestra oraria") != std::string::npos);
        CHECK(v.riga_patto().find("IFF spento") != std::string::npos);
        CHECK(v.impronta_patto() != 0u);
        // chi ha sparato è nella lista del debriefing, col perché
        bool nella_lista = false;
        for (const FuocoNato& f : v.fuoco_nato()) nella_lista = nella_lista || f.chi == fuoco.front().chi;
        CHECK(nella_lista);
        // un fatto che resta: chi ha sparato ha la sua prova
        CHECK(v.prove().ha(6, ParteProva::patto));
        (void)lancio;
    }
}

TEST_CASE("patto nel volo, contro la NATO: un aereo NATO oltre il confine in pace è seguito e nessuno spara; in guerra un SAM lo ingaggia") {
    for (const int livello : {PACE, GUERRA}) {
        auto vp = in_volo(50.81, 10.84, 900.0, 0.0, livello, 0, 1.0);
        VoloProva& v = *vp;
        in_cerchio(v, 3000.0);
        // da est di Jena verso ovest, a 3000 m: passa a sud di Weimar, verso Erfurt e Seebergen
        v.prova_intruso_nato(50.93, 11.70, 3000.0, 270.0, 230.0);
        int lanci = 0;
        for (int n = 0; n < 60 * 240 && !v.schiantato(); ++n) {
            v.passo({}, DT);
            if (v.patto_contro_nato()) lanci = static_cast<int>(v.patto_contro_nato()->armi().fuoco().size());
        }
        INFO((livello == PACE ? "pace" : "guerra") << "; i fatti:" << fatti(v));
        REQUIRE(v.patto_contro_nato());
        // al Prizrak, dentro il piano, nessuno ha sparato
        CHECK(v.patto()->armi().fuoco().empty());
        if (livello == PACE) {
            CHECK(lanci == 0);
            CHECK(v.intruso_in_volo());
            CHECK(fra_i_fatti(v, "tiene l'aereo della NATO"));
        } else {
            CHECK(lanci >= 1);
            CHECK(v.patto_contro_nato()->armi().fuoco().front().perche.find("NATO") != std::string::npos);
            CHECK((v.patto_abbattuti() >= 1 || fra_i_fatti(v, "danneggiato")));
            std::printf("  contro la NATO in guerra: %d lanci, %d abbattuti\n", lanci, v.patto_abbattuti());
        }
    }
}

// 0.84.1: queste quattro prove sono il rollio d'ala com'era alla 0.84.0, e girano con la regola segnali_0841 SPENTA (come i nastri di prima):
// devono passare com'erano. Lo scambio dei segnali che l'ha sostituito (dossier 37) è provato in prove_segnali_volo.cpp.
// L'identificazione a vista (nodo 57) dentro la catena nuova. Fuori corridoio, in pace, senza rispondere all'autenticazione: i nostri aprono la
// pratica, la coppia di Köthen decolla, la guida da terra la porta sul Prizrak, lo vede e gli si mette di fianco. Col rollio d'ala (tre
// inversioni oltre i 15° in 20 s, col caccia entro 3 km; di notte con le luci accese) il caccia capisce, sette volte su dieci, e rientra senza
// sparare. Senza: il permesso, i razzi davanti, la raffica di sbarramento, e solo allora l'ordine; da lì le armi vere
struct Intercetto {
    bool arrivato = false, riconosciuto = false, razzi = false, raffica = false, ordine = false, sparato = false, rientrati = false;
    int rollii = 0;
    std::string storia, fatti;
};
Intercetto intercetto(bool rollio, double ora_h, int luci) {
    Intercetto r;
    auto vp = in_volo(51.42, 11.70, 3000.0, 0.0, PACE, 1, 1000.0, ora_h, false);
    VoloProva& v = *vp;
    v.prova_luci(luci);
    in_cerchio(v, 8000.0);
    int vicino_da = -1, dopo = 0;
    for (int n = 0; n < 60 * 60 * 30 && !v.schiantato(); ++n) {
        ComandiBanco k;
        const auto& s = v.aereo().stato();
        const double d = v.reazione() ? v.reazione()->caccia_patto_vicino(s.x, s.y, s.z) : 1e18;
        if (d < 2500.0 && vicino_da < 0) vicino_da = n, r.arrivato = true;
        if (rollio && vicino_da >= 0 && !v.protezione_patto().riconosciuto && d < 2800.0) {
            // la cloche da una parte e dall'altra, due secondi e mezzo per parte: l'aereo passa i 15° d'inclinazione a ogni inversione
            k.volo.cloche_analogica = true;
            k.volo.cloche_x = ((n - vicino_da) / 150) % 2 == 0 ? 1.0 : -1.0;
            if ((n - vicino_da) % 150 == 0) ++r.rollii;
        }
        v.passo(k, DT);
        r.riconosciuto = r.riconosciuto || v.protezione_patto().riconosciuto;
        if (v.patto() && !v.patto()->armi().fuoco().empty()) r.sparato = true;
        // dopo il riconoscimento, o dopo il primo colpo, ancora tre minuti e basta
        if (r.riconosciuto || r.sparato) {
            if (++dopo > 60 * 180) break;
        }
    }
    r.razzi = nella_storia(v, "razzi davanti a lui");
    r.raffica = nella_storia(v, "raffica di sbarramento");
    r.ordine = nella_storia(v, "ordine di fuoco");
    r.rientrati = true;
    for (const auto* c : coppia_patto(v)) r.rientrati = r.rientrati && c->fase == ReazioneAerea::Fase::rientro;
    r.storia = storia(v), r.fatti = fatti(v);
    // con la regola spenta non c'è scambio di segnali, e nessun verbale
    CHECK_FALSE(v.segnali_attivi());
    CHECK(v.verbale_segnali().empty());
    if (r.sparato) {
        const FuocoNato& f = v.patto()->armi().fuoco().front();
        CHECK(f.perche.find("razzi e raffica ignorati") != std::string::npos);
        CHECK(v.riga_patto().find("fuori dal corridoio") != std::string::npos);
        CHECK(v.riga_patto().find("codice respinto") != std::string::npos);
    }
    return r;
}

TEST_CASE("patto nel volo, il rollio d'ala di giorno: il caccia arriva, il Prizrak dondola le ali, il caccia lo riconosce e rientra senza sparare") {
    const Intercetto r = intercetto(true, 11.0, 0);
    INFO("la storia dei caccia:" << r.storia << "\n  i fatti:" << r.fatti);
    REQUIRE(r.arrivato);
    CHECK(r.rollii >= 1);
    CHECK(r.riconosciuto);
    CHECK(r.rientrati);
    CHECK_FALSE(r.ordine);
    CHECK_FALSE(r.sparato);
}

TEST_CASE("patto nel volo, senza rollio d'ala di giorno: razzi davanti, raffica di sbarramento, poi l'ordine e le armi vere") {
    const Intercetto r = intercetto(false, 11.0, 0);
    INFO("la storia dei caccia:" << r.storia << "\n  i fatti:" << r.fatti);
    REQUIRE(r.arrivato);
    CHECK_FALSE(r.riconosciuto);
    CHECK(r.razzi);
    CHECK(r.raffica);
    CHECK(r.ordine);
    CHECK(r.sparato);
}

TEST_CASE("patto nel volo, il rollio d'ala di notte: con le luci accese il caccia lo riconosce e rientra; a luci spente non lo vede affatto, né lui né il suo dondolio") {
    const Intercetto acceso = intercetto(true, 23.0, 2);
    INFO("luci accese, la storia dei caccia:" << acceso.storia);
    REQUIRE(acceso.arrivato);
    CHECK(acceso.riconosciuto);
    CHECK(acceso.rientrati);
    CHECK_FALSE(acceso.sparato);
    const Intercetto spento = intercetto(true, 23.0, 0);
    INFO("luci spente, la storia dei caccia:" << spento.storia);
    REQUIRE(spento.arrivato);
    CHECK(spento.rollii >= 3);
    // di notte, a luci spente, il caccia arriva col radar ma non lo vede (la vista di notte su un aereo spento è di poche centinaia di metri): il
    // dondolio non lo vede nessuno, l'identificazione a vista non comincia, e senza quella non ci sono né razzi né raffica né fuoco. È quello che
    // il gioco fa oggi (nodo 53): scritto nella consegna, per il lavoro sui segnali d'intercettazione
    CHECK_FALSE(spento.riconosciuto);
    CHECK_FALSE(spento.razzi);
    CHECK_FALSE(spento.ordine);
    CHECK_FALSE(spento.sparato);
}

// Correzione 0.84.1 (D61): le prove dentro il volo rimaste dal nodo 84. Il blocco del Parol' e l'IFF PERICOLO coi reparti, i radar e il terreno
// veri: in guerra, fuori dal piano, a nord di Mühlhausen verso sud, dentro la portata dei Buk di Mühlhausen, Bad Langensalza e Gotha (che hanno
// l'interrogatore Parol') e dei Kub (che hanno il Kremniy, muto col Parol')
TEST_CASE("patto nel volo, il Parol' e l'IFF PERICOLO (0.84.1): in guerra fuori dal piano i Buk lanciano a IFF spento; col Parol' giusto non lanciano; in PERICOLO nemmeno, e Wünsdorf avvia il soccorso") {
    for (int caso = 0; caso < 3; ++caso) {
        // 0: IFF spento; 1: Parol' acceso col codice giusto; 2: IFF PERICOLO
        auto vp = in_volo(51.42, 10.52, 3000.0, 170.0, GUERRA, 1, 1000.0);
        VoloProva& v = *vp;
        if (caso >= 1) v.prova_iff(true, VoloProva::IFF_CODICE_GIUSTO);
        if (caso == 2) v.prova_pannello("iff_pericolo", 1);
        bool fuori_dal_piano = false;
        for (int n = 0; n < 60 * 200 && !v.schiantato(); ++n) {
            v.passo({}, DT);
            if (n == 600) fuori_dal_piano = !v.nel_piano_patto();
        }
        INFO("caso " << caso << "; i fatti:" << fatti(v));
        REQUIRE(v.patto());
        CHECK(fuori_dal_piano);
        int dai_buk = 0, dagli_altri = 0;
        for (const FuocoNato& f : v.patto()->armi().fuoco()) (f.chi.find("Buk") != std::string::npos ? dai_buk : dagli_altri) += 1;
        std::printf("  Parol' nel volo, caso %d: %d lanci dei Buk, %d degli altri\n", caso, dai_buk, dagli_altri);
        if (caso == 0) {
            CHECK(dai_buk >= 1);
            CHECK(v.riga_patto().find("IFF spento") != std::string::npos);
        } else {
            // chi sente il Parol' e riceve la risposta giusta non lancia, a qualsiasi tensione
            CHECK(dai_buk == 0);
            CHECK(fra_i_fatti(v, "interroga col Parol': risposta giusta"));
            CHECK(v.protezione_patto().iff_parol);
        }
        if (caso == 2) {
            CHECK(v.iff_pericolo());
            CHECK(v.protezione_patto().iff_pericolo);
            CHECK(v.prove().ha_chiave("est_catena:soccorso"));
        }
    }
}

TEST_CASE("patto nel volo: due voli uguali con un fuoco amico danno la stessa impronta; un nastro con un ingaggio del Patto si rigioca fedele; regola spenta, niente") {
    // lo stesso volo del fuoco amico, 100 secondi: registrato, passato per i byte del file e rigiocato
    const auto vola_cosi = [](bool regola, RegistroComandi* reg, const RegistroComandi* da, std::vector<std::uint64_t>* controlli) {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r = v->regole();
        r.firma = 1000.0, r.danni = 1, r.guasti_avionica = false, r.patto_084 = regola;
        v->imposta_regole(r);
        v->guerra_aperta(true);
        v->imposta_partenza(50.95, 11.50, 1500.0, 270.0);
        for (int i = 0; i < 60 * 100; ++i) {
            ComandiBanco k;
            if (da) k = da->al_passo(i);
            else k.volo.quota = i == 0;
            v->passo(k, DT);
            if (reg) {
                reg->aggiungi(k, v->ultimo_brandeggio());
                if (reg->passi() % RegistroComandi::PASSI_CONTROLLO == 0) reg->controllo(v->impronta());
            }
            if (controlli && (i + 1) % RegistroComandi::PASSI_CONTROLLO == 0) controlli->push_back(v->impronta());
        }
        return v;
    };
    RegistroComandi reg;
    reg.testa.versione = PRIZRAK_VERSIONE;
    reg.testa.missione = "porta_aperta";
    const auto a = vola_cosi(true, &reg, nullptr, nullptr);
    REQUIRE(a->patto());
    REQUIRE_FALSE(a->patto()->armi().fuoco().empty());
    CHECK(a->impronta_patto() != 0u);
    const auto b = vola_cosi(true, nullptr, nullptr, nullptr);
    CHECK(a->impronta() == b->impronta());
    CHECK(a->impronta_patto() == b->impronta_patto());
    const RegistroComandi letto = RegistroComandi::da_byte(reg.in_byte());
    std::vector<std::uint64_t> rivisti;
    const auto c = vola_cosi(true, nullptr, &letto, &rivisti);
    REQUIRE(letto.controlli().size() == rivisti.size());
    CHECK(rivisti.size() >= 6);
    CHECK(letto.controlli() == rivisti);
    CHECK(c->impronta() == a->impronta());
    MESSAGE("ingaggio del Patto rigiocato dal nastro: " << c->patto()->armi().fuoco().size() << " lanci o raffiche, impronta " << c->impronta());
    // con la regola spenta le difese del Patto sono quelle della 0.83: nessun reparto nuovo, nessuna impronta
    const auto d = vola_cosi(false, nullptr, nullptr, nullptr);
    CHECK(d->patto() == nullptr);
    CHECK(d->impronta_patto() == 0u);
    CHECK(d->impronta() != a->impronta());
}

TEST_CASE("patto foto: un pezzo che spara visto da fuori e il debriefing d'un fuoco amico con la causa (solo con PRIZRAK_FOTO_084)") {
    const char* dove = std::getenv("PRIZRAK_FOTO_084");
    if (!dove) return;
    // quattro Shilka della NVA in fila sotto la rotta, in guerra, fuori dal piano: chi decide di sparare (0,4 per incontro) si fotografa
    {
        auto vp = in_volo(50.95, 11.50, 350.0, 270.0, GUERRA, 1, 1000.0);
        VoloProva& v = *vp;
        const auto& s = v.aereo().stato();
        std::vector<int> pezzi;
        for (int i = 0; i < 4; ++i) pezzi.push_back(v.patto_per_prova()->armi().aggiungi_pezzo("shilka_nva", s.x - 5000.0 - 1500.0 * i, s.y + 250.0, "Shilka della NVA " + std::to_string(i + 1), 90.0));
        bool fatta = false;
        for (int n = 0; n < 60 * 90 && !fatta; ++n) {
            v.passo({}, DT);
            if (v.patto()->armi().proietti().in_volo() < 12) continue;
            for (const int k : pezzi) {
                const PezzoNato& q = v.patto()->armi().pezzi()[static_cast<std::size_t>(k)];
                if (q.colpi_raffica > 0 && !fatta) {
                    const auto& a = v.aereo().stato();
                    // dalla parte opposta all'aereo, un poco in alto: il pezzo in primo piano e i traccianti che salgono
                    const double dx = q.x - a.x, dy = q.y - a.y, d = std::max(std::hypot(dx, dy), 1.0);
                    v.prova_vista_da({q.x + dx / d * 45.0, q.y + dy / d * 45.0 + 12.0, q.z + 9.0}, {q.x - dx / d * 60.0, q.y - dy / d * 60.0, q.z + 25.0});
                    Tela t;
                    v.disegna(t, 1.0, {});
                    t.salva_bmp(std::string(dove) + "/shilka_che_spara.bmp", v.palette());
                    v.prova_vista_soggetto({}, 0.0);
                    fatta = true;
                }
            }
        }
        CHECK(fatta);
    }
    // il debriefing: «Porta aperta» volata dal pilota di prova, con una batteria Kub dei nostri messa sulla sua strada quando è fuori dal
    // corridoio (a ovest del confine non ce ne sono: è un pezzo di prova, per avere la pagina con la causa)
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        PilotaProva pilota;
        PilotaProva::regole(m.opzioni_gioco().regole);
        m.opzioni_gioco().regole.danni = 1;
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) {
            if (i == 60 * 215) {
                const auto& s = m.volo().aereo().stato();
                const auto vel = m.volo().aereo().verso_mondo({s.u, s.v, s.w});
                const double vv = std::max(std::hypot(vel[0], vel[1]), 1.0);
                if (DifesaPatto* p = m.volo().patto_per_prova()) p->armi().aggiungi_pezzo("kub", s.x + vel[0] / vv * 14000.0 + 1500.0, s.y + vel[1] / vv * 14000.0, "batteria Kub di prova");
            }
            m.passo(pilota.comandi(m.volo()), DT);
        }
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        MESSAGE("debriefing d'un fuoco amico: " << m.volo().riga_patto());
        m.pagina_debriefing(0);
        Tela t;
        m.disegna(t, 0.0, {});
        t.salva_bmp(std::string(dove) + "/debriefing_fuoco_amico.bmp", m.palette());
        CHECK_FALSE(m.volo().riga_patto().empty());
    }
}
