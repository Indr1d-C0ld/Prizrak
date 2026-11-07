#pragma once
// Il suono della radio in cuffia (nodo 52; progetto docs/06_progetto_mondo_vivo.md §8.2: prima una striscia di testo con tono e fruscio, poi le voci). Senza voci vere: un borbottio con il ritmo delle
// sillabe, nella banda 300–3000 Hz, lo scatto dello squelch e il fischio di battimento di due trasmissioni insieme (dossier 23 §5.1). Fuori dalla simulazione. Niente SDL: si prova da solo.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <vector>

namespace prizrak {

struct SuonoRadio {
    bool aperta = false;      // lo squelch: qualcuno trasmette e si sente
    bool fischio = false;     // due insieme: AM non ha cattura
    double rumore = 0.2;      // da 0 a 1: più è sporca, più si sente il fruscio
    double voce_hz = 130.0;   // l'altezza di chi parla: una a testa
    double volume = 0.0;      // da 0 a 1: la manopola
    // La voce vera, se c'è (voci_radio.hpp). Cambia il numero: si ricomincia. La velocità fa stare la frase nel suo tempo
    std::shared_ptr<const std::vector<float>> parlato;
    std::uint64_t numero = 0;
    double velocita = 1.0;
};

class SintesiRadio {
public:
    static constexpr int FREQUENZA = 22050;
    // Riempie n campioni con quel che si sente adesso. Il generatore è suo: non tocca niente della simulazione
    void riempi(float* fuori, int n, const SuonoRadio& s) {
        constexpr double DUE_PI = 2.0 * std::numbers::pi;
        for (int i = 0; i < n; ++i) {
            // lo scatto: all'apertura e alla chiusura, una coda di rumore
            if (s.aperta != aperta_) {
                aperta_ = s.aperta;
                coda_ = s.aperta ? 0.02 : 0.09;
            }
            coda_ = std::max(coda_ - 1.0 / FREQUENZA, 0.0);
            inviluppo_ += ((aperta_ ? 1.0 : 0.0) - inviluppo_) * 0.005;
            // le sillabe: 4–6 al secondo, con pause e parole. Ogni sillaba ha le sue formanti
            sillaba_ -= 1.0 / FREQUENZA;
            if (sillaba_ <= 0.0) {
                sillaba_ = 0.13 + 0.12 * caso();
                forte_ = caso() < 0.15 ? 0.0 : 0.5 + 0.5 * caso();
                formante_a_ = 500.0 + 500.0 * caso();
                formante_b_ = 1100.0 + 1300.0 * caso();
            }
            ampiezza_ += (forte_ - ampiezza_) * 0.002;
            fase_ += s.voce_hz / FREQUENZA;
            if (fase_ >= 1.0) fase_ -= 1.0;
            const double sega = 2.0 * fase_ - 1.0;
            double voce = risuona(risuonatore_a_, sega, formante_a_) + 0.6 * risuona(risuonatore_b_, sega, formante_b_);
            double livello_voce = ampiezza_ * 0.35;
            if (s.parlato) {
                if (s.numero != numero_) numero_ = s.numero, posizione_ = 0.0;
                const auto j = static_cast<std::size_t>(posizione_);
                double x = j < s.parlato->size() ? static_cast<double>((*s.parlato)[j]) : 0.0;
                posizione_ += s.velocita;
                // la banda della radio, 300–3000 Hz, e un poco di saturazione. Più è sporca, più le parole si perdono
                sopra_ += (x - sopra_) * 0.082;
                const double senza_basse = (x - sopra_);
                sotto_ += (senza_basse - sotto_) * 0.55;
                voce = std::tanh(sotto_ * 3.0);
                livello_voce = s.rumore > 0.5 && ampiezza_ < 0.35 ? 0.05 : 0.55 * (1.0 - 0.5 * std::clamp(s.rumore, 0.0, 1.0));
            }
            // il fruscio nella banda: rumore bianco, passa-alto e passa-basso a un polo
            const double bianco = 2.0 * caso() - 1.0;
            basso_ += (bianco - basso_) * 0.08;
            alto_ += (basso_ - alto_) * 0.57;
            const double fruscio = alto_ - basso_ * 0.5;
            fase_fischio_ = std::fmod(fase_fischio_ + 1100.0 / FREQUENZA, 1.0);
            double q = 0.0;
            if (inviluppo_ > 0.001) {
                q += inviluppo_ * livello_voce * voce;
                q += inviluppo_ * fruscio * (0.05 + 0.45 * std::clamp(s.rumore, 0.0, 1.0));
                if (s.fischio) q += inviluppo_ * 0.25 * std::sin(DUE_PI * fase_fischio_);
            }
            if (coda_ > 0.0) q += fruscio * 0.5;
            fuori[i] = static_cast<float>(std::clamp(q * s.volume, -1.0, 1.0));
        }
    }

private:
    struct Risuonatore {
        double y1 = 0.0, y2 = 0.0;
    };
    double risuona(Risuonatore& r, double x, double hz) const {
        const double w = 2.0 * std::numbers::pi * hz / FREQUENZA, b = 0.97;
        const double y = x * 0.08 + 2.0 * b * std::cos(w) * r.y1 - b * b * r.y2;
        r.y2 = r.y1, r.y1 = y;
        return y;
    }
    double caso() {
        stato_ ^= stato_ << 13, stato_ ^= stato_ >> 7, stato_ ^= stato_ << 17;
        return static_cast<double>(stato_ >> 11) * 0x1.0p-53;
    }
    std::uint64_t stato_ = 0x1986ABCDEF012345ull, numero_ = 0;
    double posizione_ = 0.0, sopra_ = 0.0, sotto_ = 0.0;
    bool aperta_ = false;
    double coda_ = 0.0, inviluppo_ = 0.0, sillaba_ = 0.0, forte_ = 0.0, ampiezza_ = 0.0, fase_ = 0.0, fase_fischio_ = 0.0, formante_a_ = 700.0, formante_b_ = 1500.0, basso_ = 0.0, alto_ = 0.0;
    Risuonatore risuonatore_a_, risuonatore_b_;
};

}  // namespace prizrak
