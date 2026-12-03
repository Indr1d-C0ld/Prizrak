// Il tempo sull'aereo (nodo 39; dossier 07 §3.5–§3.7 e §4): il vento che sposta, il ghiaccio, la scia, la cella temporalesca. Tutto dipende solo dal tempo del volo e dalla posizione

#include <algorithm>
#include <cmath>
#include <numbers>

#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double W20_CELLA = 23.0;        // «forte» per la MIL-F-8785C (dossier 07 §3.5)
constexpr double DENSITA_GHIACCIO = 917.0;
constexpr double CATTURA = 0.5;           // efficienza di cattura, dossier 07 §3.6
constexpr double SCIOGLIE_MM_S = 0.05;    // STIMA [B]
constexpr double CD_PER_MM = 0.0025, CD_GHIACCIO_MAX = 0.03;   // STIMA [B]: una decina di mm, come un carrello fuori. Effetto sui bordi assorbenti: lacuna del dossier
constexpr double SCIA_M2 = 300000.0;      // 5 km × 60 m: dossier 07 §4.5
constexpr double LUX_SCIA = 0.01;         // senza Luna la scia non si vede: dossier 07 §4.5
}  // namespace

void VoloProva::prepara_tempo() {
    campo_pioggia_.mm_h = meteo_ora_.pioggia_mm_h;
    campo_pioggia_.nuclei.clear();
    modelli_celle_.clear();
    istanze_celle_.clear();
    il_.torri.clear();
    // la pioggia al suolo che si vede è quella del radar meteo: le stesse chiazze, le stesse celle
    if (meteo_ora_.pioggia_mm_h > 0.0 || !meteo_ora_.celle.empty()) il_.pioggia_mm = [this](double x, double y) { return meteo_ora_.pioggia_a(x, y); };
    else il_.pioggia_mm = nullptr;
    const double h = meteo_ora_.tempo_h;
    for (const CellaMeteo& c : meteo_ora_.celle) {
        const double f = c.vive(h);
        if (f <= 0.0) continue;
        const double x = c.x(h), y = c.y(h), r = c.raggio_m * (0.5 + 0.5 * f);
        campo_pioggia_.nuclei.push_back({x, y, r, std::pow(std::pow(10.0, (c.dbz - 20.0 * (1.0 - f)) / 10.0) / 200.0, 1.0 / 1.6)});
        // Il cumulonembo si disegna dalla cella stessa (ResaTerreno::disegna_torri): raggio, base e cima, l'incudine col vento in quota
        Illuminazione::Torre torre;
        torre.x = x, torre.y = y, torre.raggio = r, torre.base = c.base_m, torre.cima = c.cima_m * (0.75 + 0.25 * f), torre.forza = f;
        const auto vq = meteo_ora_.vento_a(c.cima_m);
        const double vn = std::max(std::hypot(vq[0], vq[1]), 0.1);
        torre.vento_x = vq[0] / vn, torre.vento_y = vq[1] / vn;
        il_.torri.push_back(torre);
    }
}

void VoloProva::imposta_meteo(const StatoMeteo& m) {
    meteo_ora_ = m;
    meteo_imposto_ = true;
    il_.nubi = meteo_ora_.strati;
    prepara_tempo();
}

// L'aria delle armi (0.73): la temperatura media del giorno per quota (dossier 07 §2.6), con la pressione dell'ISA; il vento medio del meteo per altezza sul
// suolo, lo stesso che sente l'aereo. Una volta al secondo, con il vento dell'aereo: il nastro lo rifà uguale
void VoloProva::prepara_ambiente_armi() {
    static constexpr double QUOTE[] = {-500.0, 0.0, 750.0, 1500.0, 3000.0, 5500.0, 9000.0, 10400.0, 11800.0, 20000.0};
    static constexpr double ALTEZZE[] = {0.0, 6.0, 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 3000.0, 4500.0, 6000.0, 8000.0, 10000.0, 12000.0, 15000.0};
    const int giorno = cielo_giorno_ >= 0 ? cielo_giorno_ : 196;
    ambiente_.temperatura = {};
    for (const double z : QUOTE) {
        ambiente_.temperatura.x.push_back(z);
        ambiente_.temperatura.y.push_back(temperatura_aria(giorno, z) + 273.15);
    }
    ambiente_.vento_est = {}, ambiente_.vento_nord = {};
    if (regole_.vento)
        for (const double h : ALTEZZE) {
            const auto v = meteo_ora_.vento_a(h);
            ambiente_.vento_est.x.push_back(h), ambiente_.vento_est.y.push_back(v[0]);
            ambiente_.vento_nord.x.push_back(h), ambiente_.vento_nord.y.push_back(v[1]);
        }
    ambiente_calmo_.temperatura = ambiente_.temperatura;
}

