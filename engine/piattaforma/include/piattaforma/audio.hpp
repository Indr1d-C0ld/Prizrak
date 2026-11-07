#pragma once
// Il Morse dell'ARK e la radio in cuffia. Fuori dalla simulazione: niente passa da qui all'impronta. Se il calcolatore non ha l'audio, tace e basta.

#include "sintesi_radio.hpp"

struct SDL_AudioStream;

namespace prizrak {

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    bool attivo() const { return flusso_ != nullptr; }
    // da chiamare a ogni immagine: tiene pieno il flusso per poche decine di millisecondi
    void tono(bool acceso, double hz, const SuonoRadio& radio = {});
    void livello(double l) { livello_ = l; }   // 0–1, dalle opzioni
    void generale(double g) { generale_ = g; }  // 0–1: anche la radio, che ha la sua manopola

private:
    SDL_AudioStream* flusso_ = nullptr;
    double fase_ = 0.0, volume_ = 0.0, livello_ = 1.0, generale_ = 1.0;
    SintesiRadio sintesi_;
};

}  // namespace prizrak
