#pragma once
// L'immagine finita su un altro filo (1.8.0): mentre il gioco disegna il fotogramma dopo, qui si elabora quello appena disegnato. Il filo riceve una
// copia della tela, dei colori e delle opzioni e non vede altro: niente simulazione, niente SDL. Un fotogramma consegnato si prende sempre, e in ordine:
// non se ne perde e non se ne salta nessuno. Costa un fotogramma di ritardo fra la tela e lo schermo.

#include <condition_variable>
#include <cstdint>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

#include "grafica/immagine.hpp"

namespace prizrak {

class FiloImmagine {
public:
    FiloImmagine();
    ~FiloImmagine();   // finisce il lavoro in corso e chiude
    FiloImmagine(const FiloImmagine&) = delete;
    FiloImmagine& operator=(const FiloImmagine&) = delete;

    // Copia il fotogramma e torna subito. Quello di prima va già preso: se no si aspetta e si butta (`consegnati` e `presi` non tornano)
    void consegna(const std::uint8_t* indici, const std::uint32_t* lut, const OpzioniImmagine& o, int k);
    // L'immagine del fotogramma consegnato: aspetta che sia finita. Nulla se non ce n'è una in viaggio. Vale fino alla consegna dopo.
    // Un errore dell'altro filo esce di qui
    const Immagine* prendi();
    bool in_viaggio() const { return in_viaggio_; }
    std::uint64_t consegnati() const { return consegnati_; }
    std::uint64_t presi() const { return presi_; }

private:
    void lavora();
    void aspetta_fine();

    // di chi chiama
    bool in_viaggio_ = false;
    std::uint64_t consegnati_ = 0, presi_ = 0;
    // del filo mentre `da_fare_` è vero, di chi chiama altrimenti
    std::vector<std::uint8_t> indici_;
    std::uint32_t lut_[256]{};
    OpzioniImmagine opzioni_;
    int k_ = 1;
    Immagine immagine_;
    std::exception_ptr errore_;
    // comuni
    std::mutex m_;
    std::condition_variable cv_;
    bool da_fare_ = false, basta_ = false;
    std::thread filo_;   // per ultimo: parte quando il resto c'è
};

}  // namespace prizrak
