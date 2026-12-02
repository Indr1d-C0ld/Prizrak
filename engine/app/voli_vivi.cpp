#include "voli_vivi.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0, G0 = 9.80665;
// STIME di come vola una linea: 25° di inclinazione, 5°/s di rollio, niente accelerazioni che si sentano in cabina. Dossier 23 §6.10
constexpr double ROLLIO_CISTERNA = 35.0;   // STIMA: il raggio del circuito della cisterna a 550 km/h indicati, 4000 m
constexpr double ROLLIO_MAX = 25.0, ROLLIO_EVITA = 35.0, ROLLIO_S = 5.0, ACCEL = 1.5, VZ_ACCEL = 2.0;
constexpr double QUOTA_MIN_PIENO_M = 600.0;   // non in finale: lì resta attivo

double angolo(double a) { return std::remainder(a, 360.0); }
double orizzontale(const PosaVolo& p) { return std::sqrt(std::max(p.velocita * p.velocita - p.vz * p.vz, 0.0)); }
}  // namespace

DatiAereo VoliVivi::dati_per(const DatiAereo& base, const TipoAereo& tipo) {
    DatiAereo d = base;
    d.nome = tipo.id;
    d.apertura = tipo.apertura_m;
    // STIME da manuale per un bimotore da trasporto: carico alare 550 kg/m², 0,3 di spinta sul peso, freccia 28°, nessun postbruciatore
    d.superficie = tipo.massa_kg / 550.0;
    d.corda = d.superficie / d.apertura;
    d.vuoto = tipo.massa_kg * 0.85;
    d.pilota = 0.0;
    d.carico = 0.0;
    d.carburante_massimo = tipo.massa_kg * 0.15;
    const double m0 = base.vuoto + base.carburante_massimo * 0.5, scala = tipo.massa_kg / m0 * std::pow(tipo.apertura_m / base.apertura, 2.0);
    for (Tabella1D* t : {&d.ixx, &d.iyy, &d.izz, &d.ixz}) {
        for (double& x : t->x) x *= tipo.massa_kg / m0;
        for (double& y : t->y) y *= scala;
    }
    d.cl_alfa = {{-10.0, 0.0, 12.0, 18.0, 30.0}, {-0.8, 0.25, 1.35, 1.5, 0.9}};
    d.cl_mach = {{0.0, 0.9}, {1.0, 1.0}};
    d.allungamento = tipo.apertura_m * tipo.apertura_m / d.superficie;
    d.cd0 = 0.02;
    d.k_sub = 1.0 / (std::numbers::pi * 0.8 * d.allungamento);
    d.cl_rottura = 1.2;
    d.freccia_ba = 28.0;
    d.cd_onda = {{0.0, 0.8, 0.9}, {0.0, 0.0, 0.02}};
    d.motori = 2;
    d.spinta_secco = tipo.massa_kg * 0.3 / 2.0;
    d.spinta_pb = d.spinta_secco;
    return d;
}

VoliVivi::VoliVivi(const CalendarioAereo& calendario, DatiAereo base, LeggiVolo leggi) : calendario_(&calendario), base_(std::move(base)), leggi_(leggi) {
    leggi_.nz_max = 2.5, leggi_.nz_min = -1.0, leggi_.alfa_max = 14.0, leggi_.p_max = 12.0;
    leggi_.sau_rollio_rotta = ROLLIO_MAX;
    leggi_.sau_k_rollio = 1.0;
}

void VoliVivi::cisterna_0901(bool si, std::uint64_t seme, double w20) {
    cisterna_0901_ = si;
    tu_c_.imposta(si ? w20 : 0.0, seme ^ 0xC15E7A00ull);
}

bool VoliVivi::tempo_piano(int volo, double& tau) const {
    const auto it = vivi_.find(volo);
    if (it == vivi_.end() || it->second.tau < 0.0) return false;
    tau = it->second.tau;
    return true;
}

bool VoliVivi::velocita(int volo, std::array<double, 3>& suolo, std::array<double, 3>& aria) const {
    const auto it = vivi_.find(volo);
    if (it == vivi_.end()) return false;
    const Vivo& q = it->second;
    const double pr = q.prua * G;
    aria = {std::sin(pr) * q.v, std::cos(pr) * q.v, q.vz};
    const bool col_vento = cisterna_0901_ && calendario_->voli()[static_cast<std::size_t>(volo)].missione == "RIFORNIMENTO";
    suolo = {aria[0] + (col_vento ? vento_c_[0] : 0.0), aria[1] + (col_vento ? vento_c_[1] : 0.0), aria[2]};
    return true;
}

