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

// 0.84.2: lo stesso, più severo col dondolio e più comodo con le luci
Gesto GestiPilota::passo(double t, double rollio_gradi, double prua_gradi, unsigned luci, bool carrello) {
    if (!severo_) return passo(t, rollio_gradi, luci != 0, carrello);
    if (primo_) {
        primo_ = false, maschera_ = luci, luci_ = luci != 0, carrello_ = carrello;
        return Gesto::nessuno;
    }
    Gesto g = Gesto::nessuno;
    // --- il dondolio: tre lati alternati oltre l'ampiezza, a ritmo, attorno alle ali in piano, tornando in piano, senza cambiare prua ---
    const int s = rollio_gradi > DONDOLIO_AMPIEZZA_GRADI ? 1 : rollio_gradi < -DONDOLIO_AMPIEZZA_GRADI ? -1 : 0;
    // chi resta inclinato da quella parte (una virata) non ricomincia a contare finché non passa dall'altra; chi è in piano ricomincia da capo
    const auto lascia = [&] { lati_ = 0, lato_ = s; };
    if (lati_ > 0) {
        rollio_max_ = std::max(rollio_max_, rollio_gradi), rollio_min_ = std::min(rollio_min_, rollio_gradi);
        if (std::abs(std::remainder(prua_gradi - prua0_, 360.0)) > DONDOLIO_PRUA_MAX_GRADI) lascia();   // sta virando
        else if (t - t_lato_ > DONDOLIO_RITMO_S) lascia();                                          // troppo piano: una virata e poi un'altra
    }
    if (s != 0 && s != lato_) {
        if (lati_ == 0) prua0_ = prua_gradi, rollio_max_ = rollio_min_ = rollio_gradi;
        ++lati_, lato_ = s, t_lato_ = t;
    }
    if (lati_ >= DONDOLIO_LATI && std::abs(rollio_gradi) < DONDOLIO_PIANO_GRADI) {
        // tornato in piano dopo il terzo lato: è un dondolio se stava attorno alle ali in piano (non dentro una virata)
        // e se alla fine la prua è quella di prima (un aereo lento e pesante, dondolando, la muove di più: conta dove finisce)
        if (std::abs((rollio_max_ + rollio_min_) * 0.5) <= DONDOLIO_CENTRO_GRADI && std::abs(std::remainder(prua_gradi - prua0_, 360.0)) <= DONDOLIO_PRUA_GRADI) g = Gesto::dondolio, t_dondolio_ = t;
        lati_ = 0, lato_ = 0;
    }
    // --- le luci: ogni gruppo che si accende o si spegne è un cambio. Sette intervalli, la mediana, e quanti le stanno vicino ---
    if (luci != maschera_) {
        maschera_ = luci;
        const double dt = t - t_luci_;
        t_luci_ = t;
        if (dt > LUCI_PAUSA_0842_S) {
            lampi_ = 0, detto_ = false;
        } else if (!detto_) {
            if (lampi_ < 7) intervalli_[lampi_] = dt;
            ++lampi_;
            if (lampi_ >= 2 * LUCI_CICLI - 1) {
                detto_ = true;
                double v[7];
                std::copy(intervalli_, intervalli_ + 7, v);
                std::sort(v, v + 7);
                int vicini = 0;
                for (const double d : v) vicini += d >= v[3] / LUCI_BANDA && d <= v[3] * LUCI_BANDA ? 1 : 0;
                g = vicini >= LUCI_REGOLARI_MIN ? Gesto::luci_regolari : vicini <= LUCI_IRREGOLARI_MAX && v[6] / std::max(v[0], 1e-3) >= LUCI_IRREGOLARE ? Gesto::luci_irregolari : Gesto::luci_confuse;
            }
        }
    }
    luci_ = luci != 0;
    if (carrello != carrello_) {
        carrello_ = carrello;
        g = carrello ? Gesto::carrello_giu : Gesto::carrello_su;
    }
    return g;
}

std::vector<std::string> righe_segnale_cabina(Gesto g) {
    switch (g) {
        case Gesto::dondolio: return {"SEGNALE DATO:", "DONDOLIO ALI"};
        case Gesto::luci_regolari: return {"SEGNALE DATO:", "NON POSSO"};
        case Gesto::luci_irregolari: return {"SEGNALE DATO:", "EMERGENZA"};
        case Gesto::luci_confuse: return {"SEGNALE LUCI:", "NON CHIARO"};
        default: return {};
    }
}

const char* nome_segnale_cabina(Gesto g) {
    switch (g) {
        case Gesto::dondolio: return "SEGNALE: DONDOLIO DELLE ALI";
        case Gesto::luci_regolari: return "SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)";
        case Gesto::luci_irregolari: return "SEGNALE: EMERGENZA (LUCI A RITMO IRREGOLARE)";
        case Gesto::luci_confuse: return "SEGNALE LUCI: RITMO NON CHIARO, RIFARE DOPO UNA PAUSA";
        default: return "";
    }
}

std::uint64_t GestiPilota::impronta() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto m = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    m(static_cast<std::uint64_t>(segno_ + 2)), m(static_cast<std::uint64_t>(lampi_)), m(luci_ ? 1 : 0), m(carrello_ ? 1 : 0);
    if (severo_) m(static_cast<std::uint64_t>(lati_)), m(static_cast<std::uint64_t>(lato_ + 2)), m(maschera_);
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
    if (per_radio) r += visto ? chi + " l'ha sentito" : chi + " non l'ha sentito: " + perche;
    else if (del_caccia) r += visto ? "Si vedeva dalla cabina" : std::string("Dalla cabina non si vedeva: ") + perche;
    else r += visto ? (capito ? chi + " l'ha visto e capito" : chi + " l'ha visto e non l'ha capito: " + perche) : chi + " non l'ha visto: " + perche;
    if (!seguito.empty()) r += ". " + seguito;
    return r;
}

}  // namespace prizrak
