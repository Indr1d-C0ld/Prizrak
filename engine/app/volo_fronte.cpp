// L'operazione aerea di fronte, seconda parte (nodo 101, regola fronte_101; docs/09 E6 e D84; visione §4.1; dossier 05 §2 e §8.2, 06 §6 e
// §8.2, 13 §2.5–§2.6 e §8.5; data/scenari/fronte_101.toml). Tutto vale solo col cielo di guerra, cioè col teatro già in guerra aperta: la sortita
// che apre la guerra («Porta aperta») vola col cielo di prima (decisione D84 dell'utente). Tre cose:
//  - il DISTURBO dei Mi-8PPA (stazione «Azaliya»: 150–250 W, bande centimetriche e decimetriche, passi di 240 MHz [M]) sui radar di scoperta che
//    girano, delle due parti: il rumore a distanza del dossier 06 §6.4, dal lobo principale se il bersaglio sta nella direzione del disturbatore,
//    se no dai lobi laterali (nucleo/radar: DisturboRadar). Aiuta il Prizrak quando il disturbatore gli sta alle spalle rispetto al radar, poco
//    altrove; e acceca anche i radar nostri nelle stesse finestre (13 §2.6: «fuoco amico elettronico»). Lo Yak-28PP e l'A-50 restano fuori:
//    senza dati con fonte (fronte_101.toml);
//  - le DIFESE NATO CONTRO LE ONDATE: un secondo motore coi reparti del nodo 82 che guarda un aereo del Patto alla volta, come le difese del Patto
//    contro la NATO (nodo 84), coi caccia della reazione che hanno la pratica su quell'aereo, e le scorte dei reparti in comune col motore che
//    guarda il Prizrak (come al nodo 98 per il Patto). L'I-HAWK della missione guarda solo il Prizrak;
//  - il FUOCO AMICO AL RIENTRO «fuori dal corridoio o senza IFF» (dossier 05 §8.2), giudicato dalla catena come per il Prizrak (volo_patto.cpp).
// Niente di qui tocca lo stato a regola spenta, né fuori dal cielo di guerra. Il disegno legge soltanto.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nato.hpp"
#include "patto.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr std::uint64_t SALE_RISPONDITORE = 0x9817F0ull;   // lo stesso di volo_guerra.cpp: il risponditore guasto è quello del nodo 98
constexpr std::uint64_t SALE_ONDATE = 0x101ull, SALE_ESITO = 0x101E5ull;

double dal_segmento(double px, double py, const std::array<double, 2>& a, const std::array<double, 2>& b) {
    const double dx = b[0] - a[0], dy = b[1] - a[1], n2 = dx * dx + dy * dy;
    const double s = n2 > 0.0 ? std::clamp(((px - a[0]) * dx + (py - a[1]) * dy) / n2, 0.0, 1.0) : 0.0;
    return std::hypot(a[0] + dx * s - px, a[1] + dy * s - py);
}

