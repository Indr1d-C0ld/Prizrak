#pragma once
// Le spille degli obiettivi (nodo 119, disegnate; nodo 120, messe nel gioco): il file data/stile/spille.bin, formato SPIL 1, descritto in tools/stile/spille.py.
// Sono indici della palette della carta: a terra si copiano com'è scritto, in volo quei colori non ci sono e le spille non si disegnano.

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

namespace prizrak {

class Spille {
public:
    static constexpr int LATO = 48;
    static constexpr std::uint8_t NIENTE = 254;   // il punto che non si disegna
    using Immagine = std::vector<std::uint8_t>;   // LATO × LATO, per righe dall'alto
    // Lancia std::runtime_error se il file manca, è di un altro formato o non torna il suo CRC
    static Spille carica(const std::string& file);
    std::size_t quante() const { return spille_.size(); }
    const Immagine* spilla(const std::string& id, int grado) const;   // grado: 0 per un singolo, 1 bronzo, 2 argento, 3 oro
    const Immagine* nascosta(int categoria) const;                    // la forma della categoria col «?»
    // Non ancora presa: il disegno a matita, coi colori veri nella parte bassa, per righe intere (`parte` da 0 a 1). Come smalti.a_matita
    static Immagine a_matita(const Immagine& pix, double parte, const Palette& carta);
    // Due volte più grande, a punti interi: gli spigoli in diagonale seguono il disegno (Scale2x), e non nasce nessun colore nuovo
    static Immagine doppia(const Immagine& pix, int lato = LATO);
    // Con l'ombra corta in basso a destra. `ombra` negativa: senza
    static void posa(Tela& t, int x, int y, const Immagine& pix, int lato, int ombra);

private:
    std::map<std::pair<std::string, int>, Immagine> spille_;
    std::array<Immagine, 16> nascoste_{};
};

}  // namespace prizrak
