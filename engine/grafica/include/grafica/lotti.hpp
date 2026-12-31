#pragma once
// I lotti del mondo popolato (1.16.0, docs/16 §1.4, regola lotti_122): oggetti che si aggiungono al mondo di data/mondo/mondo.bin senza spostarne nessuno.
// Ogni lotto è un file di data/mondo/lotti/*.toml; ogni oggetto ha un numero suo (uid) che non cambia mai. Il mondo condiviso li tiene tutti; quali ci
// sono in un volo lo dice la Scelta, che sta nel volo: due voli aperti insieme (il gioco e un nastro vecchio) non si disturbano.
//
// Identità: blocco = LOTTO_BIT | numero del lotto, indice = uid × 2 (pari, come i punti fissi). I blocchi di mondo.bin sono circa 17 000: il bit alto è
// libero. Un oggetto si riconosce così nella riga M|id|stato dello stato del teatro e del nastro, che non cambia forma.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace prizrak {

constexpr std::uint32_t LOTTO_BIT = 0x80000000u;
constexpr std::uint32_t LOTTO_MAX = 65535u;          // il numero più alto: oltre, danno_hangar (id ^ 0xFFFF…) potrebbe cadere su un altro corpo
constexpr std::uint32_t UID_MAX = 0x7FFFFFFFu;       // uid × 2 sta in 32 bit
constexpr float LOTTO_ALTEZZA_MAX = 25.0f;           // m: da qui in su serve ostacoli.bin, e un lotto non può
constexpr std::uint32_t blocco_di_lotto(std::uint32_t numero) { return LOTTO_BIT | numero; }

using VersioneMondo = std::array<int, 3>;
VersioneMondo versione_mondo(const std::string& testo);   // «1.16.0»; {-1, -1, -1} se non è una versione

// Una cosa posata: il modello (indice in Popolamento), la prua in 256 parti, il posto
struct CosaMondo {
    std::uint16_t modello = 0;
    std::uint8_t prua = 0;
    float x = 0, y = 0, z = 0;
};

struct OggettoLotto {
    std::uint32_t uid = 0;
    CosaMondo cosa;
    bool civile = false;                             // la `parte` dichiarata nel file: per il conto dei civili e per la foto
    std::array<float, 4> presenza{};                 // la probabilità ai quattro gradini
    std::array<std::array<float, 2>, 4> ore{};       // la fascia dell'ora del decollo in cui c'è, per gradino; {0, 24}: sempre
};

struct Lapide {
    std::uint32_t blocco = 0, indice = 0;            // il corpo che sparisce: dello strato 0 o di un altro lotto
};

struct Lotto {
    std::uint32_t numero = 0;
    VersioneMondo dalla{};                           // la versione da cui esiste: un nastro di prima non lo vede
    std::string file;
    std::vector<OggettoLotto> oggetti;               // per uid
    std::vector<Lapide> lapidi;
};

// Ciò da cui dipende la scelta di un volo, tutto noto al decollo
struct ContestoLotti {
    bool accesi = true;                              // la regola lotti_122
    VersioneMondo versione{};                        // del mondo che si vede: del motore in volo, del nastro nel replay
    int gradino = 0;                                 // 0 guerra fredda, 1 crisi, 2 guerra limitata, 3 guerra convenzionale
    int giorno = 0;                                  // dell'anno; negativo se non si sa
    double ora_h = 12.0;                             // del decollo
    std::uint64_t seme = 1986;                       // del teatro, non della sortita: due sortite dello stesso giorno danno la stessa risposta
    std::function<bool(std::uint64_t)> distrutto;    // fuori uso da una sortita di prima: resta lì, come relitto, qualunque sia la presenza
};

// Quel che un volo vede dei lotti. Vuota: il mondo dello strato 0, com'era fino alla 1.15.0
struct SceltaLotti {
    struct Posato {
        std::uint32_t blocco = 0, indice = 0;
        CosaMondo cosa;
        bool civile = false;
    };
    struct Tratto {                                  // un lotto: i suoi posati, e il riquadro per scartarlo in fretta
        std::size_t da = 0, a = 0;
        float x0 = 0, x1 = 0, y0 = 0, y1 = 0;        // col raggio dei modelli
    };
    struct Gruppo {                                  // i posati che stanno in un blocco del mondo: per il disegno
        std::uint32_t sotto = 0;
        std::vector<std::uint32_t> quali;
        float raggio = 0.0f;
    };
    std::vector<Posato> posati;                      // per numero di lotto e per uid
    std::vector<Tratto> tratti;
    std::vector<Gruppo> gruppi;                      // per blocco
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> nascosti;   // le lapidi sullo strato 0: per blocco, gli indici in ordine
    // le lapidi di quel blocco, o niente: si chiede una volta per blocco
    const std::vector<std::uint32_t>* nascosti_di(std::uint32_t blocco) const {
        if (nascosti.empty()) return nullptr;
        const auto it = nascosti.find(blocco);
        return it == nascosti.end() ? nullptr : &it->second;
    }
};

// Il numero da 0 a 1 di un oggetto in un giorno: c'è se sta sotto la sua presenza a quel gradino. Non dipende dal gradino: chi c'è con 0,3 c'è anche con 0,9.
// Una serie sua, che non consuma niente degli altri
double sorte_oggetto(std::uint64_t seme, int giorno, std::uint32_t lotto, std::uint32_t uid);

}  // namespace prizrak
