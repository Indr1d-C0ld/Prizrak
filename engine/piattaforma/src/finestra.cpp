#include "piattaforma/finestra.hpp"

#include <cmath>
#include <SDL3/SDL.h>

#include <algorithm>
#include <stdexcept>

#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

namespace prizrak {

namespace {
[[noreturn]] void errore_sdl(const char* cosa) { throw std::runtime_error(std::string(cosa) + ": " + SDL_GetError()); }
}  // namespace

Finestra::Finestra(const std::string& titolo, int scala_iniziale)
    : argb_(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD)) errore_sdl("SDL_Init");
    finestra_ = SDL_CreateWindow(titolo.c_str(), LARGHEZZA_TELA * scala_iniziale, ALTEZZA_TELA * scala_iniziale,
                                 SDL_WINDOW_RESIZABLE);
    if (!finestra_) errore_sdl("SDL_CreateWindow");
    renderer_ = SDL_CreateRenderer(finestra_, nullptr);
    if (!renderer_) errore_sdl("SDL_CreateRenderer");
    SDL_SetRenderVSync(renderer_, 1);   // il ritmo dello schermo; la simulazione resta a passo fisso
    if (!SDL_SetRenderLogicalPresentation(renderer_, LARGHEZZA_TELA, ALTEZZA_TELA,
                                          SDL_LOGICAL_PRESENTATION_INTEGER_SCALE))
        errore_sdl("SDL_SetRenderLogicalPresentation");
    trama_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGHEZZA_TELA,
                               ALTEZZA_TELA);
    if (!trama_) errore_sdl("SDL_CreateTexture");
    SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
}

