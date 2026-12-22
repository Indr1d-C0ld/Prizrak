#pragma once
// L'azione dell'interfaccia di volo (nodo 110, 1.6.0; docs/14 §2.3): che cosa vuol dire un clic, un trascinamento o la rotella, senza più il punto
// dello schermo. È quel che entra nella simulazione e quel che va sul nastro: un nastro di azioni si rigioca uguale anche se domani un pannello
// si sposta. Chi traduce un punto in un'azione è l'interprete (interprete_clic.hpp); chi la esegue è VoloProva::applica.
//
// Un passo ne ha al più due: quella del clic e quella del tasto destro che trascina una carta.

#include <cstdint>
#include <string>

namespace prizrak {

struct AzioneInterfaccia {
    // Il numero è quello del nastro (replay.cpp): non si cambia, si aggiunge in fondo
    enum class Tipo : std::uint8_t {
        nessuna = 0,
        tasto = 1,             // n: il tasto 0–9 dell'MFD `parte` (0 sinistro, 1 destro)
        comando = 2,           // id: il comando di un pannello; a: −1 o +1 per un rotante, la posizione 0–1 per la manetta; parte: quale dei suoi rettangoli;
                               // u, v: dove, dentro il rettangolo (solo per il cartellino della lettura)
        ingrandisci = 3,       // id: la zona; n: 2 la finestra a 2×, 3 a pieno schermo; u, v: attorno a quale punto della zona
        indietro = 4,          // la rotella indietro: un livello d'ingrandimento in meno
        manetta = 5,           // a: la posizione 0–1, mentre la mano la tiene
        rilascia = 6,          // il tasto lasciato: il punto del piano o la manetta restano dove sono
        piano_clic = 7,        // a, b: il punto del mondo, in metri; c: quanto si è larghi di manica, in metri
        piano_trascina = 8,    // a, b: dove va il punto preso, in metri
        piano_sposta = 9,      // a, b: il centro nuovo della carta della pagina PIAN, in metri
        carta = 10,            // la carta F3. a, b: il centro in metri; n: l'ingrandimento, 0–5; segue: tiene l'aereo al centro
        carta_mfd = 11,        // a, b: di quanto la pagina CART è scostata dall'aereo, in metri
        blocco_foglio = 12,    // n: il foglio del blocco appunti, 0–3
        blocco_spunta = 13,    // n: la voce della lista, 0–26
    };
    static constexpr int TIPI = 13;

    Tipo tipo = Tipo::nessuna;
    std::string id;
    int n = 0, parte = 0;
    bool segue = false;
    double a = 0.0, b = 0.0, c = 0.0;
    float u = 0.0f, v = 0.0f;      // frazioni 0–1: singola precisione, come sul nastro

    explicit operator bool() const { return tipo != Tipo::nessuna; }
    bool operator==(const AzioneInterfaccia&) const = default;
};

}  // namespace prizrak
