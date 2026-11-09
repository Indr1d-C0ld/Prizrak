#include "guidate.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
}

Famiglia famiglia(const DatiArma& d) {
    if (d.guida == TipoGuida::tv) return Famiglia::tv;
    if (d.guida == TipoGuida::antiradar) return Famiglia::antiradar;
    if (d.guida == TipoGuida::laser) return d.aggancio == "prima" ? Famiglia::laser_prima : Famiglia::laser_dopo;
    return Famiglia::nessuna;
}

bool e_missile(const DatiArma& d) { return d.tipo == TipoArma::missile; }

std::array<double, 2> campo_cercatore_deg(const DatiArma& d) {
    if (d.tipo == TipoArma::bomba_guidata) return {3.2 * 0.8, 3.2 * 0.6};   // 3,2° in diagonale, 4:3
    return {2.8, 2.1};
}

double portata_aggancio_tv(const DatiArma& d, double visibilita_m) {
    // con meno visibilità si vede meno lontano, in proporzione (STIMA): la portata vera è data con 10 km
    const double base = d.distanza_aggancio > 0.0 ? d.distanza_aggancio : d.portata_max;
    return base * std::clamp(visibilita_m / VISIBILITA_RIF_M, 0.1, 1.0);
}

EsitoCercatore vede_tv(const DatiArma& d, const VistaTv& v, bool prima_del_lancio) {
    // l'ordine è quello in cui il pilota li sistema: prima la baia, poi il bersaglio
    if (prima_del_lancio && !v.baia_aperta) return {false, "BAIA CHIUSA"};
    if (prima_del_lancio && !v.torretta_punto) return {false, "SERVE IL PUNTO"};
    if (prima_del_lancio && !v.dalla_baia) return {false, "FUORI DALLA BAIA"};
    if (v.fuori_asse_deg > d.cono) return {false, "CARDANO"};
    if (v.lux < d.luce_min_lux) return {false, "LUCE"};
    if (prima_del_lancio && v.distanza_m > portata_aggancio_tv(d, v.visibilita_m)) return {false, "PORTATA"};
    if (v.nube) return {false, "NUBE"};
    if (v.coperto > COPERTO_MAX) return {false, "FUMO"};
    if (v.contrasto < (d.tipo == TipoArma::bomba_guidata ? CONTRASTO_KR : CONTRASTO_TV)) return {false, "CONTRASTO"};
    return {true, ""};
}

bool vista_dalla_baia(const DatiBaia& b, double lunghezza_arma, const std::array<double, 3>& dir) {
    // la testa dell'arma: a poppa della baia, a `avanti` metri dal bordo davanti, e a metà altezza sopra il piano delle porte
    const double avanti = std::max(b.misure[0] - lunghezza_arma, 0.0), dietro = b.misure[0] - avanti;
    const double h = b.misure[2] / 2.0, mezza = b.misure[1] / 2.0;
    if (dir[2] <= 1e-6) return false;
    const double k = h / dir[2], x = dir[0] * k, y = dir[1] * k;
    return x <= avanti && x >= -dietro && std::abs(y) <= mezza;
}

double minimo_avanti_deg(const DatiBaia& b, double lunghezza_arma) {
    return std::atan2(b.misure[2] / 2.0, std::max(b.misure[0] - lunghezza_arma, 0.0)) / G;
}

double minimo_lato_deg(const DatiBaia& b) { return std::atan2(b.misure[2] / 2.0, b.misure[1] / 2.0) / G; }

const Sottobanda* trova_banda(const std::vector<Sottobanda>& bande, const std::string& nome) {
    for (const auto& b : bande)
        if (b.nome == nome) return &b;
    return nullptr;
}

bool copre(const std::vector<Sottobanda>& bande, const std::string& nome, double f_ghz) {
    const Sottobanda* b = trova_banda(bande, nome);
    return b && f_ghz >= b->f_min && f_ghz < b->f_max;
}

double massima_kh58_m(double quota_m) {
    if (quota_m <= 200.0) return 40000.0;
    if (quota_m >= 5000.0) return 70000.0;
    return 40000.0 + (quota_m - 200.0) / 4800.0 * 30000.0;
}

std::array<double, 3> punto_al_buio(const std::array<double, 3>& ultimo, const std::array<double, 3>& da, double volato_al_buio_m, double segno) {
    // di lato alla linea dall'arma all'ultimo punto, in pianta: tan(2,5°) della distanza più l'1% del volato al buio
    const double dx = ultimo[0] - da[0], dy = ultimo[1] - da[1], r = std::max(std::hypot(dx, dy), 1.0);
    const double scarto = (std::tan(MEMORIA_ERRORE_DEG * G) * r + MEMORIA_ERRORE_FRAZ * volato_al_buio_m) * segno;
    return {ultimo[0] - dy / r * scarto, ultimo[1] + dx / r * scarto, ultimo[2]};
}

}  // namespace prizrak
