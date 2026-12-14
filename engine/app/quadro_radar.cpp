#include "quadro_radar.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prizrak {

namespace {

constexpr double STESSA_TRACCIA_M = 6000.0;   // STIMA: la cella a 200 km (dossier 23 §6.14) più l'errore
constexpr double PERDITA_S = 40.0;            // STIMA: tre giri
constexpr double PIANO_M = 60000.0;           // STIMA: quanto un volo può stare lontano dal suo piano, ed essere lui
constexpr double CORRELA_MIN_S = 60.0, CORRELA_PIU_S = 120.0;   // 1–3 minuti: dossier 23 §3.10, STIMA
constexpr int CODICE_VFR = 7000;
constexpr int ID_PRIZRAK = 1;
constexpr double MUTO_M = 15000.0;            // STIMA: un volo senza risposta si riconosce solo se sta dove dice il suo piano
constexpr double STESSA_ECO_M = 1500.0;       // STIMA: la distanza a cui due tracce si confondono
constexpr double P_FONDE = 0.1, P_SCAMBIA = 0.02;   // al secondo: STIMA, nessun dato
constexpr double RICONTROLLA_S = 60.0;

double uniforme(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

}  // namespace

QuadroRadar::QuadroRadar(std::string nome, bool militare, std::uint64_t seme, bool est, std::function<bool(double, double)> nostro)
    : nome_(std::move(nome)), militare_(militare), est_(est), nostro_(std::move(nostro)), seme_(seme) {}

void QuadroRadar::aggiorna(double t, const std::vector<const Radar*>& radar, const std::vector<PianoDepositato>& piani) {
    const double dt = t_ >= 0.0 ? t - t_ : 0.0;
    t_ = t;
    arrivate_.clear();
    arrivate_da_.clear();
    for (const Radar* r : radar)
        if (r->acceso()) {
            r->tracce(arrivate_);
            arrivate_da_.resize(arrivate_.size(), r);
        }
    // Le tracce dei radar si fondono per vicinanza: un'identità non c'è. Stesso codice, o nessun codice tutte e due
    for (std::size_t n_a = 0; n_a < arrivate_.size(); ++n_a) {
        const TracciaRadar& a = arrivate_[n_a];
        TracciaQuadro* q = nullptr;
        double meglio = 1e30;
        for (TracciaQuadro& k : tracce_) {
            if (k.codice != a.codice) continue;
            const double salto = a.t - k.t_ultima, d = std::hypot(k.x + k.vx * salto - a.x, k.y + k.vy * salto - a.y);
            // con chi risponde basta il codice per sapere chi è, se non è lontanissimo. Senza, vicino quanto l'errore delle due battute
            if (d < (a.codice >= 0 ? PIANO_M : STESSA_TRACCIA_M + a.incertezza_m + k.incertezza_m) && d < meglio) meglio = d, q = &k;
        }
        if (!q) {
            TracciaQuadro n;
            n.numero = ++ultimo_;
            n.t_prima = n.t_ultima = a.t;
            n.t_nata = t;   // 0.102.2: l'ora del quadro, non della battuta
            n.x = a.x, n.y = a.y;
            n.codice = a.codice;
            // 0.92 (regola qualita_092): la stessa estrazione, spostata dentro la forbice dalla qualità; di linea com'è
            n.t_decide = t + (militare_ ? CORRELA_MIN_S + CORRELA_PIU_S * ritardi_q_.sposta(uniforme(seme_, static_cast<std::uint64_t>(n.numero))) : 0.0);
            tracce_.push_back(std::move(n));
            q = &tracce_.back();
        }
        // 0.102.1 (regola controllore_01021): un'eco senza risposta viene da un radar che la vede oltre la portata del suo secondario (lì nessuno
        // può rispondergli: la distanza in pianta più l'errore della battuta), o da uno che la vede dentro (e allora chi non risponde non risponde
        // davvero). Un radar senza interrogatore non dice niente: conta come «dentro»
        if (noti_ && a.codice < 0) {
            const Radar* r = arrivate_da_[n_a];
            const double ssr_m = r->dati().ssr_regola_km() * 1000.0;
            const bool oltre = ssr_m > 0.0 && std::hypot(a.x - r->x(), a.y - r->y()) + a.incertezza_m > ssr_m;
            double& quando = oltre ? q->t_oltre_ssr : q->t_dentro_ssr;
            quando = std::max(quando, a.t);
        }
        if (a.t >= q->t_ultima) {
            q->x = a.x, q->y = a.y, q->vx = a.vx, q->vy = a.vy, q->t_ultima = a.t, q->incertezza_m = a.incertezza_m;
            q->id_vero = a.id;
            if (a.ha_quota) q->z = a.z, q->ha_quota = true;
        }
    }
    std::erase_if(tracce_, [t](const TracciaQuadro& k) { return t - k.t_ultima > PERDITA_S; });
    // Due tracce troppo vicine: chi non risponde finisce sotto l'etichetta dell'altro e sparisce, e quando si separano è un'eco nuova. Fra due etichette ci si può sbagliare
    const auto secondo = static_cast<std::uint64_t>(std::llround(t));
    for (std::size_t i = 0; i < tracce_.size(); ++i)
        for (std::size_t j = i + 1; j < tracce_.size(); ++j) {
            TracciaQuadro& a = tracce_[i];
            TracciaQuadro& b = tracce_[j];
            if (std::hypot(a.x - b.x, a.y - b.y) > STESSA_ECO_M) continue;
            const double u = uniforme(seme_ + secondo, static_cast<std::uint64_t>(a.numero) * 4096 + static_cast<std::uint64_t>(b.numero));
            if (a.codice >= 0 && b.codice >= 0) {
                if (u < P_SCAMBIA && a.stato == Correlazione::correlata && b.stato == Correlazione::correlata) {
                    std::swap(a.nominativo, b.nominativo);
                    a.t_ricontrolla = b.t_ricontrolla = t + RICONTROLLA_S;
                    ++scambi_;
                }
            } else if ((a.codice >= 0) != (b.codice >= 0) && u < P_FONDE) {
                (a.codice < 0 ? a : b).t_ultima = -1e9;   // la si toglie sotto
                ++fusioni_;
            }
        }
    std::erase_if(tracce_, [](const TracciaQuadro& k) { return k.t_ultima < -1e8; });
    for (TracciaQuadro& k : tracce_) {
        const auto correla = [&] {
            for (const PianoDepositato& p : piani) {
                if (est_ && !p.noto_est) continue;
                const double d = std::hypot(p.x - k.x, p.y - k.y);
                // chi risponde si cerca col codice. Chi non risponde, solo per posizione: un guasto annunciato, o all'est chiunque abbia un piano
                bool e_lui = k.codice >= 0 ? p.codice == k.codice && d < PIANO_M : (p.muto || est_) && d < MUTO_M;
                // 0.94 (regola civili_094): per l'est, chi non risponde lo spiegano il posto e l'ora del piano, la quota se il radar la misura, e
                // un piano spiega un'eco sola: quella che il centro ha già messo sotto quel nome (chi arriva prima al confronto). Un'eco in più
                // accanto a un volo già spiegato resta ignota. Due echi alla stessa quota misurata sono invece lo stesso aereo visto due volte (la
                // fusione dei radar non le ha unite): quella è una traccia doppia, non un'eco in più. (Dare il piano all'eco più vicina fra quelle
                // che aspettano il confronto cambierebbe l'impronta del pilota di prova, F207D7839202153C: non fatto, nodo 94)
                if (e_lui && segni_ && est_ && k.codice < 0) {
                    if (k.ha_quota && p.ha_z && std::abs(k.z - p.z) > segni_quota_m_) e_lui = false;
                    if (e_lui && un_piano_)
                        for (const TracciaQuadro& o : tracce_) {
                            if (&o == &k || o.codice >= 0) continue;
                            if (k.ha_quota && o.ha_quota && std::abs(k.z - o.z) <= segni_quota_m_) continue;   // lo stesso aereo, due volte
                            // il piano è già di un'altra eco
                            if (o.stato != Correlazione::correlata || o.nominativo != *p.nominativo) continue;
                            e_lui = false;
                            break;
                        }
                    if (!e_lui) ++dubbi_;
                }
                if (e_lui) {
                    k.stato = Correlazione::correlata;
                    k.nominativo = *p.nominativo;
                    return true;
                }
            }
            return false;
        };
        if (k.stato == Correlazione::in_corso && t >= k.t_decide) {
            if (k.codice == CODICE_VFR) k.stato = Correlazione::vfr;
            else if (!correla()) k.stato = Correlazione::sconosciuta;
        }
        if (k.t_ricontrolla >= 0.0 && t >= k.t_ricontrolla) {
            k.t_ricontrolla = -1.0;
            correla();
        }
        // chi resta senza nome è un problema solo dalla parte nostra: passa il confine, e lo diventa
        if ((k.stato == Correlazione::sconosciuta || k.stato == Correlazione::oltre) && nostro_) k.stato = nostro_(k.x, k.y) ? Correlazione::sconosciuta : Correlazione::oltre;
        // 0.102.1 (regola controllore_01021): un'eco senza risposta che è un volo noto con la risposta persa
        k.risposta_persa = noti_ && !est_ && k.codice < 0 && k.stato == Correlazione::sconosciuta && risposta_persa(k, piani);
        if (k.id_vero == ID_PRIZRAK) {
            prizrak_visto_ = true;
            if (k.stato == Correlazione::sconosciuta) prizrak_sconosciuto_s_ += dt;
        }
    }
}

// 0.102.1 (regola controllore_01021). Le fonti dicono che cosa il controllore ha davanti (dossier 23 §6.7: l'etichetta col codice e il primario
// collegato [A]; senza risposta la sola eco primaria [M]; un'eco «unidentified» è quella osservata ma senza identità [M]) e che un'eco senza
// risposta si spiega col posto del piano e nient'altro (36 §3.3 [M]; 23 §3.10 la correlazione col piano). La procedura per il volo che perde la
// risposta nei dossier non c'è: la condizione qui sotto è PROPOSTA DI GIOCO. Un'eco senza risposta è un volo noto con la risposta persa se:
//  1. viene solo da radar che la vedono oltre la portata del loro secondario (lì nessuno può rispondere, e chi guarda lo sa), e da PERDITA_S
//     nessun radar del centro che la vede dentro la portata del suo l'ha data senza codice: dentro la portata, chi non risponde non è un volo atteso;
//  2. sta dove dice il piano d'un volo atteso, entro MUTO_M (la STIMA che già vale per il guasto annunciato): chi devia dal piano non è spiegato;
//  3. non c'è un'altra eco senza risposta più vicina a quel piano (un piano, un'eco). La traccia col codice di quel piano, se un altro radar
//     del centro la dà, non toglie niente: è lo stesso aereo, che al radar lontano non risponde e a quello vicino sì.
bool QuadroRadar::risposta_persa(const TracciaQuadro& k, const std::vector<PianoDepositato>& piani) const {
    if (t_ - k.t_oltre_ssr > PERDITA_S || t_ - k.t_dentro_ssr <= PERDITA_S) return false;
    for (const PianoDepositato& p : piani) {
        if (!p.atteso || p.codice < 0) continue;
        const double d = std::hypot(p.x - k.x, p.y - k.y);
        if (d >= MUTO_M) continue;
        bool di_un_altra = false;
        for (const TracciaQuadro& o : tracce_)
            if (&o != &k && o.codice < 0 && std::hypot(p.x - o.x, p.y - o.y) < d) di_un_altra = true;
        if (!di_un_altra) return true;
    }
    return false;
}

bool QuadroRadar::ha_un_piano(const TracciaQuadro& k, const std::vector<PianoDepositato>& piani) const {
    if (est_) return false;
    if (k.codice == CODICE_VFR) return true;
    for (const PianoDepositato& p : piani) {
        const double d = std::hypot(p.x - k.x, p.y - k.y);
        if (k.codice >= 0 ? p.codice == k.codice && d < PIANO_M : p.muto && d < MUTO_M) return true;
    }
    return false;
}

int QuadroRadar::quante(Correlazione c) const {
    return static_cast<int>(std::count_if(tracce_.begin(), tracce_.end(), [c](const TracciaQuadro& k) { return k.stato == c; }));
}

std::uint64_t QuadroRadar::impronta() const {
    std::uint64_t h = static_cast<std::uint64_t>(ultimo_);
    for (const TracciaQuadro& k : tracce_) h = (h ^ (static_cast<std::uint64_t>(k.numero) << 3) ^ static_cast<std::uint64_t>(k.stato)) * 1099511628211ull;
    return h;
}

}  // namespace prizrak
