// Il radar aria-aria nel volo (nodo 80, regola radar_080; docs/08_progetto_puntamento_e_cannone.md §3.1–§3.6, §4.4, §5, §6.1, §7 e la riga 80 del
// §8). Sul modello dell'N010 per tutto il periodo: anacronismo dichiarato (app/radar_bordo.*, data/radar/prizrak_radar.toml).
// Il comando PUL della console destra: spento, ГОТ (caldo e zitto: emette solo per un aggancio chiesto da IRST, casco o ОПТ), ИЗЛ (cerca ed emette).
// Parte spento. Modo (ОБЗ, СНП), settore e barre dalla pagina ВОЗД. (MEN, fino al menu del radar, che mostra il quadro distanza–azimut); il
// settore si sposta col centro della finestra di ricerca, lo stesso dell'IRST. AGGANCIO: prima il sensore zitto; se l'IRST non vede o è spento, il
// radar. РНП su un bersaglio solo, АТК con l'armamento inserito e il cannone su ВОЗД.; memoria e perdita. I passaggi: IRST → radar (0,5 s, da lì
// si emette), radar → IRST (0,75 s, e il PUL torna su ГОТ), casco → radar. Verso terra niente: il radar non ha modi aria-superficie.
// In questo nodo scopre, insegue, aggancia, misura e dà la distanza al cannone (Р): nessun missile, nessuna zona di lancio (nodo 81).
// Emette: gli ascoltatori della difesa lo sentono (DifesaAerea::radar_bordo), e gli avvisatori degli aerei dei nostri; chi è agganciato lo «sa»
// (agganciati_dal_radar: il gancio per gli RWR del nodo 82). È un apparato: vuole la corrente dei generatori, si guasta, le schegge lo prendono.
// Il disegno non tocca lo stato; le estrazioni vengono dal seme della sortita con un contatore.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr int NUMERO_RADAR = 5000;   // da qui in su (e sotto 10000) le tracce del radar

std::string segno2(double v) {
    const int n = static_cast<int>(std::lround(v));
    char b[8];
    std::snprintf(b, sizeof b, "%+03d", std::clamp(n, -99, 99));
    return b;
}
// fra 0 e 1, dal seme della sortita e da un contatore
double estrai(std::uint64_t seme, std::uint64_t k) {
    std::uint64_t z = (seme ^ 0x0800BADull) + k * 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return static_cast<double>((z ^ (z >> 31)) >> 11) / 9007199254740992.0;
}
}  // namespace

int VoloProva::pul() const { return radar_c_e() ? std::clamp(pannello("pul", 0), 0, 2) : 0; }

bool VoloProva::radar_bordo_ridotto() const { return pannello("pot_rid") != 0; }

bool VoloProva::radar_usabile() const {
    return pul() > 0 && radar_bordo_.caldo() && avionica_.bus() && rb_salute_ != SaluteRadar::fuori_uso && !aereo_.a_terra();
}

bool VoloProva::radar_atk() const {
    const TracciaBordo* a = radar_c_e() ? radar_bordo_.agganciata() : nullptr;
    return a && a->stato == StatoTraccia::agganciato && armamento_ && aria_ && arma_scelta().cannone;
}

bool VoloProva::iff_pericolo() const { return regole_.radar_080 && pannello("iff_pericolo", 0) != 0 && iff_acceso(); }

ComandoRadar VoloProva::comando_radar() const {
    ComandoRadar k;
    // a terra il radar si scalda ma non cerca (PROPOSTA DI GIOCO: l'interblocco del carrello): ИЗЛ vale ГОТ
    k.leva = aereo_.a_terra() ? std::min(pul(), 1) : pul();
    k.alimentato = avionica_.bus() && rb_salute_ != SaluteRadar::fuori_uso;
    k.degradato = rb_salute_ == SaluteRadar::a_tratti;
    k.modo = rb_modo_;
    k.settore = rb_settore_, k.barre = rb_barre_;
    k.centro_az = irst_centro_az_, k.centro_el = irst_centro_el_;
    k.ridotta = radar_bordo_ridotto();
    k.vs = modo_vicino_ == ModoVicino::vs && !irst_acceso();   // ВС col radar solo se l'IRST è spento: prima il sensore zitto
    k.stabilizzato = regole_.aria_aria_081;                    // 0.81 (D45): la scansione riferita all'orizzonte
    return k;
}

