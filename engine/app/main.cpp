// Prizrak, nodo 1: il banco di prova del motore. Simulazione a passo fisso di 1/60 s, disegno a ogni fotogramma
// dello schermo con lo stato interpolato, presentazione a 640x480 indicizzati.
//   prizrak                                  finestra
//   prizrak --dati <cartella>                altri dati (predefinita: data/ del progetto)
//   prizrak --istantanea <file.bmp>          senza finestra: 3 s di brandeggio di prova, poi l'istantanea

#include <cstdio>
#include <exception>
#include <filesystem>
#include <string>

#include "banco_prova.hpp"
#include "grafica/tela.hpp"
#include "nucleo/orologio.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/ingressi.hpp"

using namespace prizrak;

namespace {

// Senza finestra: campo medio, un tocco a destra, poi mezzo secondo tenuto in basso
int istantanea_senza_finestra(const std::string& dati, const std::string& file) {
    BancoProva banco(dati);
    for (int i = 0; i < 180; ++i) {
        ComandiBanco c;
        c.campo_stretto = i == 0;
        if (i == 10) c.brandeggio.dir_x = 1;
        if (i >= 60 && i < 90) c.brandeggio.dir_y = -1;
        banco.passo(c, 1.0 / 60.0);
    }
    Tela t;
    banco.disegna(t, 0.0, {{"ISTANTANEA SENZA FINESTRA: 180 PASSI DI BRANDEGGIO DI PROVA"}, 0.0});
    t.salva_bmp(file, banco.palette());
    std::printf("%s: %llu passi, impronta %016llX\n", file.c_str(), static_cast<unsigned long long>(banco.passi()),
                static_cast<unsigned long long>(banco.impronta()));
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::string dati = PRIZRAK_DATI_PREDEFINITI, istantanea;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--dati" && i + 1 < argc) dati = argv[++i];
            else if (a == "--istantanea" && i + 1 < argc) istantanea = argv[++i];
        }
        if (!istantanea.empty()) return istantanea_senza_finestra(dati, istantanea);

        BancoProva banco(dati);
        Finestra finestra("Prizrak — banco di prova del motore", 2);
        Ingressi ingressi(finestra);
        Orologio orologio(1.0 / 60.0);
        Tela tela;
        double prima = Finestra::secondi(), fps = 0.0;
        int n_istantanea = 0;
        for (;;) {
            const auto ev = ingressi.raccogli();
            if (ev.esci) break;
            if (ev.cambia_uscita) finestra.cambia_uscita();
            const double ora = Finestra::secondi();
            const double dt = ora - prima;
            prima = ora;
            if (dt > 0) fps += (1.0 / dt - fps) * 0.05;
            const int passi = orologio.avanza(dt);
            for (int i = 0; i < passi; ++i) banco.passo(ingressi.comandi_passo(), orologio.passo());
            banco.disegna(tela, orologio.alfa(), {ingressi.diagnostica(), fps});
            if (ev.istantanea) {
                std::filesystem::create_directories("istantanee");
                const std::string f = "istantanee/banco_" + std::to_string(++n_istantanea) + ".bmp";
                tela.salva_bmp(f, banco.palette());
                std::printf("istantanea: %s\n", f.c_str());
            }
            finestra.presenta(tela, banco.palette());
        }
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "prizrak: %s\n", e.what());
        return 1;
    }
}
