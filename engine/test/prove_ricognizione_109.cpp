#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "doctest.h"
#include "fascicolo_bersaglio.hpp"
#include "grafica/tela.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "replay.hpp"
#include "ricognizione.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "tavolo_luminoso.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 109 (regola ricognizione_109; docs/07 §6 «Nodo 109»; docs/05 §6.3, §8.1, §9, §10, §12; dossier 18 §2.1, §11.1, §11.5; dossier 08 §4.9;
// decisioni C5, C8, C13): il tipo di missione «ricognizione» e «Occhio della Rhön». Le prove: il foglio letto e riscritto; il giudizio puro (le
// soglie del voto, la traccia oltre 30 s, «visti», l'ascolto che smentisce il fascicolo, le esche contate, la dichiarazione); la missione volata
// dal pilota di prova di ricognizione, riuscita col lavoro del tavolo e fallita quando il centro la tiene oltre 30 s; la batteria spostata e le
// esche solo lì; il fascicolo con lo schizzo; l'assistenza spenta di serie; «Porta aperta» con l'impronta, l'esito e il voto di sempre.
namespace {
const std::string DATI_R = PRIZRAK_DATI;
constexpr double DT_R = 1.0 / 60.0;

std::string esa_r(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

DatiTavolo dati_r() { return DatiTavolo::carica(DATI_R + "/sensori/tavolo.toml"); }

// «Occhio della Rhön» volata dal pilota di prova di ricognizione (quote: nelle valli, sopra B, da quanto lontano)
std::unique_ptr<ScenaMissione> occhio(double bassa = 90.0, double sopra = 215.0, double salita = 1200.0, bool regola = true) {
    auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/occhio_della_rhon.toml");
    m->opzioni_gioco().regole.ricognizione_109 = regola;
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_R);
    PilotaRicognizione pilota(bassa, sopra, salita);
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_R);
    return m;
}

std::unique_ptr<ScenaMissione> porta_aperta_r(bool regola) {
    auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.ricognizione_109 = regola;
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_R);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_R);
    return m;
}

// il tavolo del pilota: ogni pezzo del bersaglio che un fotogramma lascia rilevare, rilevato; ogni esca che si legge, detta esca; il rapporto
// rapido giusto. Come farebbe a mano (le marche passano dalla stessa struttura del menù, provata dal nodo 108)
void lavora_il_tavolo(ScenaMissione& m) {
    LavoroTavolo& l = m.lavoro_tavolo();
    l.marche.clear();
    const FascicoloBersaglio& fa = m.volo().fascicolo_bersaglio();
    std::vector<std::string> fatti;
    for (const FotoTavolo& f : m.foto_del_tavolo()) {
        if (!f.oggetti) continue;
        for (const OggettoFkp& o : *f.oggetti) {
            if (o.u < 0.0 || o.lettura < LetturaFkp::rilevato || std::hypot(o.x - fa.x, o.y - fa.y) > fa.raggio_m + 30.0) continue;
            if (std::find(fatti.begin(), fatti.end(), o.chi) != fatti.end()) continue;
            fatti.push_back(o.chi);
            MarcaTavolo q;
            q.rullo = f.rullo, q.fotogramma = f.indice, q.u = o.u, q.v = o.v;
            q.livello = o.esca ? LetturaFkp::identificato : LetturaFkp::rilevato;
            if (o.esca) q.tipo = TIPO_ESCA;
            l.marche.push_back(q);
        }
    }
    RigaRapido r;
    r.bersaglio = 0;
    r.classe = "radar";
    r.quadrato = quadrato_km(fa.x, fa.y);
    r.ora_s = 200.0;
    l.rapido = {r};
    l.rapido_fatto = true, l.rapido_saltato = false, l.sviluppato = true;
    m.chiudi_rientro();
}

}  // namespace

