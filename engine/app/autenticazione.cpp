#include "autenticazione.hpp"

#include <bit>
#include <cmath>

namespace prizrak {

namespace {
std::uint64_t mescola(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
}  // namespace

CartaDelGiorno CartaDelGiorno::genera(std::uint64_t seme, int giorno, int sortita) {
    CartaDelGiorno c;
    c.codice_missione = static_cast<int>(mescola(seme ^ 0xC0D1CE, static_cast<std::uint64_t>(giorno) * 100000u + static_cast<std::uint64_t>(sortita)) % 9000u) + 1000;   // mai 0000: è la posizione di riposo
    const auto cifre = [&](int g, int k) { return static_cast<int>(mescola(seme ^ 0xCA57A, static_cast<std::uint64_t>(g) * 1000u + static_cast<std::uint64_t>(k)) % 100u); };
    c.gruppo_oggi = cifre(giorno, 0);
    c.gruppo_domani = cifre(giorno + 1, 0);
    if (c.gruppo_domani == c.gruppo_oggi) c.gruppo_domani = (c.gruppo_domani + 37) % 100;   // che si veda, se sbagli
    for (int s = 0; s < 10; ++s)
        for (int f = 0; f < 4; ++f) c.griglia[static_cast<std::size_t>(s)][static_cast<std::size_t>(f)] = cifre(giorno, 1 + s * 10 + f);
    return c;
}

int CartaDelGiorno::codice(int sfida, double ora_h) const {
    const double h = std::fmod(ora_h + 48.0, 24.0);
    const int fascia = static_cast<int>(h / 6.0) % 4;
    return (ora_h >= 24.0 ? gruppo_domani : gruppo_oggi) * 100 + griglia[static_cast<std::size_t>(sfida % 10)][static_cast<std::size_t>(fascia)];
}

void Autenticazione::riconosciuto_a_vista(double t) {
    richiesta_ = respinto_ = false;
    tentativi_ = 0;
    riconosciuto_fino_ = t + RICONOSCIUTO_S;
    prossima_ = riconosciuto_fino_;
    fatti_.push_back("RICONOSCIUTO A VISTA: IL CACCIA HA CAPITO");
}

bool Autenticazione::rollio(double t, double rollio_gradi, double distanza_caccia_m, bool buio, bool luci) {
    if (riconosciuto(t)) return false;
    const int segno = rollio_gradi > 15.0 ? 1 : rollio_gradi < -15.0 ? -1 : 0;
    if (segno == 0 || segno == segno_) return false;
    segno_ = segno;
    inversioni_[0] = inversioni_[1], inversioni_[1] = inversioni_[2], inversioni_[2] = t;
    if (t - inversioni_[0] > 20.0 || distanza_caccia_m > 3000.0 || (buio && !luci)) return false;
    inversioni_[0] = inversioni_[1] = inversioni_[2] = -1e9;
    return true;
}

void Autenticazione::azzera(const CartaDelGiorno& carta, std::uint64_t seme) {
    carta_ = carta, seme_ = seme;
    segno_ = 0;
    inversioni_[0] = inversioni_[1] = inversioni_[2] = -1e9;
    visto_da_ = -1.0;
    richiesta_ = respinto_ = false;
    sfida_ = tentativi_ = chieste_ = lampi_ = 0;
    scadenza_ = prossima_ = 0.0;
    riconosciuto_fino_ = -1.0;
    fatti_.clear();
}

void Autenticazione::apri(double t, bool secondo) {
    richiesta_ = true;
    secondo_ = secondo;
    sfida_ = static_cast<int>(mescola(seme_, static_cast<std::uint64_t>(++chieste_) + 77u) % 10u);
    scadenza_ = t + (tentativi_ == 0 ? RISPOSTA_S : SECONDA_S) * fattore_;
    fatti_.push_back(secondo ? "AUTENTICAZIONE: CODICE D'EMERGENZA, SFIDA " + std::to_string(sfida_) : std::string("AUTENTICAZIONE: CODICE DI MISSIONE"));
}

void Autenticazione::mancata(double t, const char* perche) {
    richiesta_ = false;
    fatti_.push_back(perche);
    if (++tentativi_ >= 2) {
        if (!respinto_) fatti_.push_back("AUTENTICAZIONE RESPINTA: PER I NOSTRI SEI IGNOTO");
        respinto_ = true;
        prossima_ = t + RIPETE_S;
    } else {
        apri(t, true);
    }
}

void Autenticazione::passo(double t, bool visto, bool in_corridoio, bool dubbio) {
    if (riconosciuto(t)) return;
    // Nel corridoio e nell'orario sei atteso; e chi non ti vede non chiede
    if (in_corridoio || !visto) {
        richiesta_ = false;
        visto_da_ = -1.0;
        return;
    }
    if (visto_da_ < 0.0) visto_da_ = t;
    if (t - visto_da_ < ritardo_s_) return;
    if (richiesta_) {
        if (t >= scadenza_) mancata(t, "AUTENTICAZIONE: NESSUNA RISPOSTA");
        return;
    }
    if (t >= prossima_) apri(t, dubbio || respinto_);
}

bool Autenticazione::invia(double t, double ora_h, int codice) {
    ++lampi_;
    if (!richiesta_) {
        // nessuno l'ha chiesto: chi ascolta l'ha sentito lo stesso
        fatti_.push_back("LAMPO SENZA RICHIESTA");
        return false;
    }
    if (codice == atteso(ora_h)) {
        richiesta_ = respinto_ = false;
        tentativi_ = 0;
        riconosciuto_fino_ = t + RICONOSCIUTO_S;
        prossima_ = riconosciuto_fino_;
        fatti_.push_back("AUTENTICATO: PER MEZZ'ORA SEI DEI NOSTRI");
        return true;
    }
    mancata(t, "AUTENTICAZIONE: CODICE SBAGLIATO");
    return false;
}

std::uint64_t Autenticazione::impronta() const {
    if (chieste_ == 0 && lampi_ == 0) return 0;
    return mescola(static_cast<std::uint64_t>(chieste_) << 16 | static_cast<std::uint64_t>(lampi_), std::bit_cast<std::uint64_t>(riconosciuto_fino_));
}

}  // namespace prizrak