void VoliVivi::passo_attivo(Vivo& q, const VoloCalendario& v, double t, double dt, double px, double py) {
    const PosaVolo adesso = v.posa(t);
    // 0.90.1 (regola rifornimento_0901): la cisterna del rifornimento vola nell'aria che si muove. Tiene la velocità vera del suo circuito
    // rispetto all'aria quando il Prizrak è vicino (la fisica del cestello lavora nell'aria), la rotta sul suolo col vento, e la turbolenza la
    // sposta poco: un quinto della raffica (STIMA, è pesante). Per tutti gli altri voli, e a regola spenta, niente cambia
    if (cisterna_0901_ && v.missione == "RIFORNIMENTO") {
        // segue la strada del suo piano, non l'orologio: il punto del piano più vicino a dove sta (tau), e quello 12 s più avanti. Col vento
        // la velocità rispetto al suolo non è quella del piano, e la cisterna resterebbe indietro o andrebbe avanti; così vira dove il circuito
        // vira, e chi le sta dietro sa quanto tratto dritto ha davanti
        if (q.tau < 0.0) q.tau = t;
        double migliore = q.tau, d_min = 1e30;
        for (double s = q.tau - 1.0; s <= q.tau + 3.0; s += 0.05) {
            const PosaVolo p = v.posa(s);
            const double d = (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y);
            if (d < d_min) d_min = d, migliore = s;
        }
        q.tau = migliore;
        const PosaVolo qui = v.posa(q.tau);
        const double va = std::max(orizzontale(qui), 40.0);
        const double anticipo = std::clamp(q.v / 15.0, 6.0, 20.0);
        const PosaVolo avanti = v.posa(q.tau + anticipo);
        const double pr0 = q.prua * G;
        const double gx = std::sin(pr0) * q.v + vento_c_[0], gy = std::cos(pr0) * q.v + vento_c_[1];
        const double rotta = std::atan2(gx, gy) / G;
        const double errore = angolo(std::atan2(avanti.x - q.x, avanti.y - q.y) / G - rotta);
        const double rollio_vuole = std::clamp(1.5 * errore, -ROLLIO_CISTERNA, ROLLIO_CISTERNA);
        q.rollio += std::clamp(rollio_vuole - q.rollio, -ROLLIO_S * dt, ROLLIO_S * dt);
        const double v_giro = std::max(q.v, 40.0);
        q.prua = std::fmod(q.prua + G0 * std::tan(q.rollio * G) / v_giro / G * dt + 360.0, 360.0);
        (void)px, (void)py;
        const double ax = std::sin(q.prua * G), ay = std::cos(q.prua * G);
        q.v += std::clamp(va - q.v, -ACCEL * dt, ACCEL * dt);
        const double vz_vuole = qui.vz + std::clamp((qui.z - q.z) / 8.0, -12.0, 12.0);
        q.vz += std::clamp(vz_vuole - q.vz, -VZ_ACCEL * dt, VZ_ACCEL * dt);
        double lato = 0.0, su = 0.0;
        if (tu_c_.attiva()) {
            tu_c_.avanza(std::max(q.z - 400.0, 1000.0), q.v, dt);
            lato = 0.2 * tu_c_.v, su = -0.2 * tu_c_.w;
        }
        q.x += (ax * q.v + vento_c_[0] + ay * lato) * dt, q.y += (ay * q.v + vento_c_[1] - ax * lato) * dt, q.z += (q.vz + su) * dt;
        q.beccheggio = std::atan2(q.vz, std::max(q.v, 1.0)) / G + 2.0;
        return;
    }
    const double va = std::max(orizzontale(adesso), 40.0);
    const double anticipo = std::clamp(q.v / 15.0, 6.0, 20.0);
    const PosaVolo avanti = v.posa(t + anticipo);
    // l'inclinazione: verso il punto del piano un po' avanti, fino al limite. Chi scansa, scansa
    double rollio_vuole;
    if (t >= q.evita_da && t < q.evita_fino) {
        rollio_vuole = q.evita_verso * ROLLIO_EVITA;
    } else {
        const double errore = angolo(std::atan2(avanti.x - q.x, avanti.y - q.y) / G - q.prua);
        // 0.90: la cisterna del rifornimento (docs/11 §4.2) vira il suo circuito a 35° come le chiede il piano; gli altri a 25°, da aereo di linea.
        // Solo lei ha quella missione: per tutti gli altri voli niente cambia
        const double massimo = v.missione == "RIFORNIMENTO" ? ROLLIO_CISTERNA : ROLLIO_MAX;
        rollio_vuole = std::clamp(1.5 * errore, -massimo, massimo);
    }
    q.rollio += std::clamp(rollio_vuole - q.rollio, -ROLLIO_S * dt, ROLLIO_S * dt);
    const double v_giro = std::max(q.v, 40.0);
    q.prua = std::fmod(q.prua + G0 * std::tan(q.rollio * G) / v_giro / G * dt + 360.0, 360.0);
    // la velocità: quella del piano, un po' di più se è rimasto indietro
    const double pr = q.prua * G, ax = std::sin(pr), ay = std::cos(pr);
    const double indietro = (adesso.x - q.x) * ax + (adesso.y - q.y) * ay;
    const double v_vuole = va + std::clamp(indietro / 15.0, -25.0, 25.0);
    q.v += std::clamp(v_vuole - q.v, -ACCEL * dt, ACCEL * dt);
    const double vz_vuole = adesso.vz + std::clamp((adesso.z - q.z) / 8.0, -12.0, 12.0);
    q.vz += std::clamp(vz_vuole - q.vz, -VZ_ACCEL * dt, VZ_ACCEL * dt);
    q.x += ax * q.v * dt, q.y += ay * q.v * dt, q.z += q.vz * dt;
    q.beccheggio = std::atan2(q.vz, std::max(q.v, 1.0)) / G + 2.0;
}

