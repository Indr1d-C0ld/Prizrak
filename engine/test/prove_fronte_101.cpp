#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "nato.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 101 (regola fronte_101; docs/09 E6 e D84; visione §4.1; dossier 05 §2 e §8.2, 06 §6, 13 §2.5–§2.6 e §8.5): l'operazione aerea di fronte,
// seconda parte, col teatro già in guerra aperta. Le prove: i numeri del file; il J/N del disturbo su un radar, e niente senza disturbatori; il
// calendario della 0.101 (i Mi-8PPA da Cochstedt a 1000 m, gli altri voli identici); nel volo il disturbo acceso e spento con la scoperta del
// Prizrak misurata; un'ondata ingaggiata dalle difese NATO, con le scorte in comune; il fuoco amico «fuori dal corridoio o senza IFF»; a regola
// spenta il cielo di guerra della 0.98; «Porta aperta» con l'impronta di oggi.
namespace {
const std::string DATI_F = PRIZRAK_DATI;
constexpr double DT_F = 1.0 / 60.0;

const Terreno& terreno_f() {
    static const Terreno t = Terreno::carica(DATI_F + "/terreno/fulda");
    return t;
}
ComandiBanco invio_f() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
std::unique_ptr<ScenaMissione> in_guerra_f(const std::string& foglio, double ora_h, bool regola = true) {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/" + foglio + ".toml");
    m->opzioni_gioco().regole.fronte_101 = regola;
    StatoTeatro st;
    st.sortite = 1, st.ora_h = ora_h, st.guerra_aperta = true;
    m->imposta_stato(st);
    m->ricarica();
    return m;
}
bool nei_fatti_f(const VoloProva& v, const std::string& a, const std::string& b = {}) {
    for (const auto& f : v.fatti_nato())
        if (f.second.find(a) != std::string::npos && (b.empty() || f.second.find(b) != std::string::npos)) return true;
    return false;
}
int quanti_fatti_f(const VoloProva& v, const std::string& a) {
    int n = 0;
    for (const auto& f : v.fatti_nato()) n += f.second.find(a) != std::string::npos;
    return n;
}
void foto_f(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_101");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
CalendarioAereo giorno_f(int avversario) {
    CalendarioAereo c = CalendarioAereo::carica(DATI_F + "/traffico_aereo/rete.toml", terreno_f());
    EventiCalendario e;
    e.avversario = avversario;
    c.eventi(e);
    c.genera(290, 1986, 1.0, 1.0, {}, 1.0);
    return c;
}
}  // namespace

TEST_CASE("fronte 0.101: i numeri del file, con la loro natura; la regola di serie") {
    CHECK(RegoleVolo{}.fronte_101);
    const auto d = VoloProva::DatiFronte101::carica(DATI_F + "/scenari/fronte_101.toml");
    CHECK(d.disturbatori == std::vector<std::string>{"DISTURBO", "DISTURBO_2"});
    CHECK(d.potenza_w == doctest::Approx(200.0));     // 150–250 W [M]
    CHECK(d.banda_mhz == doctest::Approx(240.0));     // passi di 240 MHz [M]
    CHECK(d.banda_min_ghz == doctest::Approx(0.3));
    CHECK(d.banda_max_ghz == doctest::Approx(30.0));
    CHECK(d.guadagno_db == doctest::Approx(5.0));     // STIMA
    CHECK(d.rumore_db == doctest::Approx(5.0));       // STIMA
    CHECK(d.radar_bersaglio.size() == 8u);
    CHECK(std::find(d.ondate.begin(), d.ondate.end(), "ONDATA_1") != d.ondate.end());
    CHECK(d.letale_per_raggio == doctest::Approx(0.4));
}

TEST_CASE("fronte 0.101: il disturbo su un radar che gira: J/N dal lobo laterale e dal principale; senza disturbatori niente cambia") {
    const DatiRadar par = DatiRadar::carica(DATI_F + "/radar/an_mpq50_par.toml");
    const Terreno& t = terreno_f();
    Radar r(par, 1, 0.0, 0.0, t.quota(0.0, 0.0));
    const FirmaRadar f = FirmaRadar::costante(0.05);
    BersaglioRadar b;
    // alto, perché la prova guarda il rumore e non il terreno
    b.id = 1, b.x = 0.0, b.y = 30000.0, b.z = 5000.0, b.vx = 0.0, b.vy = -250.0;
    const Passaggio prima = r.stima(b, f, t);
    r.disturbi({});
    const Passaggio vuoto = r.stima(b, f, t);
    CHECK(vuoto.snr == prima.snr);
    CHECK(vuoto.pd == prima.pd);
    CHECK(vuoto.disturbo == 0.0);
    // un Mi-8PPA a 40 km, di lato (90°): lobi laterali. J/N con la formula del dossier 06 §6.4
    DisturboRadar j;
    j.x = 40000.0, j.y = 0.0, j.z = 1000.0, j.erp_w = 200.0 * std::pow(10.0, 0.5), j.banda_hz = 240e6, j.presenza = 0.25, j.rumore_db = 5.0;
    r.disturbi({j});
    const double lam = 299792458.0 / 0.75e9, rj = std::sqrt(40000.0 * 40000.0 + (1000.0 - r.z()) * (1000.0 - r.z()));
    const double atteso = 0.25 * j.erp_w * std::pow(10.0, (28.0 - 30.0) / 10.0) * lam * lam / (16.0 * M_PI * M_PI * rj * rj * 240e6 * 1.380649e-23 * 290.0 * std::pow(10.0, 0.5));
    const Passaggio lato = r.stima(b, f, t);
    CHECK(lato.disturbo == doctest::Approx(atteso).epsilon(1e-9));
    CHECK(lato.snr == doctest::Approx(prima.snr / (1.0 + atteso)).epsilon(1e-12));
    MESSAGE("PAR, Mi-8PPA a 40 km di lato: J/N " << 10.0 * std::log10(atteso) << " dB, portata ×" << std::pow(1.0 + atteso, -0.25));
    // lo stesso disturbatore dietro il bersaglio: lobo principale, 30 dB in più
    j.x = 0.0, j.y = 40000.0;
    r.disturbi({j});
    const Passaggio dietro = r.stima(b, f, t);
    CHECK(dietro.disturbo == doctest::Approx(atteso * 1000.0).epsilon(1e-6));
    CHECK(dietro.pd < lato.pd);
    CHECK(lato.pd < prima.pd);
    MESSAGE("PAR, Mi-8PPA dietro al bersaglio: J/N " << 10.0 * std::log10(dietro.disturbo) << " dB; Pd " << prima.pd << " → " << lato.pd << " (di lato) → " << dietro.pd << " (dietro)");
}

TEST_CASE("fronte 0.101: il calendario della 0.101: i Mi-8PPA da Cochstedt a 1000 m durante i due colpi, gli altri voli di guerra identici") {
    const CalendarioAereo a = giorno_f(3), b = giorno_f(4);
    const int cochstedt = b.indice_base("COCHSTEDT");
    REQUIRE(cochstedt >= 0);
    std::map<std::pair<int, long long>, const VoloCalendario*> per_volo;
    for (const auto& y : b.voli()) per_volo[{y.coda, std::llround(y.t_partenza)}] = &y;
    int mi8 = 0, secondo = 0;
    for (const auto& y : b.voli()) {
        if (y.missione != "DISTURBO_2") continue;
        ++secondo;
        CHECK(y.base == cochstedt);
        CHECK(std::fmod(y.t_partenza, 86400.0) >= 12.3 * 3600.0 - 1.0);
    }
    CHECK(secondo >= 2);
    // ogni volo che non è dei Mi-8PPA c'è identico (le code si consumano anche per i voli di ieri e di domani che non toccano oggi: le ore nuove
    // dei Mi-8PPA cambiano quali di loro restano nel cielo, non le code degli altri)
    int altri = 0;
    for (const auto& x : a.voli()) {
        if (x.missione == "DISTURBO") continue;
        const auto it = per_volo.find({x.coda, std::llround(x.t_partenza)});
        if (it == per_volo.end()) {
            MESSAGE("manca " << x.missione << " " << x.nominativo << " coda " << x.coda << " partenza " << x.t_partenza);
            for (const auto& y : b.voli())
                if (y.nominativo == x.nominativo || y.coda == x.coda) MESSAGE("in b: " << y.missione << " " << y.nominativo << " coda " << y.coda << " partenza " << y.t_partenza);
        }
        REQUIRE(it != per_volo.end());
        const VoloCalendario& y = *it->second;
        ++altri;
        CHECK(x.nominativo == y.nominativo);
        CHECK(x.missione == y.missione);
        bool uguali = x.punti.size() == y.punti.size();
        for (std::size_t k = 0; uguali && k < x.punti.size(); ++k) uguali = x.punti[k].x == y.punti[k].x && x.punti[k].y == y.punti[k].y && x.punti[k].z == y.punti[k].z;
        CHECK(uguali);
    }
    CHECK(altri > 200);
    for (const auto& y : b.voli()) {
        if (y.missione != "DISTURBO") continue;
        ++mi8;
        CHECK(y.base == cochstedt);
        // in orbita a 1000 m sul mare (500–1000 m [M]); il terreno dell'orbita sta a 200–500 m
        double zmax = 0.0;
        for (const auto& p : y.punti) zmax = std::max(zmax, p.z);
        CHECK(zmax == doctest::Approx(1000.0).epsilon(0.02));
        // in orbita durante il primo colpo: parte fra le 4:18 e le 4:36
        const double h = std::fmod(y.t_partenza, 86400.0) / 3600.0;
        if (y.oggi) CHECK((h >= 4.29 && h <= 4.61));
    }
    CHECK(mi8 >= 2);
    MESSAGE("cielo di guerra del 17 ottobre: " << b.voli().size() << " voli, " << mi8 << " Mi-8PPA da Cochstedt");
}

namespace {
constexpr double ORA_ONDATA = 13.7;   // le 13:42 del 17 ottobre: la seconda ondata (Su-24 verso Fritzlar) è di qua dal confine, di giorno; i Mi-8PPA del secondo colpo in orbita
struct VoloDisturbo {
    VoloProva::Scoperta101 s;
    int disturbatori_max = 0, radar_max = 0, lanci = 0, abbattute = 0, colpite = 0, scorte = 0, passi = 0;
    double disturbo_s = 0.0;
    std::uint64_t impronta = 0;
    std::vector<std::string> righe;
};
// «Porta aperta» col teatro già in guerra aperta, alle 5:20 del 17 ottobre: la prima ondata passa il confine, i Mi-8PPA sono in orbita
VoloDisturbo vola_disturbo(bool acceso, double ora_h, const char* nastro = nullptr, const char* foto = nullptr, bool reparto = false) {
    auto m = in_guerra_f("porta_aperta", ora_h);
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_f(), DT_F);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    REQUIRE(m->volo().fronte_101_acceso());
    m->volo().prova_disturbo_101(acceso);
    // un Roland di prova sotto la via della seconda ondata, fra il confine e Fritzlar: i reparti dello scenario stanno dove servono contro il
    // Prizrak, e la via delle ondate passa fuori dalla loro portata (il Gepard di Homberg la tiene a 4,8 km e non arriva)
    if (reparto) m->volo().prova_reparto_101("roland", 50.90, 9.80);
    PilotaProva pilota;
    VoloDisturbo r;
    bool fatta = false;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
        r.disturbatori_max = std::max(r.disturbatori_max, m->volo().disturbatori_101());
        r.radar_max = std::max(r.radar_max, m->volo().radar_disturbati_101());
        if (foto && !fatta && (reparto ? m->volo().ondate_lanci_101() > 0 : i == 60 * 240)) foto_f(*m, foto), fatta = true;
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const VoloProva& v = m->volo();
    r.s = v.scoperta_prizrak_101();
    r.lanci = v.ondate_lanci_101(), r.abbattute = v.ondate_abbattute_101(), r.colpite = v.ondate_colpite_101(), r.scorte = v.scorte_nato_101();
    r.disturbo_s = v.disturbo_s_101();
    r.passi = static_cast<int>(m->passi());
    r.impronta = m->impronta();
    r.righe = v.righe_guerra();
    if (foto) foto_f(*m, std::string(foto) + "_debriefing");
    if (nastro) {
        if (const char* q = std::getenv(nastro)) m->registro().salva(q);
        ScenaReplay rp(DATI_F, RegistroComandi::da_byte(m->registro().in_byte()));
        rp.completa();
        CHECK_FALSE(rp.divergenza());
        CHECK(rp.dal_vivo().volo().ondate_lanci_101() == r.lanci);
    }
    return r;
}
}  // namespace

