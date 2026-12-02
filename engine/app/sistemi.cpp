#include "sistemi.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include "nucleo/volo.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
// le capacità dei serbatoi, come sul pannello (dossier 09 §5)
constexpr double CAPACITA[5] = {800, 2300, 2400, 2000, 1800};   // T0, T1, T2, T3, ali: dossier 09 §5.3
constexpr const char* NOME_SERBATOIO[5] = {"T0", "T1", "T2", "T3", "ALI"};
constexpr double BAR = 210.0;   // Su-24 (dossier 09 §3.1)
constexpr double RIEMPIMENTO_MINIMO_KG = 0.001;   // 0.90: sotto, una differenza è arrotondamento e non un riempimento
}  // namespace

// 0.90 (docs/11 §5.3): l'acqua che sale in vasi di forme diverse. Si cerca la frazione comune f a cui arrivano i serbatoi che si riempiono:
// ognuno prende max(0, C·f − dentro), al più fino a C. Prima i più vuoti in proporzione, poi gli altri insieme. Niente caso, niente ordine
// che dipenda da altro che dai numeri
double SistemiAereo::riempi(double kg) {
    if (kg <= 0.0) return 0.0;
    bool su[5];
    double cap = 0.0, dentro = 0.0;
    for (int i = 0; i < 5; ++i) {
        su[i] = !isolato_[i];
        if (su[i]) cap += CAPACITA[i], dentro += serbatoi_[i];
    }
    if (cap <= 0.0) return 0.0;
    const double entra = std::min(kg, std::max(cap - dentro, 0.0));
    if (entra <= 0.0) return 0.0;
    // la frazione comune per bisezione: la somma di ciò che serve per portare tutti a f cresce con f
    const auto serve = [&](double f) {
        double s = 0.0;
        for (int i = 0; i < 5; ++i)
            if (su[i]) s += std::max(0.0, CAPACITA[i] * f - serbatoi_[i]);
        return s;
    };
    double f0 = 0.0, f1 = 1.0;
    for (int k = 0; k < 60; ++k) {
        const double fm = 0.5 * (f0 + f1);
        (serve(fm) < entra ? f0 : f1) = fm;
    }
    const double f = f1, dato = serve(f);
    // in proporzione a ciò che ognuno vuole, così la somma è esattamente `entra`
    double messo = 0.0;
    for (int i = 0; i < 5; ++i)
        if (su[i]) {
            const double vuole = std::max(0.0, CAPACITA[i] * f - serbatoi_[i]);
            const double q = dato > 0.0 ? entra * vuole / dato : 0.0;
            const double prima = serbatoi_[i];
            serbatoi_[i] = std::min(CAPACITA[i], prima + q);
            messo += serbatoi_[i] - prima;
        }
    return messo;
}

double SistemiAereo::rifornisci(Aereo& a, double kg) {
    const double entrato = riempi(kg);
    a.riprendi_carburante(entrato);
    return entrato;
}

double SistemiAereo::spazio_serbatoi() const {
    double s = 0.0;
    for (int i = 0; i < 5; ++i)
        if (!isolato_[i]) s += std::max(0.0, CAPACITA[i] - serbatoi_[i]);
    return s;
}

