#pragma once
// Il Morse dell'ARK e la radio in cuffia. Fuori dalla simulazione: niente passa da qui all'impronta. Se il calcolatore non ha l'audio, tace e basta.

#include <string>
#include <vector>

#include "miscelatore.hpp"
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
    void effetti(double e) { misc_.volume(e); }  // 0–1: i suoni del mondo
    int carica_musica(const std::string& cartella, const std::string& scheda);   // i brani, come «musica/<scheda>/<nome>»
    int carica_suoni(const std::string& cartella);   // i .wav della cartella: quanti ne ha trovati
    Miscelatore& miscelatore() { return misc_; }
    static bool leggi_wav(const std::string& file, std::vector<float>& campioni, int* canali = nullptr);   // mono, alla frequenza del gioco

private:
    SDL_AudioStream* flusso_ = nullptr, *flusso_effetti_ = nullptr;
    double fase_ = 0.0, volume_ = 0.0, livello_ = 1.0, generale_ = 1.0;
    SintesiRadio sintesi_;
    Miscelatore misc_;
};

}  // namespace prizrak
