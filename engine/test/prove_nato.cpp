#include <cstdio>
#include <filesystem>

#include "doctest.h"
#include "nato_prova.hpp"

using namespace prizrak;
using namespace np;

// Armi e reazione NATO (nodo 82, regola nato_082), le armi: ogni arma nuova contro i numeri del dossier 30 (velocità, portata, tempo di volo),
// l'autodistruzione, i proietti. Lo schema e i reparti stanno in prove_nato_schema.cpp, i caccia e il volo in prove_nato_volo.cpp.

TEST_CASE("nato: le armi nuove si leggono, col formato del nodo 82: aspetto, fumo, inganno, velocità di lancio, comando a linea di vista") {
    for (const char* id : {"aim9l", "aim9m", "aim7f", "aim7m", "skyflash", "mim14b", "mim104a", "roland2", "mim72c", "fim92a", "fim43c"}) {
        const std::string nome = id;
        CAPTURE(nome);
        const DatiArma d = arma(id);
        CHECK(d.tipo == TipoArma::missile);
        CHECK_FALSE(d.fumo.empty());
        CHECK_FALSE(d.inganno.empty());   // il gancio per il nodo 83: ogni missile dice che cosa lo ingannerebbe
        CHECK(d.guida != TipoGuida::nessuna);
        CHECK((guida_attiva(d.guida) || guida_cercatore(d.guida) || guida_linea(d.guida)));
    }
    CHECK(arma("fim43c").aspetto == "coda");
    CHECK(arma("aim9l").aspetto == "ogni");
    CHECK(arma("aim9m").fumo == "ridotto");
    CHECK(arma("mim14b").v_lancio == doctest::Approx(640.0));
    CHECK(arma("mim14b").stadi.size() == 1);   // il booster: letto, non volato
    CHECK(arma("mim14b").guida == TipoGuida::comando_sar);
    CHECK(arma("aim7f").illuminatore == "caccia");
    CHECK(arma("aim7m").memoria > arma("aim7f").memoria);
    CHECK(arma("fim92a").sp.tipo == TipoSpoletta::impatto);
    CHECK(arma("fim92a").avvio > 0.0);
    for (const char* id : {"m61a1", "suu23a", "bk27", "kda35", "m168", "rh202", "m2hb", "m242", "mg3"}) {
        const std::string nome = id;
        CAPTURE(nome);
        CHECK(file_di_cannone(DATI + "/armi/" + id + ".toml"));
        const DatiCannoneNato c = DatiCannoneNato::carica(DATI + "/armi/" + id + ".toml");
        CHECK(c.cadenza_colpi_min > 0.0);
        CHECK(c.colpi > 0);
        if (!c.nuvola) CHECK(arma(c.proietto).tipo == TipoArma::proietto);
    }
    CHECK(DatiCannoneNato::carica(DATI + "/armi/mg3.toml").nuvola);
    // un file sbagliato ferma il caricamento con la chiave
    const std::string p = (std::filesystem::temp_directory_path() / "prizrak_nato_prova.toml").string();
    const std::string testo = "nome = \"x\"\ntipo = \"missile\"\nfamiglia = \"aria_aria\"\ndata_servizio = \"1980\"\nmassa_kg = 10.0\nmassa_vuota_kg = 8.0\ndiametro_m = 0.1\ncd_mach = [0.0, 1.0]\ncd = [0.3, 0.5]\n[guida]\ntipo = \"ir\"\naspetto = \"di lato\"\n";
    std::FILE* f = std::fopen(p.c_str(), "w");
    REQUIRE(f);
    std::fputs(testo.c_str(), f);
    std::fclose(f);
    CHECK_THROWS_AS(DatiArma::carica(p), std::runtime_error);
}