TEST_CASE("ricognizione 1.5.0: il foglio di «Occhio della Rhön» si legge, si riscrive uguale (l'editor) e rifiuta i fogli sbagliati") {
    const VoloProva vt(DATI_R);
    const Terreno& t = vt.terreno();
    const DatiMissione d = DatiMissione::carica(DATI_R + "/missioni/occhio_della_rhon.toml", t);
    const DatiRicognizione& r = d.ricognizione;
    REQUIRE(r.attivo);
    CHECK(r.tipo == "sorvolo_negabile");
    CHECK(r.traccia_massima_s == 30.0);
    REQUIRE(r.eei.size() == 5u);
    CHECK(r.eei[0].compito == CompitoEei::rilevare);
    CHECK(r.eei[1].compito == CompitoEei::identificare);
    CHECK(r.eei[1].dichiarata);
    CHECK(r.eei[2].compito == CompitoEei::contare);
    CHECK(r.eei[3].compito == CompitoEei::ascoltare);
    CHECK(r.eei[3].radar == "CWAR");
    CHECK(r.eei[4].radar == "TPS-43E");
    REQUIRE(r.sposta.size() == 1u);
    CHECK(r.sposta[0].posto == "missione");
    CHECK(std::abs(r.sposta[0].dxy()[0] - 565.685) < 0.01);
    CHECK(std::abs(r.sposta[0].dxy()[1] - 565.685) < 0.01);
    CHECK(r.esche == std::vector<std::string>{"lanciatore A3", "lanciatore B3"});
    CHECK(d.primari.empty());
    CHECK(d.giorno_foglio == 276);   // il 3 ottobre 1986
    CHECK(d.conflitto.ammessi[0]);   // solo guerra fredda
    CHECK_FALSE(d.conflitto.ammessi[1]);
    CHECK_FALSE(d.conflitto.ammessi[2]);
    CHECK_FALSE(d.conflitto.ammessi[3]);
    CHECK_FALSE(d.conflitto.non_offerta[1].empty());
    // l'editor: riscritto e riletto, la stessa sezione
    const DatiMissione e = DatiMissione::carica("riscritto.toml", t, d.in_toml());
    CHECK(e.ricognizione == d.ricognizione);
    // i fogli sbagliati
    const std::string base = "nome = \"x\"\n[partenza]\nlat = 50.5\nlon = 10.4\n[[rotta]]\nnome = \"B\"\nlat = 50.2\nlon = 10.1\ntempo_s = 100\n[obiettivi]\n";
    CHECK_THROWS(DatiMissione::carica("a.toml", t, base));   // né bersagli né ricognizione
    CHECK_NOTHROW(DatiMissione::carica("b.toml", t, base + "[ricognizione]\n[[ricognizione.eei]]\nnome = \"e\"\ncompito = \"rilevare\"\ncategoria = \"difese\"\n"));
    CHECK_THROWS(DatiMissione::carica("c.toml", t, base + "[ricognizione]\n"));
    CHECK_THROWS(DatiMissione::carica("d.toml", t, base + "[ricognizione]\n[[ricognizione.eei]]\nnome = \"e\"\ncompito = \"guardare\"\ncategoria = \"difese\"\n"));
    CHECK_THROWS(DatiMissione::carica("e.toml", t, base + "[ricognizione]\n[[ricognizione.eei]]\nnome = \"e\"\ncompito = \"ascoltare\"\ncategoria = \"difese\"\n"));
    CHECK_THROWS(DatiMissione::carica("f.toml", t, base + "[ricognizione]\n[[ricognizione.eei]]\nnome = \"e\"\ncompito = \"rilevare\"\n"));
    CHECK_THROWS(DatiMissione::carica("g.toml", t, base + "[ricognizione]\nsoglie = [0.2, 0.5, 0.8]\n[[ricognizione.eei]]\nnome = \"e\"\ncompito = \"rilevare\"\ncategoria = \"difese\"\n"));
}

