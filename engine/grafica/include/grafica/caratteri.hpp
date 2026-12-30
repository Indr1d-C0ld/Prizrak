#pragma once
// Caratteri bitmap della guida di stile (dossier 10 §7.2): GOST 2.304, fosforo 5×7, macchina da scrivere, stampino.
// File FNT2 di tools/stile/esporta_motore.py. Stesse regole di tools/stile/caratteri.py: y è la sommità delle
// maiuscole; avanzamento = monospazio, oppure larghezza del glifo + spaziatura; i glifi mancanti diventano «?».

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace prizrak {

class Tela;

enum class Allinea { sinistra, centro, destra };

class Carattere {
public:
    static Carattere carica(const std::string& percorso);   // lancia std::runtime_error

    // Scrive una riga (UTF-8); restituisce la x dopo l'ultimo carattere. `ombra`: incisione di 1 px in basso a destra.
    int disegna(Tela& t, int x, int y, std::string_view testo, std::uint8_t colore, Allinea a = Allinea::sinistra,
                std::optional<std::uint8_t> ombra = std::nullopt) const;
    int misura(std::string_view testo) const;
    // L'inchiostro di una riga scritta con la x a sinistra e la y data (0.83.1): scostamento dall'origine e misure del rettangolo che contiene tutti
    // i punti accesi, accenti e discendenti compresi. Vuoto ({0, 0, 0, 0}) se la riga non accende niente
    struct Ingombro {
        int dx = 0, dy = 0, w = 0, h = 0;
    };
    Ingombro ingombro(std::string_view testo) const;
    int altezza() const { return altezza_; }
    int interlinea() const { return interlinea_; }
    bool ha(char32_t c) const { return glifi_.contains(c); }
    // 1.14.0: ogni lettera ha il suo disegno, o quello di una sorella uguale: nessuna esce «?» (i nomi dei piloti)
    bool sa_scrivere(std::string_view testo) const;

private:
    struct Glifo {
        int w = 0, h = 0, riga = 0;
        std::vector<std::uint8_t> bit;   // per riga ceil(w / 8) byte, bit 7 = colonna 0
        bool acceso(int x, int y) const { return bit[static_cast<std::size_t>(y) * ((w + 7) / 8) + x / 8] & (0x80 >> (x % 8)); }
    };
    const Glifo* glifo(char32_t c) const;
    const Glifo* suo_glifo(char32_t c) const;   // niente se non ce l'ha
    int avanzamento(char32_t c) const;
    std::vector<char32_t> lettere(std::string_view testo) const;   // con le frazioni che il carattere non ha scritte coi decimali

    int altezza_ = 0, interlinea_ = 0, spazio_ = 0, spaziatura_ = 0, monospazio_ = 0;
    std::unordered_map<char32_t, Glifo> glifi_;
};

// Per le prove (1.12.0, nodo 114): quel che si scrive, e i fogli su cui si scrive. Spenta di serie; accesa, ogni riga scritta lascia il suo ingombro, e un
// foglio posato sopra le toglie quelle che copre intere. Non cambia un punto del disegno
struct SpiaScritte {
    struct Scritta {
        int x = 0, y = 0, w = 0, h = 0;   // l'inchiostro
        std::string testo;
        bool ritagliata = false;          // scritta dentro un riquadro (una carta): la cornice può tagliarla
    };
    struct Foglio {
        int x = 0, y = 0, w = 0, h = 0;
    };
    std::vector<Scritta> scritte;
    std::vector<Foglio> fogli;
    std::vector<Scritta> tagliate;        // coperte a metà da un foglio
    void posa(int x, int y, int w, int h, bool copre = true);
};
inline SpiaScritte* spia_scritte = nullptr;

std::vector<char32_t> decodifica_utf8(std::string_view s);

// Le frazioni ¼ ½ ¾ come decimali, che ogni carattere sa scrivere (1.6.1, docs/09 D94): «2½ t» diventa «2,5 t», «×½» diventa «×0,5»
std::string frazioni_decimali(std::string_view s);

}  // namespace prizrak
