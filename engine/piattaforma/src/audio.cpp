#include "piattaforma/audio.hpp"

#include <SDL3/SDL.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace prizrak {

namespace {
constexpr int FREQUENZA = 22050, RISERVA = FREQUENZA / 20;   // 50 ms
constexpr double VOLUME = 0.15;
}  // namespace

Audio::Audio() {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = FREQUENZA;
    flusso_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (flusso_) SDL_ResumeAudioStreamDevice(flusso_);
}

Audio::~Audio() {
    if (flusso_) SDL_DestroyAudioStream(flusso_);
}

void Audio::tono(bool acceso, double hz) {
    if (!flusso_) return;
    const int in_coda = SDL_GetAudioStreamQueued(flusso_) / static_cast<int>(sizeof(float));
    if (in_coda >= RISERVA) return;
    std::vector<float> c(static_cast<std::size_t>(RISERVA - in_coda));
    const double passo = 2.0 * std::numbers::pi * hz / FREQUENZA, verso = acceso ? VOLUME : 0.0;
    for (float& q : c) {
        volume_ += (verso - volume_) * 0.01;   // senza scatti: niente clic
        q = static_cast<float>(std::sin(fase_) * volume_ * livello_);
        fase_ = std::fmod(fase_ + passo, 2.0 * std::numbers::pi);
    }
    SDL_PutAudioStreamData(flusso_, c.data(), static_cast<int>(c.size() * sizeof(float)));
}

}  // namespace prizrak
