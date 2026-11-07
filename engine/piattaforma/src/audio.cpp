#include "piattaforma/audio.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <vector>

namespace prizrak {

namespace {
constexpr int FREQUENZA = SintesiRadio::FREQUENZA, RISERVA = FREQUENZA / 20;   // 50 ms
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

bool Audio::leggi_wav(const std::string& file, std::vector<float>& campioni) {
    SDL_AudioSpec da{};
    Uint8* dati = nullptr;
    Uint32 lun = 0;
    if (!SDL_LoadWAV(file.c_str(), &da, &dati, &lun)) return false;
    SDL_AudioSpec a{};
    a.format = SDL_AUDIO_F32;
    a.channels = 1;
    a.freq = FREQUENZA;
    Uint8* fuori = nullptr;
    int n = 0;
    const bool ok = SDL_ConvertAudioSamples(&da, dati, static_cast<int>(lun), &a, &fuori, &n);
    SDL_free(dati);
    if (!ok) return false;
    campioni.resize(static_cast<std::size_t>(n) / sizeof(float));
    std::copy_n(reinterpret_cast<float*>(fuori), campioni.size(), campioni.begin());
    SDL_free(fuori);
    return true;
}

int Audio::carica_suoni(const std::string& cartella) {
    int n = 0;
    if (!std::filesystem::exists(cartella)) return 0;
    for (const auto& e : std::filesystem::directory_iterator(cartella)) {
        if (e.path().extension() != ".wav") continue;
        std::vector<float> c;
        if (leggi_wav(e.path().string(), c)) misc_.carica(e.path().stem().string(), std::move(c)), ++n;
    }
    return n;
}

void Audio::tono(bool acceso, double hz, const SuonoRadio& radio) {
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
    // la radio sopra al Morse
    std::vector<float> r(c.size());
    sintesi_.riempi(r.data(), static_cast<int>(r.size()), radio);
    for (std::size_t i = 0; i < c.size(); ++i) c[i] += static_cast<float>(r[i] * generale_ * 0.5);
    misc_.mescola(c.data(), static_cast<int>(c.size()));
    for (float& q : c) q = std::clamp(q, -1.0f, 1.0f);
    SDL_PutAudioStreamData(flusso_, c.data(), static_cast<int>(c.size() * sizeof(float)));
}

}  // namespace prizrak
