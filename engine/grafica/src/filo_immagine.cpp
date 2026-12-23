#include "grafica/filo_immagine.hpp"

#include <algorithm>
#include <utility>

#include "grafica/tela.hpp"

namespace prizrak {

FiloImmagine::FiloImmagine() : indici_(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA), filo_([this] { lavora(); }) {}

FiloImmagine::~FiloImmagine() {
    {
        std::lock_guard<std::mutex> g(m_);
        basta_ = true;
    }
    cv_.notify_all();
    filo_.join();
}

void FiloImmagine::lavora() {
    std::unique_lock<std::mutex> g(m_);
    for (;;) {
        cv_.wait(g, [&] { return basta_ || da_fare_; });
        if (!da_fare_) return;   // si chiude solo a mani vuote
        g.unlock();
        try {
            immagine_.elabora(indici_.data(), lut_, opzioni_, k_);
        } catch (...) {
            errore_ = std::current_exception();
        }
        g.lock();
        da_fare_ = false;
        cv_.notify_all();
    }
}

void FiloImmagine::aspetta_fine() {
    std::unique_lock<std::mutex> g(m_);
    cv_.wait(g, [&] { return !da_fare_; });
}

void FiloImmagine::consegna(const std::uint8_t* indici, const std::uint32_t* lut, const OpzioniImmagine& o, int k) {
    aspetta_fine();
    std::copy_n(indici, indici_.size(), indici_.begin());
    std::copy_n(lut, 256, lut_);
    opzioni_ = o, k_ = k;
    {
        std::lock_guard<std::mutex> g(m_);
        da_fare_ = true;
    }
    cv_.notify_all();
    in_viaggio_ = true;
    ++consegnati_;
}

const Immagine* FiloImmagine::prendi() {
    if (!in_viaggio_) return nullptr;
    aspetta_fine();
    in_viaggio_ = false;
    ++presi_;
    if (errore_) std::rethrow_exception(std::exchange(errore_, nullptr));
    return &immagine_;
}

}  // namespace prizrak