void VoloProva::comando_pul() {
    if (!radar_c_e()) {
        non_collegato("PUL");
        return;
    }
    int& v = posizioni_["pul"];
    v = (v + 1) % 3;
    if (v == 0) annota("PUL: RADAR SPENTO");
    else if (v == 1) annota(radar_bordo_.caldo() ? "PUL: ГОТ, RADAR CALDO E ZITTO" : "PUL: ГОТ, IL RADAR SI SCALDA, " + numero(dati_rb_.riscaldamento_s, 0) + " S");
    else annota(aereo_.a_terra() ? "PUL: ИЗЛ, A TERRA NON EMETTE" : radar_bordo_.caldo() ? "PUL: ИЗЛ, IL RADAR CERCA ED EMETTE" : "PUL: ИЗЛ, EMETTERÀ APPENA CALDO");
}

void VoloProva::comando_iff_pericolo() {
    // Il segnale «pericolo» del Parol' (02 §6.2): il risponditore dice a chi interroga dei nostri che l'aereo è in emergenza. Risponde, quindi emette
    // verso chi interroga; a est sapranno che c'era un aereo. Che valga con qualunque codice è PROPOSTA DI GIOCO
    const bool su = pannello("iff_pericolo", 0) != 0;
    if (!su) annota("IFF: PERICOLO TOLTO");
    else if (!iff_acceso()) annota("IFF: PERICOLO INSERITO, MA L'IFF È SPENTO");
    else annota("IFF: PERICOLO, RISPONDE COME AEREO IN EMERGENZA");
}

void VoloProva::radar_colpi(int quanti) {
    // una scheggia nel muso: con la sua estrazione, che non tocca quelle degli altri apparati. Sano → a tratti → fuori uso
    for (int i = 0; i < quanti; ++i) {
        if (estrai(seme_sortita_, ++rb_schegge_) >= dati_rb_.p_scheggia || rb_salute_ == SaluteRadar::fuori_uso) continue;
        rb_salute_ = rb_salute_ == SaluteRadar::sano ? SaluteRadar::a_tratti : SaluteRadar::fuori_uso;
        annota(rb_salute_ == SaluteRadar::a_tratti ? "RADAR COLPITO: A TRATTI" : "RADAR COLPITO: FUORI USO");
    }
}

