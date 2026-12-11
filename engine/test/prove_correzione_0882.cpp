// Correzione 0.88.2 (docs/07 §6; diagnosi di «Colonna di Hersfeld»): il pilota di prova che guarda anche gli ostacoli nell'uscita bassa
// dalla Sosna, l'urto contro il suolo o contro un ostacolo scritto nel registro e negli eventi (regola correzione_0882), la colonna del
// foglio come bersaglio, le rotte di «Lauda» e «Waldheide» oltre i 15 km dalla I-HAWK di Kitzingen. I voli interi delle tre missioni
// dalla Sosna alla fine, con l'esito che hanno davvero: una prova per caso, così la suite a fette le distribuisce.
// Le istantanee della consegna escono con PRIZRAK_FOTO_0882=cartella (solo disegno: il volo è lo stesso).

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>

#include "doctest.h"
#include "luoghi.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_replay.hpp"
#include "scena_missione.hpp"
#include "sommario_nel_foglio.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double HATTORF_LAT = 50.83167, HATTORF_LON = 9.9642;   // il cumulo di potassa di Hattorf (tools/mondo/singoli.json, voce 570)

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) return true;
    return false;
}
int quante_nel_registro(const VoloProva& v, const std::string& pezzo) {
    int n = 0;
    for (const auto& r : v.registro()) n += r.testo.find(pezzo) != std::string::npos;
    return n;
}
bool negli_eventi(const Missione& m, const std::string& pezzo) {
    for (const auto& e : m.eventi())
        if (e.testo.find(pezzo) != std::string::npos) return true;
    return false;
}
bool nelle_osservazioni(const Missione& m, const std::string& riga) {
    for (const auto& o : m.osservazioni())
        if (o == riga) return true;
    return false;
}

void foto(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_0882");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}

double dal_segmento(double ax, double ay, double bx, double by, double px, double py) {
    const double dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy;
    const double t = l > 0.0 ? std::clamp(((px - ax) * dx + (py - ay) * dy) / l, 0.0, 1.0) : 0.0;
    return std::hypot(ax + t * dx - px, ay + t * dy - py);
}

// La missione dalla Sosna al debriefing col pilota di prova e il foglio (danni «non ti abbattono», come sempre). Misura quanto il volo passa
// vicino agli elementi di Kitzingen, prima e dopo il primo impatto
struct Volo {
    std::unique_ptr<ScenaMissione> m;
    double kitz_prima_m = 1e18, kitz_dopo_m = 1e18;
};
Volo vola(const std::string& foglio, bool zona_0883 = true) {
    Volo r;
    r.m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + foglio + ".toml");
    ScenaMissione& m = *r.m;
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.opzioni_gioco().regole.zona_base_0883 = zona_0883;   // 0.88.3: spenta, la zona della base di 12 km della 0.88.2
    // 0.93 (regola zona_093): con la zona delle operazioni, in guerra limitata «Lauda» è dentro la zona e la I-HAWK di Kitzingen è libera senza
    // aspettare la bomba: il pilota di prova è preso prima dello sgancio (consegna del nodo 93). Qui si prova la rotta col mondo della 0.92
    m.opzioni_gioco().regole.zona_093 = false;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    REQUIRE(m.volo().a_terra());
    PilotaProva pp;
    for (int i = 0; i < 60 * 3600 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(pp.comandi(m.volo(), m.missione()), DT);
        const VoloProva& v = m.volo();
        if (i % 30 == 0 && v.difesa())
            for (const auto& e : v.difesa()->elementi())
                if (e.nome.rfind("Kitzingen", 0) == 0) {
                    const Istanza& q = v.difesa()->istanze()[e.istanza];
                    double& d = v.impatti().empty() ? r.kitz_prima_m : r.kitz_dopo_m;
                    d = std::min(d, std::hypot(q.x - v.aereo().stato().x, q.y - v.aereo().stato().y));
                }
    }
    CHECK(pp.pista().da_terra());
    const Missione& mi = m.missione();
    MESSAGE(mi.dati().nome << ": fine a " << mi.tempo() << " s, " << std::string(nome_esito(mi.esito())) << ", voto " << mi.voto() << "; più vicino a Kitzingen "
                           << r.kitz_prima_m / 1000.0 << " km prima dell'impatto, " << r.kitz_dopo_m / 1000.0 << " km dopo");
    for (const auto& q : m.volo().registro())
        if (q.testo.find("SGANCIO") != std::string::npos || q.testo.find("IMPATTO") != std::string::npos || q.testo.find("Kitzingen") != std::string::npos ||
            q.testo.find("SCOPPIO") != std::string::npos || q.testo.find("IDRAULICA PERSA") != std::string::npos || q.testo.find("URTO") != std::string::npos ||
            q.testo.find("COLPITI DAI NOSTRI") != std::string::npos || q.testo.find("FUORI USO") != std::string::npos)
            MESSAGE("  " << q.t << " s: " << q.testo);
    if (m.fase() == ScenaMissione::Fase::debriefing) prova_0891::sommario_nel_foglio(m);   // 0.89.1: il sommario sta nel foglio, o a pagine
    return r;
}