DatiSistemi DatiSistemi::carica(const std::string& percorso) {
    DatiSistemi d;
    if (!std::filesystem::exists(percorso)) return d;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    const auto s = t["sistemi"];
    if (!s) return d;
    const auto v = [&](const char* k, double& dove) { dove = s[k].value_or(dove); };
    v("p_fuoco", d.p_fuoco);
    v("n2_danneggiato", d.n2_danneggiato);
    v("fuoco_idraulica_s", d.fuoco_idraulica_s);
    v("fuoco_esplosione_s", d.fuoco_esplosione_s);
    v("p_estinto_spento", d.p_estinto_spento);
    v("p_estinto_acceso", d.p_estinto_acceso);
    v("perdita_idraulica_s", d.perdita_idraulica_s);
    v("perdita_serbatoio_kg_s", d.perdita_serbatoio_kg_s);
    v("moltiplica_sigma", d.moltiplica_sigma);
    v("sigma_massima", d.sigma_massima);
    v("cd_per_colpo", d.cd_per_colpo);
    v("riaccensione_s", d.riaccensione_s);
    v("p_riaccensione", d.p_riaccensione);
    v("riaccensione_v_min", d.riaccensione_v_min);
    v("riaccensione_quota_max", d.riaccensione_quota_max);
    const auto lista = [&](const char* k, std::vector<double>& dove) {
        if (const auto* a = s[k].as_array()) {
            dove.clear();
            for (const auto& e : *a) dove.push_back(e.value_or(0.0));
        }
    };
    lista("colpi_distanza_m", d.colpi_distanza);
    lista("colpi_numero", d.colpi_numero);
    if (d.colpi_distanza.size() != d.colpi_numero.size() || d.colpi_distanza.empty())
        throw std::runtime_error(percorso + ": [sistemi] colpi_distanza_m e colpi_numero devono avere la stessa lunghezza");
    std::vector<double> pesi;
    lista("pesi", pesi);
    if (!pesi.empty()) {
        if (pesi.size() != d.pesi.size()) throw std::runtime_error(percorso + ": [sistemi] pesi deve avere 8 valori");
        std::copy(pesi.begin(), pesi.end(), d.pesi.begin());
    }
    return d;
}