void VoloProva::passo_radar_bordo(double dt) {
    if (!radar_c_e()) return;
    const auto& s = aereo_.stato();
    const PosaIrst p = posa_irst();
    auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    vel[0] += aereo_.vento()[0], vel[1] += aereo_.vento()[1];
    rb_bersagli_.clear();
    for (std::size_t i = 0; i < sorgenti_ir_.size(); ++i) {
        const SorgenteIR& q = sorgenti_ir_[i];
        rb_bersagli_.push_back({q.id, q.x, q.y, q.z, q.vx, q.vy, q.vz, i < sorgenti_sigma_.size() ? sorgenti_sigma_[i] : 5.0});
    }
    const ComandoRadar k = comando_radar();
    radar_bordo_.passo(dt, p, vel, k, rb_bersagli_, ambiente_irst());
    switch (radar_bordo_.esito()) {
        case EsitoRadar::agganciato:
            annota("RADAR: AGGANCIATO · РНП");
            if (const TracciaBordo* t = radar_bordo_.agganciata()) aria_scelta_ = t->numero;
            rb_classe_s_ = 0.0;
            break;
        case EsitoRadar::nessun_bersaglio: annota("RADAR: NESSUN BERSAGLIO LÌ"); break;
        case EsitoRadar::perso:
            annota("RADAR: AGGANCIO PERSO");
            voce_.chiedi(Frase::aggancio_perso, tempo());
            break;
        case EsitoRadar::niente: break;
    }
    // il passaggio radar → IRST: quando l'IRST lo ha preso il radar lo lascia e tace (il PUL torna su ГОТ). Se l'IRST non lo vede, resta il radar
    if (rb_passa_a_irst_s_ >= 0.0) {
        rb_passa_a_irst_s_ += dt;
        if (irst_.agganciata()) {
            radar_bordo_.lascia();
            posizioni_["pul"] = 1;
            rb_passa_a_irst_s_ = -1.0;
            annota("RADAR → IRST: IL RADAR TACE");
        } else if (rb_passa_a_irst_s_ > dati_rb_.a_irst_s + 0.5) {
            rb_passa_a_irst_s_ = -1.0;
            annota("RADAR → IRST: L'IRST NON LO VEDE");
        }
    }
    const TracciaBordo* agg = radar_bordo_.agganciata();
    // la classe dal radar (PROPOSTA DI GIOCO): agganciato da un poco, dall'eco e dalla velocità. Mai il tipo
    if (agg && agg->stato == StatoTraccia::agganciato) {
        if ((rb_classe_s_ += dt) >= dati_rb_.classe_s && note_aria_[agg->numero].classe.empty())
            for (const SorgenteIR& q : sorgenti_ir_)
                if (q.id == agg->vero) note_aria_[agg->numero].classe = firme_ir_.classi[static_cast<std::size_t>(q.classe)].filtro;
    }
    // l'emissione: quanto, e su chi
    const bool emette = radar_bordo_.emette();
    if (emette) {
        rb_emesso_s_ += dt;
        if (!rb_emetteva_) {
            annota(std::string("RADAR: EMETTE") + (k.ridotta ? " · POTENZA RIDOTTA" : ""));
            voce_.chiedi(Frase::radar_emette, tempo());
        }
        if (agg) rb_aggancio_s_ += dt, rb_agganciati_[agg->vero] += dt;
        // gli avvisatori degli aerei dei nostri, una volta al secondo: la formula a una via degli ascoltatori (06 §6.1), con la soglia dell'SPO-15
        if (passi_ % 60 == 0 && dati_rb_.eq.f_ghz >= spo_amici_.f_min_ghz && dati_rb_.eq.f_ghz <= spo_amici_.f_max_ghz) {
            const double lambda = 0.299792458 / dati_rb_.eq.f_ghz;
            const double eirp = 10.0 * std::log10(dati_rb_.eq.potenza_picco_kw * 1.0e6 * (k.ridotta ? dati_rb_.potenza_ridotta : 1.0)) - dati_rb_.perdite_db;
            for (std::size_t i = 0; i < sorgenti_ir_.size() && i < sorgenti_beryoza_.size(); ++i) {
                if (!sorgenti_beryoza_[i]) continue;
                const SorgenteIR& q = sorgenti_ir_[i];
                const double r = std::max(std::sqrt((q.x - s.x) * (q.x - s.x) + (q.y - s.y) * (q.y - s.y) + (q.z - s.z) * (q.z - s.z)), 1.0);
                const double pr = eirp + radar_bordo_.guadagno_verso(p, q.x, q.y, q.z) + spo_amici_.guadagno_dbi - spo_amici_.perdite_db - 20.0 * std::log10(4.0 * std::numbers::pi * r / lambda);
                if (pr >= spo_amici_.sensibilita_dbm && Radar::linea_di_vista(terreno_, s.x, s.y, s.z, q.x, q.y, q.z)) rb_beryoza_[q.id] += 1.0;
            }
        }
        // il guasto: per ogni minuto d'emissione, una probabilità dal tempo medio fra i guasti
        if (regole_.guasti_avionica && (rb_minuto_s_ += dt) >= 60.0) {
            rb_minuto_s_ -= 60.0;
            if (rb_salute_ != SaluteRadar::fuori_uso && dati_rb_.mtbf_h > 0.0 && estrai(seme_sortita_ ^ 0x6A57ull, ++rb_minuti_) < 1.0 / (dati_rb_.mtbf_h * 60.0)) {
                rb_salute_ = rb_salute_ == SaluteRadar::sano ? SaluteRadar::a_tratti : SaluteRadar::fuori_uso;
                annota(rb_salute_ == SaluteRadar::a_tratti ? "RADAR: GUASTO, A TRATTI" : "RADAR: GUASTO, FUORI USO");
            }
        }
    }
    rb_emetteva_ = emette;
}