TEST_CASE("fronte 0.101: nel volo, il disturbo acceso e spento: la scoperta del Prizrak sui radar NATO nei due casi") {
    const VoloDisturbo on = vola_disturbo(true, ORA_ONDATA, "PRIZRAK_NASTRO_101_DISTURBO", "cielo_di_guerra_col_disturbo");
    const VoloDisturbo off = vola_disturbo(false, ORA_ONDATA);
    MESSAGE("disturbo acceso: " << on.disturbatori_max << " Mi-8PPA, " << on.radar_max << " radar disturbati, " << on.disturbo_s << " s·disturbatore; passaggi NATO sul Prizrak "
                                << on.s.passaggi << ", nel disturbo " << on.s.disturbati << ", visto " << on.s.scoperti << " volte, la prima a " << on.s.primo_t << " s");
    MESSAGE("disturbo spento: passaggi " << off.s.passaggi << ", visto " << off.s.scoperti << " volte, la prima a " << off.s.primo_t << " s");
    CHECK(on.disturbatori_max >= 1);
    CHECK(on.radar_max >= 1);
    CHECK(on.s.disturbati > 0);
    CHECK(off.s.disturbati == 0);
    CHECK(off.disturbatori_max == 0);
    CHECK(on.s.scoperti <= off.s.scoperti);
    CHECK(on.impronta != off.impronta);
    bool riga = false;
    for (const auto& q : on.righe) riga = riga || q.find("Disturbo amico") != std::string::npos;
    CHECK(riga);
}