double SistemiAereo::estrai() {
    // un contatore mescolato: il risultato non dipende da quante volte si disegna né dall'ordine degli altri generatori
    std::uint64_t z = seme_ ^ (0xA0761D6478BD642Full * ++contatore_);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

void SistemiAereo::scarica(Aereo& a, double kg) {
    // i serbatoi seguono da soli il carburante dell'aereo, in proporzione, al passo dopo
    a.perdi_carburante(kg);
}

void SistemiAereo::azzera(const Aereo& a) {
    for (Motore& m : motori_) m = {};
    livello_[0] = livello_[1] = 1.0;
    perdita_idr_[0] = perdita_idr_[1] = 0.0;
    const double frazione = a.carburante() / 9300.0;
    for (int i = 0; i < 5; ++i) {
        serbatoi_[i] = CAPACITA[i] * frazione;
        perdita_[i] = 0.0;
        isolato_[i] = false;
    }
    for (bool& p : pompa_spenta_) p = false;
    sequenza_manuale_ = false;
    for (int i = 0; i < 2; ++i) motori_[i].u_grippo = hash01(i, 90, 0), colpi_motore_[i] = 0;
    fuoco_serbatoio_ = -1, fuoco_serbatoio_s_ = 0.0, colpi_serb_ = 0;
    for (double& q : sigilla_s_) q = -1.0;
    sigma_ = sigma_residua_ = 1.0;
    torretta_guasta_ = baia_bloccata_ = false;
    colpi_ = 0;
    contatore_ = 0;
    toccati_ = false;
    messaggi_.clear();
}

void SistemiAereo::scoppio(double distanza, Aereo& a) {
    // i colpi per distanza: il primo gradino che la comprende
    int n = static_cast<int>(d_.colpi_numero.back());
    for (std::size_t i = 0; i < d_.colpi_distanza.size(); ++i)
        if (distanza <= d_.colpi_distanza[i]) {
            n = static_cast<int>(d_.colpi_numero[i]);
            break;
        }
    double somma = 0.0;
    for (const double p : d_.pesi) somma += p;
    for (int k = 0; k < n; ++k) {
        double u = estrai() * somma;
        int s = 0;
        while (s < N_SISTEMI - 1 && u >= d_.pesi[static_cast<std::size_t>(s)]) u -= d_.pesi[static_cast<std::size_t>(s++)];
        colpisci(static_cast<Sistema>(s), a);
    }
}

double SistemiAereo::hash01(int a, int b, int c) const {
    std::uint64_t z = (seme_ * 0x9E3779B97F4A7C15ull) ^ (static_cast<std::uint64_t>(a + 1) * 0xC2B2AE3D27D4EB4Full) ^ (static_cast<std::uint64_t>(b + 1) * 0x165667B19E3779F9ull) ^ (static_cast<std::uint64_t>(c + 1) * 0x27D4EB2F165667C5ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return std::clamp(static_cast<double>(z >> 11) * 0x1.0p-53, 1e-12, 1.0 - 1e-12);
}

void SistemiAereo::ingerisci(int i) {
    Motore& m = motori_[i];
    toccati_ = true;
    if (!d_.stadi) return;
    m.compressore = true;
    m.danneggiato = true;
    messaggi_.push_back("MOTORE " + std::to_string(i + 1) + ": HA INGOIATO QUALCOSA");
}

double SistemiAereo::vibrazione_motori_g() const {
    double v = 0.0;
    for (const Motore& m : motori_) {
        if (m.olio_basso_s > d_.olio_basso_s) v = std::max(v, 0.02 + 0.08 * std::min(m.h_grippo, 1.0));
        if (m.pompaggio_s > 0.0) v = std::max(v, 0.12);
    }
    return v;
}

double SistemiAereo::dx_baricentro() const {
    // I bracci dei serbatoi, dal baricentro: STIMA dal dossier 09 §5.3. Finché si consuma in proporzione resta zero
    if (!toccati_) return 0.0;
    static constexpr double BRACCIO[5] = {4.0, 1.5, -0.5, -4.0, -1.0};
    double kg = 0.0, mom = 0.0, nominale = 0.0;
    for (int i = 0; i < 5; ++i) kg += serbatoi_[i];
    if (kg <= 0.0) return 0.0;
    for (int i = 0; i < 5; ++i) mom += serbatoi_[i] * BRACCIO[i], nominale += CAPACITA[i] / 9300.0 * kg * BRACCIO[i];
    return (mom - nominale) / 21650.0;
}

void SistemiAereo::colpisci(Sistema s, Aereo& a) {
    toccati_ = true;
    ++colpi_;
    a.aggiungi_resistenza(d_.cd_per_colpo);
    switch (s) {
        case Sistema::motore1:
        case Sistema::motore2: {
            const int i = s == Sistema::motore1 ? 0 : 1;
            Motore& m = motori_[i];
            const std::string nome = "MOTORE " + std::to_string(i + 1);
            if (d_.stadi) {
                // Che cosa ha preso: dove è passata la scheggia. Un'estrazione per colpo, per motore
                const double u = hash01(i, 10, colpi_motore_[i]++);
                if (u < d_.p_grippa) {
                    a.motore_grippa(i);
                    m.riaccensione_s = -1.0;
                    m.danneggiato = true;
                    messaggi_.push_back("SCHEGGE: " + nome + " DISTRUTTO");
                } else if (u < d_.p_grippa + d_.p_olio) {
                    m.perdita_olio = std::max(m.perdita_olio, 1.0 / d_.olio_svuota_s * (0.5 + 1.5 * hash01(i, 11, colpi_motore_[i])));
                    m.danneggiato = true;
                    messaggi_.push_back("SCHEGGE: " + nome + ", PERDE OLIO");
                } else if (u < d_.p_grippa + d_.p_olio + d_.p_compressore) {
                    m.compressore = true;
                    m.danneggiato = true;
                    a.motore_limite(i, d_.n2_danneggiato);
                    messaggi_.push_back("SCHEGGE: " + nome + ", COMPRESSORE COLPITO");
                } else {
                    messaggi_.push_back("SCHEGGE: " + nome + ", DI STRISCIO");
                }
                if (!m.fuoco && !m.bruciato && hash01(i, 12, colpi_motore_[i]) < d_.p_fuoco) incendia(i);
                break;
            }
            if (m.danneggiato) {
                // il secondo colpo lo ferma
                a.motore_grippa(i);
                m.riaccensione_s = -1.0;
                messaggi_.push_back("SCHEGGE: " + nome + " GRIPPATO");
            } else {
                m.danneggiato = true;
                a.motore_limite(i, d_.n2_danneggiato);
                messaggi_.push_back("SCHEGGE: " + nome + " DANNEGGIATO");
            }
            if (!m.fuoco && !m.bruciato && estrai() < d_.p_fuoco) incendia(i);
            break;
        }
        case Sistema::idraulica1:
        case Sistema::idraulica2: {
            const int i = s == Sistema::idraulica1 ? 0 : 1;
            if (perdita_idr_[i] <= 0.0) perdita_idr_[i] = 1.0 / d_.perdita_idraulica_s;
            messaggi_.push_back("SCHEGGE: IDRAULICA " + std::to_string(i + 1) + " PERDE");
            break;
        }
        case Sistema::carburante: {
            // uno a caso fra quelli che hanno ancora qualcosa
            int scelto = static_cast<int>(estrai() * 5.0);
            for (int k = 0; k < 5 && (serbatoi_[scelto] <= 0.0 || isolato_[scelto]); ++k) scelto = (scelto + 1) % 5;
            if (d_.stadi) {
                const int n = colpi_serb_++;
                const double pieno = serbatoi_[scelto] / CAPACITA[scelto];
                const double foro = d_.perdita_serbatoio_kg_s * (0.4 + 2.0 * hash01(scelto, 20, n));
                // l'ariete idraulico: un serbatoio pieno scoppia più di uno vuoto. Uno vuoto ha i vapori
                const bool ariete = pieno > 0.5 && hash01(scelto, 21, n) < d_.p_ariete;
                if (ariete) {
                    if (!isolato_[scelto]) perdita_[scelto] += foro * d_.ariete_fattore;
                    messaggi_.push_back(std::string("SCHEGGE: SERBATOIO ") + NOME_SERBATOIO[scelto] + ": ARIETE, SQUARCIATO");
                    // il carburante finisce nelle prese che gli stanno accanto
                    if ((scelto == 1 || scelto == 2) && hash01(scelto, 22, n) < d_.p_ingestione) ingerisci(n % 2);
                } else {
                    if (!isolato_[scelto]) perdita_[scelto] += foro;
                    messaggi_.push_back(std::string("SCHEGGE: SERBATOIO ") + NOME_SERBATOIO[scelto] + " FORATO");
                    // i fori piccoli si richiudono: gomma autosigillante. Non ci sono dati sui tempi: STIMA
                    if (foro < d_.perdita_serbatoio_kg_s * 1.2 && hash01(scelto, 23, n) < d_.p_sigilla) sigilla_s_[scelto] = d_.sigilla_s;
                }
                const double p_fuoco = d_.p_fuoco_serbatoio * (pieno < 0.25 ? 2.0 : 1.0);   // nel vuoto i vapori
                if (fuoco_serbatoio_ < 0 && hash01(scelto, 24, n) < p_fuoco) {
                    fuoco_serbatoio_ = scelto;
                    fuoco_serbatoio_s_ = 0.0;
                    messaggi_.push_back(std::string("FUOCO AL SERBATOIO ") + NOME_SERBATOIO[scelto]);
                }
                break;
            }
            if (!isolato_[scelto]) perdita_[scelto] += d_.perdita_serbatoio_kg_s;
            messaggi_.push_back(std::string("SCHEGGE: SERBATOIO ") + NOME_SERBATOIO[scelto] + " FORATO");
            break;
        }
        case Sistema::rivestimento:
            sigma_ = std::min(sigma_ * d_.moltiplica_sigma, d_.sigma_massima);
            messaggi_.push_back("SCHEGGE: RIVESTIMENTO, FIRMA ×" + std::to_string(static_cast<int>(sigma_)));
            break;
        case Sistema::torretta:
            torretta_guasta_ = true;
            messaggi_.push_back("SCHEGGE: TORRETTA GUASTA");
            break;
        case Sistema::baia:
            baia_bloccata_ = true;
            messaggi_.push_back("SCHEGGE: BAIA BLOCCATA APERTA");
            break;
    }
}

void SistemiAereo::incendia(int i) {
    toccati_ = true;
    motori_[i].fuoco = true;
    motori_[i].fuoco_s = 0.0;
    messaggi_.push_back("FUOCO AL MOTORE " + std::to_string(i + 1));
}

void SistemiAereo::fora_idraulica(int i) { perdita_idr_[i] = std::max(perdita_idr_[i], 1.0 / d_.perdita_idraulica_s); }

void SistemiAereo::fuoco_a_idraulica(int i) {
    Motore& m = motori_[i];
    if (m.idraulica_colpita) return;
    m.idraulica_colpita = true;
    perdita_idr_[i] = std::max(perdita_idr_[i], 1.0 / d_.perdita_idraulica_s);
    messaggi_.push_back("IL FUOCO HA RAGGIUNTO L'IDRAULICA " + std::to_string(i + 1));
}

bool SistemiAereo::passo(Aereo& a, double dt) {
    // il carburante: quel che i motori hanno bruciato, in proporzione fra i serbatoi aperti; poi i fori
    double aperti = 0.0;
    for (int i = 0; i < 5; ++i)
        if (!isolato_[i]) aperti += serbatoi_[i];
    const double bruciato = aperti - a.carburante();
    if (riempimento_090_ && bruciato < -RIEMPIMENTO_MINIMO_KG) {
        // 0.90: il carburante è salito senza passare da `rifornisci`. Si riempie alla stessa frazione, col tetto; quel che non entra non c'è.
        // Sotto il grammo è l'arrotondamento del serbatoio di baia che rimette quel che si è bruciato: lì resta il conto di sempre
        const double entrato = riempi(-bruciato);
        if (-bruciato > entrato) a.perdi_carburante(-bruciato - entrato);
    } else if (sequenza_manuale_ && bruciato > 0.0) {
        // MAN: un serbatoio alla volta, nell'ordine
        double resta = bruciato;
        for (int i = 0; i < 5 && resta > 0.0; ++i)
            if (!isolato_[i]) {
                const double kg = std::min(serbatoi_[i], resta);
                serbatoi_[i] -= kg, resta -= kg;
            }
    } else if (bruciato != 0.0 && aperti > 0.0)
        for (int i = 0; i < 5; ++i)
            if (!isolato_[i]) serbatoi_[i] = std::max(0.0, serbatoi_[i] - bruciato * serbatoi_[i] / aperti);
    for (int i = 0; i < 5; ++i)
        if (perdita_[i] > 0.0 && !isolato_[i] && serbatoi_[i] > 0.0) {
            const double kg = std::min(serbatoi_[i], perdita_[i] * dt);
            serbatoi_[i] -= kg;
            a.perdi_carburante(kg);
        }
    // l'idraulica: chi perde cala fino a secco; e la pompa è sul suo motore: grippato, niente pressione
    for (int i = 0; i < 2; ++i) livello_[i] = std::max(0.0, livello_[i] - perdita_idr_[i] * dt);
    if (toccati_) {
        int attivi = 0;
        for (int i = 0; i < 2; ++i) attivi += idraulica_bar(i, a) > 0.0 ? 1 : 0;
        if (attivi != a.impianti_idraulici()) {
            a.impianti_idraulici(attivi);
            if (attivi == 1) messaggi_.push_back("UN SOLO IMPIANTO IDRAULICO");
            if (attivi == 0) messaggi_.push_back("IDRAULICA PERSA: COMANDI BLOCCATI");
        }
    }
    bool esploso = false;
    if (d_.stadi && toccati_) {
        // i fori che si richiudono
        for (int i = 0; i < 5; ++i)
            if (sigilla_s_[i] > 0.0 && (sigilla_s_[i] -= dt) <= 0.0) {
                perdita_[i] = 0.0;
                messaggi_.push_back(std::string("SERBATOIO ") + NOME_SERBATOIO[i] + ": SI È RICHIUSO");
            }
        // il fuoco nel serbatoio: finché c'è carburante brucia, e nei vapori scoppia
        if (fuoco_serbatoio_ >= 0) {
            fuoco_serbatoio_s_ += dt * (serbatoi_[fuoco_serbatoio_] < CAPACITA[fuoco_serbatoio_] * 0.25 ? 2.0 : 1.0);
            if (serbatoi_[fuoco_serbatoio_] <= 0.0) {
                fuoco_serbatoio_ = -1;
                messaggi_.push_back("IL FUOCO AL SERBATOIO SI È SPENTO: NON C'È PIÙ NIENTE");
            } else if (fuoco_serbatoio_s_ >= d_.serbatoio_esplode_s) {
                messaggi_.push_back("IL SERBATOIO È ESPLOSO");
                esploso = true;
                if (una_volta_) fuoco_serbatoio_ = -1;
            }
        }
        for (int i = 0; i < 2; ++i) {
            Motore& m = motori_[i];
            // l'olio: si vuota; bassa pressione; a g negativi manca comunque
            if (m.perdita_olio > 0.0 && m.olio > 0.0) {
                const double prima = m.olio;
                m.olio = std::max(0.0, m.olio - m.perdita_olio * dt);
                if (prima >= 0.25 && m.olio < 0.25) messaggi_.push_back("MOTORE " + std::to_string(i + 1) + ": OLIO, BASSA PRESSIONE");
            }
            const bool a_secco = m.olio < 0.25 || a.nz() < 0.0;
            m.olio_basso_s = a_secco ? m.olio_basso_s + dt : std::max(0.0, m.olio_basso_s - dt);
            const double tiene = a.nz() < 0.0 && m.olio >= 0.25 ? d_.olio_basso_s / 3.0 : d_.olio_basso_s;
            if (m.olio_basso_s > tiene && a.motore_acceso(i) && !a.motore_grippato(i)) {
                const double giri = std::clamp(a.giri(i), 0.2, 1.0);
                m.h_grippo += d_.grippa_h_s * giri * giri * dt;
                if (m.h_grippo >= -std::log(m.u_grippo)) {
                    a.motore_grippa(i);
                    m.riaccensione_s = -1.0;
                    messaggi_.push_back("MOTORE " + std::to_string(i + 1) + ": I CUSCINETTI HANNO CEDUTO, GRIPPATO");
                }
            }
            // il compressore colpito: pompaggi, più spesso ad alta incidenza e a giri pieni
            if (m.pompaggio_s > 0.0) m.pompaggio_s -= dt;
            if (m.compressore && a.motore_acceso(i)) {
                const double stress = std::clamp(a.giri(i), 0.0, 1.0) * (1.0 + std::max(a.alfa(), 0.0) / 10.0);
                m.h_pompaggio += d_.pompaggio_h_s * stress * dt;
                if (m.h_pompaggio >= -std::log(hash01(i, 30, m.pompaggi))) {
                    m.h_pompaggio = 0.0;
                    ++m.pompaggi;
                    m.pompaggio_s = 1.5;
                    a.motore_pompaggio(i, 1.5);
                    messaggi_.push_back("MOTORE " + std::to_string(i + 1) + ": POMPAGGIO");
                    // al terzo o quarto si spegne
                    if (m.pompaggi >= 3 && hash01(i, 31, m.pompaggi) < 0.4) {
                        a.motore_acceso(i, false);
                        messaggi_.push_back("MOTORE " + std::to_string(i + 1) + " SPENTO DAL POMPAGGIO");
                    }
                }
            }
        }
    }
    for (int i = 0; i < 2; ++i) {
        Motore& m = motori_[i];
        if (m.fuoco) {
            m.fuoco_s += dt;
            if (m.fuoco_s >= d_.fuoco_idraulica_s) fuoco_a_idraulica(i);
            if (m.fuoco_s >= d_.fuoco_esplosione_s) {
                messaggi_.push_back("IL MOTORE " + std::to_string(i + 1) + " È ESPLOSO");
                esploso = true;
                if (una_volta_) {
                    m.fuoco = false, m.bruciato = m.danneggiato = true;
                    a.motore_acceso(i, false);
                }
            }
        }
        if (m.riaccensione_s >= 0.0 && (m.riaccensione_s -= dt) < 0.0) {
            const std::string nome = "MOTORE " + std::to_string(i + 1);
            const double v = a.velocita();
            const bool possibile = v >= d_.riaccensione_v_min && a.stato().z <= d_.riaccensione_quota_max && a.carburante() > 0.0 && !m.fuoco;
            if (possibile && estrai() < d_.p_riaccensione) {
                a.motore_acceso(i, true);
                messaggi_.push_back(nome + " RIACCESO");
            } else {
                messaggi_.push_back(nome + ": RIACCENSIONE FALLITA");
            }
        }
    }
    return esploso;
}

void SistemiAereo::interruttore_motore(int i, Aereo& a) {
    toccati_ = true;
    Motore& m = motori_[i];
    const std::string nome = "MOTORE " + std::to_string(i + 1);
    if (a.motore_acceso(i)) {
        a.motore_acceso(i, false);
        messaggi_.push_back(nome + " SPENTO");
        return;
    }
    if (m.riaccensione_s >= 0.0) return;
    if (a.motore_grippato(i) || m.bruciato) {
        messaggi_.push_back(nome + ": NON SI RIACCENDE");
    } else if (m.fuoco) {
        messaggi_.push_back(nome + ": NON CON IL FUOCO");
    } else if (a.velocita() < d_.riaccensione_v_min || a.stato().z > d_.riaccensione_quota_max) {
        messaggi_.push_back(nome + ": TROPPO LENTI O TROPPO ALTI");
    } else {
        m.riaccensione_s = d_.riaccensione_s;
        messaggi_.push_back(nome + ": RIACCENSIONE IN CORSO");
    }
}

void SistemiAereo::scarica_estintore(int i, const Aereo& a) {
    toccati_ = true;
    Motore& m = motori_[i];
    if (!m.estintore) return;
    m.estintore = false;
    const std::string nome = "MOTORE " + std::to_string(i + 1);
    if (!m.fuoco) {
        messaggi_.push_back("ESTINTORE SCARICATO SUL " + nome);
        return;
    }
    // con il motore acceso che continua a bruciare carburante, una scarica di solito non basta: prima si spegne
    const double p = a.motore_acceso(i) ? d_.p_estinto_acceso : d_.p_estinto_spento;
    if (estrai() < p) {
        m.fuoco = false;
        m.bruciato = true;
        messaggi_.push_back("FUOCO SPENTO SUL " + nome);
    } else {
        messaggi_.push_back("ESTINTORE SCARICO, IL " + nome + " BRUCIA ANCORA");
    }
}

void SistemiAereo::sequenza_manuale(bool m) {
    if (m == sequenza_manuale_) return;
    toccati_ = toccati_ || m;   // da qui il baricentro si muove
    sequenza_manuale_ = m;
    messaggi_.push_back(m ? "SEQUENZA DEI SERBATOI: MANUALE, UNO ALLA VOLTA" : "SEQUENZA DEI SERBATOI: AUTOMATICA");
}

void SistemiAereo::pompa(int i, Aereo& a) {
    if (i < 0 || i >= 4) return;
    toccati_ = true;
    pompa_spenta_[i] = !pompa_spenta_[i];
    if (pompa_spenta_[i] && !isolato_[i]) {
        isolato_[i] = true;
        a.chiudi_carburante(serbatoi_[i]);
    } else if (!pompa_spenta_[i] && isolato_[i] && perdita_[i] <= 0.0) {   // chi perde resta chiuso: la pompa non lo riapre
        isolato_[i] = false;
        a.apri_carburante(serbatoi_[i]);
    }
    messaggi_.push_back("POMPA " + std::string(NOME_SERBATOIO[i]) + (pompa_spenta_[i] ? " SPENTA" : " ACCESA"));
}

void SistemiAereo::isola_serbatoi(Aereo& a) {
    toccati_ = true;
    for (int i = 0; i < 5; ++i)
        if (perdita_[i] > 0.0 && !isolato_[i]) {
            isolato_[i] = true;
            a.chiudi_carburante(serbatoi_[i]);   // resta dentro e pesa, ma non arriva più ai motori
            messaggi_.push_back(std::string("SERBATOIO ") + NOME_SERBATOIO[i] + " ISOLATO");
        }
}

double SistemiAereo::idraulica_bar(int i, const Aereo& a) const {
    if (livello_[i] <= 0.0 || a.motore_grippato(i)) return 0.0;
    return BAR;
}

double SistemiAereo::perdita_kg_s() const {
    double kg = 0.0;
    for (int i = 0; i < 5; ++i)
        if (perdita_[i] > 0.0 && !isolato_[i] && serbatoi_[i] > 0.0) kg += perdita_[i];
    return kg;
}

std::string SistemiAereo::ekran(const Aereo& a) const {
    for (int i = 0; i < 2; ++i)
        if (motori_[i].fuoco) return "FUOCO MOTORE " + std::to_string(i + 1);
    if (a.impianti_idraulici() == 0) return "IDRAULICA PERSA";
    for (int i = 0; i < 2; ++i)
        if (!a.motore_acceso(i)) return "MOTORE " + std::to_string(i + 1) + " SPENTO";
    if (a.impianti_idraulici() == 1) return "UN IMPIANTO IDRAULICO";
    if (perdita_idr_[0] > 0.0 && livello_[0] > 0.0) return "PERDITA IDRAULICA 1";
    if (perdita_idr_[1] > 0.0 && livello_[1] > 0.0) return "PERDITA IDRAULICA 2";
    if (c_e_perdita()) return "PERDITA DI CARBURANTE";
    for (int i = 0; i < 2; ++i)
        if (motori_[i].danneggiato) return "MOTORE " + std::to_string(i + 1) + " DANNEGGIATO";
    if (baia_bloccata_) return "BAIA BLOCCATA APERTA";
    if (torretta_guasta_) return "TORRETTA GUASTA";
    if (sigma_ > 1.0) return "RIVESTIMENTO DANNEGGIATO";
    return "";
}

bool SistemiAereo::grave(const Aereo& a) const {
    return fuoco() || a.impianti_idraulici() == 0 || (!a.motore_acceso(0) && !a.motore_acceso(1));
}

bool SistemiAereo::attenzione(const Aereo& a) const { return !ekran(a).empty(); }

std::vector<std::string> SistemiAereo::messaggi() {
    std::vector<std::string> m;
    m.swap(messaggi_);
    return m;
}

std::uint64_t SistemiAereo::impronta() const {
    if (!toccati_) return 0;
    std::uint64_t h = 1469598103934665603ull ^ contatore_;
    const auto mescola = [&h](double v) { h = (h ^ std::bit_cast<std::uint64_t>(v)) * 1099511628211ull; };
    for (const Motore& m : motori_) {
        mescola(m.fuoco_s);
        mescola(m.riaccensione_s);
        mescola((m.fuoco ? 1.0 : 0.0) + (m.danneggiato ? 2.0 : 0.0) + (m.bruciato ? 4.0 : 0.0) + (m.estintore ? 8.0 : 0.0));
    }
    for (const double v : livello_) mescola(v);
    for (const double v : serbatoi_) mescola(v);
    mescola(sigma_ * sigma_residua_);
    mescola((torretta_guasta_ ? 1.0 : 0.0) + (baia_bloccata_ ? 2.0 : 0.0));
    return h;
}

}  // namespace prizrak
