// I libretti d'esempio (nodo 120): dalle righe dei nastri di riferimento, rigiocati col motore, ai libretti dei piloti di prova. Nessun numero è scritto a mano:
// ogni riga `S` è quella che il gioco ricava da quel volo; la data è quella del file del nastro, cioè di quando il volo è stato registrato.
//   crea <dati> <cartella delle righe> <cartella dei nastri> <uscita>
// Le righe: un file per nastro, con una riga «#<nastro>|…» e la riga «S|…». Vedi LEGGIMI.md.
#include <sys/stat.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "libretto.hpp"
#include "obiettivi.hpp"

using namespace prizrak;
namespace fs = std::filesystem;

int main(int argc, char** argv) {
    if (argc < 5) return 2;
    const Catalogo cat = Catalogo::carica(std::string(argv[1]) + "/obiettivi");
    struct Volo {
        std::string quando, riga;
        int chi = 0;
    };
    std::vector<Volo> voli;
    for (const auto& e : fs::directory_iterator(argv[2])) {
        std::ifstream f(e.path());
        std::string l, nastro, s;
        while (std::getline(f, l)) {
            if (l.rfind("S|", 0) == 0) s = l;
            else if (l.rfind("#", 0) == 0 && nastro.empty()) nastro = l.substr(1, l.find('|') - 1);
        }
        if (s.empty()) continue;
        std::string quando;
        if (const auto k = s.find("|quando="); k != std::string::npos) quando = s.substr(k + 8, 15);   // un volo fatto apposta: data e nastro li ha già scritti il gioco
        else {
            struct stat st {};
            if (stat((std::string(argv[3]) + "/" + nastro).c_str(), &st) != 0) continue;
            char b[24];
            std::strftime(b, sizeof b, "%Y%m%d_%H%M%S", std::localtime(&st.st_mtime));
            quando = b, s += "|quando=" + quando + "|nastro=" + nastro;
        }
        const bool ric = s.find("|missione=occhio_della_rhon|") != std::string::npos, attacco = s.find("|missione=porta_aperta|") != std::string::npos;
        voli.push_back({quando, s, ric ? 2 : attacco ? 0 : 1});
    }
    std::sort(voli.begin(), voli.end(), [](const Volo& a, const Volo& b) { return a.quando != b.quando ? a.quando < b.quando : a.riga < b.riga; });
    const char* NOMI[] = {"PILOTA DEGLI ATTACCHI", "PILOTA DEI TRATTI", "PILOTA DI RICOGNIZIONE"};
    const std::string cartella = std::string(argv[4]) + "/libretti";
    fs::create_directories(cartella);
    for (int chi = 0; chi < 3; ++chi) {
        std::string numero = "00" + std::to_string(chi + 1), perche;
        int n = 0, o = 0;
        for (const Volo& v : voli) {
            if (v.chi != chi) continue;
            const Libretto r = Libretto::da_testo("PRIZRAK LIBRETTO 1\n" + v.riga + "\n");
            if (r.righe.size() != 1 || sortita_in_cartella(cartella, numero, r.righe[0], &perche) != EsitoScrittura::scritta) {
                std::printf("saltato: %s %s\n", v.riga.substr(v.riga.rfind("nastro=")).c_str(), perche.c_str());   // lo stesso volo su due nastri
                continue;
            }
            ++n;
            const std::string file = file_del_libretto(cartella, numero);
            const auto nuove = valuta(cat, Libretto::leggi(file)).nuove;
            if (!nuove.empty()) aggiungi_obiettivi(file, nuove, &perche), o += static_cast<int>(nuove.size());
        }
        nomina_libretto(cartella, numero, NOMI[chi], &perche);
        std::printf("%s %s: %d sortite, %d obiettivi %s\n", numero.c_str(), NOMI[chi], n, o, perche.c_str());
    }
}
