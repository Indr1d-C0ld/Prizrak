#pragma once
// L'intro all'avvio (data/regia/intro.toml): la regia girata dal vivo, con la sua musica. Ogni volta; un tasto qualsiasi, un clic o un pulsante la salta.

#include <memory>
#include <string>

#include "regia.hpp"
#include "scena.hpp"

namespace prizrak {

class ScenaIntro final : public Scena {
public:
    ScenaIntro(const std::string& dati, const std::string& file) : r_(dati, Regia::carica(file)) {}
    void passo(const ComandiBanco&, double dt) override { da_fare_ += dt; }
    void disegna(Tela& t, double, const Diagnostica&) override {
        if (!r_.fotogramma(t, std::max(da_fare_, 1.0 / 120.0))) finita_ = true;
        da_fare_ = 0.0;
    }
    const Palette& palette() const override { return r_.palette(); }
    std::uint64_t impronta() const override { return 0; }
    std::uint64_t passi() const override { return 0; }
    bool ingrandita() const override { return true; }   // Esc la salta, non chiude il programma
    const char* brano() const override { return finita_ || r_.regia().brano.empty() ? nullptr : r_.regia().brano.c_str(); }
    SuonoRadio suono_radio() const override { return r_.scena_c() ? r_.scena_c()->suono_radio() : SuonoRadio{}; }
    void suoni(StatoSuoni& q) override {
        if (r_.scena()) r_.scena()->suoni(q);
    }
    bool finita() const { return finita_; }

private:
    Riproduttore r_;
    double da_fare_ = 0.0;
    bool finita_ = false;
};

}  // namespace prizrak
