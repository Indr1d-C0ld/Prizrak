// Il rifornimento in volo, prima metà (nodo 90, regola rifornimento_090; progetto docs/11): la sonda del Prizrak nel volo. La sonda sta in
// app/sonda.hpp; qui la leva e il tasto, il passo con l'idraulica e la corrente, la resistenza nel contributo, la configurazione della firma, gli
// avvisi. La cisterna e l'urto per volumi stanno in traffico_aereo.cpp e in VoloProva::cielo_incontri. Con la regola spenta niente di qui gira:
// la sonda non esce, il contributo è quello di prima, la firma pure.

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/camera.hpp"
#include "volo_prova.hpp"

namespace prizrak {

void VoloProva::passo_sonda(const ComandiBanco& c, double dt) {
    if (!regole_.rifornimento_090) return;
    if (c.sonda) sonda_.cambia_leva();
    const double ias_kmh = aereo_.velocita_indicata() * 3.6;
    sonda_.passo(dt, aereo_.impianti_idraulici(), ias_kmh, avionica_.bus());
    for (const std::string& f : sonda_.fatti()) {
        // la riga del registro e le due corte dell'HUD
        if (f == "SONDA: FUORI") annota(f, {"SONDA", "FUORI"});
        else if (f == "SONDA: DENTRO") annota(f, {"SONDA", "DENTRO"});
        else if (f == "SONDA: TROPPO VELOCI") annota("SONDA: TROPPO VELOCI, OLTRE 700 KM/H", {"SONDA:", "TROPPO VELOCI"});
        else if (f == "SPORTELLO SONDA DEFORMATO") annota("SPORTELLO DELLA SONDA DEFORMATO: NON SI CHIUDE PIÙ", {"SPORTELLO SONDA", "DEFORMATO"});
        else if (f == "SONDA: NON ESCE, BLOCCATA") annota(f, {"SONDA", "BLOCCATA"});
        else if (f == "SONDA: NON RIENTRA, CESTELLO SULLA SONDA") annota(f, {"CESTELLO", "SULLA SONDA"});   // 0.91
        else annota(f);
    }
    sonda_.fatti().clear();
}

// --- l'urto per volumi (docs/11 §6.3) ---
namespace {
struct Scatola {
    double x0, x1, y0, y1, z0, z1;   // metri, nel modello della cisterna (x avanti, y a destra, z in alto, origine al suolo)
};
// Il Su-24M col contenitore (data/modelli/unita/u322_su_24m_upaz.toml): misure dal modello, larghe d'un palmo. STIMA
constexpr Scatola CISTERNA[] = {
    {-11.3, 11.3, -1.3, 1.3, 0.45, 2.65},    // fusoliera
    {-7.5, -1.5, -7.0, 7.0, 2.15, 2.70},     // ali (a freccia aperta come nel modello)
    {-11.3, -7.5, -0.3, 0.3, 2.40, 5.45},    // deriva
    {-11.3, -8.5, -4.0, 4.0, 0.85, 1.90},    // piani di coda
    {-3.0, 2.8, -0.35, 0.35, 0.0, 0.70},     // il contenitore UPAZ, sotto la fusoliera
};
struct Sfera {
    double x, y, z, r;   // metri, assi del corpo del Prizrak dal baricentro (x avanti, y a destra, z giù)
};
// Il Prizrak (data/modelli/prizrak.toml, baricentro 1,4 m dietro l'origine del modello): sfere lungo la fusoliera, sulle ali e sulle derive. STIMA
constexpr Sfera PRIZRAK[] = {
    {-9.0, 0.0, 0.0, 1.1}, {-7.5, 0.0, 0.0, 1.2}, {-6.0, 0.0, 0.0, 1.3}, {-4.5, 0.0, 0.0, 1.4}, {-3.0, 0.0, 0.0, 1.4}, {-1.5, 0.0, 0.0, 1.4},
    {0.0, 0.0, 0.0, 1.4}, {1.5, 0.0, 0.0, 1.3}, {3.0, 0.0, 0.0, 1.2}, {4.5, 0.0, -0.2, 1.1}, {6.0, 0.0, -0.3, 1.0}, {7.5, 0.0, -0.2, 0.9},
    {9.0, 0.0, 0.0, 0.7}, {10.5, 0.0, 0.1, 0.5}, {11.8, 0.0, 0.2, 0.3},
    {-4.0, 2.5, 0.2, 0.8}, {-4.0, -2.5, 0.2, 0.8}, {-5.0, 4.0, 0.2, 0.6}, {-5.0, -4.0, 0.2, 0.6}, {-6.0, 5.5, 0.2, 0.5}, {-6.0, -5.5, 0.2, 0.5},
    {-7.0, 6.8, 0.2, 0.4}, {-7.0, -6.8, 0.2, 0.4},
    {-8.0, 1.6, -1.6, 0.7}, {-8.0, -1.6, -1.6, 0.7}, {-8.8, 2.0, -2.6, 0.5}, {-8.8, -2.0, -2.6, 0.5},
};
}  // namespace

bool VoloProva::urto_cisterna_in(const std::array<double, 3>& q, double prua, double becc, double rollio, const PosaVolo& p) const {
    // gli assi della cisterna nel mondo, per portare ogni sfera nel suo modello
    const auto av = corpo_a_mondo(p.prua, p.beccheggio, p.rollio, {1, 0, 0});
    const auto de = corpo_a_mondo(p.prua, p.beccheggio, p.rollio, {0, 1, 0});
    const auto gi = corpo_a_mondo(p.prua, p.beccheggio, p.rollio, {0, 0, 1});
    for (const Sfera& s : PRIZRAK) {
        const auto w = corpo_a_mondo(prua, becc, rollio, {s.x, s.y, s.z});
        const double dx = q[0] + w[0] - p.x, dy = q[1] + w[1] - p.y, dz = q[2] + w[2] - p.z;
        const double mx = dx * av[0] + dy * av[1] + dz * av[2], my = dx * de[0] + dy * de[1] + dz * de[2], mz = -(dx * gi[0] + dy * gi[1] + dz * gi[2]);
        for (const Scatola& b : CISTERNA) {
            const double ex = std::max({b.x0 - mx, 0.0, mx - b.x1}), ey = std::max({b.y0 - my, 0.0, my - b.y1}), ez = std::max({b.z0 - mz, 0.0, mz - b.z1});
            if (ex * ex + ey * ey + ez * ez < s.r * s.r) return true;
        }
    }
    return false;
}

bool VoloProva::urto_cisterna(const PosaVolo& p) const {
    const auto& s = aereo_.stato();
    return urto_cisterna_in({s.x, s.y, s.z}, aereo_.prua(), aereo_.beccheggio(), aereo_.rollio(), p);
}

// Dalla cabina il Prizrak non si disegna: la sonda sì, che sta davanti al vetro, a sinistra (docs/11 §5.1). Un modello con le sole facce della
// sonda e del suo sportello, preso da quello del Prizrak la prima volta, e posato come nella vista esterna. Solo quando la camera è all'occhio
// del pilota (non la torretta, sotto la fusoliera). Solo disegno
void VoloProva::disegna_sonda_dalla_cabina(Tela& t, const Camera& cam) {
    if (!regole_.rifornimento_090 || !sonda_.aperta() || !mod_prizrak_) return;
    // la camera della cabina sta nel baricentro (camera_corpo): la sonda si posa in modo che l'occhio del modello (data/cockpit/prizrak.toml,
    // 4,475 m avanti e 2,10 m su) cada nella camera, così la si vede da dove la vede il pilota
    // (la posa disegnata sta fra due passi: qualche metro dal baricentro del passo)
    if (norma(cam.pos() - V3{posa_.x, posa_.y, posa_.z}) > 8.0) return;
    if (!mod_sonda_) {
        auto m = std::make_unique<Modello>();
        const Modello& p = *mod_prizrak_;
        m->nome = p.nome, m->categoria = p.categoria, m->vertici = p.vertici, m->materiali = p.materiali, m->raggio = p.raggio, m->chiuso = p.chiuso;
        for (const char* nome : {"sportello_sonda", "sonda"}) {
            const int k = p.parte(nome);
            if (k < 0) continue;
            Modello::Parte q = p.parti[static_cast<std::size_t>(k)];
            const int prima = static_cast<int>(m->facce.size());
            for (int f = q.prima; f <= q.ultima; ++f) {
                m->facce.push_back(p.facce[static_cast<std::size_t>(f)]);
                m->materiale_faccia.push_back(p.materiale_faccia[static_cast<std::size_t>(f)]);
            }
            q.prima = prima, q.ultima = static_cast<int>(m->facce.size()) - 1;
            m->parti.push_back(q);
        }
        mod_sonda_ = std::move(m);
    }
    Istanza io;
    io.modello = mod_sonda_.get();
    // 0.90.1 (regola rifornimento_0901): la sonda dov'è davvero rispetto al baricentro, come il resto del mondo che la camera della cabina
    // vede dal baricentro (l'origine del modello 1,4 m avanti e 1,2 m sotto): così la testa coincide col cestello agganciato. Prima, posata
    // all'occhio, stava 5,9 m più vicina del mondo attorno
    const auto o2 = regole_.rifornimento_0901 ? corpo_a_mondo(posa_.prua, posa_.becc, posa_.rollio, {1.4, 0.0, 1.2}) : corpo_a_mondo(posa_.prua, posa_.becc, posa_.rollio, {-4.475, 0.0, 2.10});
    io.x = cam.pos().x + o2[0], io.y = cam.pos().y + o2[1], io.z = cam.pos().z + o2[2];
    io.prua = posa_.prua, io.beccheggio = posa_.becc, io.rollio = posa_.rollio;
    io.angoli.assign(io.modello->parti.size(), 0.0);
    for (std::size_t k = 0; k < io.modello->parti.size(); ++k)
        io.angoli[k] = io.modello->parti[k].nome == "sonda" ? sonda_.braccio() * SONDA_GIRO_DEG : sonda_.sportello() * SPORTELLO_SONDA_DEG;
    resa_->disegna_istanze(t, cam, std::vector<Istanza>{std::move(io)}, 0.0);
}

}  // namespace prizrak