// La carta del briefing di un foglio, ingrandita su un punto: per la consegna
void foto_carta(const std::string& foglio, int x, int y, int volte) {
    if (!std::getenv("PRIZRAK_FOTO_0882")) return;
    ScenaMissione m(DATI, DATI + "/missioni/" + foglio + ".toml");
    for (int k = 0; k < volte; ++k) {
        ComandiBanco c;
        c.clic.tipo = ClicSchermo::Tipo::ingrandisci, c.clic.x = x, c.clic.y = y;
        m.passo(c, DT);
    }
    foto(m, "carta_" + foglio);
}

// Il Prizrak messo in aria, a 860 km/h, diritto verso un punto: si lascia la cloche e si guarda come finisce
struct Schianto {
    std::unique_ptr<ScenaMissione> m;
};
Schianto vola_contro(double lat, double lon, double prua, double z_sul_mare, bool regola, double cloche_y = 0.0) {
    Schianto u;
    u.m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/colonna_hersfeld.toml");
    ScenaMissione& m = *u.m;
    m.opzioni_gioco().regole.correzione_0882 = regola;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    m.volo().imposta_partenza_quota(lat, lon, z_sul_mare, prua, 860.0, 6000.0);
    REQUIRE_FALSE(m.volo().a_terra());
    ComandiBanco c;
    c.volo.cloche_analogica = cloche_y != 0.0, c.volo.cloche_y = cloche_y;
    for (int i = 0; i < 60 * 40 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(c, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    return u;
}
}  // namespace

TEST_CASE("0.88.2: il nome d'un ostacolo è quello del suo modello, ritrovato in mondo.bin; il cumulo di Hattorf è «Hattorf, Philippsthal»") {
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    const auto l = Luoghi::carica(DATI, t);
    REQUIRE(l->ostacoli().size() > 1000);
    double cx = 0.0, cy = 0.0;
    t.metri(HATTORF_LAT, HATTORF_LON, cx, cy);
    const Ostacolo* cumulo = nullptr;
    for (const Ostacolo& o : l->ostacoli())
        if (std::hypot(o.x - cx, o.y - cy) < 50.0 && o.raggio > 700.0) cumulo = &o;
    REQUIRE(cumulo != nullptr);
    CHECK(cumulo->indice >= 0);
    CHECK(l->nome_ostacolo(*cumulo) == "Hattorf, Philippsthal");
    CHECK(cumulo->cima - t.quota(cumulo->x, cumulo->y) == doctest::Approx(120.0).epsilon(0.001));
    // un campione di tutto il teatro: ogni ostacolo ha un nome (torri, tralicci, ciminiere), e lo stesso indice dà lo stesso nome
    int con_nome = 0, provati = 0;
    for (std::size_t i = 0; i < l->ostacoli().size(); i += 4999) {
        const std::string n = l->nome_ostacolo(l->ostacoli()[i]);
        CAPTURE(i);
        CHECK_FALSE(n.empty());
        con_nome += !n.empty(), ++provati;
    }
    CHECK(provati >= 9);
    CHECK(con_nome == provati);
    Ostacolo senza = *cumulo;
    senza.indice = -1;
    CHECK(l->nome_ostacolo(senza).empty());
}

TEST_CASE("0.88.2: l'urto contro un ostacolo va nel registro col suo nome, negli eventi e nel debriefing; a regola spenta il registro di prima") {
    // da 1,5 km a sud-ovest del cumulo, a prua 60, venti metri sotto la cima: dritti nel cumulo
    double cx = 0.0, cy = 0.0, lat = 0.0, lon = 0.0;
    {
        const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
        t.metri(HATTORF_LAT, HATTORF_LON, cx, cy);
        constexpr double G = 3.14159265358979323846 / 180.0;
        t.gradi(cx - 1500.0 * std::sin(60.0 * G), cy - 1500.0 * std::cos(60.0 * G), lat, lon);
    }
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        Schianto u = vola_contro(lat, lon, 60.0, 505.0, regola);
        const ScenaMissione& m = *u.m;
        const VoloProva& v = m.volo();
        const Missione& mi = m.missione();
        CHECK(v.schiantato());
        CHECK_FALSE(v.abbattuto());
        CHECK(mi.fine() == FineMissione::schianto);
        if (regola) {
            CHECK(v.urto() == VoloProva::FineUrto::ostacolo);
            CHECK(v.urto_nome() == "Hattorf, Philippsthal");
            CHECK(quante_nel_registro(v, "URTO CONTRO UN OSTACOLO: Hattorf, Philippsthal, ALTO 120 M") == 1);
            CHECK_FALSE(nel_registro(v, "URTO COL SUOLO"));
            CHECK(negli_eventi(mi, "urto contro un ostacolo: Hattorf, Philippsthal"));
            CHECK(nelle_osservazioni(mi, "Aereo perso contro un ostacolo: Hattorf, Philippsthal."));
            CHECK_FALSE(nelle_osservazioni(mi, "Aereo perso contro il terreno."));
            foto(*u.m, "debriefing_ostacolo");
        } else {
            // i nastri di prima: niente nel registro né negli eventi, e il debriefing di allora
            CHECK(v.urto() == VoloProva::FineUrto::nessuno);
            CHECK_FALSE(nel_registro(v, "URTO"));
            CHECK_FALSE(negli_eventi(mi, "urto"));
            CHECK(nelle_osservazioni(mi, "Aereo perso contro il terreno."));
        }
    }
}

