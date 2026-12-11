#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "caccia.hpp"
#include "doctest.h"
#include "scena_missione.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 85, punto 7 (regola caccia_0850; catalogo D65): la coppia d'allarme che decolla quattro volte per la stessa traccia.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

std::string storia(const VoloProva& v, int id = 1) {
    std::string s;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == id) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}

// «Occhio spento» alle undici, in pace (com'era quando il difetto è stato visto), col Prizrak in cerchio sull'Hunsrück a 3500 m e firma ×1000
std::unique_ptr<ScenaMissione> sull_hunsruck(bool regola, const std::string& nome) {
    std::string missione;
    {
        std::ifstream f(DATI + "/missioni/occhio_spento.toml");
        std::stringstream b;
        b << f.rdbuf();
        missione = b.str();
        const std::string notte = "ora_partenza = [23, 10, 0]";
        const auto dove = missione.find(notte);
        REQUIRE(dove != std::string::npos);
        missione.replace(dove, notte.size(), "ora_partenza = [11, 0, 0]");
    }
    const std::string file = (std::filesystem::temp_directory_path() / (nome + ".toml")).string();
    std::ofstream(file) << missione;
    auto m = std::make_unique<ScenaMissione>(DATI, file);
    RegoleVolo& r = m->opzioni_gioco().regole;
    r.firma = 1000.0, r.danni = 1, r.guasti_avionica = false;
    r.caccia_0850 = regola;
    r.eventi_088 = false;   // 0.88: il caso è quello misurato nel cielo della 0.85. Col reparto di copertura della Sosna in volo il quadro ha altre tracce e la storia della pratica cambia
    // 0.102.1 (regola portata_01012): il caso è quello misurato coi radar d'allora. Con la portata strumentale del PAR (100 km: l'Hunsrück sta oltre
    // lo schermo delle batterie) il centro vede il Prizrak più tardi: la chiamata a Bitburg parte a 311 s invece che a 275 e il capo decolla a
    // 611 s invece che a 575; nei 620 s della prova il gregario non è ancora partito, e a regola caccia_0850 spenta la seconda chiamata (a
    // Wildenrath) non c'è: un decollo d'allarme in meno. È l'effetto atteso (il PAR vede meno lontano), ma il caso che questa prova misura, la
    // traccia persa in virata a 288 s con la coppia appena chiamata, non è più quello: qui la regola portata_01012 è spenta.
    // PRIZRAK_PORTATA_0850=1 la accende, per rivedere la storia
    r.portata_01012 = std::getenv("PRIZRAK_PORTATA_0850") != nullptr;
    m->imposta_gradino(Gradino::guerra_fredda);
    ComandiBanco via;
    via.conferma = true;
    m->passo(via, DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    VoloProva& v = m->volo();
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.0, 7.6, 3500.0, 0.0);
    v.imposta_sole(290, 11.0, 50.0, 7.6);
    v.prova_esercitazione(0);
    ComandiBanco q;
    q.volo.quota = true;
    m->passo(q, DT);
    m->passo({}, DT);
    v.aereo_prova().sau_circuito(v.aereo().stato().x + 8000.0, v.aereo().stato().y, 8000.0, 1);
    return m;
}

int quanti(const VoloProva& v, const std::string& testo, int id = 1) {
    int n = 0;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == id && f.testo.find(testo) != std::string::npos) ++n;
    return n;
}
}  // namespace

// La causa (trovata con la storia delle pratiche): il quadro perde la traccia del Prizrak in virata a 288 s e la ritrova con un altro numero a
// 3 km dall'ultimo punto; ma l'ultima velocità della traccia vecchia era sbagliata (528 m/s per un aereo a 200) e, tirata dritta per i 215 s di
// buio, metteva l'aereo a 110 km da lì. La traccia nuova non era riconosciuta: si apriva una seconda pratica, la prima moriva a 300 s con la
// coppia di Bitburg appena decollata (che rientrava), e la seconda pratica chiamava Wildenrath. PRIZRAK_STORIA_0850=1 stampa la storia
TEST_CASE("caccia 0.85: una pratica, una coppia. La traccia rinata vicino all'ultimo punto visto resta della coppia già decollata; a regola spenta ne parte una seconda") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        auto m = sull_hunsruck(regola, regola ? "prizrak_prova_caccia_0850" : "prizrak_prova_caccia_0850_spenta");
        for (int n = 0; n < 620 * 60 && m->fase() == ScenaMissione::Fase::volo; ++n) m->passo({}, DT);
        const VoloProva& v = m->volo();
        INFO(storia(v));
        if (std::getenv("PRIZRAK_STORIA_0850")) std::printf("regola %d%s\n", regola, storia(v).c_str());
        REQUIRE(quanti(v, "Alpha scramble: decollano da Bitburg") == 1);
        if (regola) {
            // una chiamata sola, la coppia decolla tutta e prende il contatto: nessuno la richiama
            CHECK(quanti(v, "Alpha scramble") == 1);
            CHECK(quanti(v, "decolla da Bitburg") == 2);
            CHECK(quanti(v, "contatto sul radar di bordo") == 1);
        } else {
            // com'era: la pratica muore due secondi dopo il decollo del capo, il gregario non parte, e si chiama un'altra base
            CHECK(quanti(v, "Alpha scramble") == 2);
            CHECK(quanti(v, "decolla da Bitburg") == 1);
            CHECK(quanti(v, "contatto sul radar di bordo") == 0);
        }
    }
}