bool VoloProva::comando_aggancio_radar() {
    // AGGANCIO in ATT-VOZ col radar (08 §3.5, §5.1): chi tiene lascia; la traccia del radar sotto il cursore va al radar; altrimenti prima il sensore
    // zitto (l'IRST, se è acceso), e se quello non vede passa al radar; con l'IRST spento il cerchio di ОПТ e l'anello del casco vanno al radar
    if (!radar_c_e()) return false;
    if (radar_bordo_.agganciata() || radar_bordo_.in_aggancio()) {
        radar_bordo_.lascia();
        rb_dopo_irst_ = {};
        rb_passa_a_irst_s_ = -1.0;
        annota("RADAR: AGGANCIO LASCIATO");
        return true;
    }
    if (irst_.agganciata() || irst_.in_aggancio()) return false;
    if (!radar_usabile()) return false;
    const DatiRadarBordo& d = dati_rb_;
    if (modo_vicino_ == ModoVicino::nessuno && voce_cursore_ > NUMERO_RADAR && voce_cursore_ < 10000) {
        if (radar_bordo_.chiedi_aggancio_traccia(voce_cursore_, posa_irst())) aria_scelta_ = voce_cursore_;
        return true;
    }
    const bool irst = irst_acceso();
    switch (modo_vicino_) {
        case ModoVicino::opt: {
            const bool al_cursore = cursore_attivo();
            const double az = al_cursore ? cursore_.az : 0.0, el = al_cursore ? cursore_.el : 0.0;
            if (irst) {
                rb_dopo_irst_ = {true, az, el, d.opt_raggio_deg, d.aggancio_s};
                return false;
            }
            radar_bordo_.chiedi_aggancio(az, el, d.opt_raggio_deg, d.aggancio_s);
            return true;
        }
        case ModoVicino::shlem: {
            if (!vista_di_cabina()) return false;
            const PassaggioSensori ps = passaggio(Sorgente::casco, Sorgente::radar, Genere::aria, true, true);
            if (irst) {
                rb_dopo_irst_ = {true, anello_.az, anello_.el, dati_irst_.anello_raggio_deg, d.da_casco_s};
                return false;
            }
            if (ps.possibile) radar_bordo_.chiedi_aggancio(anello_.az, anello_.el, dati_irst_.anello_raggio_deg, d.da_casco_s);
            return true;
        }
        case ModoVicino::vs:
            if (irst) return false;
            annota(pul() == 2 ? "ВС: IL RADAR AGGANCIA DA SOLO NELLA FASCIA" : "ВС: COL RADAR SERVE ИЗЛ");
            return true;
        default: return false;
    }
}

void VoloProva::comando_passaggio_sensori() {
    // PAS (08 §3.5): dal radar all'IRST per smettere di emettere, dall'IRST al radar per avere la distanza lontano. Solo fra sensori d'aria:
    // verso terra il radar non passa niente
    if (!radar_c_e()) return;
    const TracciaBordo* r = radar_bordo_.agganciata();
    const TracciaIrst* i = irst_.agganciata();
    const auto dal_mondo = [this](const std::array<double, 3>& d, double& az, double& el) {
        const auto c = aereo_.verso_corpo(d);
        az = std::atan2(c[1], c[0]) / G, el = std::asin(std::clamp(-c[2], -1.0, 1.0)) / G;
    };
    if (r) {
        const PassaggioSensori ps = passaggio(Sorgente::radar, Sorgente::irst, Genere::aria, true, true);
        if (!irst_acceso()) {
            annota("RADAR → IRST: IRST SPENTO");
            return;
        }
        double az = 0, el = 0;
        dal_mondo(r->dir, az, el);
        irst_.chiedi_aggancio(az, el, 3.0, ps.tempo_s);
        rb_passa_a_irst_s_ = 0.0;
        annota("RADAR → IRST");
    } else if (i) {
        const PassaggioSensori ps = passaggio(Sorgente::irst, Sorgente::radar, Genere::aria, true, true);
        if (!radar_usabile()) {
            annota(pul() == 0 ? "IRST → RADAR: RADAR SPENTO" : "IRST → RADAR: RADAR NON PRONTO");
            return;
        }
        double az = 0, el = 0;
        dal_mondo(i->dir, az, el);
        radar_bordo_.chiedi_aggancio(az, el, dati_rb_.fascio_deg, ps.tempo_s);
        annota("IRST → RADAR: EMETTE");
    } else {
        annota("PASSAGGIO: NESSUN BERSAGLIO AGGANCIATO");
    }
}

