#include "aggancio.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;

// fra −1 e 1, dal seme e dal numero del coefficiente: una per sortita, sempre la stessa
double coefficiente(std::uint64_t seme, std::uint64_t k) {
    std::uint64_t h = (seme * 0x9E3779B97F4A7C15ull) ^ ((k + 0x76) * 0xC2B2AE3D27D4EB4Full);
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
    return static_cast<double>((h ^ (h >> 31)) >> 11) * 0x1.0p-52 - 1.0;
}
}  // namespace

const char* nome_sorgente(Sorgente s) {
    switch (s) {
        case Sorgente::torretta: return "TORRETTA";
        case Sorgente::irst: return "IRST";
        case Sorgente::casco: return "CASCO";
        case Sorgente::radar: return "RADAR";
        case Sorgente::localizzatore: return "LOCALIZZ.";
        case Sorgente::lista: return "LISTA";
        case Sorgente::cercatore: return "CERCATORE";
        case Sorgente::hud: return "HUD";
    }
    return "";
}

const char* nome_stato(StatoTraccia s) {
    switch (s) {
        case StatoTraccia::cerca: return "CERCA";
        case StatoTraccia::insegue: return "INSEGUE";
        case StatoTraccia::agganciato: return "AGGANCIATO";
        case StatoTraccia::memoria: return "MEMORIA";
        case StatoTraccia::perso: return "PERSO";
    }
    return "";
}

Traccia traccia_torretta(const LetturaTorretta& l) {
    // 08 §3.3: LIBERA e ASSERV. cercano; AREA e PUNTO sono agganciati; la vista persa è la MEMORIA, 8 s; dentro o guasta non c'è niente
    Traccia t;
    t.sorgente = Sorgente::torretta;
    t.genere = Genere::terra;
    t.x = l.x, t.y = l.y, t.z = l.z, t.vx = l.vx, t.vy = l.vy;
    if (!l.fuori || l.guasta) {
        t.stato = StatoTraccia::perso;
        return t;
    }
    if (!l.punto) {
        t.stato = StatoTraccia::cerca;
        t.errore_m = l.asservita ? l.errore_m : 0.0;
        t.distanza = Distanza::assente;
        return t;
    }
    t.oggetto = l.su_oggetto;
    t.distanza = l.laser ? Distanza::misurata : Distanza::stimata;   // senza laser, dalla quota e dalla linea di mira sul terreno
    if (l.memoria_s > 0.0) {
        t.stato = StatoTraccia::memoria;
        t.eta_s = l.memoria_s;
        t.qualita = std::clamp(1.0 - l.memoria_s / MEMORIA_TORRETTA_S, 0.0, 1.0) * 0.5;
    } else {
        t.stato = StatoTraccia::agganciato;
        t.qualita = l.su_oggetto ? 1.0 : 0.7;   // il punto tiene un oggetto; l'area il terreno (PROPOSTA)
    }
    return t;
}

bool sensore_presente(Sorgente s, bool sensori_078, bool radar_080) {
    return s == Sorgente::torretta || s == Sorgente::lista || s == Sorgente::hud || (sensori_078 && (s == Sorgente::irst || s == Sorgente::casco)) || (radar_080 && s == Sorgente::radar);
}

bool genere_di(Sorgente s, Genere g) {
    switch (s) {
        case Sorgente::torretta: return g == Genere::terra;
        case Sorgente::irst: return g == Genere::aria;   // a terra solo la distanza laser: non designa
        case Sorgente::casco: return g == Genere::aria;
        case Sorgente::radar: return g == Genere::aria;
        case Sorgente::localizzatore: return g == Genere::emettitore;
        case Sorgente::lista: return g == Genere::terra || g == Genere::aria;   // la lista aria arriva col nodo 78
        case Sorgente::cercatore: return true;
        case Sorgente::hud: return true;
    }
    return false;
}

PassaggioSensori passaggio(Sorgente da, Sorgente a, Genere g, bool sensori_078, bool radar_080) {
    PassaggioSensori p;
    if (!genere_di(da, g) || !genere_di(a, g)) {
        // i limiti veri del dossier 33 §3.4: la torretta non va in aria, il casco e il radar non vanno a terra
        p.motivo = std::string(nome_sorgente(a)) + (g == Genere::terra ? ": NON VEDE A TERRA" : g == Genere::aria ? ": NON VEDE IN ARIA" : ": NON SENTE GLI EMETTITORI");
        return p;
    }
    if (!sensore_presente(a, sensori_078, radar_080)) {
        p.motivo = std::string(nome_sorgente(a)) + ": NON COLLEGATO";
        return p;
    }
    p.possibile = true;
    // i tempi del 08 §3.5, STIMA: l'IRST e il radar fra loro 0,5–1 s; la torretta ci va alla sua velocità (lo fa il servo, qui 0)
    if (da == Sorgente::irst && a == Sorgente::radar) p.tempo_s = radar_080 ? 0.5 : 0.75;   // 0.80: per avere la distanza lontano, 0,5 s; da lì si emette
    else if (da == Sorgente::radar && a == Sorgente::irst) p.tempo_s = 0.75;
    else if (da == Sorgente::casco && (a == Sorgente::irst || a == Sorgente::radar)) p.tempo_s = 0.75;
    return p;
}