TEST_CASE("ricognizione 1.5.0: il giudizio dal valore dell'informazione, con le soglie; la traccia oltre la soglia, «visti», l'aereo perso; ascolto, esche, dichiarazione") {
    const DatiTavolo d = dati_r();
    DatiRicognizione dr;
    dr.attivo = true;
    dr.traccia_massima_s = 30.0;
    Eei foto;
    foto.nome = "batteria", foto.compito = CompitoEei::rilevare, foto.modelli = {"PAR"}, foto.categoria = "difese";
    Eei conta = foto;
    conta.nome = "lanciatori", conta.compito = CompitoEei::contare, conta.modelli = {"LANCIATORE"};
    Eei ascolto;
    ascolto.nome = "cwar", ascolto.compito = CompitoEei::ascoltare, ascolto.radar = "CWAR", ascolto.categoria = "difese";
    Eei id;
    id.nome = "identificata", id.compito = CompitoEei::identificare, id.modelli = {"HPI"}, id.dichiarata = true, id.peso = 4.0;
    dr.eei = {foto, conta, ascolto, id};
    CHECK(livello_del_compito(CompitoEei::rilevare) == 1);
    CHECK(livello_del_compito(CompitoEei::identificare) == 3);
    CHECK(livello_del_compito(CompitoEei::contare) == 1);
    CHECK(livello_del_compito(CompitoEei::ascoltare) == 0);
    // il valore del nodo 108, voce per voce, ai tre livelli: qui lo stesso
    const auto voce = [](const std::string& n, int pezzi, int coperti, double qual, double giu, double nuovo) {
        RigaValore r;
        r.voce = n, r.pezzi = pezzi, r.coperti = coperti, r.qualita = qual, r.giustezza = giu, r.nuovo = nuovo;
        return r;
    };
    FattiRicognizione f;
    f.dati = &dr;
    for (auto& v : f.valore) v.voci = {voce("PAR", 1, 1, 1.0, 1.0, 1.0), voce("LANCIATORE", 4, 4, 1.0, 1.0, 1.0), voce("HPI", 2, 0, 0.0, 0.0, 1.0)};
    AnalisiElint a;
    a.nome = "AN/MPQ-55 CWAR", a.righe = 30, a.a_km = 2.0, a.b_km = 1.0, a.ex = 0.0, a.ey = 0.0, a.rx = 100.0, a.ry = 0.0;
    f.elint = {a};
    // pieno: 2 + 2 + 2 + 4 = 10. La batteria 2, i lanciatori senza esche 2, l'ascolto 2, l'identificazione niente
    GiudizioRicognizione g = giudica_ricognizione(f, d);
    REQUIRE(g.righe.size() == 4u);
    CHECK(g.pieno == 10.0);
    CHECK(g.righe[0].valore == doctest::Approx(2.0));
    CHECK(g.righe[1].valore == doctest::Approx(2.0));
    CHECK(g.righe[2].valore == doctest::Approx(2.0));
    CHECK(g.righe[2].dentro);
    CHECK(g.righe[3].valore == 0.0);
    CHECK(g.parte == doctest::Approx(0.6));
    CHECK(g.esito == 1);
    CHECK(g.voto_base == 4);
    // la dichiarazione giusta in volo con due criteri su tre: l'identificazione vale 4 × 2/3
    f.dichiarazioni = {{0, true, 2, 3}};
    g = giudica_ricognizione(f, d);
    CHECK(g.righe[3].da_dichiarazione);
    CHECK(g.righe[3].valore == doctest::Approx(4.0 * 2.0 / 3.0));
    CHECK(g.parte == doctest::Approx((6.0 + 8.0 / 3.0) / 10.0));
    CHECK(g.voto_base == 5);
    // un'esca presa per vera in volo: −1 × peso
    f.dichiarazioni = {{2, true, 3, 3}};
    g = giudica_ricognizione(f, d);
    CHECK(g.righe[3].valore == doctest::Approx(-4.0));
    CHECK(g.parte == doctest::Approx(0.2));
    CHECK(g.esito == 2);
    CHECK(g.voto_base == 2);   // 0,2 sotto la soglia del 3 (0,25): parziale col 2
    f.dichiarazioni.clear();
    // le esche da contare: due lette, una detta esca → × 0,75
    f.esche_viste = {{"LANCIATORE", 2}};
    f.esche_dette = {{"LANCIATORE", 1}};
    g = giudica_ricognizione(f, d);
    CHECK(g.righe[1].esche == doctest::Approx(0.75));
    CHECK(g.righe[1].valore == doctest::Approx(1.5));
    f.esche_viste.clear(), f.esche_dette.clear();
    // l'ellisse che lascia fuori il posto del fascicolo e ha dentro il radar: smentisce il satellite, vale il doppio
    f.fascicolo_spostato = true, f.fascicolo_x = 0.0, f.fascicolo_y = 0.0, f.fascicolo_fx = -566.0, f.fascicolo_fy = -2600.0;
    g = giudica_ricognizione(f, d);
    CHECK(g.righe[2].nuovo == d.nuovo_contro_noto);
    CHECK(g.righe[2].valore == doctest::Approx(4.0));
    // l'ellisse che non ha dentro il radar: un'informazione falsa
    f.elint[0].rx = 5000.0;
    g = giudica_ricognizione(f, d);
    CHECK_FALSE(g.righe[2].dentro);
    CHECK(g.righe[2].valore < 0.0);
    f.elint[0].rx = 100.0;
    // la traccia: 30 s si possono, 30,5 no; e allora fallita col 2, comunque siano le foto
    f.traccia_s = 30.0;
    CHECK(giudica_ricognizione(f, d).esito == 1);
    f.traccia_s = 30.5;
    g = giudica_ricognizione(f, d);
    CHECK(g.tracciato_oltre);
    CHECK(g.esito == 3);
    CHECK(g.voto_base == 2);
    f.traccia_s = 0.0;
    // «visti»: tracciati abbassa il politico; identificati a vista in pace è il fallimento; in guerra limitata no
    for (auto& v : f.valore) v.politico = 0.4;
    g = giudica_ricognizione(f, d);
    CHECK(g.politico == doctest::Approx(0.4));
    CHECK(g.esito == 2);
    f.visti = Visti::identificati;
    CHECK(giudica_ricognizione(f, d).esito == 3);
    f.gradino = Gradino::guerra_limitata;
    CHECK(giudica_ricognizione(f, d).esito != 3);
    f.gradino = Gradino::guerra_fredda, f.visti = Visti::no;
    for (auto& v : f.valore) v.politico = 1.0;
    // le soglie: 5 da 0,8, 4 da 0,5, 3 da 0,25, poi 2; niente, fallita col 2; l'aereo perso 1
    const auto voto_con = [&](double par) {
        FattiRicognizione q = f;
        q.elint.clear();
        for (auto& v : q.valore) v.voci = {voce("PAR", 1, 1, 1.0, par, 1.0)};
        DatiRicognizione x = dr;
        x.eei = {foto};
        q.dati = &x;
        return giudica_ricognizione(q, d);
    };
    CHECK(voto_con(0.9).voto_base == 5);
    CHECK(voto_con(0.6).voto_base == 4);
    CHECK(voto_con(0.3).voto_base == 3);
    CHECK(voto_con(0.3).esito == 2);
    CHECK(voto_con(0.1).voto_base == 2);
    CHECK(voto_con(0.0).esito == 3);
    f.aereo_perso = true;
    CHECK(giudica_ricognizione(f, d).voto_base == 1);
}