TEST_CASE("nato: velocità, portata e tempo di volo d'ogni missile contro i numeri del dossier 30") {
    const double a = isa(9000.0).a, a0 = isa(0.0).a;
    // aria-aria: lanciati a Mach 0,9 a 9000 m contro un bersaglio di fronte. Dalla 0.82.1 i limiti di velocità sono quelli che il motore delle
    // fonti dà da questo lancio subsonico: «Mach 4» dell'AIM-7 e dello Sky Flash è il massimo da un lancio supersonico in quota, non questo
    // (le fonti, le condizioni e le prove fini: prove_nato_aim.cpp)
    struct Riga {
        const char* id;
        double mach_min, mach_max, km, t_max;
    };
    for (const Riga& r : {Riga{"aim9l", 2.5, 3.6, 8.0, 25.0}, Riga{"aim9m", 2.5, 3.6, 8.0, 25.0}, Riga{"aim7f", 2.6, 3.4, 30.0, 50.0}, Riga{"aim7m", 2.6, 3.4, 30.0, 50.0}, Riga{"skyflash", 2.4, 3.0, 20.0, 40.0}}) {
        const std::string id = r.id;
        CAPTURE(id);
        const DatiArma d = arma(r.id);
        const double v0 = 0.9 * a;
        const Volo v = vola(d, {0, 0, 9000}, {0, v0, 0}, {0, r.km * 1000.0, 9000}, {0, -250, 0});
        MESSAGE(id << " da Mach 0,9 a 9000 m: Mach massimo " << v.v_max / a << ", a segno a " << r.km << " km in " << v.t << " s, scarto " << v.d_min << " m");
        CHECK(v.v_max / a >= r.mach_min);
        CHECK(v.v_max / a <= r.mach_max);
        CHECK(v.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(v.t < r.t_max);
    }
    {
        // al livello del mare l'AIM-9L fa il «Mach 2,5» tondo delle fonti; l'AIM-7 fa Mach 4 se parte veloce e in alto
        const Volo basso = vola(arma("aim9l"), {0, 0, 300}, {0, 0.9 * a0, 0}, {0, 5000, 300}, {0, -250, 0});
        MESSAGE("AIM-9L al livello del mare: Mach massimo " << basso.v_max / a0);
        CHECK(basso.v_max / a0 >= 2.3);
        CHECK(basso.v_max / a0 <= 3.0);
        const double a11 = isa(11000.0).a;
        const Volo alto = vola(arma("aim7f"), {0, 0, 11000}, {0, 1.4 * a11, 0}, {0, 45000, 11000}, {0, -270, 0});
        MESSAGE("AIM-7F da Mach 1,4 a 11 000 m: Mach massimo " << alto.v_max / a11 << ", a segno a 45 km in " << alto.t << " s");
        CHECK(alto.v_max / a11 >= 3.3);   // Mach 4 [A] è il massimo: da Mach 1,4 il Mk 58 porta a Mach 3,5 (0.82.1; a Mach 4 da Mach 2: prove_nato_aim.cpp)
        CHECK(alto.v_max / a11 <= 3.9);
        CHECK(alto.esito == EsitoOrdigno::esploso_prossimita);
        // 70 km frontali in quota «in condizioni ottimali» [M]: il bersaglio viene incontro supersonico
        const Volo lungo = vola(arma("aim7f"), {0, 0, 11000}, {0, 1.4 * a11, 0}, {0, 70000, 11000}, {0, -1.2 * a11, 0});
        MESSAGE("AIM-7F a 70 km di fronte, bersaglio a Mach 1,2: " << std::string(lungo.esito == EsitoOrdigno::esploso_prossimita ? "a segno" : "non arriva") << " in " << lungo.t << " s, scarto " << lungo.d_min << " m");
        CHECK(lungo.esito == EsitoOrdigno::esploso_prossimita);
        // Sky Flash: 31 km a 9000 m [M]
        const Volo sf = vola(arma("skyflash"), {0, 0, 9000}, {0, 0.9 * a, 0}, {0, 31000, 9000}, {0, -250, 0});
        MESSAGE("Sky Flash a 31 km a 9000 m: " << std::string(sf.esito == EsitoOrdigno::esploso_prossimita ? "a segno" : "non arriva") << " in " << sf.t << " s");
        CHECK(sf.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(sf.t <= 40.0);
    }
    // terra-aria, da fermi (o con la velocità del booster), contro un bersaglio che viene incontro
    {
        const DatiArma d = arma("mim14b");
        const Volo v = vola(d, {0, 0, 10}, {0, d.v_lancio * std::cos(50 * G), d.v_lancio * std::sin(50 * G)}, {0, 80000, 12000}, {0, -250, 0});
        MESSAGE("Nike Hercules: Mach massimo " << v.v_max / isa(15000.0).a << ", a 80 km e 12 000 m in " << v.t << " s, scarto " << v.d_min << " m");
        CHECK(v.v_max / isa(15000.0).a >= 3.3);   // Mach 3,5–3,6 [A]
        CHECK(v.v_max / isa(15000.0).a <= 3.9);
        CHECK(v.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(v.t < 110.0);
    }
    {
        const DatiArma d = arma("mim104a");
        const Volo v = vola(d, {0, 0, 10}, {0, 30 * std::cos(38 * G), 30 * std::sin(38 * G)}, {0, 40000, 6000}, {0, -250, 0});
        MESSAGE("Patriot: velocità massima " << v.v_max << " m/s, a 40 km e 6000 m in " << v.t << " s, scarto " << v.d_min << " m");
        // 0.83.0 (D55): il motore della fonte, 108 kN per 11,75 s [B], e la velocità che viene da sé: circa 1550 m/s, il «Mach 5» d'una delle
        // due famiglie di fonti. Fino alla 0.82.1 qui c'era 1050–1350 m/s (84 kN tarati su ~1200 m/s) e il tempo sotto i 60 s
        CHECK(v.v_max >= 1450.0);
        CHECK(v.v_max <= 1650.0);
        CHECK(v.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(v.t < 48.0);
        // la portata massima dichiarata, 70 km [M], contro un bersaglio in quota che viene incontro: ci arriva, e con che velocità
        const Volo lungo = vola(d, {0, 0, 10}, {0, 30 * std::cos(45 * G), 30 * std::sin(45 * G)}, {0, 70000, 10000}, {0, -250, 0});
        MESSAGE("Patriot: a 70 km e 10 000 m in " << lungo.t << " s, arriva a " << lungo.v_fine << " m/s, scarto " << lungo.d_min << " m");
        CHECK(lungo.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(lungo.t < d.tempo_max);
        // in basso: 20 km a 300 m
        const Volo basso = vola(d, {0, 0, 10}, {0, 30 * std::cos(20 * G), 30 * std::sin(20 * G)}, {0, 20000, 300}, {0, -250, 0});
        MESSAGE("Patriot: a 20 km e 300 m in " << basso.t << " s, arriva a " << basso.v_fine << " m/s, velocità massima " << basso.v_max << " m/s");
        CHECK(basso.esito == EsitoOrdigno::esploso_prossimita);
    }
    {
        const DatiArma d = arma("roland2");
        const Volo v = vola(d, {0, 0, 3}, {0, 30 * std::cos(20 * G), 30 * std::sin(20 * G)}, {0, 5000, 600}, {0, -200, 0});
        MESSAGE("Roland 2: velocità massima " << v.v_max << " m/s, a 5 km in " << v.t << " s, scarto " << v.d_min << " m");
        CHECK(v.v_max >= 500.0);   // Mach 1,6, 550 m/s [A]
        CHECK(v.v_max <= 600.0);
        CHECK(v.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(v.t < 15.0);
        // alla portata massima di 6,3 km [M] ci arriva dentro il suo tempo
        const Volo lungo = vola(d, {0, 0, 3}, {0, 30 * std::cos(20 * G), 30 * std::sin(20 * G)}, {0, 6300, 1000}, {0, 0, 0});
        MESSAGE("Roland 2 a 6,3 km: " << std::string(lungo.esito == EsitoOrdigno::esploso_prossimita ? "a segno" : "non arriva") << " in " << lungo.t << " s");
        CHECK(lungo.esito == EsitoOrdigno::esploso_prossimita);
        CHECK(lungo.t < d.tempo_max);
    }
    {
        const DatiArma d = arma("mim72c");
        const Volo v = vola(d, {0, 0, 3}, {0, 30 * std::cos(20 * G), 30 * std::sin(20 * G)}, {0, 4500, 800}, {0, -200, 0});
        MESSAGE("Chaparral: Mach massimo " << v.v_max / a0 << ", a 4,5 km in " << v.t << " s, scarto " << v.d_min << " m");
        CHECK(v.v_max / a0 >= 1.5);   // Mach 1,5 o «circa 2,5»: fra le due
        CHECK(v.v_max / a0 <= 2.5);
        CHECK(v.esito == EsitoOrdigno::esploso_prossimita);
    }
    {
        const DatiArma d = arma("fim92a");
        // lo Stinger ha la spoletta a impatto: qui si guarda quanto vicino passa (il colpo lo decide chi lo fa volare, nato_armi.cpp)
        const Volo v = vola(d, {0, 0, 2}, {0, 30 * std::cos(25 * G), 30 * std::sin(25 * G)}, {0, 3000, 500}, {0, -200, 0});
        MESSAGE("Stinger: Mach massimo " << v.v_max / a0 << ", a 3 km: passa a " << v.d_min << " m; finisce dopo " << v.t << " s (autodistruzione)");
        CHECK(v.v_max / a0 >= 2.0);   // Mach 2,2 in 2 s, fino a 2,6 [M]
        CHECK(v.v_max / a0 <= 2.7);
        CHECK(v.d_min < 3.0);
        CHECK(v.esito == EsitoOrdigno::autodistrutto);
        CHECK(v.t == doctest::Approx(17.0).epsilon(0.02));   // autodistruzione a 15–19 s [A]
    }
    {
        const DatiArma d = arma("fim43c");
        const Volo v = vola(d, {0, 0, 2}, {0, 30 * std::cos(25 * G), 30 * std::sin(25 * G)}, {0, 1500, 400}, {0, 200, 0});   // in coda: il bersaglio si allontana
        MESSAGE("Redeye: velocità massima " << v.v_max << " m/s, in coda a 1,5 km: passa a " << v.d_min << " m");
        CHECK(v.v_max >= 470.0);   // Mach 1,7, 522 m/s [M]
        CHECK(v.v_max <= 600.0);
        CHECK(v.d_min < 3.0);
    }
    // i proietti: alla portata utile del loro cannone ci arrivano, in un tempo da proietto
    for (const char* id : {"kda35", "m168", "rh202", "m2hb", "m242", "m61a1"}) {
        const std::string nome = id;
        CAPTURE(nome);
        const DatiCannoneNato c = DatiCannoneNato::carica(DATI + "/armi/" + id + ".toml");
        const DatiArma d = arma(c.proietto);
        Proietti p;
        const int tipo = p.tipo(&d);
        p.spara(tipo, {0, 0, 2000}, {0, d.v0, 0});
        Ambito amb;
        amb.terreno = &suolo();
        std::vector<ColpoProietto> arrivati;
        double t = 0.0;
        while (p.in_volo() > 0 && p.colpi().front().y < c.portata_utile_m) p.avanza(DT, amb, arrivati), t += DT;
        MESSAGE(c.nome << ": " << d.nome << " a " << c.portata_utile_m << " m in " << t << " s" << std::string(p.in_volo() > 0 ? "" : " (non ci arriva)"));
        REQUIRE(p.in_volo() > 0);   // alla portata utile il colpo c'è ancora (l'autodistruzione viene dopo)
        CHECK(t < c.portata_utile_m / d.v0 * 2.0);
    }
}
