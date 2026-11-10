#include "cannone.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {
std::uint64_t mescola(std::uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
}  // namespace

const char* nome_colpo(TipoColpo t) {
    static constexpr const char* N[4] = {"OFZ", "OFZT", "BR", "BT"};
    return N[static_cast<int>(t)];
}

const char* file_colpo(TipoColpo t) {
    static constexpr const char* N[4] = {"ofz30gsh", "ofzt30gsh", "br30gsh", "bt30gsh"};
    return N[static_cast<int>(t)];
}

std::vector<TipoColpo> sequenza_nastro(const std::string& nastro) {
    // 08 §4.3: MISTO OFZ, OFZ, BR (PROPOSTA del 29 §3.2, sul modello del GSh-6-30A [M]); ALTO ESPLOSIVO; PERFORANTE BR, BT; CON TRACCIANTI OFZ, OFZT, BR
    if (nastro == "alto_esplosivo") return {TipoColpo::ofz};
    if (nastro == "perforante") return {TipoColpo::br, TipoColpo::bt};
    if (nastro == "traccianti") return {TipoColpo::ofz, TipoColpo::ofzt, TipoColpo::br};
    return {TipoColpo::ofz, TipoColpo::ofz, TipoColpo::br};
}

DatiCannone DatiCannone::carica(const std::string& percorso) {
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("cannone: " + percorso + ": " + std::string(e.description()));
    }
    DatiCannone d;
    d.nome = t["nome"].value_or(d.nome);
    const auto r = t["raffica"];
    d.cadenza_colpi_min = r["cadenza_colpi_min"].value_or(d.cadenza_colpi_min);
    d.primo_colpo_s = r["primo_colpo_s"].value_or(d.primo_colpo_s);
    d.raffica_otsechka = r["otsechka_colpi"].value_or(d.raffica_otsechka);
    d.raffica_ucheb = r["ucheb_colpi"].value_or(d.raffica_ucheb);
    d.frazione_avt = r["avt_frazione"].value_or(d.frazione_avt);
    d.fra_raffiche_s = r["fra_raffiche_s"].value_or(d.fra_raffiche_s);
    const auto c = t["calore"];
    d.calore_colpo = c["per_colpo"].value_or(d.calore_colpo);
    d.raffredda_acqua = c["raffredda_acqua_s"].value_or(d.raffredda_acqua);
    d.raffredda_secco = c["raffredda_secco_s"].value_or(d.raffredda_secco);
    d.soglia_acqua = c["soglia_acqua"].value_or(d.soglia_acqua);
    d.acqua_l = c["acqua_l"].value_or(d.acqua_l);
    d.acqua_per_indice_l = c["acqua_per_indice_l"].value_or(d.acqua_per_indice_l);
    d.soglia_pausa = c["soglia_pausa"].value_or(d.soglia_pausa);
    d.pausa_min_s = c["pausa_min_s"].value_or(d.pausa_min_s);
    d.pausa_max_s = c["pausa_max_s"].value_or(d.pausa_max_s);
    d.soglia_caldo = c["soglia_caldo"].value_or(d.soglia_caldo);
    d.soglia_autoaccensione = c["soglia_autoaccensione"].value_or(d.soglia_autoaccensione);
    d.autoaccensione_per_indice = c["autoaccensione_per_indice"].value_or(d.autoaccensione_per_indice);
    d.autoaccensione_p_max = c["autoaccensione_p_max"].value_or(d.autoaccensione_p_max);
    d.autoaccensione_min_s = c["autoaccensione_min_s"].value_or(d.autoaccensione_min_s);
    d.autoaccensione_max_s = c["autoaccensione_max_s"].value_or(d.autoaccensione_max_s);
    d.soglia_usura = c["soglia_usura"].value_or(d.soglia_usura);
    d.colpi_canna_deformata = c["colpi_canna_deformata"].value_or(d.colpi_canna_deformata);
    const auto p = t["dispersione"];
    d.dispersione_80_mrad = p["cerchio_80_mrad"].value_or(d.dispersione_80_mrad);
    d.dispersione_usata = p["canna_deformata"].value_or(d.dispersione_usata);
    const auto g = t["guasti"];
    d.p_mancata = g["p_mancata"].value_or(d.p_mancata);
    d.mancata_s = g["mancata_s"].value_or(d.mancata_s);
    d.mancate_max = g["mancate_max"].value_or(d.mancate_max);
    d.p_inceppato = g["p_inceppato"].value_or(d.p_inceppato);
    d.p_vibrazioni = g["p_vibrazioni"].value_or(d.p_vibrazioni);
    d.raffica_vibrazioni = g["raffica_vibrazioni"].value_or(d.raffica_vibrazioni);
    const auto m = t["montaggio"];
    if (const auto* a = m["volata_m"].as_array(); a && a->size() == 3)
        for (std::size_t i = 0; i < 3; ++i) d.volata_m[i] = (*a)[i].value_or(d.volata_m[i]);
    d.carica_kg = m["carica_kg"].value_or(d.carica_kg);
    d.beta_gas = m["beta_gas"].value_or(d.beta_gas);
    const auto mi = t["mira"];
    d.croce_max_m = mi["croce_max_m"].value_or(d.croce_max_m);
    d.tiro_terra_min_m = mi["tiro_terra_min_m"].value_or(d.tiro_terra_min_m);
    d.tiro_terra_max_m = mi["tiro_terra_max_m"].value_or(d.tiro_terra_max_m);
    d.otv_m = mi["otv_m"].value_or(d.otv_m);
    d.base_m = mi["base_m"].value_or(d.base_m);
    d.senza_distanza_m = mi["senza_distanza_m"].value_or(d.senza_distanza_m);
    const auto s = t["sportello"];
    d.sportello_cda_m2 = s["cda_m2"].value_or(d.sportello_cda_m2);
    d.sportello_lento_s = s["lento_s"].value_or(d.sportello_lento_s);
    d.p_usura_sportello = s["p_usura"].value_or(d.p_usura_sportello);
    d.ghiaccio_mm = s["ghiaccio_mm"].value_or(d.ghiaccio_mm);
    d.p_ghiaccio = s["p_ghiaccio"].value_or(d.p_ghiaccio);
    const auto f = t["firma"];
    d.vampata_m2 = f["vampata_m2"].value_or(d.vampata_m2);
    d.vampata_s = f["vampata_s"].value_or(d.vampata_s);
    d.rumore_m = f["rumore_m"].value_or(d.rumore_m);
    d.tracciante_m2 = f["tracciante_m2"].value_or(d.tracciante_m2);
    d.aria_min_m = mi["aria_min_m"].value_or(d.aria_min_m);
    const auto ef = t["effetti"];
    d.p_ofz_caccia = ef["p_ofz_caccia"].value_or(d.p_ofz_caccia);
    d.p_ofz_grandi = ef["p_ofz_grandi"].value_or(d.p_ofz_grandi);
    d.fattore_perforante = ef["fattore_perforante"].value_or(d.fattore_perforante);
    d.raggio_aereo = ef["raggio_aereo"].value_or(d.raggio_aereo);
    d.p_fuoco_ofz = ef["p_fuoco_ofz"].value_or(d.p_fuoco_ofz);
    d.p_gas_motore = ef["p_gas_motore"].value_or(d.p_gas_motore);
    d.bt_mm_a_700 = ef["bt_mm_a_700"].value_or(d.bt_mm_a_700);
    d.p_bt_mezzo = ef["p_bt_mezzo"].value_or(d.p_bt_mezzo);
    if (d.cadenza_colpi_min < 60.0 || d.cadenza_colpi_min > 3600.0) throw std::runtime_error("cannone: " + percorso + ": cadenza fuori campo");
    if (d.raffica_otsechka < 1 || d.raffica_ucheb < 1 || d.frazione_avt <= 0.0 || d.frazione_avt > 1.0) throw std::runtime_error("cannone: " + percorso + ": raffiche fuori campo");
    if (d.dispersione_80_mrad < 0.0 || d.dispersione_usata < 1.0) throw std::runtime_error("cannone: " + percorso + ": dispersione fuori campo");
    return d;
}

