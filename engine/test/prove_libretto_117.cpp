#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "fatti_sortita.hpp"
#include "libretto.hpp"
#include "opzioni.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

#ifdef __linux__
#include <csignal>
#include <sys/resource.h>
#include <unistd.h>
#endif

using namespace prizrak;

// Nodo 117 (docs/07 §6, docs/17 §2): il libretto del pilota. Il formato e i suoi guai, i totali, e poi i voli veri: un volo una riga, un nastro rivisto
// nessuna, un volo ripreso la sua; il tavolo che rettifica, la finestra chiusa in volo, e la simulazione che non se ne accorge

namespace {
const std::string DATI_117 = PRIZRAK_DATI;
constexpr double DT_117 = 1.0 / 60.0;

// una cartella dei replay tutta di una prova, vuota
std::string cartella_117(const std::string& nome) {
    const std::string c = (std::filesystem::temp_directory_path() / ("prizrak_prova_117_" + nome)).string();
    std::error_code e;
    std::filesystem::permissions(c, std::filesystem::perms::owner_all, e);
    std::filesystem::remove_all(c);
    std::filesystem::create_directories(c);
    return c;
}

std::string leggi_117(const std::string& file) {
    std::ifstream f(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
void scrivi_117(const std::string& file, const std::string& testo) { std::ofstream(file, std::ios::binary) << testo; }

std::string esa_117(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

RigaLibretto sortita_117(const std::string& chiave, std::vector<std::pair<std::string, std::string>> campi = {}) {
    RigaLibretto r;
    r.genere = "S";
    r.campi = {{"chiave", chiave}};
    r.campi.insert(r.campi.end(), campi.begin(), campi.end());
    return r;
}

// i campi che due sortite non hanno uguali, coi due valori: vuoto se dicono la stessa cosa
std::string differenze(const FattiSortita& a, const FattiSortita& b) {
    const RigaLibretto ra = in_riga(a), rb = in_riga(b);
    std::string d;
    per_ogni_campo(a, [&](const char* nome, const auto&) {
        const std::string *x = ra.testo(nome), *y = rb.testo(nome);
        const std::string sx = x ? *x : "assente", sy = y ? *y : "assente";
        if (sx != sy) d += std::string(nome) + ": " + sx + " / " + sy + "; ";
    });
    return d;
}

int conta_righe(const Libretto& l, const std::string& genere) {
    return static_cast<int>(std::count_if(l.righe.begin(), l.righe.end(), [&](const RigaLibretto& r) { return r.genere == genere; }));
}

std::unique_ptr<ScenaMissione> missione_117(const std::string& file = "/missioni/porta_aperta.toml") { return std::make_unique<ScenaMissione>(DATI_117, DATI_117 + file); }

void vola_117(ScenaMissione& m, double secondi, const ComandiBanco& c = {}) {
    for (int i = 0; i < static_cast<int>(secondi * 60.0) && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(c, DT_117);
}

ComandiBanco fine_a_comando() {
    ComandiBanco c;
    c.fine_missione = true;
    return c;
}

void rigioca_fedele(const std::string& nastro) {
    ScenaReplay r(DATI_117, RegistroComandi::carica(nastro));
    r.completa();
    CHECK_FALSE(r.divergenza());
}
}  // namespace

// --- il formato ---

TEST_CASE("libretto 1.9.0: una riga regge ogni valore, e un campo assente non è zero") {
    RigaLibretto r = sortita_117("A.1");
    const std::string cattivo = "Notte | «a\\b» = 3\nS|chiave=finta\r\n\\p \\n | \\";
    r.metti("missione", cattivo);
    r.metti("vuoto", "");
    const std::string s = r.in_testo();
    CHECK(s.find('\n') == std::string::npos);
    CHECK(s.find('\r') == std::string::npos);
    const Libretto l = Libretto::da_testo("PRIZRAK LIBRETTO 1\n" + s + "\n");
    REQUIRE(l.righe.size() == 1u);
    CHECK(l.righe[0] == r);
    CHECK(*l.righe[0].testo("missione") == cattivo);
    REQUIRE(l.righe[0].testo("vuoto"));
    CHECK(l.righe[0].testo("vuoto")->empty());
    CHECK_FALSE(l.righe[0].testo("assente"));
    CHECK_FALSE(l.righe[0].numero("assente"));
    CHECK_FALSE(l.righe[0].numero("vuoto"));
    CHECK_FALSE(l.righe[0].numero("missione"));

    CHECK(numero_libretto(479.6) == "479.6");
    CHECK(numero_libretto(0.1 + 0.2) == "0.3");
    CHECK(numero_libretto(-0.0004) == "0");
    CHECK(numero_libretto(100.0) == "100");
    CHECK(numero_libretto(-12.3456) == "-12.346");
    CHECK(numero_libretto(std::nan("")) == "0");

    // i fatti: scritti e riletti, coi campi assenti che restano assenti e gli zeri che restano zeri
    FattiSortita f;
    CHECK(in_riga(f).campi.empty());
    f.chiave = "B.2", f.missione = cattivo, f.voto = 0, f.traccia_s = 0.0, f.regole_std = false, f.km = 12.5, f.pancia = -1, f.nastro = "x.prz";
    const FattiSortita g = da_riga(Libretto::da_testo("PRIZRAK LIBRETTO 1\n" + in_riga(f).in_testo() + "\n").righe.at(0));
    CHECK(g == f);
    REQUIRE(g.voto);
    CHECK(*g.voto == 0);
    REQUIRE(g.traccia_s);
    CHECK_FALSE(g.illuminato_s);
    CHECK_FALSE(g.ripreso);
    std::set<std::string> nomi;
    int n = 0;
    per_ogni_campo(f, [&](const char* nome, const auto&) { nomi.insert(nome), ++n; });
    CHECK(static_cast<int>(nomi.size()) == n);
    MESSAGE("campi della riga: ", n);
}

TEST_CASE("libretto 1.9.0: un campo composto torna uguale: i nomi coi separatori, le parti vuote, quelle di una versione futura; la voce guasta si salta") {
    using V = std::vector<VoceLibretto>;
    const V voci = {{"KAB-500L", {{2.0}, {1.0}, {0.0, 1840.0}}},
                    {"a:b;c,d%e|f\\g=h\ni\r «è» %3A", {{1.0}, {}, {7.0}}},   // la seconda parte non si sa
                    {"M2 12,7 mm", {{3.0}}},
                    {"solo il nome", {}},
                    {"futura", {{1.0}, {2.0}, {3.5, -4.25}, {}, {9.0}}}};
    const std::string s = in_voci(voci);
    CHECK(s.substr(0, 20) == "KAB-500L:2:1:0,1840;");
    CHECK(s.find("M2 12%2C7 mm:3;solo il nome;futura:1:2:3.5,-4.25::9") != std::string::npos);
    CHECK(da_voci(s) == voci);
    // dentro una riga del file, coi suoi segni in più
    RigaLibretto r = sortita_117("A.1");
    r.metti("armi", s);
    const Libretto l = Libretto::da_testo("PRIZRAK LIBRETTO 1\n" + r.in_testo() + "\n");
    REQUIRE(l.righe.size() == 1u);
    REQUIRE(l.righe[0].testo("armi"));
    CHECK(da_voci(*l.righe[0].testo("armi")) == voci);
    // assente non è zero
    CHECK(voci[0].numero(1) == 1.0);
    CHECK_FALSE(voci[1].numero(1));
    CHECK_FALSE(voci[3].numero(0));
    CHECK_FALSE(voci[2].numero(5));
    // le parti vuote in fondo non si scrivono; senza nome non c'è voce
    CHECK(in_voci({{"x", {{1.0}, {}, {}}}, {"", {{1.0}}}}) == "x:1");
    CHECK(in_voci({}).empty());
    CHECK(da_voci("").empty());
    // un guasto porta via la sua voce, non le altre; un «%» che non è un segno resta com'è
    CHECK(da_voci("a:1;:2;b:x;c:1,;d:1,,2;e:1e999;;100%:4;%zz:5;f:6;") == V{{"a", {{1.0}}}, {"100%", {{4.0}}}, {"%zz", {{5.0}}}, {"f", {{6.0}}}});
    // e i fatti: un campo composto vuoto non è un campo assente
    FattiSortita f;
    f.chiave = "B.2", f.armi = voci, f.radar = V{}, f.fuoco = V{{"MIM-23B", {{2.0}, {0.0}}}};
    const FattiSortita g = da_riga(Libretto::da_testo("PRIZRAK LIBRETTO 1\n" + in_riga(f).in_testo() + "\n").righe.at(0));
    CHECK(g == f);
    CHECK(g.radar);
    CHECK_FALSE(FattiSortita{}.armi);
}

TEST_CASE("libretto 1.9.0: il file nuovo, quello cominciato a metà, la stessa chiave due volte, i nomi, le righe e i campi di una versione futura") {
    const std::string c = cartella_117("file");
    const std::string f = c + "/sotto/libretto.txt", testa = "PRIZRAK LIBRETTO 1\n";
    std::string perche;
    CHECK(Libretto::leggi(f).stato == Libretto::Stato::nuovo);
    CHECK_FALSE(std::filesystem::exists(f));   // leggere non lo crea
    CHECK(aggiungi_sortita(f, sortita_117("A.1", {{"voto", "3"}}), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(f) == testa + "S|chiave=A.1|voto=3\n");
    CHECK(aggiungi_sortita(f, sortita_117("A.1", {{"voto", "5"}}), &perche) == EsitoScrittura::gia_c_e);
    CHECK(aggiungi_sortita(f, sortita_117("A.2"), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(f) == testa + "S|chiave=A.1|voto=3\nS|chiave=A.2\n");
    CHECK(perche.empty());
    // vuoto, o con la prima riga cominciata: si completa
    for (std::size_t n = 0; n < testa.size(); ++n) {
        CAPTURE(n);
        scrivi_117(f, testa.substr(0, n));
        CHECK(Libretto::leggi(f).stato == Libretto::Stato::nuovo);
        REQUIRE(aggiungi_sortita(f, sortita_117("A.1"), &perche) == EsitoScrittura::scritta);
        CHECK(leggi_117(f) == testa + "S|chiave=A.1\n");
    }
    // il nome: vale l'ultima riga N, dovunque sia; senza nessuna è senza nome
    CHECK(Libretto::leggi(f).nome.empty());
    CHECK(Libretto::da_testo(testa + "S|chiave=A.1\nN|nome=Falco\nS|chiave=A.2\nN|nome=Сокол\n").nome == "Сокол");
    CHECK(Libretto::da_testo(testa + "N|nome=Falco\nN|nome=\n").nome.empty());
    CHECK(Libretto::da_testo(testa + "N|nome=Falco\nN|altro=1\n").nome == "Falco");

    // campi e righe che questa versione non conosce: restano nel file byte per byte, e la lettura li tiene
    const std::string futuro = testa + "S|chiave=F.1|versione=2.4.0|vento_solare=12,5|voto=4|senza uguale\nO|libretto|nome=primo_volo|tier=2|quando=20270101_000000\nQ\n\nZ|x=1\n";
    scrivi_117(f, futuro);
    REQUIRE(aggiungi_sortita(f, sortita_117("F.2"), &perche) == EsitoScrittura::scritta);
    REQUIRE(aggiungi_rettifica(f, sortita_117("F.1", {{"voto", "5"}}), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(f) == futuro + "S|chiave=F.2\nV|chiave=F.1|voto=5\n");
    Libretto l = Libretto::leggi(f);
    CHECK(l.stato == Libretto::Stato::buono);
    CHECK(l.avvisi.empty());
    REQUIRE(l.righe.size() == 6u);
    CHECK(*l.righe[0].testo("vento_solare") == "12,5");
    CHECK(l.righe[0].in_testo() == "S|chiave=F.1|versione=2.4.0|vento_solare=12,5|voto=4|senza uguale");
    CHECK(l.righe[1].in_testo() == "O|libretto|nome=primo_volo|tier=2|quando=20270101_000000");
    CHECK(l.righe[2].genere == "Q");
    REQUIRE(l.sortite().size() == 2u);
    CHECK(*l.sortite()[0].testo("vento_solare") == "12,5");
    CHECK(l.sortite()[0].intero("voto") == 5);
    // un editor di testo di Windows: a capo diversi e il segno d'inizio
    scrivi_117(f, "\xEF\xBB\xBFPRIZRAK LIBRETTO 1\r\nS|chiave=W.1|voto=4\r\n");
    l = Libretto::leggi(f);
    CHECK(l.stato == Libretto::Stato::buono);
    REQUIRE(l.sortita("W.1"));
    CHECK(l.sortita("W.1")->intero("voto") == 4);
    // un volo senza chiave non è un volo
    l = Libretto::da_testo(testa + "S|voto=4\nS|chiave=|voto=4\nV|voto=4\nS|chiave=X.1\n");
    CHECK(l.saltate == 3);
    CHECK(l.sortite().size() == 1u);
}

TEST_CASE("libretto 1.9.0: la riga a metà, il formato futuro, il file che non è un libretto, la sola lettura, il disco pieno") {
    const std::string c = cartella_117("guasti"), f = c + "/libretto.txt", testa = "PRIZRAK LIBRETTO 1\n";
    std::string perche;
    // la corrente è mancata a metà della seconda riga: la prima resta buona, e la riga dopo comincia su una riga sua
    scrivi_117(f, testa + "S|chiave=A.1|voto=3\nS|chiave=A.2|vo");
    Libretto l = Libretto::leggi(f);
    CHECK(l.stato == Libretto::Stato::buono);
    CHECK(l.saltate == 1);
    REQUIRE(l.avvisi.size() == 1u);
    CHECK(l.avvisi[0].find("riga 3") != std::string::npos);
    CHECK(l.sortite().size() == 1u);
    CHECK(leggi_117(f) == testa + "S|chiave=A.1|voto=3\nS|chiave=A.2|vo");   // leggere non ripara
    REQUIRE(aggiungi_sortita(f, sortita_117("A.3"), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(f) == testa + "S|chiave=A.1|voto=3\nS|chiave=A.2|vo|tronca=1\nS|chiave=A.3\n");
    l = Libretto::leggi(f);
    CHECK(l.saltate == 1);
    REQUIRE(l.sortite().size() == 2u);
    CHECK_FALSE(l.sortita("A.2"));
    REQUIRE(aggiungi_sortita(f, sortita_117("A.2"), &perche) == EsitoScrittura::scritta);   // quel volo, se torna, entra
    CHECK(Libretto::leggi(f).sortite().size() == 3u);

    // un formato che verrà: si legge quel che si capisce, e non ci si scrive
    const std::string futuro = "PRIZRAK LIBRETTO 7\nS|chiave=A.1|voto=3\n@nuovo\n";
    scrivi_117(f, futuro);
    l = Libretto::leggi(f);
    CHECK(l.stato == Libretto::Stato::futuro);
    CHECK(l.formato == 7);
    CHECK(l.sortite().size() == 1u);
    CHECK(aggiungi_sortita(f, sortita_117("A.9"), &perche) == EsitoScrittura::negata);
    CHECK_FALSE(perche.empty());
    CHECK(aggiungi_rettifica(f, sortita_117("A.1", {{"voto", "5"}}), &perche) == EsitoScrittura::negata);
    CHECK(leggi_117(f) == futuro);
    // un altro file con quel nome
    for (const std::string& altro : {std::string("cara mamma\nS|chiave=A.1\n"), std::string("PRIZRAK LIBRETTO\nS|chiave=A.1\n"), std::string("PRIZRAK LIBRETTO x\n"), std::string("\0\0\0", 3)}) {
        scrivi_117(f, altro);
        CHECK(Libretto::leggi(f).stato == Libretto::Stato::estraneo);
        CHECK(aggiungi_sortita(f, sortita_117("A.9"), &perche) == EsitoScrittura::negata);
        CHECK(leggi_117(f) == altro);
    }
    // al posto del file c'è una cartella
    std::filesystem::remove(f);
    std::filesystem::create_directories(f);
    perche.clear();
    CHECK(aggiungi_sortita(f, sortita_117("A.9"), &perche) != EsitoScrittura::scritta);
    CHECK_FALSE(perche.empty());
    std::filesystem::remove(f);

#ifdef __linux__
    if (geteuid() != 0) {   // a chi amministra il sistema la sola lettura non dice niente
        scrivi_117(f, testa + "S|chiave=A.1|voto=3\n");
        std::filesystem::permissions(f, std::filesystem::perms::owner_read);
        perche.clear();
        CHECK(aggiungi_sortita(f, sortita_117("A.2"), &perche) == EsitoScrittura::fallita);
        CHECK_FALSE(perche.empty());
        CHECK(Libretto::leggi(f).sortite().size() == 1u);
        std::filesystem::permissions(f, std::filesystem::perms::none);
        CHECK(Libretto::leggi(f).stato == Libretto::Stato::illeggibile);
        CHECK(aggiungi_sortita(f, sortita_117("A.2"), &perche) == EsitoScrittura::fallita);
        std::filesystem::permissions(f, std::filesystem::perms::owner_all);
        CHECK(leggi_117(f) == testa + "S|chiave=A.1|voto=3\n");
    }
    // il disco che finisce a metà della riga: il file non può crescere oltre 60 byte. Al volo dopo c'è posto di nuovo
    {
        scrivi_117(f, testa + "S|chiave=A.1|voto=3\n");
        rlimit prima{};
        REQUIRE(getrlimit(RLIMIT_FSIZE, &prima) == 0);
        const auto segnale = std::signal(SIGXFSZ, SIG_IGN);
        rlimit corto = prima;
        corto.rlim_cur = 60;
        REQUIRE(setrlimit(RLIMIT_FSIZE, &corto) == 0);
        perche.clear();
        const EsitoScrittura e = aggiungi_sortita(f, sortita_117("A.2", {{"missione", "una riga lunga che non ci sta tutta"}}), &perche);
        setrlimit(RLIMIT_FSIZE, &prima);
        std::signal(SIGXFSZ, segnale);
        CHECK(e == EsitoScrittura::fallita);
        CHECK_FALSE(perche.empty());
        CHECK(std::filesystem::file_size(f) == 60u);
        CHECK(Libretto::leggi(f).sortite().size() == 1u);
        CHECK(aggiungi_sortita(f, sortita_117("A.2", {{"voto", "4"}}), &perche) == EsitoScrittura::scritta);
        l = Libretto::leggi(f);
        CHECK(l.saltate == 1);
        CHECK(l.sortite().size() == 2u);
    }
#endif
}

TEST_CASE("libretto 1.9.0: la rettifica porta solo quel che cambia, vale l'ultima, e i totali si rifanno dalle righe") {
    const std::string f = cartella_117("totali") + "/libretto.txt";
    std::string perche;
    scrivi_117(f, "PRIZRAK LIBRETTO 1\nN|nome=Ivan\n");
    const auto s = [&](const std::string& k, std::vector<std::pair<std::string, std::string>> campi) { REQUIRE(aggiungi_sortita(f, sortita_117(k, std::move(campi)), &perche) == EsitoScrittura::scritta); };
    s("A.1", {{"genere", "missione"}, {"missione", "porta_aperta"}, {"esito", "2"}, {"voto", "3"}, {"durata_s", "3600"}, {"notte_s", "3600"}, {"oltre_s", "900"}, {"regole_std", "1"}, {"fine", "rientro"}});
    s("A.2", {{"genere", "missione"}, {"missione", "occhio_della_rhon"}, {"esito", "3"}, {"voto", "2"}, {"tavolo_chiuso", "0"}, {"durata_s", "1800"}, {"notte_s", "0"}, {"oltre_s", "0"}, {"regole_std", "0"}});
    s("A.3", {{"genere", "esercizio"}, {"missione", "es04"}, {"esito", "1"}, {"durata_s", "600"}, {"fine", "interrotta"}});   // senza notte né confine: non si sanno
    s("A.4", {{"genere", "missione"}, {"missione", "porta_aperta"}, {"esito", "1"}, {"voto", "5"}, {"durata_s", "7200"}, {"notte_s", "7200"}, {"oltre_s", "0"}, {"ripreso", "1"}});
    s("A.5", {{"genere", "missione"}, {"missione", "porta_aperta"}, {"esito", "3"}, {"voto", "1"}, {"aereo_perso", "1"}, {"durata_s", "1800"}, {"notte_s", "9999"}, {"oltre_s", "900"}});
    TotaliLibretto t = totali(Libretto::leggi(f));
    CHECK(t.tutti.sortite == 4);
    CHECK(t.ripresi.sortite == 1);
    CHECK(t.ripresi.ore == doctest::Approx(2.0));
    CHECK(t.tutti.ore == doctest::Approx(1.0 + 0.5 + 1.0 / 6.0 + 0.5));
    CHECK(t.tutti.notte == doctest::Approx(1.5));    // la notte non supera mai la durata
    CHECK(t.tutti.giorno == doctest::Approx(0.5));   // l'esercizio non dice la luce: non sta né di qua né di là
    CHECK(t.tutti.senza_luce == 1);
    CHECK(t.tutti.oltre_confine == doctest::Approx(0.5));
    CHECK(t.tutti.senza_confine == 1);
    CHECK(t.tutti.esiti == std::array<int, 4>{0, 1, 1, 2});
    CHECK(t.tutti.voti == std::array<int, 6>{1, 1, 1, 1, 0, 0});
    CHECK(t.tutti.voto_medio() == doctest::Approx(2.0));
    CHECK(t.per_genere.at("missione").sortite == 3);
    CHECK(t.per_genere.at("esercizio").sortite == 1);
    REQUIRE(t.per_missione.size() == 3u);
    CHECK(t.per_missione[0].missione == "porta_aperta");
    CHECK(t.per_missione[0].voli.sortite == 2);
    CHECK(t.per_missione[0].voto_migliore == 3);   // il 5 è di un volo ripreso
    CHECK(t.per_missione[0].ultimo_voto == 1);
    CHECK(t.regole_cambiate == 1);
    CHECK(t.interrotte == 1);
    CHECK(t.aerei_persi == 1);
    CHECK(t.rettificate == 0);

    // il tavolo: cambia il voto e l'esito; una seconda volta uguale non scrive; la terza cambia di nuovo, e vale l'ultima
    const std::vector<std::pair<std::string, std::string>> v1 = {{"esito", "1"}, {"voto", "4"}, {"tavolo_chiuso", "1"}, {"ric_parte", "0.6"}};
    CHECK(aggiungi_rettifica(f, sortita_117("A.2", v1), &perche) == EsitoScrittura::scritta);
    const std::string dopo = leggi_117(f);
    CHECK(dopo.find("V|chiave=A.2|esito=1|voto=4|tavolo_chiuso=1|ric_parte=0.6\n") != std::string::npos);
    CHECK(aggiungi_rettifica(f, sortita_117("A.2", v1), &perche) == EsitoScrittura::gia_c_e);
    CHECK(leggi_117(f) == dopo);
    CHECK(aggiungi_rettifica(f, sortita_117("A.2", {{"esito", "1"}, {"voto", "5"}}), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(f) == dopo + "V|chiave=A.2|voto=5\n");
    CHECK(aggiungi_rettifica(f, sortita_117("Z.9", {{"voto", "5"}}), &perche) == EsitoScrittura::negata);
    const Libretto l = Libretto::leggi(f);
    t = totali(l);
    CHECK(t.rettificate == 1);
    CHECK(t.tutti.sortite == 4);
    CHECK(t.tutti.esiti == std::array<int, 4>{0, 2, 1, 1});
    CHECK(t.tutti.voti[5] == 1);
    CHECK(t.tutti.voti[2] == 0);
    CHECK(l.sortita("A.2")->intero("voto") == 2);   // la riga scritta allora resta com'era
    // una rettifica senza il suo volo, e una riga S ripetuta: non cambiano i conti
    scrivi_117(f, leggi_117(f) + "V|chiave=Q.1|voto=5\nS|chiave=A.1|voto=5|durata_s=99999\n");
    const TotaliLibretto u = totali(Libretto::leggi(f));
    CHECK(u.tutti.sortite == 4);
    CHECK(u.tutti.ore == t.tutti.ore);
    CHECK(u.rettificate == 1);

    const std::string stampa = stampa_libretto(Libretto::leggi(f), "libretto.txt");
    CHECK(stampa.find("«Ivan»") != std::string::npos);
    CHECK(stampa.find("occhio_della_rhon") != std::string::npos);
    CHECK(stampa.find("4 sortite, 2:10 ore (giorno 0:30, notte 1:30; oltre il confine 0:30)") != std::string::npos);
    CHECK(stampa.find("Ripresi da un replay, a parte: 1 sortita, 2:00 ore") != std::string::npos);
    CHECK(stampa_libretto(Libretto::leggi(f + ".non_c_e"), "x").find("Nessun volo") != std::string::npos);
}

// --- i libretti di una cartella (docs/17 §2.3, «Un libretto per nome») ---

TEST_CASE("libretto 1.9.0: il nome: 24 caratteri e non byte, niente «|», a capo e controlli; è lo stesso con altre maiuscole, accenti e cirillico compresi") {
    const auto cirillico = [](int n) { std::string s; for (int i = 0; i < n; ++i) s += "Ж"; return s; };
    CHECK(nome_valido("Falco") == "Falco");
    CHECK(nome_valido("  Ivan il \"Falco\"  ") == "Ivan il \"Falco\"");
    CHECK(nome_valido("../../etc/passwd") == "../../etc/passwd");   // sta dentro il file: non è un percorso
    CHECK(nome_valido("a=b\\n %s") == "a=b\\n %s");
    CHECK(nome_valido(std::string(24, 'x')));
    CHECK(nome_valido(cirillico(24)));                              // 48 byte
    CHECK(nome_valido("  " + cirillico(24) + "  "));
    CHECK(nome_valido("飛行士"));
    for (const std::string& n : {std::string(), std::string("   "), std::string(25, 'x'), cirillico(25), std::string("a|b"), std::string("a\nb"), std::string("a\r"), std::string("a\tb"), std::string("a\0b", 3),
                                 std::string("a\x7F"), std::string("a\xC2\x85z"), std::string("a\xE2\x80\xA8z"), std::string("\xFF\xFE"), std::string("a\xC3"), std::string("\xC0\xAF"), std::string("\xED\xA0\x80")}) {
        std::string perche;
        CAPTURE(n);
        CHECK_FALSE(nome_valido(n, &perche));
        CHECK_FALSE(perche.empty());
    }
    for (const auto& [a, b] : std::vector<std::pair<std::string, std::string>>{{"Falco", "FALCO"}, {"Perché", "PERCHÉ"}, {"ÀÈÌÒÙ", "àèìòù"}, {"Иван Ёлкин", "ИВАН ёлкин"}, {"Ґалаґан Їжак", "ґАЛАҐАН їЖАК"}, {"Łódź Žižkov", "łÓDŹ žIŽKOV"},
                                                                               {"ÿ", "Ÿ"}, {"Ὀδυσσεύς x", "Ὀδυσσεύς X"}, {"ΑΘΗΝΆ", "αθηνά"}, {"Nguyễn", "NGUYỄN"}, {"日本", "日本"}}) {
        CAPTURE(a);
        CHECK(stesso_nome(a, b));
        CHECK(stesso_nome(b, a));
    }
    for (const auto& [a, b] : std::vector<std::pair<std::string, std::string>>{{"Falco", "Falco 2"}, {"e", "é"}, {"е", "e"}, {"и", "й"}, {"×", "÷"}, {"", "a"}, {"ı", "i"}}) {
        CAPTURE(a);
        CHECK_FALSE(stesso_nome(a, b));
    }
}

TEST_CASE("libretto 1.9.0: un libretto per nome: il nome arriva dopo i primi voli e i voli restano suoi; un altro nome un altro file; cambiarlo; ripeterlo apre quello che c'è") {
    using Fatto = SceltaPilota::Fatto;
    const std::string c = cartella_117("nomi") + "/libretti", testa = "PRIZRAK LIBRETTO 1\n";
    std::string perche, numero;
    CHECK(libretti(c).empty());
    CHECK(libretto_in_uso(c, "") == "");
    CHECK(numero_libero(c) == "001");
    CHECK_FALSE(std::filesystem::exists(c));   // guardare non crea niente
    // il primo volo crea 001.txt, senza nome
    CHECK(sortita_in_cartella(c, numero, sortita_117("A.1"), &perche) == EsitoScrittura::scritta);
    CHECK(numero == "001");
    CHECK(sortita_in_cartella(c, numero, sortita_117("A.2"), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(c + "/001.txt") == testa + "S|chiave=A.1\nS|chiave=A.2\n");
    // il nome arriva dopo: una riga in più, nello stesso file
    SceltaPilota s = scegli_pilota(c, "", "  Сокол ");
    CHECK(s.fatto == Fatto::nominato);
    CHECK(s.numero == "001");
    CHECK(s.nome == "Сокол");
    CHECK(leggi_117(c + "/001.txt") == testa + "S|chiave=A.1\nS|chiave=A.2\nN|nome=Сокол\n");
    CHECK(Libretto::leggi(c + "/001.txt").sortite().size() == 2u);
    // un altro nome: un altro file, e il primo non si tocca
    const std::string primo = leggi_117(c + "/001.txt");
    s = scegli_pilota(c, "001", "Perché");
    CHECK(s.fatto == Fatto::creato);
    CHECK(s.numero == "002");
    CHECK(leggi_117(c + "/002.txt") == testa + "N|nome=Perché\n");
    CHECK(leggi_117(c + "/001.txt") == primo);
    // gli stessi nomi con altre maiuscole: si aprono quelli, e non si scrive niente
    for (const auto& [n, dove] : std::vector<std::pair<std::string, std::string>>{{"сокол", "001"}, {"СОКОЛ", "001"}, {" PERCHÉ", "002"}, {"Perché", "002"}}) {
        CAPTURE(n);
        const std::string due = leggi_117(c + "/002.txt");
        s = scegli_pilota(c, "001", n);
        CHECK(s.fatto == Fatto::aperto);
        CHECK(s.numero == dove);
        CHECK(leggi_117(c + "/001.txt") == primo);
        CHECK(leggi_117(c + "/002.txt") == due);
    }
    // nomi che non vanno: non si scrive niente
    for (const std::string& n : {std::string(), std::string(25, 'x'), std::string("a|b"), std::string("a\nb")}) {
        CAPTURE(n);
        s = scegli_pilota(c, "001", n);
        CHECK(s.fatto == Fatto::non_valido);
        CHECK_FALSE(s.perche.empty());
        CHECK(libretti(c).size() == 2u);
        CHECK(leggi_117(c + "/001.txt") == primo);
    }
    // il nome cambiato: vale l'ultimo, i voli restano, e il vecchio torna libero; quello di un altro no
    CHECK(nomina_libretto(c, "001", "perchÉ", &perche) == EsitoScrittura::negata);
    CHECK(perche.find("002") != std::string::npos);
    CHECK(leggi_117(c + "/001.txt") == primo);
    CHECK(nomina_libretto(c, "001", "Сокол", &perche) == EsitoScrittura::gia_c_e);
    CHECK(nomina_libretto(c, "001", "СОКОЛ", &perche) == EsitoScrittura::scritta);   // le sue maiuscole
    CHECK(nomina_libretto(c, "001", "Беркут", &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(c + "/001.txt") == primo + "N|nome=СОКОЛ\nN|nome=Беркут\n");
    CHECK(Libretto::leggi(c + "/001.txt").nome == "Беркут");
    CHECK(Libretto::leggi(c + "/001.txt").sortite().size() == 2u);
    s = scegli_pilota(c, "001", "Сокол");
    CHECK(s.fatto == Fatto::creato);
    CHECK(s.numero == "003");
    // senza nessun libretto, il nome ne comincia uno
    const std::string vuota = cartella_117("nomi_vuota") + "/libretti";
    s = scegli_pilota(vuota, "", "Falco");
    CHECK(s.fatto == Fatto::creato);
    CHECK(s.numero == "001");
    CHECK(leggi_117(vuota + "/001.txt") == testa + "N|nome=Falco\n");
}

TEST_CASE("libretto 1.9.0: il libretto in uso: le opzioni senza numero, con uno che non c'è o storto; salvarle non lo perde, i valori di serie non lo toccano") {
    const std::string c = cartella_117("in_uso"), l = c + "/libretti", f = c + "/opzioni.txt", testa = "PRIZRAK LIBRETTO 1\n";
    std::filesystem::create_directories(l);
    for (const char* n : {"002", "003", "010", "1000"}) scrivi_117(l + "/" + n + ".txt", testa);
    // file che non sono libretti, o che non si chiamano come un libretto: non contano, ma il loro numero non si riusa
    scrivi_117(l + "/001.txt", "la lista della spesa\n");
    scrivi_117(l + "/1.txt", testa), scrivi_117(l + "/0004.txt", testa), scrivi_117(l + "/000.txt", testa), scrivi_117(l + "/005.TXT", testa), scrivi_117(l + "/x.txt", testa), scrivi_117(l + "/2000.txt", "altro\n");
    std::string numeri;
    for (const VoceCartella& v : libretti(l)) numeri += v.numero + " ";
    CHECK(numeri == "002 003 010 1000 ");
    CHECK(numero_libero(l) == "2001");
    CHECK(libretto_in_uso(l, "") == "002");      // manca: il più basso
    CHECK(libretto_in_uso(l, "003") == "003");
    CHECK(libretto_in_uso(l, "1000") == "1000");
    CHECK(libretto_in_uso(l, "007") == "002");   // non c'è
    CHECK(libretto_in_uso(l, "001") == "002");   // c'è, ma non è un libretto
    for (const std::string& n : {std::string("../x"), std::string("../../opzioni"), std::string("abc"), std::string("1"), std::string("0001"), std::string("000"), std::string("-01"), std::string("+01"), std::string(" 01"), std::string("001 "),
                                 std::string("001/../../x"), std::string("0x1"), std::string("001\0", 4), std::string("99999999999999999999"), std::string("٠٠١")}) {
        CAPTURE(n);
        CHECK_FALSE(numero_valido(n));
        CHECK(file_del_libretto(l, n).empty());
        CHECK(libretto_in_uso(l, n) == "002");
        scrivi_117(f, "volume=0.5\nlibretto=" + n + "\n");
        CHECK(Opzioni::leggi(f, {}).libretto.empty());
    }
    // quello che si scrive si rilegge; un valore storto in memoria non arriva sul file
    Opzioni o;
    CHECK(o.libretto.empty());
    o.scrivi(f);
    CHECK(leggi_117(f).find("libretto=") == std::string::npos);
    o.libretto = "../x";
    o.scrivi(f);
    CHECK(leggi_117(f).find("libretto=") == std::string::npos);
    o.libretto = "003", o.volume = 3;
    o.scrivi(f);
    CHECK(Opzioni::leggi(f, {}) == o);
    // la pagina delle opzioni: i valori di serie rimettono tutto, ma non chi vola; e salvare non perde il libretto
    Opzioni viva = Opzioni::leggi(f, {});
    PaginaOpzioni p(viva, Opzioni{});
    p.torna_di_serie();
    CHECK(viva.volume == Opzioni{}.volume);
    CHECK(viva.libretto == "003");
    viva.scrivi(f);
    CHECK(Opzioni::leggi(f, {}).libretto == "003");
    // `--pilota` cambia quella riga sola: anche quel che questa versione non conosce resta com'è
    scrivi_117(f, "volume=0.5\nlibretto=003\nuna_cosa_futura=7\nlibretto=storto\nr_danni=1");
    CHECK(Opzioni::scrivi_libretto(f, "010"));
    CHECK(leggi_117(f) == "volume=0.5\nuna_cosa_futura=7\nr_danni=1\nlibretto=010\n");
    CHECK_FALSE(Opzioni::scrivi_libretto(f, "../x"));
    CHECK(leggi_117(f) == "volume=0.5\nuna_cosa_futura=7\nr_danni=1\nlibretto=010\n");
    CHECK(Opzioni::scrivi_libretto(c + "/nuova/opzioni.txt", "002"));   // senza file: gli altri valori restano quelli del gioco
    CHECK(leggi_117(c + "/nuova/opzioni.txt") == "libretto=002\n");
    CHECK_FALSE(Opzioni::scrivi_libretto(f + "/sotto/opzioni.txt", "002"));
}

TEST_CASE("libretto 1.9.0: la chiave è unica fra tutti i libretti e la rettifica segue il suo volo; il futuro e l'estraneo non si toccano; l'elenco degli altri") {
    using Fatto = SceltaPilota::Fatto;
    const std::string c = cartella_117("cartella") + "/libretti", testa = "PRIZRAK LIBRETTO 1\n";
    std::filesystem::create_directories(c);
    const std::string uno = testa + "N|nome=Falco\nS|chiave=A.1|voto=3|durata_s=3600|notte_s=0|oltre_s=0\n", due = testa + "S|chiave=B.1|voto=4|durata_s=1800|notte_s=0|oltre_s=0\nS|chiave=B.2|durata_s=60|ripreso=1\n";
    scrivi_117(c + "/001.txt", uno), scrivi_117(c + "/002.txt", due);
    std::string perche, numero = "002";
    // lo stesso volo, con l'altro libretto in uso: non entra due volte, e si dice dov'è
    CHECK(sortita_in_cartella(c, numero, sortita_117("A.1", {{"voto", "5"}}), &perche) == EsitoScrittura::gia_c_e);
    CHECK(numero == "001");
    CHECK(leggi_117(c + "/001.txt") == uno);
    CHECK(leggi_117(c + "/002.txt") == due);
    // la rettifica va dove sta il volo, non nel libretto in uso
    CHECK(rettifica_in_cartella(c, sortita_117("A.1", {{"voto", "5"}}), &perche) == EsitoScrittura::scritta);
    CHECK(leggi_117(c + "/001.txt") == uno + "V|chiave=A.1|voto=5\n");
    CHECK(leggi_117(c + "/002.txt") == due);
    CHECK(rettifica_in_cartella(c, sortita_117("Z.9", {{"voto", "5"}}), &perche) == EsitoScrittura::negata);
    // un formato futuro: è un libretto, si legge e si elenca, non ci si scrive; chi dà un nome comincia un altro file
    const std::string futuro = "PRIZRAK LIBRETTO 9\nS|chiave=F.1|durata_s=7200\n", estraneo = "la lista della spesa";
    scrivi_117(c + "/003.txt", futuro), scrivi_117(c + "/004.txt", estraneo);
    numero = "003";
    CHECK(sortita_in_cartella(c, numero, sortita_117("C.1"), &perche) == EsitoScrittura::negata);
    CHECK(sortita_in_cartella(c, numero, sortita_117("F.1"), &perche) == EsitoScrittura::gia_c_e);
    CHECK(nomina_libretto(c, "003", "Aquila", &perche) == EsitoScrittura::negata);
    CHECK(nomina_libretto(c, "004", "Aquila", &perche) == EsitoScrittura::negata);
    SceltaPilota s = scegli_pilota(c, "003", "Aquila");
    CHECK(s.fatto == Fatto::creato);
    CHECK(s.numero == "005");
    CHECK(leggi_117(c + "/003.txt") == futuro);
    CHECK(leggi_117(c + "/004.txt") == estraneo);
    // una riga a metà si chiude anche quando arriva il nome, e il nome vale
    scrivi_117(c + "/002.txt", due + "S|chiave=B.3|dur");
    CHECK(scegli_pilota(c, "002", "Иван").fatto == Fatto::nominato);
    CHECK(leggi_117(c + "/002.txt") == due + "S|chiave=B.3|dur|tronca=1\nN|nome=Иван\n");
    // la stampa: quello in uso per intero, poi gli altri; la somma non conta i voli ripresi
    const std::string stampa = stampa_libretti(c, "001");
    MESSAGE(stampa);
    CHECK(stampa.find("LIBRETTO " + c + "/001.txt\n") == 0u);
    CHECK(stampa.find("pilota «Falco»") != std::string::npos);
    const std::size_t altri = stampa.find("GLI ALTRI LIBRETTI");
    REQUIRE(altri != std::string::npos);
    CHECK(stampa.find("002    Иван                     1 sortita, 0:30 ore; riprese da un replay, a parte: 1\n", altri) != std::string::npos);
    CHECK(stampa.find("003    senza nome               1 sortita, 2:00 ore; di un formato più nuovo\n", altri) != std::string::npos);
    CHECK(stampa.find("004", altri) == std::string::npos);
    CHECK(stampa.find("005    Aquila                   0 sortite, 0:00 ore\n", altri) != std::string::npos);
    CHECK(stampa.find("Falco", altri) == std::string::npos);
    const std::string niente = stampa_libretti(cartella_117("cartella_vuota") + "/libretti", "");
    CHECK(niente.find("/001.txt") != std::string::npos);
    CHECK(niente.find("Nessun volo") != std::string::npos);
    CHECK(niente.find("GLI ALTRI") == std::string::npos);
}

// --- i voli ---

TEST_CASE("libretto 1.9.0: dal gioco: il primo volo comincia 001 senza nome, il nome dato dopo tiene i voli già fatti, e la riga va nel libretto in uso al decollo") {
    const std::string c = cartella_117("piloti"), l = c + "/libretti";
    const auto un_volo = [](ScenaMissione& m, double s) {
        m.decolla();
        vola_117(m, s);
        m.passo(fine_a_comando(), DT_117);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        m.chiudi_rientro();
    };
    const auto voli = [&](const std::string& n) { return Libretto::leggi(l + "/" + n + ".txt").sortite().size(); };
    auto m = missione_117();
    m->salva_replay_in(c);
    un_volo(*m, 2.0), un_volo(*m, 3.0);
    CHECK(voli("001") == 2u);
    // il nome arriva dopo, come con `--pilota`
    SceltaPilota s = scegli_pilota(l, m->opzioni_gioco().libretto, "Сокол");
    CHECK(s.fatto == SceltaPilota::Fatto::nominato);
    un_volo(*m, 4.0);
    CHECK(voli("001") == 3u);
    CHECK(Libretto::leggi(l + "/001.txt").nome == "Сокол");
    // un altro pilota
    s = scegli_pilota(l, "001", "Falco");
    REQUIRE(s.numero == "002");
    m->opzioni_gioco().libretto = s.numero;
    un_volo(*m, 5.0);
    CHECK(voli("001") == 3u);
    CHECK(voli("002") == 1u);
    // cambiato in volo: vale dal volo dopo
    m->decolla();
    vola_117(*m, 2.5);
    m->opzioni_gioco().libretto = "001";
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    m->chiudi_rientro();
    CHECK(m->numero_libretto() == "002");
    CHECK(voli("002") == 2u);
    un_volo(*m, 3.5);
    CHECK(voli("001") == 4u);
    // il file in uso cancellato a metà volo: si rifà con lo stesso numero
    m->opzioni_gioco().libretto = "002";
    m->decolla();
    vola_117(*m, 1.5);
    std::filesystem::remove(l + "/002.txt");
    m->passo(fine_a_comando(), DT_117);
    CHECK(voli("002") == 1u);
}

TEST_CASE("libretto 1.9.0: un volo finito è una riga; rivederlo, completarne l'analisi e guardarlo non ne aggiunge; riprenderlo sì, una, segnata") {
    const std::string c = cartella_117("volo");
    auto m = missione_117();
    m->salva_replay_in(c);
    m->opzioni_gioco().libretto = "../x";   // un valore storto non fa uscire dalla cartella
    const std::string f = c + "/libretti/001.txt";
    m->decolla();
    vola_117(*m, 20.0);
    CHECK_FALSE(std::filesystem::exists(f));
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE_FALSE(m->ultimo_replay().empty());
    Libretto l = Libretto::leggi(f);
    CHECK(l.stato == Libretto::Stato::buono);
    CHECK(l.nome.empty());
    CHECK(m->numero_libretto() == "001");
    REQUIRE(l.sortite().size() == 1u);
    const RigaLibretto riga = l.righe.back();
    MESSAGE("la riga (", riga.in_testo().size(), " byte): ", riga.in_testo());
    CHECK(da_riga(riga).chiave == m->fatti_sortita().chiave);
    CHECK(in_riga(da_riga(riga)) == riga);
    CHECK(*riga.testo("chiave") == esa_117(m->registro().testa.impronta_finale) + "." + std::to_string(m->registro().passi()) + "." + std::to_string(m->registro().testa.seme) + ".porta_aperta");
    CHECK(*riga.testo("versione") == PRIZRAK_VERSIONE);
    CHECK(*riga.testo("missione") == "porta_aperta");
    CHECK(*riga.testo("genere") == "missione");
    CHECK(*riga.testo("fine") == "interrotta");
    CHECK(riga.intero("ripreso") == 0);
    CHECK(riga.intero("regole_std") == 1);
    CHECK(std::abs(*riga.numero("durata_s") - m->missione().tempo()) < 0.001);   // tre decimali
    CHECK(riga.testo("gradino"));
    CHECK(riga.testo("voto"));
    // niente percorsi, niente di chi usa il computer
    CHECK(c + "/" + *riga.testo("nastro") == m->ultimo_replay());
    CHECK(leggi_117(f).find(c) == std::string::npos);
    CHECK(leggi_117(f).find("/home/") == std::string::npos);
    if (const char* u = std::getenv("USER"); u && *u) CHECK(leggi_117(f).find(u) == std::string::npos);
    // quel che la missione non usa è assente, non zero
    for (const char* q : {"es_n", "es_voto", "ric_parte", "eei_tot", "tentativi", "strisce_buone", "scoppi_fuori", "ricerca", "accanto", "scorta_notata"}) {
        CAPTURE(q);
        CHECK_FALSE(riga.testo(q));
    }

    const std::string prima = leggi_117(f), nastro = m->ultimo_replay();
    // il nastro rivisto dal debriefing (tasto R), con la cartella della scena
    ComandiBanco r;
    r.volo.riparti = true;
    m->passo(r, DT_117);
    REQUIRE(m->replay());
    m->replay()->completa();
    CHECK_FALSE(m->replay()->divergenza());
    m->replay()->salta(5.0);
    m->replay()->completa();
    m->gioco_chiuso();   // la finestra chiusa guardando un nastro
    ComandiBanco esc;
    esc.indietro = true;
    m->passo({}, DT_117);
    m->passo(esc, DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK(leggi_117(f) == prima);
    // e da `--replay`: l'analisi, un salto alla fine, l'immagine
    {
        ScenaReplay q(DATI_117, RegistroComandi::carica(nastro));
        q.salva_replay_in(c);
        q.completa();
        CHECK_FALSE(q.divergenza());
        q.salta(q.durata());
        q.completa();
        Tela t;
        q.disegna(t, 0.5, {});
        q.gioco_chiuso();
        CHECK(leggi_117(f) == prima);
        // ripreso a metà e chiuso a comando: una riga in più, segnata; il libretto in uso viene dalle opzioni di chi gioca, non dal nastro
        scrivi_117(c + "/libretti/000.txt", "non è un libretto");
        REQUIRE(Opzioni::scrivi_libretto(c + "/opzioni.txt", "001"));
        q.salta(10.0);
        q.completa();
        q.passo(r, DT_117);
        REQUIRE(q.ripreso());
        for (int i = 0; i < 120; ++i) q.passo({}, DT_117);
        q.passo(fine_a_comando(), DT_117);
        REQUIRE(q.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
        l = Libretto::leggi(f);
        REQUIRE(l.sortite().size() == 2u);
        CHECK(leggi_117(f).rfind(prima, 0) == 0);
        CHECK(l.sortite()[1].intero("ripreso") == 1);
        CHECK(totali(l).tutti.sortite == 1);
        CHECK(totali(l).ripresi.sortite == 1);
        // i secondi contati comprendono il pezzo rigiocato, come la durata
        CHECK(q.dal_vivo().conta_volo().campioni == static_cast<int>(q.dal_vivo().missione().telemetria().size()));
    }
    // un altro volo della stessa scena: un'altra riga, non più ripresa, coi conti da capo
    m->passo([] { ComandiBanco i; i.conferma = true; return i; }(), DT_117);
    m->decolla();
    CHECK(m->conta_volo().campioni == 0);
    vola_117(*m, 4.0);
    m->passo(fine_a_comando(), DT_117);
    l = Libretto::leggi(f);
    REQUIRE(l.sortite().size() == 3u);
    CHECK(l.sortite()[2].intero("ripreso") == 0);
    CHECK(m->conta_volo().campioni == static_cast<int>(m->missione().telemetria().size()));
}

TEST_CASE("libretto 1.9.0: senza cartella non si scrive niente; se il libretto non si può scrivere il debriefing si apre lo stesso") {
    auto m = missione_117();
    CHECK(m->cartella_libretti().empty());
    m->decolla();
    vola_117(*m, 3.0);
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(m->fatti_sortita().chiave);      // i fatti ci sono, ma restano in memoria
    CHECK_FALSE(m->fatti_sortita().nastro);
    CHECK_FALSE(m->fatti_sortita().quando);
    m->chiudi_rientro();
    // con la cartella, ma col libretto di un formato futuro
    const std::string c = cartella_117("negato"), futuro = "PRIZRAK LIBRETTO 9\n";
    std::filesystem::create_directories(c + "/libretti");
    scrivi_117(c + "/libretti/001.txt", futuro);
    m->salva_replay_in(c);
    m->decolla();
    vola_117(*m, 3.0);
    m->passo(fine_a_comando(), DT_117);
    CHECK(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK_FALSE(m->ultimo_replay().empty());
    m->chiudi_rientro();
    CHECK(leggi_117(c + "/libretti/001.txt") == futuro);
    // e con la cartella che non si può creare: né nastro né riga, ma il debriefing sì
    scrivi_117(c + "/file", "x");
    m->salva_replay_in(c + "/file/sotto");
    m->decolla();
    vola_117(*m, 3.0);
    m->passo(fine_a_comando(), DT_117);
    CHECK(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK(m->ultimo_replay().empty());
}

TEST_CASE("libretto 1.9.0: il contatore legge il confine al decollo e poi non torna sul disco") {
    // Con `VoloProva::a_est_del_confine` erano sei letture di rete.toml al secondo, finché non scoppiava una bomba
    const std::string c = cartella_117("confine");
    auto m = missione_117();
    m->decolla();
    vola_117(*m, 1.0);
    const auto& s = m->volo().aereo().stato();
    REQUIRE(m->volo().a_est_del_confine(s.x, s.y));
    ContaVolo vero;
    vero.azzera(DATI_117, m->volo().terreno());
    vero.campione(m->missione(), m->volo());
    CHECK(vero.oltre_s == 0.0);
    // un confine finto, tutto a est dell'aereo, cancellato prima di volare: vale quello letto al decollo
    std::filesystem::create_directories(c + "/traffico_aereo");
    std::ofstream(c + "/traffico_aereo/rete.toml") << "[confine]\nlinea = [[56.0, 30.0], [45.0, 30.0]]\n";
    ContaVolo finto;
    finto.azzera(c, m->volo().terreno());
    std::filesystem::remove(c + "/traffico_aereo/rete.toml");
    finto.campione(m->missione(), m->volo());
    CHECK(finto.oltre_s == 1.0);
    CHECK(finto.campioni == 1);
    // spenta resta spenta anche dopo un decollo
    finto.raccolta(false);
    finto.azzera(DATI_117, m->volo().terreno());
    finto.passo(m->missione(), m->volo());
    CHECK(finto.campioni == 0);
}

namespace {
const VoceLibretto* voce_117(const std::optional<std::vector<VoceLibretto>>& campo, const std::string& nome) {
    if (campo)
        for (const VoceLibretto& v : *campo)
            if (v.nome == nome) return &v;
    return nullptr;
}
double somma_117(const std::optional<std::vector<VoceLibretto>>& campo, std::size_t parte) {
    double s = 0.0;
    if (campo)
        for (const VoceLibretto& v : *campo) s += v.numero(parte).value_or(0.0);
    return s;
}
}  // namespace

TEST_CASE("libretto 1.9.0: per arma: una bomba a segno e una fuori, coi loro scarti dal primario; il volo dopo riparte da capo") {
    auto m = missione_117();
    m->decolla();
    vola_117(*m, 1.0);
    VoloProva& v = m->volo();
    const DifesaAerea& d = *v.difesa();
    const Istanza* hpi = nullptr;
    for (const ElementoSito& e : d.elementi())
        if (!hpi && e.ruolo == "hpi" && e.posto == m->missione().dati().posto) hpi = &d.istanze()[e.istanza];
    REQUIRE(hpi);
    const double x = hpi->x, y = hpi->y;
    v.prova_bomba_a(x, y);
    v.prova_bomba_a(x - 9000.0, y - 7000.0);
    const std::vector<double> scarti = m->missione().scarti_impatti(v);
    REQUIRE(scarti.size() == 2u);
    vola_117(*m, 1.0);
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const FattiSortita& f = m->fatti_sortita();
    MESSAGE("armi: ", in_voci(f.armi.value_or(std::vector<VoceLibretto>{})), "; scarti ", scarti[0], " e ", scarti[1]);
    REQUIRE(f.armi);
    REQUIRE(f.armi->size() == 1u);
    CHECK((*f.armi)[0] == VoceLibretto{"KAB-500L", {{2.0}, {1.0}, {std::round(scarti[0]), std::round(scarti[1])}}});
    CHECK(scarti[0] < 5.0);
    CHECK(scarti[1] > 5000.0);
    CHECK(f.lasciate == 2);
    CHECK(f.armi_a_segno == "KAB-500L");
    CHECK_FALSE(f.fuoco);   // nessuno ha sparato: lo zero sta in fuoco_subito
    CHECK(f.fuoco_subito == 0);
    m->decolla();
    vola_117(*m, 1.0);
    m->passo(fine_a_comando(), DT_117);
    CHECK_FALSE(m->fatti_sortita().armi);
    CHECK(m->fatti_sortita().lasciate == 0);
}

TEST_CASE("libretto 1.9.0: per arma, dalle baie: bombe inerti, un missile guidato e uno aria-aria; il conto per tipo è quello delle armi lasciate") {
    VoloProva v(DATI_117);
    RegoleVolo r = v.regole();
    r.danni = 2, r.guasti_avionica = false;
    v.imposta_regole(r);
    CaricoMissione c;
    c.baie[0].arma = "fab500m62", c.baie[0].quante = 3;
    c.baie[1].arma = "kh29l", c.baie[1].quante = 1;
    c.baie[2].arma = "r73", c.baie[2].quante = 1;
    c.baie[3].arma = "r73", c.baie[3].quante = 1;
    v.imposta_carico(c);
    v.imposta_partenza(50.52, 10.45, 1500.0, 215.0);
    Missione mi(DatiMissione::carica(DATI_117 + "/missioni/porta_aperta.toml", v.terreno()));
    ContaVolo conta;
    conta.azzera(DATI_117, v.terreno());
    const auto avanti = [&](double s, const ComandiBanco& k = {}) {
        for (int i = 0; i < static_cast<int>(std::lround(s * 60.0)); ++i) v.passo(i == 0 ? k : ComandiBanco{}, DT_117), mi.passo(v, DT_117), conta.passo(mi, v);
    };
    ComandiBanco quota, sgancio, tasto, baie;
    quota.volo.quota = true, sgancio.sgancio = true, tasto.mfd_tasto = 2, baie.baie = true;
    avanti(0.5, quota);
    // tre FAB inerti dalla B1: nessun impatto, e quindi nessuno scarto
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, tasto);
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, tasto);
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, tasto, 5);
    REQUIRE(v.inerte());
    avanti(5.0, sgancio);
    CHECK(v.armi_sganciate() == std::vector<std::string>(3, "FAB-500 M-62"));
    // la Kh-29L dalla B2, senza aggancio
    v.prova_pannello("staz", 1);
    avanti(0.1);
    if (!v.baie_aperte()) avanti(3.0, baie);   // la serie le ha lasciate aperte
    REQUIRE(v.baie_aperte());
    v.prova_lancio_guidata();
    avanti(0.5);
    // e un R-73 dalle laterali, contro nessuno
    v.prova_pannello("staz", 2);
    avanti(0.1);
    v.prova_lancio_aria(987654);
    avanti(60.0);
    ContestoSortita cs;
    const FattiSortita f = raccogli_sortita(mi, v, conta, cs);
    MESSAGE("armi: ", in_voci(f.armi.value_or(std::vector<VoceLibretto>{})), "; impatti ", v.impatti().size(), "; radar: ", in_voci(f.radar.value_or(std::vector<VoceLibretto>{})));
    REQUIRE(f.armi);
    CHECK(static_cast<int>(v.armi_sganciate().size()) == v.armi_lasciate());
    CHECK(f.lasciate == 5);
    CHECK(somma_117(f.armi, 0) == 5.0);
    const VoceLibretto *fab = voce_117(f.armi, "FAB-500 M-62"), *kh = voce_117(f.armi, "Kh-29L"), *r73 = voce_117(f.armi, "R-73");
    REQUIRE(fab);
    CHECK(fab->numero(0) == 3.0);
    CHECK(fab->numero(1) == 0.0);
    CHECK_FALSE(fab->numero(2));
    REQUIRE(kh);
    CHECK(kh->numero(0) == 1.0);
    REQUIRE(r73);
    CHECK(r73->numero(0) == 1.0);
    CHECK(r73->numero(1) == 0.0);
    CHECK_FALSE(r73->numero(2));   // è scoppiato a terra, e sta fra gli impatti: ma dov'è caduto non è uno scarto
    CHECK(std::any_of(v.impatti_armi().begin(), v.impatti_armi().end(), [](const VoloProva::ImpattoArma& q) { return q.arma == "R-73"; }));
    CHECK(f.lanci_aria == 1);
    CHECK(f.aria_abbattuti == 0);
    CHECK(f.aria_danneggiati == 0);
    // la macchina del reparto c'è quando la guerra va avanti da una sortita all'altra
    CHECK_FALSE(f.macchina);
    VoloProva w(DATI_117);
    w.imposta_stato(w.chiudi_sortita(600.0));
    REQUIRE(w.macchina_in_volo() == 1);
    CHECK(raccogli_sortita(mi, w, conta, cs).macchina == 1);
}

TEST_CASE("libretto 1.9.0: un MIM-23B lanciato contro un altro aereo sta nella lista della difesa, e non è fuoco subito") {
    // come nelle prove del nodo 102: il collegamento della batteria tagliato, e un aereo NATO muto che le arriva addosso; il Prizrak è lontano a ovest
    VoloProva v(DATI_117);
    RegoleVolo r = v.regole();
    r.danni = 2, r.schianto = false;
    v.imposta_regole(r);
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.2, 7.9, 6000.0, 270.0);
    v.imposta_sole(290, 11.0, 50.2, 7.9);
    v.prova_aereo_muto(50.18, 9.62, 3000.0, 90.0, 150.0, true);
    for (int i = 0; i < 60 * 240 && v.fuoco_avversario().empty(); ++i) v.prova_collegamento(0, false), v.passo({}, DT_117);
    REQUIRE(v.fuoco_avversario().size() >= 1u);
    REQUIRE(static_cast<int>(v.fuoco_avversario().size()) == v.difesa()->lanci_su_altri());
    CHECK(v.fuoco_avversario()[0].su_altro);
    const Missione mi(DatiMissione::carica(DATI_117 + "/missioni/porta_aperta.toml", v.terreno()));
    const FattiSortita f = raccogli_sortita(mi, v, ContaVolo{}, ContestoSortita{});
    CHECK(f.fuoco_subito == 0);
    CHECK_FALSE(f.fuoco);
}

TEST_CASE("libretto 1.9.0: l'esercizio e il volo libero sono voli, senza i campi del conflitto; il teatro non si muove") {
    const std::string c = cartella_117("esercizio");
    auto m = missione_117("/addestramento/es04_avvicinamento.toml");
    m->salva_replay_in(c);
    m->decolla();
    vola_117(*m, 5.0);
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const Libretto l = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(l.sortite().size() == 1u);
    const RigaLibretto r = l.sortite()[0];
    CHECK(*r.testo("genere") == "esercizio");
    CHECK(r.intero("es_n") == m->dati_missione().ordine);
    CHECK(r.si_no("es_fasi_5") == false);
    for (const char* q : {"gradino", "avversario", "negabilita", "guerra", "indizi_nato", "visti", "non_assegnati", "annullata", "tavolo_chiuso", "primari"}) {
        CAPTURE(q);
        CHECK_FALSE(r.testo(q));
    }
    CHECK_FALSE(std::filesystem::exists(c + "/teatro.txt"));
    // il volo libero, dalla pagina dell'addestramento: non ha voto, e la riga non ne inventa uno
    auto n = missione_117();
    n->salva_replay_in(c);
    n->apri_scelta();
    ComandiBanco k, invio;
    k.clic = {ClicSchermo::Tipo::sinistro, ScenaMissione::BOTTONE_ADDESTRAMENTO.x + 5, ScenaMissione::BOTTONE_ADDESTRAMENTO.y + 5};
    invio.conferma = true;
    n->passo(k, DT_117);
    REQUIRE(n->fase() == ScenaMissione::Fase::addestramento);
    const Rettangolo libero = n->riga_esercizio(static_cast<int>(n->esercizi().size()) - 1);
    k.clic = {ClicSchermo::Tipo::sinistro, libero.x + 10, libero.y + 10};
    n->passo(k, DT_117);
    n->passo(invio, DT_117);
    REQUIRE(n->fase() == ScenaMissione::Fase::briefing);
    n->passo(invio, DT_117);
    REQUIRE(n->fase() == ScenaMissione::Fase::volo);
    vola_117(*n, 3.0);
    n->gioco_chiuso();
    REQUIRE(n->fase() == ScenaMissione::Fase::debriefing);
    const Libretto due = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(due.sortite().size() == 2u);
    CHECK(*due.sortite()[1].testo("genere") == "libero");
    CHECK_FALSE(due.sortite()[1].testo("voto"));
    CHECK_FALSE(due.sortite()[1].testo("es_n"));
    CHECK(due.righe.back().in_testo().find("addestramento/") == std::string::npos);
    CHECK(totali(due).per_genere.at("libero").sortite == 1);
}

TEST_CASE("libretto 1.9.0: la finestra chiusa in volo vale «CHIUDI IL VOLO»: nastro, riga, lo stesso teatro; anche in pausa e con le opzioni aperte") {
    // lo stesso volo dalla scheda degli ordini, chiuso in quattro modi: a comando (E), con la finestra in volo, in pausa, dalla pagina delle opzioni
    std::string teatro, riga_a_comando;
    for (const std::string modo : {"comando", "volo", "pausa", "opzioni"}) {
        CAPTURE(modo);
        const std::string c = cartella_117("chiusura_" + modo);
        auto m = missione_117();
        m->salva_replay_in(c);
        m->rientro_al_tavolo(true);
        m->apri_scelta();
        REQUIRE(m->fase() == ScenaMissione::Fase::scelta);
        m->gioco_chiuso();   // sulla scheda non c'è niente da chiudere
        CHECK(m->fase() == ScenaMissione::Fase::scelta);
        int k = -1;
        for (int i = 0; i < static_cast<int>(m->ordini().size()); ++i)
            if (m->ordini()[static_cast<std::size_t>(i)].file.find("porta_aperta") != std::string::npos) k = i;
        REQUIRE(k >= 0);
        m->scegli_ordine(k);
        m->gioco_chiuso();   // sul briefing nemmeno
        CHECK_FALSE(std::filesystem::exists(c + "/libretti/001.txt"));
        m->decolla();
        vola_117(*m, 6.0);
        ComandiBanco p;
        p.pausa = true;
        if (modo == "comando") m->passo(fine_a_comando(), DT_117);
        if (modo == "pausa" || modo == "opzioni") {
            m->passo(p, DT_117);
            REQUIRE(m->in_pausa());
        }
        if (modo == "opzioni") {
            ComandiBanco o;
            o.opzioni = true;
            m->passo(o, DT_117);
            REQUIRE(m->fase() == ScenaMissione::Fase::opzioni);
        }
        if (modo != "comando") m->gioco_chiuso();
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        CHECK(m->rientro() == ScenaMissione::Rientro::chiuso);
        CHECK(m->missione().fine() == FineMissione::interrotta);
        const Libretto l = Libretto::leggi(c + "/libretti/001.txt");
        REQUIRE(l.sortite().size() == 1u);
        CHECK(*l.sortite()[0].testo("fine") == "interrotta");
        rigioca_fedele(m->ultimo_replay());
        // il teatro è andato avanti, e uguale in tutti i modi; e così la riga, a parte l'ora e il nome del nastro
        const std::string t = leggi_117(c + "/teatro.txt");
        REQUIRE_FALSE(t.empty());
        RigaLibretto r = l.sortite()[0];
        r.metti("quando", ""), r.metti("nastro", "");
        if (modo == "comando") teatro = t, riga_a_comando = r.in_testo();
        CHECK(t == teatro);
        CHECK(r.in_testo() == riga_a_comando);
        const std::string file = leggi_117(c + "/libretti/001.txt");
        m->gioco_chiuso();   // nel debriefing non succede niente
        CHECK(leggi_117(c + "/libretti/001.txt") == file);
    }
}

TEST_CASE("libretto 1.9.0: la finestra chiusa con la fine già in arrivo la aspetta, ma non si blocca; un volo ripreso si chiude anche lui") {
    const std::string c = cartella_117("attesa");
    auto m = missione_117();
    m->salva_replay_in(c);
    m->decolla();
    vola_117(*m, 3.0);
    // il sedile: in quota ci vogliono minuti di paracadute. Senza tempo da aspettare il volo si perde, e il gioco si chiude
    ComandiBanco sedile;
    sedile.eiezione = true;
    for (int i = 0; i < 600 && !m->volo().eiezione().partita(); ++i) m->passo(i % 2 == 0 ? sedile : ComandiBanco{}, DT_117);
    REQUIRE(m->volo().eiezione().partita());
    const auto da = std::chrono::steady_clock::now();
    m->gioco_chiuso(0.2);
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - da).count();
    MESSAGE("chiusura con 0,2 s d'attesa: ", s, " s");
    CHECK(s < 5.0);
    if (m->fase() == ScenaMissione::Fase::volo) CHECK_FALSE(std::filesystem::exists(c + "/libretti/001.txt"));
    // e con tutto il tempo che serve finisce da sé, con la sua fine vera
    m->gioco_chiuso(120.0);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK(m->missione().fine() == FineMissione::eiezione);
    const Libretto l = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(l.sortite().size() == 1u);
    CHECK(*l.sortite()[0].testo("fine") == "eiezione");
    CHECK(l.sortite()[0].si_no("aereo_perso") == true);
    CHECK(l.sortite()[0].testo("ricerca"));
    rigioca_fedele(m->ultimo_replay());

    // il volo ripreso da `--replay`, chiuso con la finestra
    ScenaReplay q(DATI_117, RegistroComandi::carica(m->ultimo_replay()));
    q.salva_replay_in(c);
    q.completa();
    q.salta(1.0);
    q.completa();
    q.gioco_chiuso();
    CHECK(Libretto::leggi(c + "/libretti/001.txt").sortite().size() == 1u);   // finché si guarda, niente
    ComandiBanco r;
    r.volo.riparti = true;
    q.passo(r, DT_117);
    REQUIRE(q.ripreso());
    for (int i = 0; i < 60; ++i) q.passo({}, DT_117);
    q.gioco_chiuso();
    const Libretto d = Libretto::leggi(c + "/libretti/001.txt");
    REQUIRE(d.sortite().size() == 2u);
    CHECK(d.sortite()[1].intero("ripreso") == 1);
    CHECK(*d.sortite()[1].testo("fine") == "interrotta");
}

namespace {
// «Porta aperta» intera col pilota di prova, con o senza la raccolta
std::unique_ptr<ScenaMissione> porta_aperta_117(bool raccolta) {
    auto m = missione_117();
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->raccolta(raccolta);
    m->passo([] { ComandiBanco c; c.conferma = true; return c; }(), DT_117);
    CHECK(m->conta_volo().accesa() == raccolta);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    MESSAGE("raccolta ", raccolta ? "accesa" : "spenta", ": ", m->passi(), " passi, impronta ", esa_117(m->impronta()));
    CHECK(m->passi() == 28776u);
    CHECK(m->impronta() == 0x6A78DFAAD2A08B30ull);
    CHECK(m->missione().esito() == EsitoMissione::parziale);
    CHECK(m->missione().voto() == 3);
    return m;
}
}  // namespace

TEST_CASE("libretto 1.9.0: «Porta aperta» col pilota di prova senza la raccolta: impronta 6A78DFAAD2A08B30, PARZIALE 3") {
    auto m = porta_aperta_117(false);
    CHECK(m->conta_volo().campioni == 0);
    CHECK_FALSE(m->fatti_sortita().notte_s);   // senza contatore quei campi sono assenti, non zero
    CHECK(m->fatti_sortita().durata_s);
}

TEST_CASE("libretto 1.9.0: «Porta aperta» con la raccolta: la stessa impronta, e i fatti uguali al SOMMARIO e alla missione") {
    auto pm = porta_aperta_117(true);
    const ScenaMissione& m = *pm;
    const Missione& mi = m.missione();
    const VoloProva& v = m.volo();
    const FattiSortita& f = m.fatti_sortita();
    MESSAGE(in_riga(f).in_testo());
    // le formule del SOMMARIO com'erano scritte fino alla 1.8.0, rifatte qui
    double km = 0.0, somma_agl = 0.0, min_agl = 1e9, v_max = 0.0, mach_max = 0.0, g_max = 0.0, g_min = 9.0, sotto300 = 0.0, sotto150 = 0.0, in_traccia = 0.0, quota = -1e9;
    const auto& tel = mi.telemetria();
    for (std::size_t i = 0; i < tel.size(); ++i) {
        const CampioneVolo& q = tel[i];
        if (i > 0) km += std::hypot(q.x - tel[i - 1].x, q.y - tel[i - 1].y) / 1000.0;
        const double agl = q.z - q.suolo;
        somma_agl += agl, min_agl = std::min(min_agl, agl);
        v_max = std::max(v_max, static_cast<double>(q.ias)), mach_max = std::max(mach_max, static_cast<double>(q.mach));
        g_max = std::max(g_max, static_cast<double>(q.nz)), g_min = std::min(g_min, static_cast<double>(q.nz));
        sotto300 += agl < 300.0, sotto150 += agl < 150.0;
        in_traccia += q.tracce > 0;
        quota = std::max(quota, static_cast<double>(q.z));
    }
    const NumeriTraccia n = numeri_traccia(tel);
    CHECK(n.km == km);
    CHECK(n.somma_agl == somma_agl);
    CHECK(n.min_agl == min_agl);
    CHECK(n.v_max == v_max);
    CHECK(n.mach_max == mach_max);
    CHECK(n.sotto300 == sotto300);
    CHECK(n.sotto150 == sotto150);
    CHECK(f.durata_s == mi.tempo());
    CHECK(f.km == km);
    CHECK(f.g_max == g_max);
    CHECK(f.g_min == g_min);
    CHECK(f.agl_media_m == somma_agl / static_cast<double>(tel.size()));
    CHECK(f.agl_min_m == min_agl);
    CHECK(f.quota_max_m == quota);
    CHECK(f.sotto300_s == sotto300);
    CHECK(f.sotto150_s == sotto150);
    CHECK(f.ias_max_ms == v_max);
    CHECK(f.mach_max == mach_max);
    CHECK(f.traccia_s == in_traccia);
    REQUIRE(f.basso_fila_s);
    CHECK(*f.basso_fila_s > 0.0);
    CHECK(*f.basso_fila_s <= sotto150);
    REQUIRE(f.ultima_traccia_t);
    // e gli accessori della missione
    CHECK(f.esito == static_cast<int>(mi.esito()));
    CHECK(f.voto == mi.voto());
    CHECK(f.carburante_kg == mi.carburante_finale());
    CHECK(f.primari == mi.primari_distrutti());
    CHECK(f.primari_tot == mi.primari_totali());
    CHECK(f.lasciate == v.armi_lasciate());   // il primo volo della scena
    CHECK(f.regole_std == false);   // il pilota di prova vola con «non ti abbattono»
    // i secondi: un campione al secondo, mai più della durata
    CHECK(m.conta_volo().campioni == static_cast<int>(tel.size()));
    REQUIRE(f.notte_s);
    CHECK(*f.notte_s <= *f.durata_s);
    REQUIRE(f.oltre_s);
    CHECK(*f.oltre_s > 0.0);
    CHECK(*f.oltre_s < *f.durata_s);
    REQUIRE(f.baie_s);
    CHECK(*f.baie_s > 0.0);
    REQUIRE(f.laser_s);
    CHECK(*f.laser_s > 0.0);
    // la KAB sull'HPI: un impatto, a segno, col nome dell'arma
    REQUIRE(v.impatti_armi().size() == v.impatti().size());
    REQUIRE(f.armi_a_segno);
    CHECK(*f.armi_a_segno == "KAB-500L");
    REQUIRE(f.scarto_min_m);
    CHECK(*f.scarto_min_m < 30.0);
    REQUIRE(f.armi);
    CHECK(*f.armi == std::vector<VoceLibretto>{{"KAB-500L", {{1.0}, {1.0}, {std::round(*f.scarto_min_m)}}}});
    // i radar per tipo: mai meno di ogni elemento di `esposizione()`, mai più di `traccia_s`; e un passaggio solo da chi non ci ha mai avuti in traccia
    REQUIRE(voce_117(f.radar, "AN/TPS-43E"));
    REQUIRE(voce_117(f.radar, "AN/APY-2"));
    CHECK(voce_117(f.radar, "AN/APY-2")->numero(0) == f.awacs_traccia_s);
    const auto& radar = v.difesa()->radar();
    REQUIRE(mi.esposizione().size() > radar.size());   // ci sono anche gli E-3
    for (std::size_t i = 0; i < mi.esposizione().size(); ++i) {
        const Missione::Esposizione& e = mi.esposizione()[i];
        if (e.secondi <= 0.0) continue;
        const VoceLibretto* q = voce_117(f.radar, i < radar.size() ? radar[i]->dati().nome : "AN/APY-2");
        CAPTURE(e.radar);
        REQUIRE(q);
        CHECK(*q->numero(0) >= e.secondi);
        CHECK(*q->numero(0) <= *f.traccia_s);
    }
    std::set<std::string> tipi;
    for (const VoceLibretto& q : *f.radar) {
        CAPTURE(q.nome);
        CHECK(tipi.insert(q.nome).second);
        CHECK(q.nome.rfind("AN/", 0) == 0);   // il tipo, non il nome dell'elemento: anche gli E-3
        CHECK((*q.numero(0) > 0.0 || q.numero(1)));
        if (q.numero(1)) {
            REQUIRE(f.mai_visto_m);
            CHECK(*q.numero(1) >= std::round(*f.mai_visto_m));
        }
    }
    // chi ha sparato: tanti quanti la lista del volo, meno quelli contro altri
    CHECK(f.fuoco_subito == static_cast<int>(v.fuoco_avversario().size()) - v.difesa()->lanci_su_altri());
    CHECK(somma_117(f.fuoco, 0) == *f.fuoco_subito);
    CHECK(somma_117(f.fuoco, 1) <= somma_117(f.fuoco, 0));
    CHECK(f.macchina.value_or(0) == v.macchina_in_volo());
    CHECK(f.bengala == v.rapporto_cm().bengala);
    CHECK(f.chaff == v.rapporto_cm().chaff);
}

TEST_CASE("libretto 1.9.0: il nastro rigiocato racconta gli stessi fatti, e il volo dopo non eredita quelli del volo prima") {
    // «Porta aperta» col pilota di prova fino a 40 s dopo la prima bomba, poi chiusa a comando
    auto m = missione_117();
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->decolla();
    PilotaProva pilota;
    for (int i = 0, coda = 0; i < 60 * 400 && coda < 60 * 40 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        m->passo(pilota.comandi(m->volo(), m->missione()), DT_117);
        coda += m->volo().armi_lasciate() > 0;
    }
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const FattiSortita f = m->fatti_sortita();
    CHECK(f.lasciate == 1);
    CHECK(f.armi_a_segno == "KAB-500L");
    // l'analisi lo vola una volta, il salto alla fine un'altra con la stessa scena: il secondo decollo dopo la bomba
    ScenaReplay r(DATI_117, RegistroComandi::da_byte(m->registro().in_byte()));
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    REQUIRE(r.dal_vivo().fase() == ScenaMissione::Fase::debriefing);
    CHECK(differenze(f, r.dal_vivo().fatti_sortita()) == "");
    // e un volo in cui non si fa niente, dopo quello, non conta la bomba di prima
    m->decolla();
    vola_117(*m, 2.0);
    m->passo(fine_a_comando(), DT_117);
    CHECK(m->fatti_sortita().lasciate == 0);
    CHECK_FALSE(m->fatti_sortita().armi_a_segno);
    CHECK(m->fatti_sortita().laser_s == 0.0);
}

TEST_CASE("libretto 1.9.0: la ricognizione col tavolo luminoso: la riga del volo, poi la rettifica quando il rapporto è consegnato; i totali la seguono") {
    const std::string c = cartella_117("tavolo"), f = c + "/libretti/001.txt";
    auto m = missione_117("/missioni/occhio_della_rhon.toml");
    m->salva_replay_in(c);
    m->passo([] { ComandiBanco q; q.conferma = true; return q; }(), DT_117);
    PilotaRicognizione pilota(90.0, 215.0, 1200.0);
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    Libretto l = Libretto::leggi(f);
    REQUIRE(l.sortite().size() == 1u);
    CHECK(conta_righe(l, "V") == 0);
    const RigaLibretto s = l.sortite()[0];
    MESSAGE(s.in_testo());
    CHECK(s.si_no("tavolo_chiuso") == false);
    CHECK_FALSE(s.testo("tavolo_solo"));
    REQUIRE(s.intero("voto"));
    CHECK(s.intero("eei_tot") == static_cast<int>(m->missione().giudizio_ricognizione()->righe.size()));
    const int voto_prima = *s.intero("voto");
    // il tavolo del pilota, come nelle prove del nodo 109: ogni pezzo che si legge, marcato; ogni esca, detta esca; il rapporto rapido giusto
    LavoroTavolo& lavoro = m->lavoro_tavolo();
    const FascicoloBersaglio& fa = m->volo().fascicolo_bersaglio();
    std::vector<std::string> fatti;
    for (const FotoTavolo& q : m->foto_del_tavolo()) {
        if (!q.oggetti) continue;
        for (const OggettoFkp& o : *q.oggetti) {
            if (o.u < 0.0 || o.lettura < LetturaFkp::rilevato || std::hypot(o.x - fa.x, o.y - fa.y) > fa.raggio_m + 30.0) continue;
            if (std::find(fatti.begin(), fatti.end(), o.chi) != fatti.end()) continue;
            fatti.push_back(o.chi);
            MarcaTavolo k;
            k.rullo = q.rullo, k.fotogramma = q.indice, k.u = o.u, k.v = o.v;
            k.livello = o.esca ? LetturaFkp::identificato : LetturaFkp::rilevato;
            if (o.esca) k.tipo = TIPO_ESCA;
            lavoro.marche.push_back(k);
        }
    }
    RigaRapido rr;
    rr.bersaglio = 0, rr.classe = "radar", rr.quadrato = quadrato_km(fa.x, fa.y), rr.ora_s = 200.0;
    lavoro.rapido = {rr};
    lavoro.rapido_fatto = true, lavoro.sviluppato = true;
    m->chiudi_rientro();
    CHECK(m->missione().esito() == EsitoMissione::riuscita);
    l = Libretto::leggi(f);
    REQUIRE(l.sortite().size() == 1u);
    REQUIRE(conta_righe(l, "V") == 1);
    MESSAGE(l.righe.back().in_testo());
    CHECK(l.righe.back().campi.size() < 10u);   // solo quel che il tavolo ha cambiato
    const RigaLibretto d = l.sortite()[0];
    CHECK(d.intero("voto") == m->missione().voto());
    CHECK(*d.intero("voto") > voto_prima);
    CHECK(d.intero("esito") == 1);
    CHECK(d.si_no("tavolo_chiuso") == true);
    CHECK(d.si_no("tavolo_solo") == true);
    CHECK(*d.numero("ric_parte") > *s.numero("ric_parte"));
    int esche = 0;
    for (const RigaEei& e : m->missione().giudizio_ricognizione()->righe) esche += e.esche_dette;
    CHECK(esche > 0);
    CHECK(d.intero("esche_dette") == esche);
    CHECK(totali(l).tutti.sortite == 1);
    CHECK(totali(l).tutti.esiti[1] == 1);
    CHECK(totali(l).tutti.voti[static_cast<std::size_t>(m->missione().voto())] == 1);
    CHECK(totali(l).rettificate == 1);
    // riaperto e richiuso senza toccare niente: nessuna riga in più
    m->apri_rientro(ScenaMissione::Rientro::tavolo);
    m->chiudi_rientro();
    CHECK(conta_righe(Libretto::leggi(f), "V") == 1);
    // con l'interprete il giudizio cambia ancora, e vale l'ultima
    m->apri_rientro(ScenaMissione::Rientro::tavolo);
    lavoro.interprete = true;
    m->chiudi_rientro();
    l = Libretto::leggi(f);
    CHECK(conta_righe(l, "V") == 2);
    CHECK(l.sortite()[0].si_no("tavolo_solo") == false);
    CHECK(l.sortite()[0].intero("voto") == m->missione().voto());
    CHECK(conta_righe(l, "S") == 1);
}

TEST_CASE("libretto 1.9.0: il libretto sopravvive al cambio di versione e alla guerra nuova") {
    const std::string c = cartella_117("guerra"), f = c + "/libretti/001.txt";
    std::filesystem::create_directories(c + "/libretti");
    const std::string vecchio = "PRIZRAK LIBRETTO 1\nS|chiave=0.1.1.porta_aperta|versione=1.9.0|missione=porta_aperta|esito=1|voto=5|durata_s=600\n";
    scrivi_117(f, vecchio);
    auto m = missione_117();
    m->salva_replay_in(c);
    m->apri_scelta();
    int k = -1;
    for (int i = 0; i < static_cast<int>(m->ordini().size()); ++i)
        if (m->ordini()[static_cast<std::size_t>(i)].file.find("porta_aperta") != std::string::npos) k = i;
    REQUIRE(k >= 0);
    m->scegli_ordine(k);
    m->decolla();
    vola_117(*m, 3.0);
    m->passo(fine_a_comando(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    m->chiudi_rientro();
    const std::string due = leggi_117(f);
    CHECK(due.rfind(vecchio, 0) == 0);
    CHECK(Libretto::leggi(f).sortite().size() == 2u);
    m->passo([] { ComandiBanco q; q.conferma = true; return q; }(), DT_117);
    REQUIRE(m->fase() == ScenaMissione::Fase::scelta);
    const std::string teatro = leggi_117(c + "/teatro.txt");
    ComandiBanco r;
    r.volo.riparti = true;
    m->passo(r, DT_117);
    m->passo({}, DT_117);
    m->passo(r, DT_117);
    CHECK(leggi_117(c + "/teatro.txt") != teatro);   // la guerra è ricominciata
    CHECK(leggi_117(f) == due);
    // un teatro che non si legge si mette da parte (1.16.1: prima si buttava, come ogni altra versione); il libretto non cambia
    scrivi_117(c + "/teatro.txt", "0.1.0\nqualcosa\n");
    auto n = missione_117();
    n->salva_replay_in(c);
    n->apri_scelta();
    CHECK(n->fase() == ScenaMissione::Fase::scelta);
    CHECK(leggi_117(f) == due);
}