// Le scorte in comune fra due motori con gli stessi reparti: ciò che uno ha consumato lo perde anche l'altro, prima la riserva. La stessa regola
// del nodo 98 (volo_guerra.cpp, VoloProva::scorte_in_comune_098), qui per la NATO. I pezzi si accoppiano per nome, nell'ordine: il primo motore
// ha dopo quelli dello scenario le armi di reparto delle colonne, che il secondo non ha
void in_comune(ArmiNato& a, ArmiNato& b, std::vector<std::array<int, 2>>& sa, std::vector<std::array<int, 2>>& sb, std::vector<int>& coppia, int& toccate) {
    if (coppia.size() != b.pezzi().size()) {
        coppia.assign(b.pezzi().size(), -1);
        std::vector<bool> preso(a.pezzi().size(), false);
        for (std::size_t k = 0; k < b.pezzi().size(); ++k)
            for (std::size_t i = 0; i < a.pezzi().size(); ++i)
                if (!preso[i] && a.pezzi()[i].nome == b.pezzi()[k].nome && a.pezzi()[i].sistema == b.pezzi()[k].sistema) {
                    coppia[k] = static_cast<int>(i), preso[i] = true;
                    break;
                }
        sb.clear();
    }
    const std::size_t n = coppia.size();
    const auto tot = [](const PezzoNato& p) { return std::array<int, 2>{p.pronti + p.riserva, p.colpi + p.colpi_riserva}; };
    const auto consuma = [](PezzoNato& p, int missili, int colpi) {
        const int r = std::min(missili, p.riserva);
        p.riserva -= r, missili -= r;
        p.pronti = std::max(p.pronti - missili, 0);
        const int c = std::min(colpi, p.colpi_riserva);
        p.colpi_riserva -= c, colpi -= c;
        p.colpi = std::max(p.colpi - colpi, 0);
    };
    if (sb.size() != n) {
        // il motore delle ondate è appena nato: parte con le scorte che il primo ha adesso, e coi pezzi che il primo ha perso
        sa.assign(n, {}), sb.assign(n, {});
        for (std::size_t k = 0; k < n; ++k) {
            if (coppia[k] < 0) continue;
            const PezzoNato& pa = a.pezzi()[static_cast<std::size_t>(coppia[k])];
            PezzoNato& pb = b.pezzo(static_cast<int>(k));
            const auto ta = tot(pa), tb = tot(pb);
            consuma(pb, std::max(tb[0] - ta[0], 0), std::max(tb[1] - ta[1], 0));
            if (pa.stato == StatoPezzo::fuori_uso) pb.stato = StatoPezzo::fuori_uso;
            sa[k] = tot(pa), sb[k] = tot(pb);
        }
        return;
    }
    for (std::size_t k = 0; k < n; ++k) {
        if (coppia[k] < 0) continue;
        PezzoNato& pa = a.pezzo(coppia[k]);
        PezzoNato& pb = b.pezzo(static_cast<int>(k));
        const auto ta = tot(pa), tb = tot(pb);
        const int ma = std::max(sa[k][0] - ta[0], 0), ca = std::max(sa[k][1] - ta[1], 0);
        const int mb = std::max(sb[k][0] - tb[0], 0), cb = std::max(sb[k][1] - tb[1], 0);
        if (mb > 0 || cb > 0) consuma(pa, mb, cb), ++toccate;
        if (ma > 0 || ca > 0) consuma(pb, ma, ca);
        if (pa.stato == StatoPezzo::fuori_uso) pb.stato = StatoPezzo::fuori_uso;
        if (pb.stato == StatoPezzo::fuori_uso) pa.stato = StatoPezzo::fuori_uso;
        sa[k] = tot(pa), sb[k] = tot(pb);
    }
}
}  // namespace

VoloProva::DatiFronte101 VoloProva::DatiFronte101::carica(const std::string& file) {
    DatiFronte101 d;
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const auto lista = [](const auto& n, std::vector<std::string>& v) {
        if (const auto* a = n.as_array()) {
            v.clear();
            for (const auto& q : *a) v.push_back(q.value_or(std::string{}));
        }
    };
    if (const auto* s = t["disturbo"].as_table()) {
        lista((*s)["missioni"], d.disturbatori);
        d.potenza_w = (*s)["potenza_w"].value_or(d.potenza_w);
        d.guadagno_db = (*s)["guadagno_db"].value_or(d.guadagno_db);
        d.banda_mhz = (*s)["banda_mhz"].value_or(d.banda_mhz);
        d.banda_min_ghz = (*s)["banda_min_ghz"].value_or(d.banda_min_ghz);
        d.banda_max_ghz = (*s)["banda_max_ghz"].value_or(d.banda_max_ghz);
        d.rumore_db = (*s)["rumore_db"].value_or(d.rumore_db);
        d.stazione_m = (*s)["stazione_m"].value_or(d.stazione_m);
        d.portata_m = (*s)["portata_m"].value_or(d.portata_m);
        lista((*s)["radar_bersaglio"], d.radar_bersaglio);
    }
    if (const auto* s = t["ondate"].as_table()) {
        lista((*s)["missioni"], d.ondate);
        d.oltre_confine_m = (*s)["oltre_confine_m"].value_or(d.oltre_confine_m);
        d.letale_per_raggio = (*s)["letale_per_raggio"].value_or(d.letale_per_raggio);
    }
    if (d.potenza_w < 0.0 || d.banda_mhz <= 0.0 || d.banda_max_ghz <= d.banda_min_ghz || d.stazione_m < 0.0 || d.portata_m <= 0.0)
        throw std::runtime_error(file + ": potenza, bande e distanze positive");
    if (d.letale_per_raggio < 0.0 || d.letale_per_raggio > 1.0) throw std::runtime_error(file + ": letale_per_raggio sta fra 0 e 1");
    return d;
}

