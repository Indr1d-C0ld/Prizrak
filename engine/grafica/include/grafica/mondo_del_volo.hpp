#pragma once
// Il mondo come lo vede un volo: quello condiviso (Popolamento) con la scelta dei lotti di questo volo. Chi vuole un corpo del mondo passa di qui, così
// disegno, urti, bombe, cannone, incendi, foto e fascicolo vedono gli stessi oggetti e nessuno può dimenticare la scelta (1.16.0, regola lotti_122).

#include <memory>
#include <utility>

#include "grafica/popolamento.hpp"

namespace prizrak {

class MondoDelVolo {
public:
    MondoDelVolo(std::shared_ptr<Popolamento> p) : p_(std::move(p)) {}
    explicit operator bool() const { return p_ != nullptr; }
    const MondoDelVolo* operator->() const { return this; }

    void scegli(const ContestoLotti& c) { scelta_ = p_ ? p_->scegli(c) : SceltaLotti{}; }
    const SceltaLotti& scelta() const { return scelta_; }
    const Popolamento& condiviso() const { return *p_; }

    void raccogli(const Camera& cam, double visibilita, double temperatura, const Popolamento::Danni* danni, const Popolamento::Traffico* traffico, const Popolamento::Cadute* cadute, Popolamento::Scena& s) const {
        p_->raccogli(cam, visibilita, temperatura, danni, traffico, cadute, s, &scelta_);
    }
    void corpi_vicini(double x, double y, double raggio, std::vector<Popolamento::CorpoVicino>& fuori) const { p_->corpi_vicini(x, y, raggio, fuori, &scelta_); }
    bool corpo(std::uint32_t blocco, std::uint32_t indice, Popolamento::CorpoVicino& c) const { return p_->corpo(blocco, indice, c, &scelta_); }
    bool dentro_un_corpo(double x, double y, double z, const Popolamento::Danni* danni) const { return p_->dentro_un_corpo(x, y, z, danni, &scelta_); }
    bool urto_corpo(const std::array<double, 3>& a, const std::array<double, 3>& b, const Popolamento::Danni* danni, Popolamento::UrtoCorpo& u) const { return p_->urto_corpo(a, b, danni, u, &scelta_); }
    void veicoli_vicini(double x, double y, double raggio, const Popolamento::Traffico& tr, std::vector<Popolamento::Veicolo>& fuori) const { p_->veicoli_vicini(x, y, raggio, tr, fuori); }
    const Modello* modello_di(const std::string& parte) const { return p_->modello_di(parte); }
    float strada_vicina(double x, double y, double metri) const { return p_->strada_vicina(x, y, metri); }
    void dettaglio(double f) const { p_->dettaglio(f); }

private:
    std::shared_ptr<Popolamento> p_;
    SceltaLotti scelta_;
};

}  // namespace prizrak