TEST_CASE("0.88.2: l'urto col suolo va nel registro e negli eventi; il debriefing dice «contro il terreno»") {
    // a 30 m sul suolo, cloche in avanti: il suolo arriva in pochi secondi, prima di qualunque ostacolo
    const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    double x = 0.0, y = 0.0;
    t.metri(50.95, 10.35, x, y);
    Schianto u = vola_contro(50.95, 10.35, 265.0, t.quota(x, y) + 30.0, true, -0.3);
    ScenaMissione& m = *u.m;
    const VoloProva& v = m.volo();
    const Missione& mi = m.missione();
    CHECK(v.schiantato());
    CHECK(v.urto() == VoloProva::FineUrto::suolo);
    CHECK(v.urto_nome().empty());
    CHECK(quante_nel_registro(v, "URTO COL SUOLO") == 1);
    CHECK_FALSE(nel_registro(v, "URTO CONTRO UN OSTACOLO"));
    CHECK(negli_eventi(mi, "urto col suolo"));
    CHECK(nelle_osservazioni(mi, "Aereo perso contro il terreno."));
}

TEST_CASE("0.88.2: la regola correzione_0882 è spenta per i nastri di prima della 0.88.2 e accesa per quelli di adesso") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 20; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.88.2", "0.88.1", "0.88.0", "0.87.0", "0.89.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        const std::string v = versione;
        CHECK(r.dal_vivo().opzioni_gioco().regole.correzione_0882 == (v == "0.88.2" || v == "0.89.0"));
    }
}

TEST_CASE("0.88.2: su «Porta aperta» il pilota col foglio vola come senza: la stessa impronta, 28 776 passi, PARZIALE 3") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.passi() == 28776u);
    // dalla 0.102.1 (regola portata_01012); dalla 0.98.2 alla 0.102.0 E85ECF44DFB52EC6 (regola modo_c_0982); fino alla 0.98.1 B11DD66B7D36DB3C
    CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    CHECK_FALSE(nel_registro(m.volo(), "URTO"));
}