bool VoloProva::fronte_101_acceso() const { return regole_.fronte_101 && cielo_di_guerra(); }

void VoloProva::fronte_azzera_101() {
    // i radar che restano da un volo all'altro non portano con sé il disturbo del volo di prima
    for (Radar* r : radar_del_teatro_101())
        if (!r->disturbi().empty()) r->disturbi({});
    nato_ondata_.reset();
    nato_ondata_provato_ = false;
    nato_ondata_id_ = 0, ondate_lanci_ = 0, ondate_abbattute_ = 0, ondate_colpite_ = 0, scorte_nato_toccate_ = 0, esiti_ondate_ = 0;
    scorte_nato_a_.clear(), scorte_nato_b_.clear(), coppie_nato_.clear();
    ondate_colpite_id_.clear();
    disturbatori_ora_.clear(), disturbatori_visti_.clear();
    disturbo_s_ = 0.0, radar_disturbati_ = 0;
    if (!dati_fronte_letti_) {
        dati_fronte_letti_ = true;
        dati_fronte_ = DatiFronte101::carica(dati_ + "/scenari/fronte_101.toml");
        finestre_101_.clear();
    }
}

// Un nostro delle ondate al rientro (dossier 05 §8.2): fuori dal corridoio se un guasto o un danno lo fa tornare dritto; il risponditore muto con la
// stessa estrazione del nodo 98, al rientro
VoloProva::Rientro101 VoloProva::rientro_101(const VoloCalendario& v, double t_s) const {
    Rientro101 r;
    if (!v.patto || v.genere != GenereVolo::militare || v.colpito || !v.attivo(t_s)) return r;
    if (std::find(dati_guerra_.ondate.begin(), dati_guerra_.ondate.end(), v.missione) == dati_guerra_.ondate.end()) return r;
    const bool dopo = v.t_sul_bersaglio >= 0.0 && t_s > v.t_sul_bersaglio;
    for (const Forzato101& f : forzati_101_)
        if (f.nominativo == v.nominativo) return dopo ? Rientro101{f.fuori, f.muto} : r;
    if (std::find(forzati_098_.begin(), forzati_098_.end(), v.nominativo) != forzati_098_.end()) return dopo ? Rientro101{true, true} : r;
    r.fuori = (v.imprevisto == Imprevisto::rientro || v.imprevisto == Imprevisto::motore) && t_s >= v.t_imprevisto;
    const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986;
    r.muto = (r.fuori || dopo) && uniforme_nato(seme, SALE_RISPONDITORE, static_cast<std::uint64_t>(v.coda)) < p_risponditore_guasto_099();
    return r;
}

// --- il disturbo ---

std::vector<Radar*> VoloProva::radar_del_teatro_101() {
    std::vector<Radar*> r;
    if (difesa_)
        for (const auto& q : difesa_->radar()) r.push_back(q.get());
    for (const auto& q : radar_civili_) r.push_back(q.get());
    for (const Awacs& a : awacs_)
        if (a.radar) r.push_back(a.radar.get());
    for (ArmiNato* a : {nato_.get(), nato_ondata_.get(), patto_ ? &patto_->armi() : nullptr, patto_nato_ ? &patto_nato_->armi() : nullptr})
        if (a)
            for (Radar* q : a->radar_tutti()) r.push_back(q);
    return r;
}