void VoloProva::tasto_radar_bordo(int tasto) {
    // il menu del radar della pagina ВОЗД.: MOD il modo, SEC il settore, BAR le barre, PAS il passaggio fra i sensori
    const DatiRadarBordo& d = dati_rb_;
    if (tasto == 5) {
        rb_modo_ = rb_modo_ == ModoRadar::obz ? ModoRadar::snp : ModoRadar::obz;
        annota(rb_modo_ == ModoRadar::obz ? "RADAR: ОБЗ, SCOPERTA" : "RADAR: СНП, FINO A " + std::to_string(d.tracce_max) + " TRACCE");
    }
    if (tasto == 6) rb_settore_ = (rb_settore_ + 1) % static_cast<int>(d.settori.size());
    if (tasto == 7) rb_barre_ = (rb_barre_ + 1) % static_cast<int>(d.barre.size());
    if (tasto == 8) comando_passaggio_sensori();
}

void VoloProva::pagina_quadro_radar() {
    // Il quadro del radar (08 §5.2): distanza in su, azimut di lato, da −90° a +90°. Il settore fra due linee, il fascio in basso, gli echi come
    // punti, le tracce di СНП come quadretti col trattino di chi si avvicina (in giù) o si allontana (in su), l'agganciato pieno. Solo disegno
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    const DatiRadarBordo& d = dati_rb_;
    const RadarBordo& rb = radar_bordo_;
    const TracciaBordo* agg = rb.agganciata();
    const StatoRadar st = rb.stato();
    scrivi(3, 3, std::string("РЛС ") + (agg ? (radar_atk() ? "АТК" : agg->stato == StatoTraccia::memoria ? "ПАМ" : "РНП") : nome_modo_radar(rb_modo_)), 6);
    std::string stato = "SP";
    if (rb_salute_ == SaluteRadar::fuori_uso) stato = "FUORI USO";
    else if (st == StatoRadar::riscalda) stato = "ГОТ " + numero(std::max(d.riscaldamento_s - rb.caldo_s(), 0.0), 0) + " S";
    else if (st == StatoRadar::pronto) stato = "ГОТ";
    else if (rb.emette()) stato = std::string("ИЗЛ") + (radar_bordo_ridotto() ? " 1/3" : "") + (rb_salute_ == SaluteRadar::a_tratti ? " !" : "");
    else if (pul() > 0 && !avionica_.bus()) stato = "SENZA CORR.";
    scrivi(125, 3, stato, rb.emette() ? 7 : 4, Allinea::destra);
    t.linea_orizzontale(3, 124, 12, static_cast<std::uint8_t>(C + 3));
    // la scala: la più piccola che tiene tutto quel che si vede
    double lontano = 0.0;
    for (const TracciaBordo& q : rb.tracce()) lontano = std::max(lontano, q.distanza_m / 1000.0);
    double scala = d.scale_km[2];
    for (int i = 2; i >= 0; --i)
        if (lontano * 1.1 <= d.scale_km[i]) scala = d.scale_km[i];
    const SettoreRadar& se = d.settori[static_cast<std::size_t>(std::clamp(rb_settore_, 0, static_cast<int>(d.settori.size()) - 1))];
    scrivi(3, 14, numero(se.az_deg, 0) + " " + std::to_string(d.quante_barre(rb_barre_)) + "Б A" + segno2(irst_centro_az_) + " E" + segno2(irst_centro_el_), 5);
    scrivi(125, 14, numero(scala, 0) + "KM", 5, Allinea::destra);
    const int x0 = 8, x1 = 120, y0 = 25, y1 = 77, xm = (x0 + x1) / 2;
    const auto col = [&](int g) { return static_cast<std::uint8_t>(C + g); };
    t.cornice(x0, y0, x1 - x0 + 1, y1 - y0 + 1, col(3));
    for (int k = 1; k < 4; ++k) t.pixel(x0 + 1, y1 - (y1 - y0) * k / 4, col(4)), t.pixel(x1 - 1, y1 - (y1 - y0) * k / 4, col(4));
    t.linea_verticale(xm, y1 - 2, y1, col(4));
    const auto ax = [&](double az) { return xm + static_cast<int>(std::lround(std::clamp(az / d.az_max_deg, -1.0, 1.0) * (xm - x0 - 1))); };
    const auto dy = [&](double m) { return y1 - 1 - static_cast<int>(std::lround(std::clamp(m / (scala * 1000.0), 0.0, 1.0) * (y1 - y0 - 2))); };
    const auto f = rb.settore_ora();
    if (st == StatoRadar::scoperta) {
        for (int y = y0 + 2; y < y1; y += 3) t.pixel(ax(f[0]), y, col(4)), t.pixel(ax(f[1]), y, col(4));
        // il fascio: dov'è adesso nella sua corsa
        const int nb = d.quante_barre(rb_barre_);
        const double corsa = rb.fase() * nb;
        const int kb = std::min(static_cast<int>(corsa), nb - 1);
        double q = corsa - kb;
        if (kb % 2 == 1) q = 1.0 - q;
        if (!comando_radar().vs) t.linea_verticale(ax(f[0] + (f[1] - f[0]) * q), y1 - 5, y1 - 1, col(6));
    }
    int tracce = 0;
    for (const TracciaBordo& q : rb.tracce()) {
        const auto c = aereo_.verso_corpo(q.dir);
        if (c[0] <= 0.0) continue;
        const double az = std::atan2(c[1], c[0]) / G;
        const int x = ax(az), y = dy(q.distanza_m - (q.stato == StatoTraccia::agganciato ? 0.0 : q.chiusura_m_s * q.eta_s));
        const int su = q.chiusura_m_s > 0.0 ? 1 : -1;
        if (q.stato == StatoTraccia::cerca) {
            t.rettangolo_pieno(x, y, 2, 2, col(5));
        } else if (q.stato == StatoTraccia::agganciato || (q.numero == (agg ? agg->numero : 0) && (passi_ / 8) % 2 == 0)) {
            t.rettangolo_pieno(x - 2, y - 2, 5, 5, col(7));
            t.linea_verticale(x, std::min(y + su * 3, y + su * 7), std::max(y + su * 3, y + su * 7), col(7));
            ++tracce;
        } else if (q.numero != (agg ? agg->numero : 0)) {
            t.cornice(x - 1, y - 1, 3, 3, col(q.stato == StatoTraccia::memoria ? 4 : 7));
            t.linea_verticale(x, std::min(y + su * 2, y + su * 4), std::max(y + su * 2, y + su * 4), col(q.stato == StatoTraccia::memoria ? 4 : 6));
            ++tracce;
        }
        if (q.numero == aria_scelta_ && q.stato != StatoTraccia::cerca) t.linea_orizzontale(x - 4, x + 4, y - 5, col(6)), t.linea_orizzontale(x - 4, x + 4, y + 5, col(6));
    }
    scrivi(3, 81, "TR " + std::to_string(tracce) + "/" + std::to_string(static_cast<int>(rb.tracce().size())), 5);
    if (agg && agg->stato == StatoTraccia::agganciato) scrivi(125, 81, "D " + numero(agg->distanza_m / 1000.0, 1) + " V" + numero(agg->chiusura_m_s, 0, true), 7, Allinea::destra);
    else if (agg) scrivi(125, 81, "ПАМ " + numero(std::max(d.memoria_s - agg->eta_s, 0.0), 0) + " S", 6, Allinea::destra);
    else scrivi(125, 81, "ИЗЛ " + numero(rb_emesso_s_, 0) + " S", rb.emette() ? 7 : 4, Allinea::destra);
}