TEST_CASE("0.88.2: le rotte di «Lauda» e «Waldheide» stanno tutte oltre i 15 km dalla I-HAWK di Kitzingen, come dicono i briefing") {
    for (const char* foglio : {"lauda", "waldheide"}) {
        CAPTURE(foglio);
        ScenaMissione m(DATI, DATI + std::string("/missioni/") + foglio + ".toml");
        foto_carta(foglio, std::string(foglio) == "lauda" ? 500 : 450, std::string(foglio) == "lauda" ? 225 : 275, 1);
        const DatiMissione& d = m.missione().dati();
        REQUIRE(d.rotta.size() >= 2);
        // le gambe: dal punto concordato al primo punto, poi punto per punto fino a U
        std::vector<std::array<double, 2>> p;
        double px = 0.0, py = 0.0;
        m.volo().terreno().metri(d.partenza[0], d.partenza[1], px, py);
        p.push_back({px, py});
        for (const auto& q : d.rotta) p.push_back({q.x, q.y});
        // il bersaglio non cambia: il punto B è quello di sempre
        bool b = false;
        for (const auto& q : d.rotta)
            if (q.nome == "B") b = std::string(foglio) == "lauda" ? q.lat == 49.5605 && q.lon == 9.7095 : q.lat == 49.1284 && q.lon == 9.275;
        CHECK(b);
        // la batteria: tutti i suoi elementi accesi nel teatro (radar e lanciatori). Dopo l'invio il foglio è un altro oggetto: d non vale più
        m.passo(invio(), DT);
        REQUIRE(m.volo().difesa() != nullptr);
        int elementi = 0;
        double minimo = 1e18;
        for (const auto& e : m.volo().difesa()->elementi())
            if (e.nome.rfind("Kitzingen", 0) == 0) {
                ++elementi;
                const Istanza& q = m.volo().difesa()->istanze()[e.istanza];
                for (std::size_t i = 0; i + 1 < p.size(); ++i) minimo = std::min(minimo, dal_segmento(p[i][0], p[i][1], p[i + 1][0], p[i + 1][1], q.x, q.y));
            }
        CHECK(elementi > 0);
        MESSAGE(std::string(foglio) << ": la rotta passa al più vicino a " << minimo / 1000.0 << " km da Kitzingen");
        CHECK(minimo > 15000.0);
    }
}

TEST_CASE("volo intero 0.88.2: «Colonna di Hersfeld» dalla Sosna alla Sosna, senza urti e sulla colonna del foglio") {
    const Volo r = vola("colonna_hersfeld");
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const Missione& mi = m.missione();
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    // A: niente urto; fino alla 0.88.1 finiva nel cumulo a 609,3 s
    CHECK_FALSE(v.schiantato());
    CHECK_FALSE(nel_registro(v, "URTO"));
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(v.fermo() == VoloProva::Fermo::sosna);
    CHECK(negli_eventi(mi, "fermo sulla pista della Sosna"));
    // E: una KAB sulla colonna, non sul punto B. Dove scoppia, la colonna c'è: i mezzi fuori uso sono quelli del 3°/11° ACR
    CHECK(v.kab_rimaste() == 1);
    CHECK(nel_registro(v, "IMPATTO KAB N. 1 GUIDATA"));
    REQUIRE(v.colonne() != nullptr);
    int fuori = 0;
    for (const auto& z : v.colonne()->mezzi())
        if (z.distrutto) {
            CHECK(v.colonne()->colonne()[static_cast<std::size_t>(z.colonna)].nome == mi.dati().colonna);
            ++fuori;
        }
    CHECK(fuori == 2);   // misurato: una KAB, due M1 Abrams fuori uso (i mezzi della colonna marciano vicini)
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    foto(m, "debriefing_colonna_hersfeld");
}