Finestra::~Finestra() {
    if (filtrata_) SDL_DestroyTexture(filtrata_);
    if (intermedia_) SDL_DestroyTexture(intermedia_);
    if (trama_) SDL_DestroyTexture(trama_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (finestra_) SDL_DestroyWindow(finestra_);
    SDL_Quit();
}

void Finestra::cambia_uscita() {
    nitida_ = !nitida_;
    SDL_SetRenderLogicalPresentation(renderer_, LARGHEZZA_TELA, ALTEZZA_TELA,
                                     nitida_ ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE
                                             : SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

void Finestra::in_tela(float wx, float wy, int& x, int& y) const {
    float fx = 0, fy = 0;
    SDL_RenderCoordinatesFromWindow(renderer_, wx, wy, &fx, &fy);
    if (opz_immagine_.curvatura > 0) {   // sul vetro curvo il puntatore indica dove si vede, non dove sarebbe sulla tela piatta
        double u = 2.0 * fx / LARGHEZZA_TELA - 1.0, v = 2.0 * fy / ALTEZZA_TELA - 1.0;
        Immagine::curva(opz_immagine_.curvatura, u, v);
        fx = static_cast<float>((u + 1.0) * 0.5 * LARGHEZZA_TELA), fy = static_cast<float>((v + 1.0) * 0.5 * ALTEZZA_TELA);
    }
    const bool dentro = fx >= 0 && fy >= 0 && fx < LARGHEZZA_TELA && fy < ALTEZZA_TELA;
    x = dentro ? static_cast<int>(fx) : -1;
    y = dentro ? static_cast<int>(fy) : -1;
}

void Finestra::mouse_relativo(bool si) { SDL_SetWindowRelativeMouseMode(finestra_, si); }

void Finestra::presenta(const Tela& t, const Palette& p) {
    std::uint32_t lut[256];
    for (int i = 0; i < 256; ++i) {
        lut[i] = p.argb(i);
        if (gamma_ != 1.0) {
            const std::uint32_t c = lut[i];
            lut[i] = (c & 0xFF000000u) | (static_cast<std::uint32_t>(lut_gamma_[(c >> 16) & 255u]) << 16) | (static_cast<std::uint32_t>(lut_gamma_[(c >> 8) & 255u]) << 8) | lut_gamma_[c & 255u];
        }
    }
    const std::uint8_t* src = t.dati();
    if (!opz_immagine_.neutra()) {
        // la finestra sta a s volte la tela: si lavora almeno a 2, e fino a 4 (oltre, i bordi non guadagnano e il lavoro è tanto); il resto lo fa il lineare
        int w = 0, h = 0;
        SDL_GetCurrentRenderOutputSize(renderer_, &w, &h);
        const double scala = std::min(w / static_cast<double>(LARGHEZZA_TELA), h / static_cast<double>(ALTEZZA_TELA));
        const int s = nitida_ ? std::max(static_cast<int>(scala), 1) : static_cast<int>(std::ceil(scala));
        const int k = std::clamp(s, 2, 4);
        immagine_.elabora(src, lut, opz_immagine_, k);
        if (!filtrata_ || k != k_filtrata_) {
            if (filtrata_) SDL_DestroyTexture(filtrata_);
            filtrata_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGHEZZA_TELA * k, ALTEZZA_TELA * k);
            k_filtrata_ = k;
        }
        if (filtrata_) {
            SDL_SetTextureScaleMode(filtrata_, nitida_ && k == s ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
            SDL_UpdateTexture(filtrata_, nullptr, immagine_.pixel(), immagine_.larghezza() * 4);
            SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
            SDL_RenderClear(renderer_);
            SDL_RenderTexture(renderer_, filtrata_, nullptr, nullptr);
            SDL_RenderPresent(renderer_);
            return;
        }
    }
    for (std::size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[src[i]];
    SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGHEZZA_TELA * 4);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    if (nitida_) {
        SDL_RenderTexture(renderer_, trama_, nullptr, nullptr);
    } else {
        // sharp bilinear: la tela al multiplo intero che copre la finestra, nitida, poi lineare fino alla finestra
        int w = 0, h = 0;
        SDL_GetCurrentRenderOutputSize(renderer_, &w, &h);
        const int k = std::clamp((std::max(h, 1) + ALTEZZA_TELA - 1) / ALTEZZA_TELA, 1, 8);
        if (!intermedia_ || k != scala_intermedia_) {
            if (intermedia_) SDL_DestroyTexture(intermedia_);
            intermedia_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                                            LARGHEZZA_TELA * k, ALTEZZA_TELA * k);
            scala_intermedia_ = k;
            if (intermedia_) SDL_SetTextureScaleMode(intermedia_, SDL_SCALEMODE_LINEAR);
        }
        if (intermedia_ && SDL_SetRenderTarget(renderer_, intermedia_)) {
            SDL_RenderTexture(renderer_, trama_, nullptr, nullptr);
            SDL_SetRenderTarget(renderer_, nullptr);
            SDL_RenderTexture(renderer_, intermedia_, nullptr, nullptr);
        } else {
            SDL_RenderTexture(renderer_, trama_, nullptr, nullptr);
        }
    }
    SDL_RenderPresent(renderer_);
}

void Finestra::imposta(int scala, bool schermo_intero, bool vsync, double gamma) {
    if (schermo_intero != (intero_ == 1)) {
        SDL_SetWindowFullscreen(finestra_, schermo_intero);
        intero_ = schermo_intero ? 1 : 0;
    }
    if (scala != scala_ && !schermo_intero) {
        SDL_SetWindowSize(finestra_, LARGHEZZA_TELA * scala, ALTEZZA_TELA * scala);
        scala_ = scala;
    }
    if (vsync != (vsync_ == 1)) {
        SDL_SetRenderVSync(renderer_, vsync ? 1 : SDL_RENDERER_VSYNC_DISABLED);
        vsync_ = vsync ? 1 : 0;
    }
    if (gamma != gamma_) {
        gamma_ = gamma;
        for (int i = 0; i < 256; ++i) lut_gamma_[i] = static_cast<std::uint8_t>(std::clamp(std::lround(255.0 * std::pow(i / 255.0, 1.0 / gamma)), 0L, 255L));
    }
}

double Finestra::secondi() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

}  // namespace prizrak