void VoloProva::disturbo_passo_101() {
    if (!fronte_101_acceso() || !calendario_ || passi_ % 60 != 49) return;
    const DatiFronte101& d = dati_fronte_;
    // le finestre di 240 MHz che coprono le frequenze dei radar NATO di scoperta: una volta per volo
    if (finestre_101_.empty()) {
        std::vector<double> f;
        for (const std::string& n : d.radar_bersaglio) {
            const std::string p = dati_ + "/radar/" + n + ".toml";
            if (std::filesystem::exists(p)) f.push_back(DatiRadar::carica(p).f_ghz);
        }
        std::sort(f.begin(), f.end());
        const double b = d.banda_mhz / 1000.0;
        for (const double q : f)
            if (finestre_101_.empty() || q > finestre_101_.back()[0] + b) finestre_101_.push_back({q, q + b});
        if (finestre_101_.empty()) finestre_101_.push_back({0.0, 0.0});
    }
    // chi emette: un Mi-8PPA in volo, sulla sua orbita
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    disturbatori_ora_.clear();
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size() && !disturbo_spento_101_; ++n) {
        const VoloCalendario& v = voli[n];
        if (!v.patto || v.colpito || !v.attivo(t_s) || std::find(d.disturbatori.begin(), d.disturbatori.end(), v.missione) == d.disturbatori.end()) continue;
        if (t_s < v.t_stacco || t_s > v.t_contatto) continue;
        const PosaVolo p = posa_volo(static_cast<int>(n), t_s, false);
        const auto via = calendario_->via_evento(v.missione);
        double dist = via.size() == 1 ? std::hypot(p.x - via[0][0], p.y - via[0][1]) : 1e18;
        for (std::size_t i = 0; i + 1 < via.size(); ++i) dist = std::min(dist, dal_segmento(p.x, p.y, via[i], via[i + 1]));
        if (dist > d.stazione_m) continue;
        disturbatori_ora_.push_back({p.x, p.y, p.z});
        if (std::find(disturbatori_visti_.begin(), disturbatori_visti_.end(), v.nominativo) == disturbatori_visti_.end()) {
            disturbatori_visti_.push_back(v.nominativo);
            nato_fatti_.push_back({tempo(), "Mi-8PPA " + v.nominativo + " sulla sua orbita: l'Azaliya disturba i radar di scoperta (e anche i nostri, nelle stesse bande)"});
        }
    }
    disturbo_s_ += static_cast<double>(disturbatori_ora_.size());
    // su ogni radar di scoperta che gira con la frequenza in una finestra: i disturbatori che vede (orizzonte e terreno)
    const double presenza = 1.0 / static_cast<double>(finestre_101_.size());
    radar_disturbati_ = 0;
    for (Radar* r : radar_del_teatro_101()) {
        const DatiRadar& q = r->dati();
        const bool in_finestra = std::any_of(finestre_101_.begin(), finestre_101_.end(), [&](const std::array<double, 2>& w) { return q.f_ghz >= w[0] && q.f_ghz <= w[1]; });
        if (q.tipo != TipoRadar::rotante || q.f_ghz < d.banda_min_ghz || q.f_ghz > d.banda_max_ghz || !in_finestra) continue;
        std::vector<DisturboRadar> lista;
        for (const auto& j : disturbatori_ora_) {
            if (std::hypot(j[0] - r->x(), j[1] - r->y()) > d.portata_m || !Radar::linea_di_vista(terreno_, r->x(), r->y(), r->z(), j[0], j[1], j[2])) continue;
            DisturboRadar k;
            k.x = j[0], k.y = j[1], k.z = j[2];
            k.erp_w = d.potenza_w * std::pow(10.0, d.guadagno_db / 10.0);
            k.banda_hz = d.banda_mhz * 1e6;
            k.presenza = presenza;
            k.rumore_db = d.rumore_db;
            lista.push_back(k);
        }
        if (!lista.empty()) ++radar_disturbati_;
        if (!lista.empty() || !r->disturbi().empty()) r->disturbi(std::move(lista));
    }
}

VoloProva::Scoperta101 VoloProva::scoperta_prizrak_101() const {
    Scoperta101 s;
    const auto conta = [&s](const Radar* r) {
        if (!r || r->dati().tipo == TipoRadar::inseguimento) return;
        for (const Passaggio& p : r->storia(1)) {
            ++s.passaggi;
            if (p.disturbo > 0.0) ++s.disturbati;
            if (p.scoperto) {
                ++s.scoperti;
                if (s.primo_t < 0.0 || p.t < s.primo_t) s.primo_t = p.t;
            }
        }
    };
    if (difesa_)
        for (const auto& q : difesa_->radar()) conta(q.get());
    for (const Awacs& a : awacs_) conta(a.radar.get());
    if (nato_)
        for (const PezzoNato& p : nato_->pezzi()) conta(p.ricerca.get());
    return s;
}

// --- le difese NATO contro le ondate ---

