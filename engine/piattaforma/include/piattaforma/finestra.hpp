#pragma once
// Finestra SDL3: presenta la tela 640x480 indicizzata attraverso la palette, a multipli interi senza filtri
// (predefinita) o «sharp bilinear» sulla finestra intera. Ripresa da melchior-688, senza il CRT per ora.

#include <cstdint>
#include <string>
#include <vector>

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
    std::vector<std::uint32_t> argb_;
};

}  // namespace prizrak
