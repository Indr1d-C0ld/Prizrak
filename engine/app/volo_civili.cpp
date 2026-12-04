// I segni del civile nel volo (nodo 94, regola civili_094; app/civili.hpp): le battute nascoste di tutti i radar, il lampo del radar meteo dei
// civili sull'SPO-15 e l'orario civile per il briefing. Tutto in lettura: niente di qui entra nel passo né nell'impronta.

#include <cmath>
#include <filesystem>

#include "difesa.hpp"
#include "volo_prova.hpp"

namespace prizrak {

VoloProva::BattuteNascoste VoloProva::battute_nascoste() const {
    BattuteNascoste b;
    if (difesa_)
        for (const auto& r : difesa_->radar()) b.difesa += r->nascoste(1);
    // i centri civili e dell'est (il primo centro è quello della difesa, coi radar contati sopra)
    for (std::size_t i = 1; i < centri_.size(); ++i)
        for (const Radar* r : centri_[i]->radar) (centri_[i]->est ? b.centri_est : b.centri_ovest) += r->nascoste(1);
    for (const auto& a : awacs_)
        if (a.radar) b.awacs += a.radar->nascoste(1);
    return b;
}

std::vector<LampoMeteo> VoloProva::lampi_radar_meteo() const {
    if (!regole_.civili_094 || !calendario_ || !difesa_ || centri_.empty() || !avionica_.funziona(Avionica::spo15) || schianto_) return {};
    const auto& s = aereo_.stato();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    Ricevitore r;
    r.x = s.x, r.y = s.y, r.z = s.z, r.prua_deg = aereo_.prua();
    r.radar_emette = radar_bordo_emette() || radar_meteo_emette();   // la banda X davanti: l'SPO-15 è cieco in quella metà (dossier 02 §4.1)
    const int tempo = tempo_per_radar_meteo(meteo_ora_.copertura(), meteo_ora_.pioggia_mm_h, !meteo_ora_.celle.empty());
    // la linea di vista sopra il terreno: venti campioni lungo il raggio, la Terra curva coi 4/3
    const auto vede = [this](double x1, double y1, double z1, double x2, double y2, double z2) {
        const double d = std::hypot(x2 - x1, y2 - y1);
        constexpr double R43 = 4.0 / 3.0 * 6371000.0;
        for (int i = 1; i < 20; ++i) {
            const double u = i / 20.0, x = x1 + (x2 - x1) * u, y = y1 + (y2 - y1) * u;
            const double curva = u * (1.0 - u) * d * d / (2.0 * R43);
            if (z1 + (z2 - z1) * u - curva < terreno_.quota_griglia(x, y)) return false;
        }
        return true;
    };
    return prizrak::lampi_radar_meteo(segni_civili_, difesa_->dati_beryoza(), *calendario_, [this, t_s](int i) { return posa_volo(i, t_s, true); }, t_s, r, difesa_->seme(), tempo, vede);
}

std::unique_ptr<CalendarioAereo> VoloProva::orario_civile(int giorno) const {
    const std::string f = dati_ + "/traffico_aereo/rete.toml";
    if (giorno < 0 || stato_.guerra_aperta || regole_.traffico_aereo <= 0.0 || !std::filesystem::exists(f)) return nullptr;
    auto c = std::make_unique<CalendarioAereo>(CalendarioAereo::carica(f, terreno_));
    // il cielo del gradino, come nel volo (prepara_calendario); niente eventi del giorno, niente militari, niente imprevisti: è l'orario
    EventiCalendario ev;
    if (regole_.zona_093 && regole_.conflitto_085 && gradino_) {
        if (*gradino_ == Gradino::crisi) ev.cielo = 1;
        else if (*gradino_ == Gradino::guerra_limitata) ev.cielo = 2, ev.zona = zona_;
    }
    c->eventi(ev);
    c->correggi_basi(regole_.segnali_0842);
    c->genera(giorno, difesa_ ? difesa_->seme() : 1986, regole_.traffico_aereo, 0.0, {}, 0.0);
    return c;
}

}  // namespace prizrak