TEST_CASE("volo intero 0.88.2: «Lauda» dalla Sosna con la rotta nuova: l'attacco, il ritorno dal varco fra Schweinfurt e Kitzingen, l'esito vero") {
    // FALLITA 1, misurato: il pilota di prova non schiva (decisione dell'utente del 1/12/2026). La rotta e il volo stanno oltre i 15 km da
    // Kitzingen, ma dopo l'attacco la batteria è libera di sparare e lancia da 25,5, 19,9, 16,8 e 18,5 km: le schegge di quattro MIM-23B
    // tolgono l'idraulica e l'aereo finisce al suolo. Due varianti col ritorno più a sud sono state provate (consegna della 0.88.2)
    const Volo r = vola("lauda");
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const Missione& mi = m.missione();
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(r.kitz_prima_m > 15000.0);
    CHECK(r.kitz_dopo_m > 15000.0);
    // l'attacco c'è: con la corsa dritta dal PI nuovo il pilota sgancia (con un PI girato di 80° arrivava in virata e non sganciava)
    CHECK(quante_nel_registro(v, "SGANCIO KAB-500L N. 1") == 1);
    CHECK(nel_registro(v, "IMPATTO KAB N. 1 GUIDATA"));
    // prima dell'attacco Kitzingen non spara; dopo sì, quattro volte
    CHECK(quante_nel_registro(v, "LANCIO MIM-23B DA Kitzingen") == 4);
    CHECK(nel_registro(v, "IDRAULICA PERSA"));
    // B: la fine scritta, nel registro, negli eventi e nel debriefing
    CHECK(quante_nel_registro(v, "URTO COL SUOLO") == 1);
    CHECK(negli_eventi(mi, "urto col suolo"));
    CHECK(nelle_osservazioni(mi, "Aereo perso contro il terreno."));
    CHECK(mi.fine() == FineMissione::schianto);
    CHECK(mi.esito() == EsitoMissione::fallita);
    CHECK(mi.voto() == 1);
    foto(m, "debriefing_lauda");
}

TEST_CASE("volo intero 0.88.2: «Waldheide» dalla Sosna con la rotta nuova: l'attacco, il ritorno a sud di Kitzingen, l'esito vero") {
    // FALLITA 1, misurato: il ritorno nuovo passa a 26,5 km da Kitzingen, che lancia una volta (scoppio a 13 m, l'aereo resta in volo).
    // Lo perde il circuito d'atterraggio della Sosna: a 14,5 km a ovest della base esce dalla zona della base e dal corridoio, e in guerra
    // convenzionale la difesa del Patto spara sugli ignoti fuori dai corridoi (Kub, Buk, S-75). È del pilota della pista della 0.88.1, non di
    // questa correzione: lo dice la consegna. Fino alla 0.88.1 il volo non ci arrivava, lo abbatteva prima Kitzingen.
    // 0.88.3: la zona della base ora copre il circuito (regola zona_base_0883; il volo di adesso è in prove_correzione_0883.cpp). Qui il volo
    // della 0.88.2, a regola spenta come per i suoi nastri: deve restare quello di allora
    const Volo r = vola("waldheide", false);
    ScenaMissione& m = *r.m;
    const VoloProva& v = m.volo();
    const Missione& mi = m.missione();
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(r.kitz_prima_m > 15000.0);
    CHECK(r.kitz_dopo_m > 15000.0);
    CHECK(quante_nel_registro(v, "SGANCIO KAB-500L N. 1") == 1);
    CHECK(nel_registro(v, "IMPATTO KAB N. 1 GUIDATA"));
    CHECK(nel_registro(v, "FUORI USO: Hangar"));
    CHECK(quante_nel_registro(v, "LANCIO MIM-23B DA Kitzingen") == 2);   // uno all'andata, da 32,8 km, mancato; uno al ritorno
    CHECK(nel_registro(v, "COLPITI DAI NOSTRI"));
    CHECK(quante_nel_registro(v, "URTO COL SUOLO") == 1);
    CHECK(negli_eventi(mi, "urto col suolo"));
    CHECK(mi.fine() == FineMissione::schianto);
    CHECK(mi.esito() == EsitoMissione::fallita);
    CHECK(mi.voto() == 1);
    foto(m, "debriefing_waldheide");
}