TEST_CASE("ricognizione 1.5.0: «Occhio della Rhön» col pilota di prova di ricognizione, riuscita col tavolo; traccia sotto i 30 s, batteria spostata, esche, fascicolo, assistenza spenta") {
    auto pm = occhio();
    ScenaMissione& m = *pm;
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const VoloProva& v = m.volo();
    const Missione& mi = m.missione();
    REQUIRE(mi.ricognizione());
    MESSAGE("Occhio della Rhön: ", m.passi(), " passi, impronta ", esa_r(m.impronta()), ", ", mi.tempo(), " s, traccia tenuta ", mi.traccia_tenuta_s(), " s");
    CHECK(mi.fine() == FineMissione::rientro);
    // la notte del foglio, senza Luna: il 3 ottobre 1986
    CHECK(m.giorno_del_volo() == 276);
    // l'assistenza «nome automatico» spenta di serie, sul nastro
    CHECK_FALSE(v.regole().nome_automatico);
    CHECK(m.registro().testa.regole.find("r_nome_automatico=0") != std::string::npos);
    // la traccia: sotto i 30 s
    CHECK(mi.traccia_tenuta_s() > 0.0);
    CHECK(mi.traccia_tenuta_s() <= 30.0);
    // la batteria spostata 800 m a nord-est e due lanciatori su sei esche fredde
    const Istanza* hpi = nullptr;
    int esche = 0, lanciatori = 0;
    for (const auto& e : v.difesa()->elementi()) {
        if (!e.posto.empty()) continue;
        if (e.nome == "HPI della sezione A") hpi = &v.difesa()->istanze()[e.istanza];
        if (e.ruolo == "lanciatore") ++lanciatori, esche += e.esca;
        if (e.esca) CHECK(e.missili == 0);
    }
    CHECK(lanciatori == 6);
    CHECK(esche == 2);
    REQUIRE(hpi);
    // la stessa batteria in «Porta aperta» è al posto di sempre
    {
        VoloProva w(DATI_R);
        const Istanza* h0 = nullptr;
        for (const auto& e : w.difesa()->elementi())
            if (e.nome == "HPI della sezione A") h0 = &w.difesa()->istanze()[e.istanza];
        REQUIRE(h0);
        CHECK(std::abs(hpi->x - h0->x - 565.685) < 0.01);
        CHECK(std::abs(hpi->y - h0->y - 565.685) < 0.01);
        for (const auto& e : w.difesa()->elementi()) CHECK_FALSE(e.esca);
    }
    // il fascicolo: satellite di 11 giorni a 1 m del pomeriggio, schizzo di 3 giorni con le sue parole, la batteria dov'era
    const FascicoloBersaglio& fa = v.fascicolo_bersaglio();
    REQUIRE(fa.c_e);
    const auto fonte = [&](const std::string& g) -> const FonteFasc* {
        for (const FonteFasc& q : fa.fonti)
            if (q.genere == g) return &q;
        return nullptr;
    };
    REQUIRE(fonte("satellite"));
    REQUIRE(fonte("agente"));
    CHECK(fonte("satellite")->eta_giorni == 11.0);
    CHECK(fonte("satellite")->qualita_m == 1.0);
    CHECK(fa.pass_ora == 15.5);
    CHECK(fa.pass_sole_el > 10.0);   // le ombre del pomeriggio
    CHECK(fonte("agente")->eta_giorni == 3.0);
    CHECK(fonte("agente")->nota == "batteria spostata 800 m a nord-est, nel bosco");
    CHECK(fa.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)]);
    CHECK(std::abs(fa.fx - (fa.x - 565.685)) < 1.0);
    CHECK(std::abs(fa.fy - (fa.y - 565.685)) < 1.0);
    for (const ElementoFasc& e : fa.elementi)
        if (e.nome == "M192 lanciatore trinato") CHECK(e.quanti == 4);   // le esche il fascicolo non le ha
    CHECK(fa.esche.size() == 2u);
    // la dichiarazione in volo, giusta: il pilota ha guardato dove dice lo schizzo, non dove dice il satellite
    REQUIRE_FALSE(v.dichiarazioni().empty());
    CHECK(v.dichiarazioni().front().verita == Verita::giusta);
    // il giudizio prima del tavolo: niente marche, i pezzi visti valgono −1
    REQUIRE(mi.giudizio_ricognizione());
    const double prima = mi.giudizio_ricognizione()->totale;
    // il tavolo: il pilota marca ciò che vede, dice le esche, il rapporto rapido giusto; il voto viene dal valore
    lavora_il_tavolo(m);
    REQUIRE(mi.giudizio_ricognizione());
    const GiudizioRicognizione& g = *mi.giudizio_ricognizione();
    for (const std::string& r : g.righe_testo()) MESSAGE(r);
    CHECK(g.totale > prima);
    CHECK(g.righe[1].da_dichiarazione);
    CHECK(g.righe[1].nuovo == dati_r().nuovo_contro_noto);   // l'identificazione smentisce il satellite: vale il doppio
    CHECK(g.righe[3].sentito);
    CHECK(g.righe[4].sentito);
    CHECK_FALSE(g.tracciato_oltre);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() >= 4);
    CHECK(m.registro().testa.voto == mi.voto());
    // il nastro rigiocato: fedele, la stessa traccia tenuta; col lavoro del tavolo riletto, lo stesso giudizio
    const std::string tav = (std::filesystem::temp_directory_path() / "prizrak_prova_109_occhio.tav").string();
    m.salva_tavolo(tav);
    const RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
    if (const char* q = std::getenv("PRIZRAK_NASTRO_109")) {
        m.registro().salva(q);
        m.salva_tavolo(file_tavolo(q));
    }
    ScenaReplay r(DATI_R, n);
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    ScenaMissione& w = r.dal_vivo();
    CHECK_FALSE(w.volo().regole().nome_automatico);
    CHECK(w.missione().traccia_tenuta_s() == mi.traccia_tenuta_s());
    w.carica_tavolo(tav);
    REQUIRE(w.missione().giudizio_ricognizione());
    CHECK(w.missione().giudizio_ricognizione()->totale == g.totale);
    CHECK(w.missione().voto() == mi.voto());
    std::filesystem::remove(tav);
}