void VoloProva::nato_ondate_passo_101(double dt, bool con_cielo) {
    if (!fronte_101_acceso() || !calendario_ || !nato_) return;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    // chi: una volta al secondo. Un aereo del Patto del cielo di guerra, di qua dal confine o appena oltre; si tiene quello che si guarda già,
    // e se no si prende il più dentro, cioè il più lontano dal confine verso ovest (PROPOSTA DI GIOCO: è quello che i reparti hanno davanti)
    if (passi_ % 60 == 51) {
        std::vector<std::pair<int, double>> candidati;   // id, quanto è dentro (metri a ovest del confine; negativo a est)
        for (const VoloCalendario& v : calendario_->voli()) {
            if (!v.patto || v.genere != GenereVolo::militare || v.colpito || !v.attivo(t_s)) continue;
            if (std::find(dati_fronte_.ondate.begin(), dati_fronte_.ondate.end(), v.missione) == dati_fronte_.ondate.end()) continue;
            const PosaVolo p = posa_volo(static_cast<int>(&v - calendario_->voli().data()), t_s, false);
            const double dentro = calendario_->a_est(p.x, p.y) ? -calendario_->dal_confine(p.x, p.y) : calendario_->dal_confine(p.x, p.y);
            if (dentro < -dati_fronte_.oltre_confine_m) continue;
            candidati.push_back({1000 + v.coda, dentro});
        }
        int scelto = 0;
        double meglio = -1e18;
        for (const BersaglioRadar& b : bersagli_cielo_) {
            const auto c = std::find_if(candidati.begin(), candidati.end(), [&b](const auto& q) { return q.first == b.id; });
            if (c == candidati.end()) continue;
            if (b.id == nato_ondata_id_) {
                scelto = b.id;
                break;
            }
            if (c->second > meglio) scelto = b.id, meglio = c->second;
        }
        if (scelto != nato_ondata_id_ && nato_ondata_) nato_ondata_->abbandona();
        nato_ondata_id_ = scelto;
    }
    if (nato_ondata_id_ == 0) return;
    const BersaglioRadar* b = nullptr;
    for (const BersaglioRadar& q : bersagli_cielo_)
        if (q.id == nato_ondata_id_) b = &q;
    if (!b) return;
    if (!nato_ondata_ && !nato_ondata_provato_) {
        nato_ondata_provato_ = true;
        try {
            const bool sensori = regole_.sensori_078 && sensori_dati_;
            SchieramentoNato sch;
            sch.spostati = avv_.reparti, sch.tutte_pronte = avv_.pronte;
            const bool con_sch = !sch.spostati.empty() || sch.tutte_pronte;
            nato_ondata_ = std::make_unique<ArmiNato>(dati_, terreno_, difesa_->seme() ^ SALE_ONDATE, livello_nato(), nullptr, sensori ? &firme_ir_ : nullptr,
                                                      sensori ? &dati_irst_ : nullptr, "nato_fulda.toml", con_sch ? &sch : nullptr);
            nato_ondata_->qualita(parte_qualita(false));
            // per le prove: i reparti in più, in tutti e due i motori, con lo stesso nome
            for (const RepartoProva101& q : reparti_prova_101_) {
                double x = 0, y = 0;
                terreno_.metri(q.lat, q.lon, x, y);
                const std::string nome = "reparto di prova (" + q.sistema + ")";
                for (ArmiNato* a : {nato_.get(), nato_ondata_.get()}) {
                    PezzoNato& p = a->pezzo(a->aggiungi_pezzo(q.sistema, x, y, nome));
                    p.stato = StatoPezzo::in_posizione;
                }
            }
        } catch (const std::exception& e) {
            errore_difesa_ = e.what();
            return;
        }
    }
    if (!nato_ondata_) return;
    MondoNato m = mondo_nato(dt, con_cielo);
    m.prizrak = *b;
    m.altro = true;
    m.cm = nullptr, m.regola_083 = false;
    m.luci_m2 = 0.0, m.postbruciatore = false, m.prizrak_attacca = false;
    std::string tipo = "MIG27";
    for (const VoloCalendario& v : calendario_->voli())
        if (1000 + v.coda == b->id) tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)].id;
    if (const SorgenteIR* s = aereo_aa(b->id)) m.ir = *s;
    else {
        m.ir = {};
        m.ir.id = b->id, m.ir.x = b->x, m.ir.y = b->y, m.ir.z = b->z, m.ir.vx = b->vx, m.ir.vy = b->vy, m.ir.vz = b->vz;
        const double v = std::max(std::sqrt(b->vx * b->vx + b->vy * b->vy + b->vz * b->vz), 1.0);
        m.ir.avanti = {b->vx / v, b->vy / v, b->vz / v};
        m.ir.regime = 1.0, m.ir.apertura_m = 12.0;
        if (sensori_dati_) m.ir.classe = firme_ir_.classe_di(tipo);
    }
    // i caccia della reazione che hanno la pratica su quell'aereo: sparano con le loro armi, se lo schema lo permette (in guerra sì)
    std::vector<CacciaNato> caccia;
    if (reazione_) {
        for (const auto& c : reazione_->caccia()) {
            if (c->patto || c->fase == ReazioneAerea::Fase::in_attesa || c->fase == ReazioneAerea::Fase::decollo) continue;
            if (reazione_->id_vero_pratica(c->pratica) != nato_ondata_id_) continue;
            CacciaNato q;
            q.id = c->id, q.nominativo = c->nominativo;
            q.tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id;
            q.sito = c->sito >= 0 ? reazione_->siti()[static_cast<std::size_t>(c->sito)].id : std::string();
            q.x = c->x, q.y = c->y, q.z = c->z, q.prua = c->prua;
            q.vx = std::sin(c->prua * G) * c->v, q.vy = std::cos(c->prua * G) * c->v, q.vz = c->vz;
            q.radar = c->radar.get();
            q.vede = c->fase == ReazioneAerea::Fase::scorta;
            q.identificato = c->identificato;
            q.rientra = c->fase == ReazioneAerea::Fase::rientro;
            caccia.push_back(std::move(q));
        }
        for (const CacciaNato& c : caccia)
            if (!c.rientra) nato_ondata_->fuoco_caccia(c, m);
    }
    m.caccia = &caccia;
    nato_ondata_->passo(m);
    esiti_ondata_101();
    in_comune(*nato_, *nato_ondata_, scorte_nato_a_, scorte_nato_b_, coppie_nato_, scorte_nato_toccate_);
}