TEST_CASE("fronte 0.101: nel volo, un'ondata del Patto ingaggiata dalle difese NATO; le scorte in comune") {
    const VoloDisturbo v = vola_disturbo(true, ORA_ONDATA, nullptr, "ondata_ingaggiata", true);
    MESSAGE("le difese NATO contro le ondate: " << v.lanci << " lanci, " << v.abbattute << " abbattuti, " << v.colpite << " colpiti; scorte in comune toccate " << v.scorte << " volte");
    CHECK(v.lanci >= 1);
    CHECK(v.abbattute + v.colpite >= 1);
    CHECK(v.scorte >= 1);
    bool riga = false;
    for (const auto& q : v.righe) riga = riga || q.find("Le difese NATO contro le ondate") != std::string::npos;
    CHECK(riga);
}

namespace {
struct VoloAmico {
    int fuoco_amico = 0, blocchi = 0, forzati = 0;
};
VoloAmico vola_amico(bool fuori, bool muto, const char* nastro = nullptr) {
    auto m = in_guerra_f("porta_aperta", 5.0 + 35.0 / 60.0);
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->passo(invio_f(), DT_F);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    PilotaProva pilota;
    VoloAmico r;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
        if (i == 30 && m->volo().calendario_cielo())
            for (const auto& q : m->volo().calendario_cielo()->voli())
                if (q.missione == "ONDATA_1") m->volo().prova_rientro_101(q.nominativo, fuori, muto), ++r.forzati;
    }
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    r.fuoco_amico = m->volo().fuoco_amico_098();
    r.blocchi = quanti_fatti_f(m->volo(), "risposta Parol' giusta");
    if (nastro)
        if (const char* q = std::getenv(nastro)) m->registro().salva(q);
    return r;
}
}  // namespace

