#include "controllore.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prizrak {

namespace {

// Dossier 23 §6.7, tutte STIMA di gioco
constexpr double BATTUTE_S = 35.0;                 // meno di 3 battute: non la guarda nessuno
constexpr double P_MIN_SCARICO = 0.5, P_MIN_CARICO = 0.1;   // al minuto, settore scarico e carico
constexpr int SCARICO = 3, CARICO = 12;            // tracce attorno
constexpr double SETTORE_M = 100000.0;
constexpr double DA_JET_MS = 120.0, ROTTE_M = 30000.0, P_MIN_JET = 1.2;   // attraversa rotte in uso a velocità da jet: quasi sempre entro 2 minuti
constexpr double VICINO_M = 25000.0;               // chi avvisare
constexpr double P_AVVISA = 0.35;                  // nella maggior parte dei casi di pericolo nessuno ha avvisato: nota BFS 1971
constexpr double P_CHIAMA_IN_SALA = 0.3, P_CHIAMA_FUORI = 0.1;   // «solo a volte», C2
constexpr double CHIAMA_MIN_S = 120.0, CHIAMA_PIU_S = 480.0;     // 2–10 minuti
constexpr double SEPARA_OGNI_S = 10.0, SEPARA_QUOTA_M = 300.0, SEPARA_VEDE_M = 18000.0, SEPARA_TEMPO_S = 120.0, SEPARA_SOPRA_M = 1500.0;
constexpr double P_RAPPORTO_AI_MILITARI = 0.5;     // STIMA: «passa la notizia al melder AMIS», dossier 23 §1.8
constexpr int ID_PRIZRAK = 1;

double uniforme(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full) ^ (c * 0x165667B19E3779F9ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

}  // namespace

Controllore::Controllore(std::string nome, bool militare, std::uint64_t seme) : nome_(std::move(nome)), militare_(militare), seme_(seme) {}

void Controllore::passo(double t, double dt, const QuadroRadar& quadro, bool militari_in_sala) {
    const auto& tracce = quadro.tracce();
    const auto secondo = static_cast<std::uint64_t>(std::llround(t));
    for (const TracciaQuadro& k : tracce) {
        if (k.stato != Correlazione::sconosciuta || viste_.count(k.numero)) continue;
        // 0.102.1 (regola controllore_01021): un volo noto che ha solo smesso di rispondere al limite della portata del secondario non è
        // un'eco ignota: il controllore civile ne ha la striscia, non avvisa nessuno e non chiama i militari. Se poi devia dal piano, o un
        // radar la vede dentro la portata del suo secondario e non risponde, il quadro non la segna più e torna un'eco come le altre
        if (!militare_ && k.risposta_persa) {
            if (note_.insert(k.numero).second) ++noti_senza_risposta_;
            continue;
        }
        // Al militare la traccia arriva quando il confronto è finito: la guarda, è il suo lavoro. Il civile ha altro da fare
        if (!militare_) {
            if (k.t_ultima - k.t_prima < BATTUTE_S) continue;
            int attorno = 0;
            bool rotte = false;
            for (const TracciaQuadro& o : tracce) {
                if (o.numero == k.numero || std::hypot(o.x - k.x, o.y - k.y) > SETTORE_M) continue;
                ++attorno;
                if (o.stato == Correlazione::correlata && std::hypot(o.x - k.x, o.y - k.y) < ROTTE_M) rotte = true;
            }
            // 0.92 (regola qualita_092): la qualità sposta il carico che sente dentro la forbice 0,5–0,1 al minuto; di linea com'è
            const double f = qualita_.attenzione.sposta(std::clamp(static_cast<double>(attorno - SCARICO) / (CARICO - SCARICO), 0.0, 1.0));
            double al_minuto = P_MIN_SCARICO + (P_MIN_CARICO - P_MIN_SCARICO) * f;
            if (rotte && std::hypot(k.vx, k.vy) > DA_JET_MS) al_minuto = std::max(al_minuto, P_MIN_JET);
            if (uniforme(seme_, static_cast<std::uint64_t>(k.numero), secondo) >= al_minuto / 60.0 * dt) continue;
        }
        viste_.insert(k.numero);
        ++notate_;
        if (k.id_vero < 0) ++notate_false_;
        if (k.id_vero == ID_PRIZRAK) ++notato_prizrak_;
        fatti_.push_back({FattoCielo::Tipo::notata, t, nome_, militare_ ? "traccia ignota: la passa al settore" : "ci fa caso: un'eco senza risposta", k.id_vero});
        if (militare_) continue;
        // chi ha vicino, e gli viene incontro: se ha tempo lo avvisa, e lo sposta dalla parte giusta
        for (const TracciaQuadro& o : tracce) {
            if (o.stato != Correlazione::correlata) continue;
            const double dx = k.x - o.x, dy = k.y - o.y, d = std::hypot(dx, dy);
            if (d > VICINO_M || dx * (o.vx - k.vx) + dy * (o.vy - k.vy) <= 0.0) continue;
            if (uniforme(seme_, static_cast<std::uint64_t>(o.numero) + 7, secondo) >= P_AVVISA) continue;
            fatti_.push_back({FattoCielo::Tipo::avviso, t, nome_, o.nominativo + ", traffico sconosciuto vicino", k.id_vero});
            // dalla parte opposta a dove sta l'eco, rispetto alla sua rotta. Oltre 30° con i passeggeri non si fa: dossier 23 §6.10
            const double lato = o.vx * dy - o.vy * dx;
            deviazioni_.push_back({o.nominativo, lato > 0.0 ? -30.0 : 30.0, 180.0, true, k.x, k.y, {}});
            fatti_.push_back({FattoCielo::Tipo::deviazione, t, nome_, o.nominativo + " vira di 30 gradi", k.id_vero});
        }
        const double p = militari_in_sala ? P_CHIAMA_IN_SALA : P_CHIAMA_FUORI;
        if (uniforme(seme_, static_cast<std::uint64_t>(k.numero) + 13, secondo) < p) {
            chiamate_.push_back(t + CHIAMA_MIN_S + CHIAMA_PIU_S * qualita_.ritardi.sposta(uniforme(seme_, static_cast<std::uint64_t>(k.numero) + 17, secondo)));
            fatti_.push_back({FattoCielo::Tipo::chiamata, t, nome_, "chiama i militari", k.id_vero});
        }
    }
    // Il suo lavoro vero: due voli che si avvicinano sulla stessa quota. Il secondo vira. Le crociere le ha già tolte il calendario: qui restano salite e discese. Dossier 23 §1.2
    if (!militare_ && std::fmod(t, SEPARA_OGNI_S) < dt) {
        for (std::size_t i = 0; i < tracce.size(); ++i)
            for (std::size_t j = i + 1; j < tracce.size(); ++j) {
                const TracciaQuadro& a = tracce[i];
                const TracciaQuadro& b = tracce[j];
                if (a.stato != Correlazione::correlata || b.stato != Correlazione::correlata || !a.ha_quota || !b.ha_quota) continue;
                if (std::abs(a.z - b.z) > SEPARA_QUOTA_M || std::min(a.z, b.z) < SEPARA_SOPRA_M) continue;
                const double dx = b.x - a.x, dy = b.y - a.y, d = std::hypot(dx, dy);
                if (d > SEPARA_VEDE_M) continue;
                const double dvx = b.vx - a.vx, dvy = b.vy - a.vy, chiude = -(dx * dvx + dy * dvy) / std::max(d, 1.0);
                if (chiude <= 0.0 || d / chiude > SEPARA_TEMPO_S) continue;
                const auto n0 = static_cast<std::uint64_t>(std::min(a.numero, b.numero)), n1 = static_cast<std::uint64_t>(std::max(a.numero, b.numero));
                if (!coppie_.insert((n0 << 32) | n1).second) continue;
                const double lato = b.vx * dy - b.vy * dx;
                deviazioni_.push_back({b.nominativo, lato > 0.0 ? 30.0 : -30.0, 120.0, false, 0.0, 0.0, a.nominativo});
                fatti_.push_back({FattoCielo::Tipo::separa, t, nome_, b.nominativo + " vira per " + a.nominativo, 0});
                ++separazioni_;
            }
    }
    // chi non c'è più si può dimenticare: i numeri non tornano
    if (note_.size() > 256)
        std::erase_if(note_, [&](int n) { return std::none_of(tracce.begin(), tracce.end(), [n](const TracciaQuadro& k) { return k.numero == n; }); });
    if (viste_.size() > 256)
        std::erase_if(viste_, [&](int n) { return std::none_of(tracce.begin(), tracce.end(), [n](const TracciaQuadro& k) { return k.numero == n; }); });
}

void Controllore::rapporto(double t, const std::string& chi, int id_vero) {
    fatti_.push_back({FattoCielo::Tipo::rapporto, t, nome_, chi + " dice di aver visto un aereo vicino", id_vero});
    const auto secondo = static_cast<std::uint64_t>(std::llround(t));
    if (uniforme(seme_, 991, secondo) < P_RAPPORTO_AI_MILITARI) {
        chiamate_.push_back(t + CHIAMA_MIN_S + CHIAMA_PIU_S * qualita_.ritardi.sposta(uniforme(seme_, 992, secondo)));
        fatti_.push_back({FattoCielo::Tipo::chiamata, t, nome_, "chiama i militari", id_vero});
    }
}

bool Controllore::chiamata_arrivata(double t) {
    const auto n = std::erase_if(chiamate_, [t](double q) { return q <= t; });
    return n > 0;
}

std::uint64_t Controllore::impronta() const {
    return (static_cast<std::uint64_t>(notate_) << 20) ^ (static_cast<std::uint64_t>(notate_false_) << 8) ^ static_cast<std::uint64_t>(chiamate_.size());
}

}  // namespace prizrak