void VoloProva::disegna_radar_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) {
    // ATT-VOZ col radar, solo disegno e il minimo (08 §5.1): gli echi come trattini, le tracce di СНП come quadretti aperti, la marca
    // dell'agganciato, la distanza con la lettera Р. Il settore, il modo e l'emissione stanno nella riga di stato del radar.
    // 0.80.1: una marca per sensore. Quella del radar è un quadrato, quella dell'IRST un cerchio: agganciati tutti e due sullo stesso bersaglio
    // si vede il cerchio nel quadrato (fino alla 0.80.0 la marca del radar, uguale all'altra, non si disegnava se c'era quella dell'IRST)
    if (!radar_c_e()) return;
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    const auto proietta = [&](const std::array<double, 3>& d, int& sx, int& sy) {
        const V3 q = cam.in_camera({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    const TracciaBordo* agg = radar_bordo_.agganciata();
    for (const TracciaBordo& q : radar_bordo_.tracce()) {
        if (agg && q.numero == agg->numero) continue;
        int sx = 0, sy = 0;
        if (!proietta(q.dir, sx, sy)) continue;
        if (sx < r.x + 4 || sx >= r.x + r.w - 4 || sy < r.y + 4 || sy >= r.y + r.h - 4) continue;
        if (q.stato == StatoTraccia::cerca) {
            t.linea_orizzontale(sx - 2, sx + 2, sy, verde);
        } else {
            const std::uint8_t c = q.stato == StatoTraccia::memoria ? verde : chiaro;
            t.linea_orizzontale(sx - 3, sx + 3, sy + 3, c);
            t.linea_verticale(sx - 3, sy - 1, sy + 3, c);
            t.linea_verticale(sx + 3, sy - 1, sy + 3, c);
        }
    }
    if (!agg) return;
    if (agg->stato != StatoTraccia::memoria || (passi_ / 8) % 2 == 0) {
        int sx = cx, sy = cy;
        const bool davanti = proietta(agg->dir, sx, sy);
        if (davanti && sx >= r.x + 12 && sx < r.x + r.w - 12 && sy >= r.y + 12 && sy < r.y + r.h - 12) {
            t.cornice(sx - 10, sy - 10, 21, 21, chiaro);
            if (!irst_.agganciata()) t.rettangolo_pieno(sx - 1, sy - 1, 3, 3, chiaro);   // il radar misura
        } else if (irst_.agganciata()) {
            // fuori dal vetro la freccia è già quella dell'IRST
        } else {
            const auto c = aereo_.verso_corpo(agg->dir);
            double fx = c[1], fy = c[2];
            const double n = std::max(std::hypot(fx, fy), 1e-6);
            fx /= n, fy /= n;
            const int x0 = cx + static_cast<int>(std::lround(fx * 26.0)), y0 = cy + static_cast<int>(std::lround(fy * 26.0));
            const int x1 = cx + static_cast<int>(std::lround(fx * 46.0)), y1 = cy + static_cast<int>(std::lround(fy * 46.0));
            t.linea(x0, y0, x1, y1, chiaro);
            t.linea(x1, y1, x1 - static_cast<int>(std::lround(fx * 5.0 - fy * 4.0)), y1 - static_cast<int>(std::lround(fy * 5.0 + fx * 4.0)), chiaro);
            t.linea(x1, y1, x1 - static_cast<int>(std::lround(fx * 5.0 + fy * 4.0)), y1 - static_cast<int>(std::lround(fy * 5.0 - fx * 4.0)), chiaro);
        }
    }
    // la distanza del radar: la prima riga della zona del tiro (con la mira del cannone è già nella sua riga, «Р 905»)
    if (agg->stato == StatoTraccia::agganciato && !(cannone_attivo() && mira_.attiva)) riga_tiro("D " + numero(agg->distanza_m / 1000.0, agg->distanza_m < 10000.0 ? 2 : 1) + " Р", chiaro);
}

}  // namespace prizrak