void VoloProva::esiti_ondata_101() {
    const double t = tempo();
    ArmiNato& a = *nato_ondata_;
    for (const EventoNato& e : a.eventi()) {
        switch (e.tipo) {
            case TipoEventoNato::lancio:
                for (int i = 0; i < 4; ++i) effetti_.scia(e.x + i * 1.5, e.y, e.z + 1.0);
                suono_a("esplosione_grande", e.x, e.y, e.z, 2000.0, 0.8);
                lampo(e.x, e.y, e.z, 1200.0, 12.0, 0.8);
                ++ondate_lanci_;
                nato_fatti_.push_back({t, e.chi + " lancia un " + e.arma + " su un aereo del Patto da " + numero(e.distanza / 1000.0, 1) + " km: " + e.perche});
                break;
            case TipoEventoNato::raffica:
                effetti_.fiamma(e.x, e.y, e.z);
                suono_a("esplosione", e.x, e.y, e.z, 800.0, 0.4);
                nato_fatti_.push_back({t, e.chi + " apre il fuoco con " + e.arma + " su un aereo del Patto da " + numero(e.distanza / 1000.0, 1) + " km: " + e.perche});
                break;
            case TipoEventoNato::scoppio:
                effetti_.esplosione(e.x, e.y, e.z, 6.0, false);
                suono_a("esplosione", e.x, e.y, e.z, 2000.0, 0.9);
                lampo(e.x, e.y, e.z, 1200.0, 10.0, 0.25);
                if (e.terzo == 0) esito_ondata_101(nato_ondata_id_, e, a.arma_per_nome(e.arma), false);
                break;
            case TipoEventoNato::colpo_proietto:
                effetti_.esplosione(e.x, e.y, e.z, 1.5, false);
                if (e.terzo == 0) esito_ondata_101(nato_ondata_id_, e, a.arma_per_nome(e.arma), true);
                break;
            case TipoEventoNato::a_secco:
                nato_fatti_.push_back({t, e.chi + ": " + e.perche});
                if (e.categoria == CategoriaNato::caccia && reazione_)
                    for (const auto& c : reazione_->caccia())
                        if (c->nominativo == e.chi) {
                            reazione_->rientra(c->id, t, "scorte finite: rientra");
                            break;
                        }
                break;
            case TipoEventoNato::guida_persa: nato_fatti_.push_back({t, e.arma + " di " + e.chi + ": " + e.perche}); break;
            default: break;
        }
    }
    a.eventi().clear();
    for (const MissileNato& q : a.missili()) {
        double combustione = 0.0;
        for (const auto& f : q.d->fasi) combustione += f.durata;
        if (q.o.t - q.d->ritardo_accensione < combustione) {
            effetti_.fiamma(q.o.x, q.o.y, q.o.z);
            if (passi_ % 2 == 0 && q.d->fumo != "ridotto") effetti_.scia(q.o.x, q.o.y, q.o.z);
        }
    }
    for (const auto& c : a.proietti().colpi())
        if ((passi_ + c.id) % 3 == 0 && c.t < 3.0) effetti_.fiamma(c.x, c.y, c.z);
}