void VoloProva::passo_tempo(double dt) {
    const auto& s = aereo_.stato();
    // al primo passo di ogni volo, qualunque sia il suo numero: il vento di prima resterebbe, e il nastro non tornerebbe
    if (passi_ % 60 == 0 || !tempo_pronto_) {
        tempo_pronto_ = true;
        const double suolo = s.z - terreno_.quota(s.x, s.y);
        const auto v = meteo_ora_.vento_a(suolo);
        if (regole_.vento) aereo_.vento(v[0], v[1]);
        else aereo_.vento(0.0, 0.0);
        prepara_ambiente_armi();
        if (!regole_.temporali) meteo_ora_.celle.clear();
        // il fumo va col vento del posto, non con quello dell'aereo: il vento a una cinquantina di metri
        const auto basso = meteo_ora_.vento_a(50.0);
        effetti_.vento_x = basso[0], effetti_.vento_y = basso[1];

        // La scia: il criterio di Schmidt-Appleman, una volta al secondo. Il rendimento è quello del dossier 07 §4.2. L'umidità in quota è del regime
        const int giorno = cielo_giorno_ >= 0 ? cielo_giorno_ : 196;
        in_scia_ = regole_.scie && scia_si_forma(temperatura_aria(giorno, s.z), s.z, meteo_ora_.umidita_quota, volo_.postbruciatore ? 0.10 : 0.25);
        if (difesa_) difesa_->scia(in_scia_ && lux_ >= LUX_SCIA ? SCIA_M2 : 0.0);
        if (in_scia_) scia_s_ += 1.0;

        // La cella: scossoni, e dentro non si vede. Il lampo, di notte, si vede da lontano e acceca il BL (dossier 07 §3.7 e §7.2)
        const bool dentro = meteo_ora_.cella_a(s.x, s.y, s.z) != nullptr;
        if (dentro != dentro_cella_) {
            dentro_cella_ = dentro;
            const double w20 = (dentro ? std::max(turbolenza_base_, W20_CELLA) : turbolenza_base_) * regole_.turbolenza;
            aereo_.turbolenza(w20, (difesa_ ? difesa_->seme() : 1986u) ^ 0x7E4B01E7ull);
            if (dentro) annota("DENTRO LA CELLA");
        }
    }
    // i lampi: uno ogni tanto per cella viva, dal seme del tempo
    const double ora = static_cast<double>(passi_) / 60.0;
    if (ora >= prossimo_lampo_s_) {
        std::uint64_t h = (static_cast<std::uint64_t>(passi_) + 3u) * 0x9E3779B97F4A7C15ull;
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
        const double u = static_cast<double>((h ^ (h >> 27)) >> 11) * 0x1.0p-53;
        prossimo_lampo_s_ = ora + 3.0 + 17.0 * u;
        if (!meteo_ora_.celle.empty()) {
            const CellaMeteo& c = meteo_ora_.celle[static_cast<std::size_t>(h >> 40) % meteo_ora_.celle.size()];
            const double oh = meteo_ora_.tempo_h;
            if (c.vive(oh) > 0.3 && std::hypot(c.x(oh) - s.x, c.y(oh) - s.y) < 40000.0) suono_a("tuono", c.x(oh), c.y(oh), s.z, 8000.0, 0.7);
            if (c.vive(oh) > 0.3 && std::hypot(c.x(oh) - s.x, c.y(oh) - s.y) < 40000.0) lampo(c.x(oh), c.y(oh), c.cima_m * 0.5, 15000.0, 18.0, 0.2);
        }
    }
    // Il ghiaccio: si forma dentro le nubi fra 0 e −20 °C, se il riscaldamento cinetico non lo impedisce (dossier 07 §3.6). A 850 km/h la superficie si scalda di 24 K: è un problema di chi vola piano
    if (passi_ % 6 == 0) {
        const double passo = 6.0 * dt, v = aereo_.velocita();
        const double t = temperatura_aria(cielo_giorno_ >= 0 ? cielo_giorno_ : 196, s.z);
        const double superficie = t + 0.85 * v * v / (2.0 * 1004.0);
        bool nube = false;
        double acqua = 0.3;   // g/m³, leggera: dossier 07 §3.6
        for (const StratoNube& n : meteo_ora_.strati)
            if (s.z >= n.base && s.z <= n.cima && n.copre(s.x, s.y)) nube = true;
        if (dentro_cella_) nube = true, acqua = 1.0;
        const double prima = ghiaccio_mm_;
        if (regole_.ghiaccio && nube && superficie < 0.0 && t > -20.0) ghiaccio_mm_ += CATTURA * acqua * v / DENSITA_GHIACCIO * passo;
        else if (superficie > 0.0) ghiaccio_mm_ = std::max(ghiaccio_mm_ - SCIOGLIE_MM_S * passo, 0.0);
        ghiaccio_mm_ = std::min(ghiaccio_mm_, CD_GHIACCIO_MAX / CD_PER_MM);
        if (ghiaccio_mm_ != prima) aereo_.aggiungi_resistenza((ghiaccio_mm_ - prima) * CD_PER_MM);
        // nelle prese il ghiaccio toglie spinta, sul tubo di Pitot l'anemometro ritarda (dossier 07 §7.5). Numeri: STIMA [B]
        aereo_.fattore_spinta(std::max(1.0 - 0.012 * ghiaccio_mm_, 0.85));
        avionica_.pitot_ghiacciato(ghiaccio_mm_ >= 1.5);
        // L'appannamento: la pelle resta fredda, scendendo in aria umida il vetro si bagna finché non si scalda. Costante di 90 s, dalla temperatura di recupero: STIMA [B]
        const double recupero = superficie;
        if (pelle_c_ > 1e8) pelle_c_ = recupero;
        pelle_c_ += (recupero - pelle_c_) * (1.0 - std::exp(-passo / 90.0));
        const double umida = meteo_ora_.pioggia_mm_h > 0.0 || !meteo_ora_.strati.empty() ? 0.95 : 0.6;
        const double rugiada = t - 15.0 * (1.0 - umida);
        // l'aria calda sul vetro, dalla manopola TEMPERATURA (F9): più calda, si appanna meno e si asciuga prima. STIMA
        static constexpr double SI_BAGNA[4] = {1.3, 1.0, 0.6, 0.2}, SI_ASCIUGA[4] = {0.7, 1.0, 1.5, 2.5};
        const auto manopola = posizioni_.find("temp");
        const int aria = manopola == posizioni_.end() ? 1 : std::clamp(manopola->second, 0, 3);
        appannato_ = !regole_.appannamento ? 0.0 : std::clamp(appannato_ + (pelle_c_ < rugiada ? passo / 20.0 * SI_BAGNA[aria] : -passo / 15.0 * SI_ASCIUGA[aria]), 0.0, 1.0);
    }
    if (in_scia_ && passi_ % 15 == 0) effetti_.scia(s.x, s.y, s.z);
    // La grandine: nei nuclei più forti, sotto il livello dei due terzi. Rovina il rivestimento. Ritmo: STIMA [B], una botta ogni mezzo minuto
    if (dentro_cella_ && passi_ % 60 == 0) {
        if (const CellaMeteo* c = meteo_ora_.cella_a(s.x, s.y, s.z); c && c->dbz >= 53.0 && s.z < c->cima_m * 0.66) {
            std::uint64_t h = (static_cast<std::uint64_t>(passi_) + 11u) * 0x9E3779B97F4A7C15ull;
            h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
            if (static_cast<double>((h ^ (h >> 27)) >> 11) * 0x1.0p-53 < 1.0 / 30.0) {
                sistemi_.colpisci(SistemiAereo::Sistema::rivestimento, aereo_);
                annota("GRANDINE: RIVESTIMENTO DANNEGGIATO");
            }
        }
    }
    // Le luci di bordo si vedono di notte: forti come la fiamma, deboli un quarto, quelle di formazione un decimo. STIMA [B]
    if (difesa_ && passi_ % 60 == 0) difesa_->luci_bordo((luci_nav_ == 2 ? 1.0 : luci_nav_ == 1 ? 0.25 : 0.0) * 2000.0 + (luci_formazione_ ? 200.0 : 0.0) + (regole_.rifornimento_090 && faro_sonda_ ? 200.0 : 0.0) + luci_vicino_cisterna());
}

}  // namespace prizrak