TEST_CASE("ricognizione 1.5.0: «Occhio della Rhön» fallita se il centro di controllo tiene la traccia oltre 30 s, anche col tavolo fatto") {
    // lo stesso volo, ma sopra B a 260 m già da 5 km: il PAR e il CWAR lo tengono a lungo
    auto pm = occhio(120.0, 260.0, 5000.0);
    ScenaMissione& m = *pm;
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const Missione& mi = m.missione();
    MESSAGE("alto da lontano: traccia tenuta ", mi.traccia_tenuta_s(), " s");
    CHECK(mi.traccia_tenuta_s() > 30.0);
    lavora_il_tavolo(m);
    REQUIRE(mi.giudizio_ricognizione());
    CHECK(mi.giudizio_ricognizione()->tracciato_oltre);
    CHECK(mi.esito() == EsitoMissione::fallita);
    CHECK(mi.voto() <= 2);
}

TEST_CASE("ricognizione 1.5.0: l'assistenza «nome automatico» in ricognizione si accende dalle opzioni ed è segnata; la regola spenta non offre il foglio") {
    ScenaMissione m(DATI_R, DATI_R + "/missioni/occhio_della_rhon.toml");
    m.opzioni_gioco().nome_automatico_ricognizione = true;
    ComandiBanco c;
    c.conferma = true;
    m.passo(c, DT_R);
    CHECK(m.volo().regole().nome_automatico);
    CHECK(m.registro().testa.regole.find("r_nome_automatico=1") != std::string::npos);
    // le altre missioni non la guardano
    ScenaMissione p(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
    p.opzioni_gioco().nome_automatico_ricognizione = true;
    p.opzioni_gioco().regole.nome_automatico = false;
    p.passo(c, DT_R);
    CHECK_FALSE(p.volo().regole().nome_automatico);
    CHECK_FALSE(p.missione_di_ricognizione());
}

TEST_CASE("ricognizione 1.5.0: «Porta aperta» col pilota di prova, impronta 6A78DFAAD2A08B30, PARZIALE 3 a regola accesa e spenta; nessun giudizio di ricognizione") {
    for (const bool regola : {true, false}) {
        auto pm = porta_aperta_r(regola);
        ScenaMissione& m = *pm;
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        MESSAGE("regola ricognizione_109 ", regola ? "accesa" : "spenta", ": ", m.passi(), " passi, impronta ", esa_r(m.impronta()));
        CHECK(m.passi() == 28776u);
        CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m.missione().esito() == EsitoMissione::parziale);
        CHECK(m.missione().voto() == 3);
        CHECK(std::abs(m.missione().tempo() - 479.6) < 0.05);
        CHECK_FALSE(m.missione().ricognizione());
        CHECK_FALSE(m.missione().giudizio_ricognizione());
        CHECK(m.volo().mondo_missione().vuoto());
        for (const auto& e : m.volo().difesa()->elementi()) CHECK_FALSE(e.esca);
        // il tavolo chiuso non cambia voto né esito d'una missione d'attacco
        m.chiudi_rientro();
        CHECK(m.missione().esito() == EsitoMissione::parziale);
        CHECK(m.missione().voto() == 3);
    }
    // un nastro di prima della 1.5.0: la regola si spegne
    auto pm = porta_aperta_r(true);
    RegistroComandi n = RegistroComandi::da_byte(pm->registro().in_byte());
    n.testa.versione = "1.4.0";
    ScenaReplay q(DATI_R, n);
    q.completa();
    CHECK_FALSE(q.divergenza());
    CHECK_FALSE(q.dal_vivo().opzioni_gioco().regole.ricognizione_109);
    CHECK(q.dal_vivo().opzioni_gioco().regole.tavolo_108);
}