bool da_tasti_brandeggio(const IngressoBrandeggio& b) {
    return (b.dir_x != 0 || b.dir_y != 0 || b.asse_x != 0.0 || b.asse_y != 0.0) && b.mouse_x == 0.0 && b.mouse_y == 0.0 && !b.leva;
}

void CursoreHud::muovi(const ComandoBrandeggio& c, double dt, double el_min) {
    // in su il brandeggio è positivo: come la torretta (Torretta::aggiorna)
    az = std::clamp(az + (c.vel_x * dt + c.passo_x) * GRADI_PER_CAMPO, -AZ_MAX, AZ_MAX);
    el = std::clamp(el + (c.vel_y * dt + c.passo_y) * GRADI_PER_CAMPO, el_min, EL_MAX);
}

int voce_sotto_cursore(const std::vector<VoceHud>& voci, const CursoreHud& c, double soglia_deg) {
    int meglio = -1;
    double d_meglio = soglia_deg, dist_meglio = 1e18;
    for (const VoceHud& v : voci) {
        const double d = std::hypot(v.az - c.az, v.el - c.el);
        if (d > soglia_deg) continue;
        if (d < d_meglio - 1e-9 || (std::abs(d - d_meglio) <= 1e-9 && v.distanza_m < dist_meglio)) d_meglio = d, dist_meglio = v.distanza_m, meglio = v.voce;
    }
    return meglio;
}

void VentoMisurato::semina(std::uint64_t seme) {
    for (std::size_t i = 0; i < k_.size(); ++i) k_[i] = coefficiente(seme, i);
    azzera();
}

void VentoMisurato::misura(const std::array<double, 2>& vento_vero, const std::array<double, 2>& aria, bool doppler, bool inerziale, double dt) {
    if (!doppler) {
        // senza la velocità al suolo il calcolatore non sa niente del vento: lo tiene a zero (e lo dice)
        e_ = n_ = 0.0;
        pronto_ = false;
        return;
    }
    // Il suolo (Doppler) meno l'aria (anemometro e prua): ogni errore entra lungo la rotta o di traverso. Il Doppler sbaglia la velocità e
    // la deriva; l'anemometro la velocità nell'aria; la prua gira il vettore dell'aria. Questo è l'errore del vento misurato
    const double va = std::hypot(aria[0], aria[1]);
    const double ve = aria[0] + vento_vero[0], vn = aria[1] + vento_vero[1];   // al suolo, vera
    const double vs = std::hypot(ve, vn);
    double se = ve, sn = vn;
    if (vs > 1.0) {
        const double fs = 1.0 + k_[0] * err_.doppler, ds = k_[1] * err_.deriva_deg * G, c = std::cos(ds), s = std::sin(ds);
        se = (ve * c + vn * s) * fs, sn = (-ve * s + vn * c) * fs;
    }
    double ae = aria[0], an = aria[1];
    if (va > 1.0) {
        const double fa = 1.0 + k_[2] * err_.anemometro, dp = k_[3] * (inerziale ? err_.prua_deg : PRUA_A_STIMA_DEG) * G, c = std::cos(dp), s = std::sin(dp);
        ae = (aria[0] * c + aria[1] * s) * fa, an = (-aria[0] * s + aria[1] * c) * fa;
    }
    const double me = se - ae, mn = sn - an;
    if (!pronto_) {
        e_ = me, n_ = mn, pronto_ = true;
        return;
    }
    const double f = 1.0 - std::exp(-dt / err_.tau_s);
    e_ += (me - e_) * f, n_ += (mn - n_) * f;
}

double quota_sicurezza_m(double tnt_kg) { return tnt_kg > 0.0 ? 110.0 * std::cbrt(tnt_kg) : 0.0; }

const char* testo_frase(Frase f) {
    switch (f) {
        case Frase::lancio_consentito: return "LANCIO CONSENTITO";
        case Frase::aggancio_perso: return "AGGANCIO PERSO";
        case Frase::cannone_pausa: return "CANNONE: PAUSA";
        case Frase::cannone_caldo: return "CANNONE CALDO";
        case Frase::sportello_bloccato: return "SPORTELLO BLOCCATO";
        case Frase::acqua_finita: return "ACQUA FINITA";
        case Frase::munizioni_quarto: return "MUNIZIONI: UN QUARTO";
        case Frase::radar_emette: return "RADAR: EMISSIONE";
        case Frase::lancio_visto: return "LANCIO";
        case Frase::N: break;
    }
    return "";
}

void VoceBordo::chiedi(Frase f, double t) {
    const auto i = static_cast<std::size_t>(f);
    if (t - ultima_[i] < RIPETI_S) return;
    if (std::find(coda_.begin(), coda_.end(), f) != coda_.end() || static_cast<int>(f) == adesso_) return;
    if (static_cast<int>(coda_.size()) >= MASSIMO) return;
    ultima_[i] = t;
    // la priorità è l'ordine dell'enum: prima chi ha il numero più basso
    coda_.insert(std::upper_bound(coda_.begin(), coda_.end(), f), f);
}

void VoceBordo::passo(double t) {
    if (adesso_ >= 0 && t < fino_) return;
    if (adesso_ >= 0 && t < fino_ + PAUSA_S) return;
    adesso_ = -1;
    if (coda_.empty()) return;
    adesso_ = static_cast<int>(coda_.front());
    coda_.erase(coda_.begin());
    fino_ = t + DURATA_S;
    ++dette_;
}

}  // namespace prizrak
