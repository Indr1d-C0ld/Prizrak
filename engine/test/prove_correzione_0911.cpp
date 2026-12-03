// Correzione 0.91.1 (docs/07 §6 «Correzione 0.91.1», D77): il sommario del debriefing di un esercizio con molte fasi. Alla 0.91.0 in es17
// (11 fasi) la riga «11. Corsa» finiva sotto la riga della pagina «PAG SU E GIÙ: LE ALTRE RIGHE (1 DI 2)», e l'esito e il voto fuori dal
// foglio: il conto delle pagine guardava solo le righe a penna. Ora anche le fasi vanno a pagine quando non ci stanno. Qui l'impaginazione
// delle fasi per ogni esercizio del gioco, col caso peggiore delle misure; sui voli veri la prova è fasi_nel_foglio (sommario_nel_foglio.hpp),
// chiamata dai voli interi della suite e da es17 ed es18 del pilota di prova (prove_rifornimento_091_volo.cpp). Solo disegno.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "doctest.h"
#include "missione.hpp"
#include "nucleo/terreno.hpp"
#include "scena_missione.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
using S = ScenaMissione;

// le regole dell'impaginazione, per una lista di altezze: ogni fase sopra il fondo (a pagine: sopra la riga della pagina), nessuna
// sovrapposizione sulla stessa pagina, il voto sotto l'ultima fase della sua pagina e sopra il fondo
void controlla(const std::vector<int>& alte, int y0, const std::string& chi) {
    const S::ImpaginaFasi una = S::impagina_fasi(alte, y0, false);
    const S::ImpaginaFasi f = S::impagina_fasi(alte, y0, true);
    REQUIRE(f.y.size() == alte.size());
    int fine = y0;
    for (const int h : alte) fine += h;
    CHECK(una.y_voto == fine);   // senza pagine, tutte di seguito com'era
    // a pagine: se tutto stava sopra la riga della pagina, nessuna pagina in più
    if (fine + S::ALTO_VOTO <= S::FONDO_FASI) CHECK(f.pagina_voto == 0);
    for (std::size_t k = 0; k < alte.size(); ++k) {
        INFO(chi << ", fase " << k + 1);
        CHECK(f.y[k] >= S::CIMA_SOMMARIO);
        CHECK(f.y[k] + alte[k] - 1 <= S::FONDO_FASI);
        CHECK(S::FONDO_FASI < S::RIGA_PAGINA_SOMMARIO.y);
        if (k > 0) {
            CHECK(f.pagina[k] >= f.pagina[k - 1]);
            CHECK(f.pagina[k] <= f.pagina[k - 1] + 1);
            if (f.pagina[k] == f.pagina[k - 1]) CHECK(f.y[k] == f.y[k - 1] + alte[k - 1]);
            else CHECK(f.y[k] == S::CIMA_SOMMARIO);
        } else {
            CHECK(f.pagina[k] == 0);
            CHECK(f.y[k] == y0);
        }
    }
    INFO(chi << ", voto");
    CHECK(f.y_voto + S::ALTO_VOTO <= S::FONDO_FASI);
    if (!alte.empty() && f.pagina_voto == f.pagina.back()) CHECK(f.y_voto == f.y.back() + alte.back());
    if (!alte.empty()) CHECK(f.pagina_voto >= f.pagina.back());
}
}  // namespace

TEST_CASE("0.91.1: le fasi di ogni esercizio del gioco stanno sopra la riga della pagina, col caso peggiore delle misure") {
    const Terreno ter = Terreno::carica(DATI + "/terreno/fulda");
    const int y0 = 22 + 42 + 13 * 7 + 3;   // sotto i sette numeri del volo d'un esercizio (scena_debriefing.cpp)
    int esercizi = 0, a_pagine = 0;
    std::vector<std::filesystem::path> fogli;
    for (const auto& e : std::filesystem::directory_iterator(DATI + "/addestramento"))
        if (e.path().extension() == ".toml") fogli.push_back(e.path());
    std::sort(fogli.begin(), fogli.end());
    for (const auto& p : fogli) {
        const DatiMissione d = DatiMissione::carica(p.string(), ter);
        if (d.esercizio.fasi.empty()) continue;
        ++esercizi;
        // il caso peggiore: ogni fase fatta, una riga per misura (ogni misura sta in 56 lettere, così sono al più tante righe quante misure); e
        // quello solito, due misure per riga; e nessuna fatta
        std::vector<int> peggio, solito, vuote;
        for (const auto& f : d.esercizio.fasi) {
            const int n = static_cast<int>(f.misure.size());
            peggio.push_back(12 + 10 * std::max(n, 1) + 1);
            solito.push_back(12 + 10 * std::max((n + 1) / 2, 1) + 1);
            vuote.push_back(12);
        }
        const std::string nome = p.filename().string();
        controlla(peggio, y0, nome + " (peggio)");
        controlla(solito, y0, nome + " (solito)");
        controlla(vuote, y0, nome + " (nessuna fatta)");
        a_pagine += S::impagina_fasi(peggio, y0, true).pagina_voto > 0;
        MESSAGE(nome << ": " << d.esercizio.fasi.size() << " fasi; nel caso peggiore voto a pagina " << S::impagina_fasi(peggio, y0, true).pagina_voto + 1);
    }
    CHECK(esercizi >= 18);
    CHECK(a_pagine >= 1);   // es16 ed es17, 11 fasi, nel caso peggiore non stanno in una pagina
}

TEST_CASE("0.91.1: l'impaginazione delle fasi, casi limite: tante fasi corte, una fase sola alta, nessuna fase") {
    const int y0 = 158;
    for (int n = 0; n <= 40; ++n) {
        controlla(std::vector<int>(static_cast<std::size_t>(n), 12), y0, "corte " + std::to_string(n));
        controlla(std::vector<int>(static_cast<std::size_t>(n), 43), y0, "da tre righe " + std::to_string(n));
        std::vector<int> miste;
        for (int k = 0; k < n; ++k) miste.push_back(12 + 10 * (k % 4) + (k % 4 ? 1 : 0));
        controlla(miste, y0, "miste " + std::to_string(n));
    }
    // una fase che riempie quasi tutta una pagina, dopo i numeri del volo
    controlla({S::FONDO_FASI - y0}, y0, "una alta");
    controlla({100, S::FONDO_FASI - S::CIMA_SOMMARIO - 10}, y0, "una alta dopo una");
}
