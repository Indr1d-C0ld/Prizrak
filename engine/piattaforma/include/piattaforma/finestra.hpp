#pragma once
// Finestra SDL3: presenta la tela 640x480 indicizzata attraverso la palette, a multipli interi senza filtri
// (predefinita) o «sharp bilinear» sulla finestra intera. Ripresa da melchior-688. I bordi lisci e i tubi d'epoca stanno in grafica/immagine.hpp.

#include <cstdint>
#include <string>
#include <vector>

#include "grafica/immagine.hpp"

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

namespace prizrak {

class Tela;
class Palette;

class Finestra {
public:
    Finestra(const std::string& titolo, int scala_iniziale = 2);   // lancia std::runtime_error
    ~Finestra();
    Finestra(const Finestra&) = delete;
    Finestra& operator=(const Finestra&) = delete;

    void presenta(const Tela& t, const Palette& p);
    void cambia_uscita();   // F10: nitida ⇄ sharp bilinear
    bool nitida() const { return nitida_; }
    // Dalle opzioni: la scala della finestra, lo schermo intero, l'attesa del monitor, la luminosità (gamma 1: quella del gioco). Fa qualcosa solo se cambia
    void imposta(int scala, bool schermo_intero, bool vsync, double gamma);
    void immagine(const OpzioniImmagine& o) { opz_immagine_ = o; }
    // Coordinate della finestra in pixel della tela (-1 se fuori)
    void in_tela(float wx, float wy, int& x, int& y) const;
    void mouse_relativo(bool si);
    SDL_Window* sdl() const { return finestra_; }
    static double secondi();   // orologio monotono ad alta risoluzione

private:
    SDL_Window* finestra_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* trama_ = nullptr;
    SDL_Texture* intermedia_ = nullptr;   // sharp bilinear: la tela al multiplo intero
    int scala_intermedia_ = 0;
    bool nitida_ = true;
    int scala_ = 0, intero_ = -1, vsync_ = -1;
    double gamma_ = 1.0;
    std::uint8_t lut_gamma_[256]{};
    std::vector<std::uint32_t> argb_;
    OpzioniImmagine opz_immagine_;
    Immagine immagine_;
    SDL_Texture* filtrata_ = nullptr;     // l'immagine finita, k volte la tela
    int k_filtrata_ = 0;
};

}  // namespace prizrak