void VoliVivi::passo_pieno(Vivo& q, const VoloCalendario& v, double t, double dt) const {
    const PosaVolo adesso = v.posa(t);
    const double anticipo = std::clamp(q.v / 15.0, 6.0, 20.0);
    const PosaVolo avanti = v.posa(t + anticipo);
    Aereo& a = *q.aereo;
    if (t >= q.evita_da && t < q.evita_fino) {
        const double pr = (a.prua() + q.evita_verso * 60.0) * G;
        a.sau_rotta(q.x + std::sin(pr) * 8000.0, q.y + std::cos(pr) * 8000.0);
    } else {
        a.sau_rotta(avanti.x, avanti.y);
    }
    a.quota_impostata(adesso.z + adesso.vz * 3.0);
    // la manetta: inseguire la velocità del piano
    const double indietro = (adesso.x - q.x) * std::sin(q.prua * G) + (adesso.y - q.y) * std::cos(q.prua * G);
    const double v_vuole = std::max(orizzontale(adesso), 60.0) + std::clamp(indietro / 15.0, -25.0, 25.0);
    q.manetta = std::clamp(q.manetta + 0.05 * (v_vuole - a.velocita()) * dt, 0.05, 1.0);
    ComandiVolo c;
    c.manetta = q.manetta;
    a.passo(c, dt);
    const auto& s = a.stato();
    q.x = s.x, q.y = s.y, q.z = s.z;
    q.prua = a.prua(), q.rollio = a.rollio(), q.beccheggio = a.beccheggio();
    q.v = a.velocita(), q.vz = a.velocita_verticale();
}