double DatiCannone::sigma_rad(double fattore) const {
    // due scarti normali uguali sui due assi: l'80% dei colpi sta entro 1,794 σ dal centro (Rayleigh: 1 − exp(−r²/2σ²) = 0,8)
    return 0.5 * dispersione_80_mrad * 1e-3 / 1.794 * fattore;
}

void Cannone::imposta(const DatiCannone& d, std::uint64_t seme, int colpi, const std::string& nastro) {
    *this = Cannone{};
    d_ = d;
    seme_ = seme;
    dotazione_ = colpi_ = std::max(colpi, 0);
    sequenza_ = sequenza_nastro(nastro);
    acqua_ = d.acqua_l;
}

double Cannone::estrai(Canale c) {
    const auto k = static_cast<std::uint64_t>(c);
    const std::uint64_t n = ++contatori_[static_cast<std::size_t>(k) % contatori_.size()];
    return static_cast<double>(mescola((seme_ ^ 0x0790'C4770ull) + k * 0xD6E8FEB86659FD93ull + n * 0x9E3779B97F4A7C15ull) >> 11) * 0x1.0p-53;
}

TipoColpo Cannone::prossimo() const { return sequenza_[static_cast<std::size_t>(sparati_) % sequenza_.size()]; }

double Cannone::fattore_dispersione() const {
    return 1.0 + (d_.dispersione_usata - 1.0) * std::min(1.0, static_cast<double>(usura_) / std::max(d_.colpi_canna_deformata, 1));
}

void Cannone::fine_raffica(Esito& e, bool logica) {
    (void)logica;
    in_raffica_ = false;
    e.fine_raffica = true;
    e.colpi_raffica = colpi_raffica_;
    blocco_s_ = d_.fra_raffiche_s;
    // le scosse di una raffica lunga sull'avionica (08 §4.2: vero il fatto nei primi MiG-29 [M], probabilità STIMA)
    if (colpi_raffica_ > d_.raffica_vibrazioni && estrai(c_vibrazioni) < d_.p_vibrazioni) e.vibrazioni = true;
    // l'autoaccensione: la canna è arrivata oltre la soglia e c'è un colpo in camera (vero il fatto, giugno 1986 [M]; numeri STIMA)
    if (picco_raffica_ > d_.soglia_autoaccensione && colpi_ > 0 && autoaccensione_tra_ < 0.0) {
        const double p = std::min(d_.autoaccensione_p_max, (picco_raffica_ - d_.soglia_autoaccensione) * d_.autoaccensione_per_indice);
        if (estrai(c_autoaccensione) < p) autoaccensione_tra_ = d_.autoaccensione_min_s + (d_.autoaccensione_max_s - d_.autoaccensione_min_s) * estrai(c_autoaccensione_t);
    }
    colpi_raffica_ = 0;
}

Cannone::Esito Cannone::passo(double dt, bool grilletto, bool puo, ModoCannone modo, bool logica) {
    Esito e;
    // il calore scende: 4 al secondo finché c'è acqua, 1 senza. L'acqua evapora solo sopra la soglia (08 §4.2)
    const double prima = indice_;
    indice_ = std::max(0.0, indice_ - (acqua_ > 0.0 ? d_.raffredda_acqua : d_.raffredda_secco) * dt);
    if (acqua_ > 0.0 && prima > d_.soglia_acqua) {
        acqua_ -= (prima - std::max(indice_, d_.soglia_acqua)) * d_.acqua_per_indice_l;
        if (acqua_ <= 0.0) {
            acqua_ = 0.0;
            if (!detto_acqua_) e.acqua_finita = detto_acqua_ = true;
        }
    }
    if (indice_ < 0.5 * d_.soglia_caldo) detto_caldo_ = false;
    blocco_s_ = std::max(0.0, blocco_s_ - dt);
    pausa_s_ = std::max(0.0, pausa_s_ - dt);
    if (autoaccensione_tra_ >= 0.0) {
        autoaccensione_tra_ -= dt;
        if (autoaccensione_tra_ <= 0.0) {
            autoaccensione_tra_ = -1.0;
            if (colpi_ > 0 && !esploso_) {
                esploso_ = true;
                --colpi_, ++sparati_;
                e.autoaccensione = true;
            }
        }
    }
    grilletto_prima_ = grilletto;
    if (!grilletto) serve_rilascio_ = false, colpi_pressione_ = 0;
    const bool vuole = grilletto && puo && !fermo() && colpi_ > 0 && !serve_rilascio_;
    if (in_raffica_ && !vuole) fine_raffica(e, logica);
    if (vuole && !in_raffica_ && pausa_s_ <= 0.0 && (blocco_s_ <= 0.0 || !logica)) {
        ++raffiche_;
        e.inizio_raffica = true;
        if (estrai(c_inceppato) < d_.p_inceppato) {
            inceppato_ = true;   // il nastro: fermo fino al rientro (08 §4.6, STIMA)
            e.inceppato = true;
            return e;
        }
        in_raffica_ = true;
        colpi_raffica_ = 0;
        prossimo_s_ = d_.primo_colpo_s;
        picco_raffica_ = indice_;
    }
    if (!in_raffica_) return e;
    prossimo_s_ -= dt;
    if (prossimo_s_ > 1e-9) return e;
    if (estrai(c_mancata) < d_.p_mancata) {
        // la cartuccia pirotecnica riarma: il colpo è perso, e un decimo di secondo con lui (08 §4.6)
        ++mancate_, --colpi_, ++sparati_;
        e.mancata = true;
        prossimo_s_ += d_.mancata_s;
        if (mancate_ >= d_.mancate_max) e.fermo_per_mancate = true;
        if (fermo() || colpi_ <= 0) fine_raffica(e, logica);
        return e;
    }
    e.sparato = true;
    e.tipo = prossimo();
    e.numero = ++sparati_;
    --colpi_, ++colpi_raffica_, ++colpi_pressione_;
    prossimo_s_ += d_.intervallo_s();
    indice_ += d_.calore_colpo;
    indice_max_ = std::max(indice_max_, indice_);
    picco_raffica_ = std::max(picco_raffica_, indice_);
    if (indice_ > d_.soglia_usura) ++usura_;
    // la dispersione: due scarti normali (Box-Muller) dal seme della sortita
    const double u1 = std::max(estrai(c_dispersione_a), 1e-12), u2 = estrai(c_dispersione_b);
    const double r = std::sqrt(-2.0 * std::log(u1)) * d_.sigma_rad(fattore_dispersione());
    e.dev_a = r * std::cos(2.0 * std::numbers::pi * u2), e.dev_b = r * std::sin(2.0 * std::numbers::pi * u2);
    if (!detto_quarto_ && dotazione_ > 0 && colpi_ * 4 <= dotazione_) e.un_quarto = detto_quarto_ = true;
    if (!detto_caldo_ && indice_ > d_.soglia_caldo) e.caldo = detto_caldo_ = true;
    const int taglio = modo == ModoCannone::otsechka ? d_.raffica_otsechka : modo == ModoCannone::ucheb ? d_.raffica_ucheb : 0;
    if (colpi_ <= 0) {
        fine_raffica(e, logica);
    } else if (taglio > 0 && colpi_raffica_ >= taglio) {
        serve_rilascio_ = true;
        fine_raffica(e, logica);
    } else if (taglio == 0 && logica && colpi_pressione_ >= static_cast<int>(d_.frazione_avt * dotazione_)) {
        serve_rilascio_ = true;   // i 3/4 della dotazione: per il resto si ripreme [M]
        fine_raffica(e, logica);
    } else if (logica && indice_ > d_.soglia_pausa) {
        // la pausa automatica: il sistema di tiro sospende il fuoco anche col pulsante premuto (vero il principio [M]; soglia e durata STIMA)
        pausa_s_ = d_.pausa_min_s + (d_.pausa_max_s - d_.pausa_min_s) * estrai(c_pausa);
        e.pausa_iniziata = true;
        fine_raffica(e, logica);
    }
    return e;
}

std::uint64_t Cannone::impronta() const {
    std::uint64_t h = 0x0790ull;
    const auto mischia = [&h](std::uint64_t v) { h = mescola(h ^ (v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2))); };
    const auto reale = [&mischia](double v) {
        std::uint64_t b;
        static_assert(sizeof b == sizeof v);
        std::memcpy(&b, &v, sizeof b);
        mischia(b);
    };
    mischia(static_cast<std::uint64_t>(colpi_)), mischia(static_cast<std::uint64_t>(sparati_)), mischia(static_cast<std::uint64_t>(mancate_)), mischia(static_cast<std::uint64_t>(usura_));
    mischia((inceppato_ ? 1u : 0u) | (esploso_ ? 2u : 0u) | (in_raffica_ ? 4u : 0u));
    reale(indice_), reale(acqua_), reale(pausa_s_), reale(blocco_s_), reale(autoaccensione_tra_);
    for (const auto c : contatori_) mischia(c);
    mischia(seme_);
    return h;
}

}  // namespace prizrak