TEST_CASE("fronte 0.101: il fuoco amico al rientro «fuori dal corridoio o senza IFF», giudicato dalla catena come per il Prizrak") {
    // fuori dal corridoio e muto: come alla 0.98, le difese amiche sparano
    const VoloAmico a = vola_amico(true, true);
    // fuori dal corridoio col Parol' che risponde: chi interroga non lancia; chi non interroga (le armi a vista) decide con la sua probabilità
    const VoloAmico b = vola_amico(true, false, "PRIZRAK_NASTRO_101_AMICO");
    // dentro il corridoio, muto: nel piano, nessuno spara (32 §8.2; 13 §8.5 punto 4a)
    const VoloAmico c = vola_amico(false, true);
    MESSAGE("fuori e muto: " << a.fuoco_amico << " colpiti; fuori col Parol': " << b.fuoco_amico << " colpiti, " << b.blocchi << " lanci bloccati dal Parol'; dentro e muto: " << c.fuoco_amico);
    REQUIRE(a.forzati > 0);
    CHECK(a.fuoco_amico >= 1);
    CHECK(b.blocchi >= 1);
    CHECK(b.fuoco_amico <= a.fuoco_amico);
    CHECK(c.fuoco_amico == 0);
}

TEST_CASE("fronte 0.101: a regola spenta il cielo di guerra della 0.98: niente disturbo, niente difese NATO contro le ondate") {
    auto m = in_guerra_f("porta_aperta", 5.0 + 20.0 / 60.0, false);
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.fronte_101 = false;
    m->passo(invio_f(), DT_F);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    CHECK(m->volo().cielo_di_guerra());
    CHECK_FALSE(m->volo().fronte_101_acceso());
    PilotaProva pilota;
    for (int i = 0; i < 60 * 300 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
    const VoloProva& v = m->volo();
    CHECK(v.disturbatori_101() == 0);
    CHECK(v.disturbo_s_101() == 0.0);
    CHECK(v.ondate_lanci_101() == 0);
    CHECK(v.ondata_ingaggiata_101() == 0);
    CHECK(v.scoperta_prizrak_101().disturbati == 0);
    REQUIRE(v.calendario_cielo());
    const int nohra = v.calendario_cielo()->indice_base("NOHRA");
    for (const auto& q : v.calendario_cielo()->voli())
        if (q.missione == "DISTURBO") CHECK(q.base == nohra);
}

TEST_CASE("fronte 0.101: «Porta aperta» del pilota di prova con l'impronta di oggi; la regola spenta per i nastri di prima della 0.101.0") {
    ScenaMissione m(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    CHECK(m.opzioni_gioco().regole.fronte_101);
    m.passo(invio_f(), DT_F);
    CHECK_FALSE(m.volo().fronte_101_acceso());   // la sortita che apre la guerra: il cielo di prima
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_F);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xE85ECF44DFB52EC6ull);   // dalla 0.98.2; invariata alla 0.101.0
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK(m.volo().disturbo_s_101() == 0.0);
    CHECK(m.volo().ondate_lanci_101() == 0);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_101")) m.registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.101.0", "0.100.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_F, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.fronte_101 == (std::string(versione) == "0.101.0"));
    }
}