TEST_CASE("ricognizione 1.5.0, le istantanee per la consegna (solo con PRIZRAK_FOTO_109=cartella): briefing, fascicolo con lo schizzo, IR a righe, tavolo con le esche, debriefing") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_109");
    if (!cartella) return;
    const std::string dove = cartella;
    Tela t;
    {
        ScenaMissione b(DATI_R, DATI_R + "/missioni/occhio_della_rhon.toml");
        b.disegna(t, 1.0, {});
        t.salva_bmp(dove + "/1_briefing.bmp", b.palette());
        b.apri_fascicolo(1);
        b.disegna(t, 1.0, {});
        t.salva_bmp(dove + "/2_fascicolo_schizzo.bmp", b.palette());
        b.apri_fascicolo(4);
        b.disegna(t, 1.0, {});
        t.salva_bmp(dove + "/3_fascicolo_criteri.bmp", b.palette());
    }
    auto pm = occhio();
    ScenaMissione& m = *pm;
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    // il fotogramma dell'IR a righe con più pezzi della batteria
    int k_ir = 0, meglio = -1;
    for (const FotoTavolo& f : m.foto_del_tavolo())
        if (f.rullo == RulloTavolo::ir && f.oggetti && static_cast<int>(f.oggetti->size()) > meglio) meglio = static_cast<int>(f.oggetti->size()), k_ir = f.indice;
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO);
    m.rullo_debriefing(3);
    m.foto_debriefing(k_ir);
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/4_ir_a_righe.bmp", m.palette());
    // il tavolo con le esche marcate
    lavora_il_tavolo(m);
    m.apri_rientro(ScenaMissione::Rientro::tavolo);
    m.scegli_foto_tavolo(RulloTavolo::ir, k_ir);
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/5_tavolo_esche.bmp", m.palette());
    m.chiudi_rientro();
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/6_valore_e_voto.bmp", m.palette());
    m.pagina_debriefing(0);
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/7_debriefing_voto.bmp", m.palette());
}
