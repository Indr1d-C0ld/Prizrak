#include "segnali.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace prizrak {

using namespace segnali;

const char* nome_gesto(Gesto g) {
    switch (g) {
        case Gesto::dondolio: return "dondola le ali";
        case Gesto::luci_regolari: return "accende e spegne le luci a ritmo regolare (serie 5)";
        case Gesto::luci_irregolari: return "lampeggia le luci a ritmo irregolare (serie 6)";
        case Gesto::luci_confuse: return "lampeggia le luci, né regolare né irregolare";
        case Gesto::carrello_giu: return "abbassa il carrello";
        case Gesto::carrello_su: return "rialza il carrello";
        default: return "";
    }
}

Gesto GestiPilota::passo(double t, double rollio_gradi, bool luci, bool carrello) {
    if (primo_) {
        primo_ = false, luci_ = luci, carrello_ = carrello;
        return Gesto::nessuno;
    }
    Gesto g = Gesto::nessuno;
    // il dondolio: l'ala oltre la soglia da una parte, poi dall'altra, dentro il tempo
    const int s = rollio_gradi > DONDOLIO_GRADI ? 1 : rollio_gradi < -DONDOLIO_GRADI ? -1 : 0;
    if (s != 0 && s != segno_) {
        segno_ = s;
        t_inversione_[0] = t_inversione_[1], t_inversione_[1] = t;
        if (t - t_inversione_[0] <= DONDOLIO_ENTRO_S) {
            g = Gesto::dondolio;
            t_dondolio_ = t;
            t_inversione_[0] = t_inversione_[1] = -1e9;   // per un altro dondolio servono altre due inversioni
            segno_ = 0;
        }
    }
    // le luci: gli intervalli fra un cambio e l'altro. Quattro cicli fanno otto cambi, sette intervalli
    if (luci != luci_) {
        luci_ = luci;
        const double dt = t - t_luci_;
        t_luci_ = t;
        if (dt > LUCI_PAUSA_S) {
            lampi_ = 0, breve_ = 1e9, lungo_ = 0.0, detto_ = false;
        } else {
            ++lampi_;
            breve_ = std::min(breve_, dt), lungo_ = std::max(lungo_, dt);
            if (lampi_ >= 2 * LUCI_CICLI - 1 && !detto_) {
                detto_ = true;
                const double r = lungo_ / std::max(breve_, 1e-3);
                g = r <= LUCI_REGOLARE ? Gesto::luci_regolari : r >= LUCI_IRREGOLARE ? Gesto::luci_irregolari : Gesto::luci_confuse;
            }
        }
    }
    if (carrello != carrello_) {
        carrello_ = carrello;
        g = carrello ? Gesto::carrello_giu : Gesto::carrello_su;
    }
    return g;
}

std::uint64_t GestiPilota::impronta() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto m = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    m(static_cast<std::uint64_t>(segno_ + 2)), m(static_cast<std::uint64_t>(lampi_)), m(luci_ ? 1 : 0), m(carrello_ ? 1 : 0);
    return h;
}

Lettura leggi_gesto(const Sguardo& s) {
    constexpr double G = std::numbers::pi / 180.0;
    Lettura r;
    const double piano = std::hypot(s.avanti_m, s.destra_m), d = std::hypot(piano, s.su_m);
    const double az = std::atan2(s.destra_m, s.avanti_m) / G, el = std::atan2(s.su_m, std::max(piano, 1e-6)) / G;
    if (s.notte && !s.luci) {
        r.perche = "di notte, a luci spente, non si vede";
        return r;
    }
    if (s.dalla_cabina) {
        // il pilota del Prizrak: la sua cabina ha un lato cieco e due montanti
        if (std::abs(az) > CABINA_DIETRO_GRADI) {
            r.perche = "era dietro le spalle del pilota: dalla cabina non si vede";
            return r;
        }
        if (el < CABINA_SOTTO_GRADI || (el < CABINA_SOTTO_MUSO_GRADI && std::abs(az) < CABINA_MUSO_GRADI) || (el < CABINA_SOTTO_GUANCIA_GRADI && std::abs(az) < CABINA_GUANCIA_GRADI)) {
            r.perche = "era sotto l'aereo: dalla cabina non si vede";
            return r;
        }
        if (std::abs(std::abs(az) - MONTANTE_GRADI) < MONTANTE_LARGO_GRADI && el > -5.0 && el < 30.0) {
            r.perche = "era coperto da un montante del parabrezza";
            return r;
        }
        if (d > std::min(s.notte ? CABINA_NOTTE_M : CABINA_GIORNO_M, s.visibilita_m)) {
            r.perche = "era troppo lontano per vederlo";
            return r;
        }
        r.visto = r.capito = true;
        return r;
    }
    if (s.del_carrello && s.notte) {
        r.perche = "di notte il carrello non si vede: servirebbero i fari d'atterraggio, e il Prizrak non li ha";
        return r;
    }
    // il pilota d'un caccia: non vede dritto dietro di sé (chi gira sul campo a guardare un carrello sì: vira apposta)
    if (!s.del_carrello && s.avanti_m < 0.0 && std::atan2(std::hypot(s.destra_m, s.su_m), -s.avanti_m) / G < CODA_CIECA_GRADI) {
        r.perche = "era dritto dietro la sua coda: il pilota non lo vede";
        return r;
    }
    const double massima = std::min(s.di_luci ? (s.notte ? LUCI_NOTTE_M : LUCI_GIORNO_M) : s.del_carrello ? CARRELLO_GIORNO_M : (s.notte ? GESTO_NOTTE_M : GESTO_GIORNO_M), s.visibilita_m);
    if (d > massima) {
        r.perche = s.di_luci && !s.notte ? "di giorno un lampeggio di luci da quella distanza non si nota" : "era troppo lontano per leggerlo";
        return r;
    }
    if (d > BORDO * massima && s.caso_visto >= P_BORDO) {
        r.perche = "al limite della vista: non l'ha notato";
        return r;
    }
    r.visto = true;
    if (s.notte && s.caso_letto >= P_LETTO_NOTTE) {
        r.perche = "di notte ha visto muoversi le luci e non ha capito che cosa volessero dire";
        return r;
    }
    r.capito = true;
    return r;
}

std::string RigaVerbale::testo() const {
    if (nota) return chi + ": " + gesto;
    std::string r = (del_caccia ? chi : std::string("Prizrak")) + ": " + gesto + ". ";
    if (del_caccia) r += visto ? "Si vedeva dalla cabina" : std::string("Dalla cabina non si vedeva: ") + perche;
    else r += visto ? (capito ? chi + " l'ha visto e capito" : chi + " l'ha visto e non l'ha capito: " + perche) : chi + " non l'ha visto: " + perche;
    if (!seguito.empty()) r += ". " + seguito;
    return r;
}

}  // namespace prizrak