// L'esito su un aereo del Patto: come le difese del Patto su un aereo della NATO (volo_patto.cpp, patto_esito_intruso). Per i missili la distanza
// di scoppio contro il raggio della spoletta; un colpo di cannone a segno lo danneggia, e torna dritto a casa (fuori dal corridoio: STIMA)
void VoloProva::esito_ondata_101(int id, const EventoNato& e, const DatiArma* d, bool proietto) {
    if (!calendario_ || id < 1000) return;
    const double t = tempo();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    bool abbattuto = false;
    if (!proietto) {
        if (!d) return;
        const double raggio = std::max(d->sp.raggio, 1.0), r1 = raggio * dati_fronte_.letale_per_raggio;
        if (e.distanza > raggio) return;
        const double pa = e.distanza <= r1 ? 1.0 : (raggio - e.distanza) / (raggio - r1);
        abbattuto = uniforme_nato(nato_ondata_->seme(), SALE_ESITO, static_cast<std::uint64_t>(++esiti_ondate_)) < pa;
    } else if (std::find(ondate_colpite_id_.begin(), ondate_colpite_id_.end(), id) != ondate_colpite_id_.end()) {
        return;   // già colpito: torna a casa
    }
    for (const auto& v : calendario_->voli()) {
        if (1000 + v.coda != id || !v.attivo(t_s)) continue;
        const std::string chi = v.nominativo;
        if (abbattuto) {
            calendario_->colpito(chi, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
            effetti_.esplosione(e.x, e.y, e.z, 14.0, false);
            rottami_aerei_.push_back({static_cast<float>(e.x), static_cast<float>(e.y)});
            ++ondate_abbattute_;
        } else {
            if (!calendario_->rientra_dritto(chi, t_s)) calendario_->danneggiato(chi, t_s, false);
            ondate_colpite_id_.push_back(id);
            ++ondate_colpite_;
        }
        calendario_toccato_ = true;
        nato_fatti_.push_back({t, e.chi + " con " + e.arma + ": " + chi + " dei nostri " + (abbattuto ? "abbattuto" : "colpito, rientra dritto") + (proietto ? "" : ", scoppio a " + numero(e.distanza, 0) + " m")});
        fatti_cielo_.push_back({FattoCielo::Tipo::caccia, t, e.chi, chi + (abbattuto ? ": abbattuto dalle difese NATO" : ": colpito dalle difese NATO, rientra"), id});
        annota(std::string("DIFESE NATO: ") + (abbattuto ? "ABBATTUTO " : "COLPITO ") + chi);
        break;
    }
}

std::vector<std::string> VoloProva::righe_fronte() const {
    std::vector<std::string> r;
    if (!fronte_101_acceso()) return r;
    if (disturbo_s_ > 0.0) {
        const Scoperta101 s = scoperta_prizrak_101();
        r.push_back("Disturbo amico: i Mi-8PPA hanno emesso per " + std::to_string(static_cast<int>(disturbo_s_ / 60.0 + 0.5)) + " min (sommati). Dei " + std::to_string(s.passaggi) +
                    " passaggi dei radar NATO di scoperta su di te, " + std::to_string(s.disturbati) + " nel disturbo; ti hanno visto " + std::to_string(s.scoperti) + " volte.");
    }
    if (ondate_lanci_ > 0 || ondate_abbattute_ + ondate_colpite_ > 0)
        r.push_back("Le difese NATO contro le ondate: " + std::to_string(ondate_lanci_) + " lanci, " + std::to_string(ondate_abbattute_) + " dei nostri abbattuti, " +
                    std::to_string(ondate_colpite_) + " colpiti che rientrano dritti.");
    if (scorte_nato_toccate_ > 0) r.push_back("Scorte in comune: i reparti NATO che hanno sparato alle ondate hanno avuto meno missili per te.");
    return r;
}

}  // namespace prizrak