void VoliVivi::passo(double t, double dt, double px, double py, double pz) {
    const auto& voli = calendario_->voli();
    // Una volta al secondo: chi entra, chi esce, chi passa di livello
    if (passi_++ % 60 == 0) {
        for (auto it = vivi_.begin(); it != vivi_.end();) {
            const VoloCalendario& v = voli[static_cast<std::size_t>(it->first)];
            Vivo& q = it->second;
            const PosaVolo p = v.posa(t);
            const double lontano = std::hypot(q.x - px, q.y - py), dal_piano = std::hypot(q.x - p.x, q.y - p.y);
            // finisce sul piano: atterrato, sparito o lontano e rientrato
            if (v.colpito || !v.attivo(t) || p.a_terra || (lontano > ATTIVO_ESCE_M && dal_piano < TORNA_M && t >= q.evita_fino)) it = vivi_.erase(it);
            else ++it;
        }
        std::vector<std::pair<double, int>> vicini;
        for (std::size_t i = 0; i < voli.size(); ++i) {
            const VoloCalendario& v = voli[i];
            if (v.colpito || !v.attivo(t)) continue;
            const auto dove = vivi_.find(static_cast<int>(i));
            if (dove == vivi_.end()) {
                const PosaVolo p = v.posa_liscia(t);
                if (p.a_terra || std::hypot(p.x - px, p.y - py) > ATTIVO_M) continue;
                Vivo q;
                q.x = p.x, q.y = p.y, q.z = p.z, q.prua = p.prua, q.rollio = p.rollio, q.beccheggio = p.beccheggio;
                q.v = orizzontale(p), q.vz = p.vz;
                vivi_.emplace(static_cast<int>(i), std::move(q));
            } else {
                vicini.emplace_back(std::hypot(dove->second.x - px, dove->second.y - py), static_cast<int>(i));
            }
        }
        std::sort(vicini.begin(), vicini.end());
        int pieni_ora = 0;
        for (const auto& [d, i] : vicini) {
            Vivo& q = vivi_.find(i)->second;
            const VoloCalendario& v = voli[static_cast<std::size_t>(i)];
            const double finale = v.atterra && v.terra_coda >= 2 ? v.punti[v.indice_finale()].t : 1e30;
            // i militari no: il modello è da aereo di linea
            const bool sopra = v.genere != GenereVolo::militare && q.z - pz > -1e9 && q.z > QUOTA_MIN_PIENO_M && t < finale - 60.0;
            if (q.livello == Livello::pieno) {
                if (d > PIENO_ESCE_M || !sopra || pieni_ora >= PIENI_MAX) {
                    // torna attivo: dov'è e come sta
                    q.aereo.reset();
                    q.livello = Livello::attivo;
                } else {
                    ++pieni_ora;
                }
            } else if (d < PIENO_M && sopra && pieni_ora < PIENI_MAX && std::abs(q.rollio) < 5.0) {
                const TipoAereo& tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)];
                q.aereo = std::make_unique<Aereo>(dati_per(base_, tipo), leggi_);
                q.aereo->inizia(q.x, q.y, q.z, q.prua, std::hypot(q.v, q.vz), tipo.massa_kg * 0.1);
                q.aereo->sau(ModoSau::rotta);
                q.aereo->quota_impostata(q.z);
                q.manetta = 0.6;
                q.livello = Livello::pieno;
                ++pieni_ora;
            }
        }
    }
    for (auto& [i, q] : vivi_) {
        const VoloCalendario& v = voli[static_cast<std::size_t>(i)];
        if (q.livello == Livello::pieno) passo_pieno(q, v, t, dt);
        else passo_attivo(q, v, t, dt, px, py);
    }
}

bool VoliVivi::posa(int volo, PosaVolo& f) const {
    const auto it = vivi_.find(volo);
    if (it == vivi_.end()) return false;
    const Vivo& q = it->second;
    f.x = q.x, f.y = q.y, f.z = q.z, f.prua = q.prua, f.rollio = q.rollio, f.beccheggio = q.beccheggio;
    f.velocita = std::hypot(q.v, q.vz), f.vz = q.vz;
    f.a_terra = false;
    f.faro = q.z < 3048.0;
    return true;
}

bool VoliVivi::livello(int volo, Livello& f) const {
    const auto it = vivi_.find(volo);
    if (it == vivi_.end()) return false;
    f = it->second.livello;
    return true;
}

void VoliVivi::evita(int volo, double verso, double da, double fino_a) {
    const auto it = vivi_.find(volo);
    if (it == vivi_.end()) return;
    it->second.evita_da = da;
    it->second.evita_fino = fino_a;
    it->second.evita_verso = verso;
}

int VoliVivi::attivi() const {
    int n = 0;
    for (const auto& [i, q] : vivi_)
        if (q.livello == Livello::attivo) ++n;
    return n;
}

int VoliVivi::pieni() const {
    int n = 0;
    for (const auto& [i, q] : vivi_)
        if (q.livello == Livello::pieno) ++n;
    return n;
}

}  // namespace prizrak
