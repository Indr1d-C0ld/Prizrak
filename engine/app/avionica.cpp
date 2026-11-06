#include "avionica.hpp"

#include <bit>
#include <cmath>
#include <filesystem>
#include <numbers>

#include "toml.hpp"

namespace prizrak {

namespace {
constexpr std::array<const char*, DatiAvionica::N> NOMI{"GENERATORE 1", "GENERATORE 2", "INERZIALE", "CALCOLATORE", "RADIOALTIMETRO", "RELYEF", "SAU", "HUD", "MFD SINISTRO", "MFD DESTRO", "SPO-15", "RSBN", "ARK", "DOPPLER", "RADAR METEO", "PITOT", "PRESA STATICA", "GIROSCOPIO", "ACCELEROMETRO", "BUSSOLA"};

std::uint64_t mescola(std::uint64_t h) {
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
    return h ^ (h >> 31);
}
}  // namespace

DatiAvionica DatiAvionica::carica(const std::string& percorso) {
    DatiAvionica d;
    if (!std::filesystem::exists(percorso)) return d;
    const toml::table t = toml::parse_file(percorso);
    const auto* a = t["avionica"].as_table();
    if (!a) return d;
    d.p_colpo = (*a)["p_colpo"].value_or(d.p_colpo);
    d.batteria_s = (*a)["batteria_min"].value_or(d.batteria_s / 60.0) * 60.0;
    d.giri_generatore = (*a)["giri_generatore"].value_or(d.giri_generatore);
    d.deriva_m_s = (*a)["deriva_m_s"].value_or(d.deriva_m_s);
    d.spento_tratti = (*a)["spento_tratti"].value_or(d.spento_tratti);
    d.allineamento_s = (*a)["allineamento_s"].value_or(d.allineamento_s);
    d.correzione_max_m = (*a)["correzione_max_km"].value_or(d.correzione_max_m / 1000.0) * 1000.0;
    d.strumento_tau_s = (*a)["strumento_tau_s"].value_or(d.strumento_tau_s);
    d.giroscopio_deriva = (*a)["giroscopio_deriva_gradi_s"].value_or(d.giroscopio_deriva);
    d.bussola_deriva = (*a)["bussola_deriva_gradi_s"].value_or(d.bussola_deriva);
    d.deriva_doppler_m_s = (*a)["deriva_doppler_m_s"].value_or(d.deriva_doppler_m_s);
    d.deriva_sana_m_s = (*a)["deriva_sana_m_s"].value_or(d.deriva_sana_m_s);
    d.deriva_stimata_m_s = (*a)["deriva_stimata_m_s"].value_or(d.deriva_stimata_m_s);
    d.rsbn_portata_m = (*a)["rsbn_portata_km"].value_or(d.rsbn_portata_m / 1000.0) * 1000.0;
    d.rsbn_errore_gradi = (*a)["rsbn_errore_gradi"].value_or(d.rsbn_errore_gradi);
    d.rsbn_errore_m = (*a)["rsbn_errore_m"].value_or(d.rsbn_errore_m);
    d.ark_memoria_s = (*a)["ark_memoria_s"].value_or(d.ark_memoria_s);
    d.ark_errore_gradi = (*a)["ark_errore_gradi"].value_or(d.ark_errore_gradi);
    d.ark_angolo_min_gradi = (*a)["ark_angolo_min_gradi"].value_or(d.ark_angolo_min_gradi);
    if (const auto* p = (*a)["pesi"].as_array(); p && p->size() == N)
        for (std::size_t i = 0; i < N; ++i) d.pesi[i] = (*p)[i].value_or(d.pesi[i]);
    return d;
}

void Avionica::azzera() {
    stato_.fill(Stato::sano);
    acceso_.fill(true);
    inserito_.fill(true);
    allineamento_perso_ = false;
    vivo_ = {true, true};
    batteria_s_ = d_.batteria_s;
    batteria_inserita_ = true;
    senza_s_ = ex_ = ey_ = gira_ = gira_bussola_ = 0.0;
    contatore_ = passi_ = 0;
    toccata_ = false;
    messaggi_.clear();
}

double Avionica::estrai() {
    return static_cast<double>(mescola((seme_ ^ 0xA510'1C5Aull) + ++contatore_ * 0x9E3779B97F4A7C15ull) >> 11) * 0x1.0p-53;
}

void Avionica::colpi(int quanti) {
    double somma = 0.0;
    for (const double p : d_.pesi) somma += p;
    for (int k = 0; k < quanti; ++k) {
        if (estrai() >= d_.p_colpo) continue;
        double u = estrai() * somma;
        int a = 0;
        while (a < N - 1 && u >= d_.pesi[static_cast<std::size_t>(a)]) u -= d_.pesi[static_cast<std::size_t>(a++)];
        colpisci(static_cast<Apparato>(a));
    }
}

void Avionica::colpisci(Apparato a) {
    toccata_ = true;
    Stato& s = stato_[a];
    if (s == Stato::spento) return;
    s = a == gen1 || a == gen2 || s == Stato::a_tratti ? Stato::spento : Stato::a_tratti;
    messaggi_.push_back(std::string("SCHEGGE: ") + NOMI[a] + (s == Stato::spento ? " FUORI USO" : " A TRATTI"));
}

void Avionica::interruttore_batteria() {
    toccata_ = true;
    batteria_inserita_ = !batteria_inserita_;
    messaggi_.push_back(batteria_inserita_ ? "BATTERIA INSERITA" : "BATTERIA DISINSERITA");
}

void Avionica::interruttore(Apparato a) {
    if (a >= N_INTERRUTTORI) return;
    toccata_ = true;
    inserito_[a] = !inserito_[a];
    if (a == inerziale && !inserito_[a]) allineamento_perso_ = true;   // riacceso, non sa più dov'è di preciso
    messaggi_.push_back(std::string(NOMI[a]) + (inserito_[a] ? " INSERITO" : " DISINSERITO"));
}

void Avionica::passo(const Aereo& aereo, double dt) {
    ++passi_;
    const bool prima = bus();
    for (int i = 0; i < 2; ++i) vivo_[static_cast<std::size_t>(i)] = inserito_[static_cast<std::size_t>(i)] && stato_[static_cast<std::size_t>(i)] != Stato::spento && aereo.motore_acceso(i) && aereo.giri(i) >= d_.giri_generatore;
    // gli strumenti: da sani seguono il vero, così al primo guasto partono da lì. A tratti ritardano o sbagliano, fuori uso l'ago resta dov'è
    const double k = 1.0 - std::exp(-dt / d_.strumento_tau_s), h_vera = aereo.stato().z;
    if (stato_[pitot] == Stato::sano && !pitot_ghiaccio_) v_ = aereo.velocita_indicata();
    else if (stato_[pitot] != Stato::spento) v_ += (aereo.velocita_indicata() - v_) * k;
    if (stato_[statica] == Stato::sano) {
        h_ = h_vera, vz_ = aereo.velocita_verticale();
    } else if (stato_[statica] == Stato::a_tratti) {
        const double dh = (h_vera - h_) * k;
        h_ += dh, vz_ = dt > 0.0 ? dh / dt : 0.0;
    } else {
        vz_ = 0.0;
    }
    if (stato_[giroscopio] == Stato::sano) {
        becc_ = aereo.beccheggio(), roll_ = aereo.rollio();
    } else if (stato_[giroscopio] == Stato::a_tratti) {
        // segue l'aereo, ma con un errore che cresce in una direzione che viene dal seme
        const double verso = (mescola(seme_ + 131u) & 1u) ? 1.0 : -1.0;
        gira_ = std::min(gira_ + d_.giroscopio_deriva * dt, 30.0);
        becc_ = aereo.beccheggio() + 0.3 * verso * gira_, roll_ = aereo.rollio() + verso * gira_;
    }
    const double prua_vera = aereo.prua();
    if (stato_[bussola] == Stato::sano) {
        prua_ = prua_vera;
    } else if (stato_[bussola] == Stato::a_tratti) {
        const double verso = (mescola(seme_ + 173u) & 1u) ? 1.0 : -1.0;
        gira_bussola_ = std::min(gira_bussola_ + d_.bussola_deriva * dt, 30.0);
        prua_ = prua_vera + verso * gira_bussola_;
    }
    if (stato_[accelerometro] == Stato::sano) g_ = aereo.nz();
    else if (stato_[accelerometro] == Stato::a_tratti && acceso_[accelerometro]) g_ = aereo.nz();
    if (prima && !bus()) messaggi_.push_back("GENERATORI PERSI: A BATTERIA"), toccata_ = true;
    if (!prima && bus()) messaggi_.push_back("GENERATORI: CORRENTE TORNATA");
    if (!bus()) {
        const bool cera = batteria_s_ > 0.0;
        if (batteria_inserita_) batteria_s_ = std::max(batteria_s_ - dt, 0.0);   // staccata non si scarica, e non dà niente
        if (cera && batteria_s_ <= 0.0) messaggi_.push_back("BATTERIA ESAURITA: COMANDI PERSI");
        senza_s_ += dt;
        // senza corrente la piattaforma non si tiene allineata: da lì in poi deriva
        if (senza_s_ >= d_.allineamento_s && !allineamento_perso_) allineamento_perso_ = true, messaggi_.push_back("INERZIALE: ALLINEAMENTO PERSO");
    } else {
        senza_s_ = 0.0;
    }
    // a tratti: a blocchi di mezzo secondo, deterministico, diverso per ogni apparato
    if (passi_ % 30 == 1)
        for (std::size_t a = 0; a < N; ++a)
            acceso_[a] = stato_[a] != Stato::a_tratti || a == inerziale ||
                         static_cast<double>(mescola(seme_ + (passi_ / 30) * 1000003u + a) >> 11) * 0x1.0p-53 >= d_.spento_tratti;
    // Di quanto sbaglia: l'inerziale a tratti o senza allineamento, sano senza Doppler, o niente inerziale e a stima. La direzione viene dal seme
    double deriva = 0.0;
    const bool dop = funziona(doppler);
    if (funziona(inerziale)) {
        if (stato_[inerziale] == Stato::a_tratti || allineamento_perso_) deriva = dop ? d_.deriva_doppler_m_s : d_.deriva_m_s;
        else if (!dop && inserito_[doppler] == false) deriva = d_.deriva_sana_m_s;
        else if (!dop && stato_[doppler] != Stato::sano) deriva = d_.deriva_sana_m_s;
    } else if (nav_a_stima()) {
        deriva = d_.deriva_stimata_m_s;
    } else if (stato_[inerziale] == Stato::a_tratti || allineamento_perso_) {
        deriva = d_.deriva_m_s;   // senza corrente continua a sbagliare, anche se non lo si legge
    }
    if (deriva > 0.0) {
        const double ang = static_cast<double>(mescola(seme_ + 77u) % 3600u) / 3600.0 * 2.0 * std::numbers::pi;
        ex_ += std::sin(ang) * deriva * dt;
        ey_ += std::cos(ang) * deriva * dt;
    }
}

double Avionica::errore_nav_m() const { return std::hypot(ex_, ey_); }

std::string Avionica::ekran() const {
    if (!comandi_vivi()) return "BATTERIA ESAURITA";
    if (su_batteria()) return "GENERATORI PERSI";
    if (stato_[inerziale] == Stato::spento) return "INERZIALE FUORI USO";
    if (stato_[calcolatore] == Stato::spento) return "CALCOLATORE FUORI USO";
    if (stato_[sau] == Stato::spento) return "SAU FUORI USO";
    for (int i = 0; i < 2; ++i)
        if (!vivo_[static_cast<std::size_t>(i)]) return "GENERATORE " + std::to_string(i + 1);
    for (std::size_t a = 2; a < N; ++a)
        if (stato_[a] != Stato::sano) return std::string(NOMI[a]) + (stato_[a] == Stato::spento ? " FUORI USO" : " A TRATTI");
    if (allineamento_perso_) return "INERZIALE IN DERIVA";
    return {};
}

bool Avionica::grave() const { return !bus(); }

bool Avionica::attenzione() const {
    if (!vivo_[0] || !vivo_[1]) return true;
    for (std::size_t a = 2; a < N; ++a)
        if (stato_[a] != Stato::sano) return true;
    return false;
}

std::vector<std::string> Avionica::messaggi() {
    std::vector<std::string> r;
    r.swap(messaggi_);
    return r;
}

std::uint64_t Avionica::impronta() const {
    if (!toccata_) return 0;
    std::uint64_t h = 0;
    for (const Stato s : stato_) h = (h ^ static_cast<std::uint64_t>(s)) * 1099511628211ull;
    for (const bool q : inserito_) h = (h ^ static_cast<std::uint64_t>(q)) * 1099511628211ull;
    h = (h ^ std::bit_cast<std::uint64_t>(batteria_s_)) * 1099511628211ull;
    return (h ^ std::bit_cast<std::uint64_t>(ex_ + ey_)) * 1099511628211ull;
}

}  // namespace prizrak
