#include "caccia.hpp"
#include "errore.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include "nucleo/terreno.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0, G0 = 9.80665, FT = 0.3048, NM = 1852.0;
// §3.10: una traccia → un ordine del comando di settore 1–2 min dopo che il quadro l'ha dichiarata sconosciuta. Dall'altra parte: numero, prontezza 1, un grado alto: 1–3 min. STIME
constexpr double ORDINE_NATO_S = 60.0, ORDINE_NATO_PIU_S = 60.0, ORDINE_PATTO_S = 60.0, ORDINE_PATTO_PIU_S = 120.0;
constexpr double V_MINIMA_SOSPETTA = 25.0;    // sotto, è una nuvola o un uccello: §3.9
constexpr double ETA_MINIMA_S = 180.0;        // un eco falso dura 30–180 s (data/radar): chi resta sul quadro di più è qualcosa. STIMA, §3.9: «spesso barca, eco, meteo»
constexpr double VIVA_S = 300.0;              // persa tanto, la pratica si chiude: §3.15, Rust
constexpr double TRACCIA_SPARITA_S = 3.0, STESSA_PRATICA_M = 8000.0, DEVIAZIONE_M_S = 100.0, NATA_PRIMA_S = 5.0, V_MASSIMA_TRACCIA = 1200.0;   // 0.82.1: dopo quanto una traccia è sparita; quanto vicino a dove sarebbe la nuova è la stessa, e quanto si allarga col tempo; quanto prima della sparizione può essere nata; oltre che velocità non è un aereo. STIME
constexpr double V_AEREO_M_S = 300.0;   // 0.85: fin dove può essere arrivato un aereo perso dal quadro: non più veloce di così, qualunque cosa dicesse l'ultima battuta. STIMA
constexpr double GCI_NATO_S = 20.0, GCI_PATTO_S = 30.0;   // ogni 10–30 s, ogni 10–60 s: §5.8. Il Patto di linea; gli altri livelli: data/scenari/qualita.toml [gci_patto]
static_assert(GCI_PATTO_S == DatiQualita::GCI_DI_LINEA_S, "la guida da terra del Patto di linea è quella di sempre");
constexpr int PRATICHE_MAX = 2;               // per parte, in aria insieme: STIMA
constexpr double VISTA_GIORNO_M = 5000.0, VISTA_NOTTE_SPENTO_M = 400.0, VISTA_NOTTE_ACCESO_M = 8000.0;   // §3.3: 5–10 s per identificare; §6.8. STIME
constexpr double SCORTA_FIANCO_M = 150.0, SCORTA_DIETRO_M = 1800.0;   // il capo di fianco, il gregario un miglio dietro: §4.6
constexpr double IDENTIFICA_M = 600.0, IDENTIFICA_S = 15.0;
constexpr double PERMESSO_S = 60.0, PERMESSO_PIU_S = 120.0, AVVISO_S = 30.0, AVVISO_PIU_S = 30.0, RAFFICA_S = 12.0;   // §4.5: il caso del 1983 sta tutto in 6 minuti. STIME
constexpr double FUOCO_M = 900.0, P_COLPO = 0.2;   // nessuna balistica: un esito. STIMA
constexpr double CODA_M = 500.0;
constexpr double PROFONDITA_M = 5000.0;   // STIMA: quanto bisogna essere entrati perché qualcuno si alzi
constexpr double SAM_DOPO_AGGANCIO_S = 6.0, SAM_INTERVALLO_S = 12.0;   // STIMA, dalla catena dell'I-HAWK

double angolo(double a) { return std::remainder(a, 360.0); }

std::string a_tre(double gradi) {
    char b[8];
    std::snprintf(b, sizeof b, "%03d", static_cast<int>(std::lround(std::fmod(gradi + 720.0, 360.0))) % 360);
    return b;
}
}  // namespace

ReazioneAerea ReazioneAerea::carica(const std::string& file, const std::string& cartella_radar, const Terreno& terreno, const CalendarioAereo& calendario, std::uint64_t seme, bool radar_veri) {
    toml::table radice;
    try {
        radice = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    ReazioneAerea r;
    r.terreno_ = &terreno;
    r.calendario_ = &calendario;
    r.cartella_radar_ = cartella_radar;
    r.seme_ = seme;
    if (const auto* a = radice["allarme"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            SitoAllarme s;
            s.id = t["id"].value_or(std::string{});
            s.nominativo = t["nominativo"].value_or(std::string{});
            s.radar = t["radar"].value_or(std::string{});
            s.radar_prima = t["radar_fino_alla_0_72_5"].value_or(std::string{});
            if (!radar_veri && !s.radar_prima.empty()) s.radar = s.radar_prima;
            s.base = calendario.indice_base(t["base"].value_or(std::string{}));
            s.tipo = calendario.indice_tipo(t["tipo"].value_or(std::string{}));
            s.patto = t["patto"].value_or(false);
            s.lento = t["lento"].value_or(false);
            s.pronto_s = t["pronto_s"].value_or(s.pronto_s);
            s.pronto_notte_s = t["pronto_notte_s"].value_or(s.pronto_s);
            s.separazione_s = t["separazione_s"].value_or(s.separazione_s);
            s.solo_internazionale_in_pace = t["in_pace_solo_spazio_internazionale"].value_or(false);
            s.autonomia_s = t["autonomia_min"].value_or(90.0) * 60.0;
            r.siti_.push_back(std::move(s));
        }
    if (const auto* a = radice["sam"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            SitoSam s;
            s.id = t["id"].value_or(std::string{});
            s.nome = t["nome"].value_or(std::string{});
            s.radar = t["radar"].value_or(std::string{});
            terreno.metri(t["lat"].value_or(0.0), t["lon"].value_or(0.0), s.x, s.y);
            s.z = terreno.quota(s.x, s.y);
            s.portata_m = t["portata_km"].value_or(25.0) * 1000.0;
            s.minima_m = t["minima_km"].value_or(4.0) * 1000.0;
            s.quota_min_m = t["quota_min_m"].value_or(s.quota_min_m);
            s.quota_max_m = t["quota_max_m"].value_or(s.quota_max_m);
            s.missile_ms = t["missile_ms"].value_or(s.missile_ms);
            s.p_colpo = t["p_colpo"].value_or(s.p_colpo);
            s.missili = t["missili"].value_or(s.missili);
            if (const auto* m = t["modelli"].as_array())
                for (const auto& q : *m) s.modelli.push_back(q.value_or(std::string{}));
            RadarSam rs;
            rs.radar = std::make_unique<Radar>(DatiRadar::carica(cartella_radar + "/" + s.radar + ".toml"), 800 + static_cast<int>(r.sam_.size()), s.x, s.y, s.z);
            rs.radar->accendi(false);
            rs.sito = static_cast<int>(r.sam_.size());
            r.radar_sam_.push_back(std::move(rs));
            r.sam_.push_back(std::move(s));
        }
    for (const BaseMilitare& b : calendario.basi()) r.campi_.push_back({b.nome, b.x, b.y, b.z, b.pista_deg, b.patto, false});
    return r;
}

void ReazioneAerea::piste_vere(const std::vector<Campo>& piste) {
    for (const Campo& q : piste) {
        Campo* vicino = nullptr;
        for (std::size_t i = 0; i < calendario_->basi().size() && i < campi_.size(); ++i)
            if (campi_[i].patto == q.patto && std::hypot(campi_[i].x - q.x, campi_[i].y - q.y) < 6000.0) vicino = &campi_[i];
        if (vicino) {
            const std::string nome = vicino->nome;
            *vicino = q;
            vicino->nome = nome, vicino->vera = true;
        } else {
            campi_.push_back(q);
            campi_.back().vera = true;
        }
    }
}

double ReazioneAerea::caso(std::uint64_t a, std::uint64_t b) const {
    std::uint64_t z = (seme_ * 0x9E3779B97F4A7C15ull) ^ (a * 0xC2B2AE3D27D4EB4Full) ^ (b * 0x165667B19E3779F9ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

void ReazioneAerea::guarda(bool patto, double t, const std::vector<Sospetto>& lista, bool notte) {
    for (const Sospetto& s : lista) {
        // con la tensione alta si guarda prima: i falsi allarmi costano meno di una sorpresa
        const double eta = (tensione_ >= 1.0 ? ETA_MINIMA_S / 3.0 : ETA_MINIMA_S) * prova_tempi_;
        bool gia_sua = false;
        if (correzioni_0821_) {
            // 0.82.1: il quadro ha perso la traccia e ne ha una nuova lì vicino, con un altro numero. Per chi guida è la stessa: la pratica passa al numero
            // nuovo, e chi è in aria resta su quella. Senza, la pratica moriva dopo VIVA_S, la coppia rientrava e ne partiva un'altra da un'altra base
            for (const Pratica& q : pratiche_) gia_sua = gia_sua || (q.patto == patto && q.aperta && q.numero == s.numero);
            if (!gia_sua)
                for (Pratica& q : pratiche_) {
                    if (q.patto != patto || !q.aperta || t - q.t_visto < TRACCIA_SPARITA_S) continue;
                    bool ancora = false;   // la sua traccia è ancora fra le sconosciute (in fondo alla lista, non ancora letta)? Allora non è sparita
                    for (const Sospetto& w : lista) ancora = ancora || w.numero == q.numero;
                    if (ancora) continue;
                    // nata quando quella è sparita, o dopo: una traccia più vecchia lì vicino è un altro aereo
                    // (0.102.2, regola allarme_01022, D91: con l'ora in cui il centro l'ha messa sul quadro. La prima battuta d'una traccia rinata
                    // può essere più vecchia della sparizione: un altro radar l'aveva data alla vecchia)
                    if ((allarme_01022_ && s.t_nata >= 0.0 ? s.t_nata : s.t_prima) < q.t_visto - NATA_PRIMA_S) continue;
                    // e vicino a dove la vecchia sarebbe adesso: 8 km, più quel che un aereo può aver deviato (100 m/s) nel tempo passato. Il quadro
                    // ci mette da uno a tre minuti a dire «sconosciuta» una traccia nuova, e intanto il bersaglio vola
                    const double buio = t - q.t_visto;
                    bool vicina = std::hypot(s.x - (q.x + q.vx * buio), s.y - (q.y + q.vy * buio)) <= STESSA_PRATICA_M + DEVIAZIONE_M_S * buio;
                    // 0.85 (regola caccia_0850, D65): la velocità di una traccia che sta per sparire non vale niente (le ultime battute sono le peggiori: qui
                    // 528 m/s per un aereo in cerchio a 200), e tirata dritta per i minuti del buio porta a cento chilometri da dove l'aereo è davvero.
                    // La traccia nuova nasceva a 3 km dall'ultimo punto e non era riconosciuta: si apriva una seconda pratica, la prima moriva a 300 s
                    // con la coppia appena decollata, e ne partiva un'altra. Chi guida ragiona anche al contrario: dall'ultimo punto visto, fin dove
                    // può essere arrivato un aereo in quel tempo, alla velocità della traccia tenuta fra 100 e 300 m/s. STIMA
                    if (!vicina && caccia_0850_) vicina = std::hypot(s.x - q.x, s.y - q.y) <= STESSA_PRATICA_M + std::clamp(std::hypot(q.vx, q.vy), DEVIAZIONE_M_S, V_AEREO_M_S) * buio;
                    if (!vicina) continue;
                    q.numero = s.numero, q.id_vero = s.id_vero;
                    gia_sua = true;
                    break;
                }
        }
        if (std::hypot(s.vx, s.vy) < V_MINIMA_SOSPETTA || (t - s.t_prima < eta && !gia_sua)) continue;
        // Pochi km oltre il confine non si alza nessuno: si conta. Nel 1985, in un anno, 6 violazioni e 93 avvicinamenti pericolosi (§3.7)
        {
            bool profondo = true;
            for (int a = 0; a < 8 && profondo; ++a) {
                const double r = a * 0.7854, qx = s.x + std::sin(r) * PROFONDITA_M, qy = s.y + std::cos(r) * PROFONDITA_M;
                if (calendario_->a_est(qx, qy) != patto) profondo = false;
            }
            if (!profondo) {
                if (std::find(avvicinati_.begin(), avvicinati_.end(), s.numero) == avvicinati_.end()) {
                    avvicinati_.push_back(s.numero);
                    ++avvicinamenti_;
                    fatti_.push_back({FattoCaccia::Tipo::avvicinamento, t, patto ? "ZGS" : "CRC", "un avvicinamento pericoloso, a pochi km dal confine", s.id_vero});
                }
                continue;
            }
        }
        Pratica* p = nullptr;
        for (Pratica& q : pratiche_)
            if (q.patto == patto && q.numero == s.numero && q.aperta) p = &q;
        // 0.95 (regola errore_095, porta 2): la traccia dell'intruso è sparita da poco, e un'eco civile senza risposta compare vicino: il centro
        // le dà l'identità che aspetta, e la pratica (con chi è in aria) passa a lei. Estratto dal seme e dal numero della traccia nuova
        if (!p && errore_ && civile(s.id_vero)) {
            const double pr = errore_->p_traccia[static_cast<std::size_t>(std::clamp(gradino_errore_, 0, N_GRADINI - 1))];
            for (Pratica& w : pratiche_) {
                if (w.patto != patto || !w.aperta || w.creduta || t - w.t_visto <= TRACCIA_SPARITA_S || t - w.t_visto > errore_->attesa_s) continue;
                const bool intruso = w.id_vero == 1 || (patto && std::find(militari_nato_.begin(), militari_nato_.end(), w.id_vero) != militari_nato_.end());
                if (!intruso || std::hypot(w.x - s.x, w.y - s.y) > errore_->attesa_m) continue;
                if (pr <= 0.0 || caso(static_cast<std::uint64_t>(s.numero) + (patto ? 97000u : 97500u), 97) >= pr) break;
                w.nesso = w.id_vero == 1;
                w.numero = s.numero, w.id_vero = s.id_vero;
                w.creduta = true, w.porta = 2, w.t_creduta = t;
                fatti_.push_back({FattoCaccia::Tipo::traccia_creduta, t, patto ? "ZGS" : "CRC", "la traccia dell'intruso è sparita e un'eco senza risposta compare vicino: le dà la sua identità", s.id_vero});
                p = &w;
                break;
            }
        }
        if (!p) {
            int aperte = 0;
            for (const Pratica& q : pratiche_)
                if (q.patto == patto && q.aperta) ++aperte;
            if (aperte >= PRATICHE_MAX) continue;
            Pratica q;
            q.numero = s.numero, q.patto = patto, q.id_vero = s.id_vero;
            // 0.92 (regola qualita_092): la stessa estrazione, spostata dentro la forbice dalla qualità di quella parte; di linea com'è
            const double u = (patto ? ritardi_patto_ : ritardi_nato_).sposta(caso(static_cast<std::uint64_t>(s.numero) + (patto ? 5000 : 0), 1));
            q.t_ordine = t + (patto ? ORDINE_PATTO_S + ORDINE_PATTO_PIU_S * u : ORDINE_NATO_S + ORDINE_NATO_PIU_S * u) * (tensione_ >= 2.0 ? 0.5 : 1.0) * prova_tempi_;
            q.t_gci = t;
            pratiche_.push_back(q);
            p = &pratiche_.back();
            // 0.95 (regola errore_095, porta 2; docs/10 §4.4): un'eco civile senza risposta che compare vicino a dove il centro ha appena visto un
            // intruso prende l'identità che il centro si aspetta. L'estrazione è del seme e del numero della traccia, e c'è solo per un civile
            if (errore_ && civile(s.id_vero)) {
                const Pratica* attesa = nullptr;
                for (const Pratica& w : pratiche_) {
                    if (&w == p || w.patto != patto || t - w.t_visto > errore_->attesa_s || std::hypot(w.x - s.x, w.y - s.y) > errore_->attesa_m) continue;
                    const bool intruso = w.id_vero == 1 || (patto && std::find(militari_nato_.begin(), militari_nato_.end(), w.id_vero) != militari_nato_.end());
                    if (intruso && (!attesa || w.id_vero == 1)) attesa = &w;
                }
                const double pr = errore_->p_traccia[static_cast<std::size_t>(std::clamp(gradino_errore_, 0, N_GRADINI - 1))];
                if (attesa && pr > 0.0 && caso(static_cast<std::uint64_t>(s.numero) + (patto ? 95000u : 95500u), 95) < pr) {
                    p->creduta = true, p->porta = 2, p->nesso = attesa->id_vero == 1, p->t_creduta = t;
                    fatti_.push_back({FattoCaccia::Tipo::traccia_creduta, t, patto ? "ZGS" : "CRC", "un'eco senza risposta vicino a dove aspettava l'intruso: le dà la sua identità", s.id_vero});
                }
            }
        }
        p->x = s.x, p->y = s.y, p->z = s.z, p->ha_quota = s.ha_quota;
        // 0.82.1: una traccia appena nata può avere una velocità impossibile (due battute di due radar a un istante di distanza): si tiene quella di prima
        if (!correzioni_0821_ || std::hypot(s.vx, s.vy) <= V_MASSIMA_TRACCIA) p->vx = s.vx, p->vy = s.vy;
        p->t_visto = t;
    }
    for (Pratica& p : pratiche_) {
        if (p.patto != patto || !p.aperta) continue;
        if (t - p.t_visto > VIVA_S) {
            // persa: chi è in aria torna a casa. Chi non è ancora partito non parte
            p.aperta = false;
            for (auto& c : caccia_)
                if (&pratiche_[static_cast<std::size_t>(c->pratica)] == &p && c->fase != Fase::rientro) c->fase = Fase::rientro;
            continue;
        }
        if (!p.fatta && t >= p.t_ordine && t - p.t_visto < 30.0) scegli_sito(p, t, notte);
    }
}

void ReazioneAerea::scegli_sito(Pratica& p, double t, bool notte) {
    const double v = std::hypot(p.vx, p.vy);
    // Il Patto: lento, basso e di giorno, un elicottero; veloce o alto, lo zveno (§3.15). La NATO: il più vicino, anche di un'altra nazione (§3.9)
    const bool da_elicottero = p.patto && v < 90.0 && p.z < 1500.0 && !notte;
    int scelto = -1;
    double meglio = 1e30;
    double meglio_tenuta = 1e30;   // 0.93: la più pronta fra le Alarmrotten della Luftwaffe, che in pace sopra la RFT non decollano
    for (std::size_t i = 0; i < siti_.size(); ++i) {
        const SitoAllarme& s = siti_[i];
        if (s.patto != p.patto || (p.patto && s.lento != da_elicottero)) continue;
        bool occupato = false;
        for (const auto& c : caccia_)
            if (c->sito == static_cast<int>(i) && c->fase != Fase::rientro) occupato = true;
        if (occupato) continue;
        const BaseMilitare& b = calendario_->basi()[static_cast<std::size_t>(s.base)];
        const double vel = std::max(calendario_->tipi()[static_cast<std::size_t>(s.tipo)].tas_ms, 1.0);
        const double quando = (notte ? s.pronto_notte_s : s.pronto_s) + std::hypot(b.x - p.x, b.y - p.y) / vel;
        // 0.93 (regola zona_093; dossier 30 §1.2 n. 1): in pace, sopra la RFT, solo americani, britannici (e francesi)
        if (pace_tre_potenze_ && !p.patto && s.solo_internazionale_in_pace && !calendario_->a_est(p.x, p.y)) {
            meglio_tenuta = std::min(meglio_tenuta, quando);
            continue;
        }
        if (quando < meglio) meglio = quando, scelto = static_cast<int>(i);
    }
    if (meglio_tenuta < meglio) ++luftwaffe_a_terra_;
    p.fatta = true;
    if (scelto < 0) return;
    p.sito = scelto;
    const SitoAllarme& s = siti_[static_cast<std::size_t>(scelto)];
    const BaseMilitare& b = calendario_->basi()[static_cast<std::size_t>(s.base)];
    // più coppie in Stufe I, piloti in cabina: 2 minuti invece di 5 (§3.8, §8.1). STIMA
    const double pronto = (notte ? s.pronto_notte_s : s.pronto_s) * (tensione_ >= 1.0 ? 0.5 : 1.0) * prova_tempi_;
    fatti_.push_back({FattoCaccia::Tipo::ordine, t, s.nominativo, (p.patto ? "numero di combattimento alla traccia: decollano da " : "Alpha scramble: decollano da ") + b.nome, p.id_vero});
    const int pratica = static_cast<int>(&p - pratiche_.data());
    for (int i = 0; i < 2; ++i) {
        auto c = std::make_unique<Caccia>();
        c->sito = scelto, c->tipo = s.tipo, c->id = prossimo_id_++, c->pratica = pratica, c->capo = i == 0, c->patto = s.patto;
        char num[8];
        if (s.patto) {
            std::snprintf(num, sizeof num, "%03d", (std::atoi(s.nominativo.c_str()) + i) % 1000);
            c->nominativo = num;
        } else {
            std::snprintf(num, sizeof num, " %02d", i + 1);
            c->nominativo = s.nominativo + num;
        }
        c->x = b.x, c->y = b.y, c->z = b.z, c->prua = b.pista_deg;
        c->t_via = t + pronto + i * s.separazione_s;
        c->t_fine = c->t_via + s.autonomia_s;
        if (!s.radar.empty()) {
            c->radar = std::make_unique<Radar>(DatiRadar::carica(cartella_radar_ + "/" + s.radar + ".toml"), c->id, b.x, b.y, b.z, b.pista_deg);
            c->radar->accendi(false);
        }
        caccia_.push_back(std::move(c));
    }
}

void ReazioneAerea::sospetti(double t, const std::vector<Sospetto>& ovest, const std::vector<Sospetto>& est, bool notte) {
    guarda(false, t, ovest, notte);
    if (corridoio_) guarda(true, t, {}, notte);
    else guarda(true, t, est, notte);
    // la guida da terra: solo con i caccia in aria
    for (Pratica& p : pratiche_) {
        if (!p.aperta || p.sito < 0) continue;
        gci(p, t);
    }
}

double ReazioneAerea::caccia_patto_vicino(double x, double y, double z) const {
    double meglio = 1e18;
    for (const auto& c : caccia_) {
        if (!c->patto || c->fase == Fase::rientro || c->fase == Fase::in_attesa || c->pratica < 0 || !per_il_prizrak(c->pratica)) continue;
        meglio = std::min(meglio, std::hypot(c->x - x, c->y - y, c->z - z));
    }
    return meglio;
}

void ReazioneAerea::richiama_prizrak(double t) {
    for (Pratica& p : pratiche_) {
        if (!p.patto || !p.aperta || p.id_vero != 1) continue;
        p.aperta = false;
        for (auto& c : caccia_)
            if (c->pratica >= 0 && &pratiche_[static_cast<std::size_t>(c->pratica)] == &p && c->fase != Fase::rientro) {
                // 0.84.1: il capo che gli sta accanto lo lascia con la serie 2, lo stacco brusco in salita (a sinistra: è da quella parte che sta)
                if (segnali_ && c->capo && c->fase == Fase::scorta) {
                    c->t_stacco = t, c->stacco_prua = c->prua - ns_.stacco_gradi, c->carrello = false, c->rollio_gesto = 0.0, c->faro = false;
                    RigaVerbale r;
                    r.t = t, r.patto = true, r.chi = c->nominativo, r.gesto = "serie 2: stacco brusco in salita, «puoi proseguire»", r.seguito = "Da terra: «è dei nostri»";
                    verbale_.push_back(std::move(r));
                    FattoCaccia q{FattoCaccia::Tipo::segnale, t, c->nominativo, "serie 2: si stacca in salita, «puoi proseguire»", p.id_vero};
                    q.cabina = "IL CACCIA SI STACCA IN SALITA";
                    fatti_.push_back(std::move(q));
                }
                c->fase = Fase::rientro;
            }
        FraseCaccia f;
        f.canale = "GCI_PATTO";
        f.da_terra = true;
        f.testo = "RIENTRATE, È DEI NOSTRI. NESSUN RAPPORTO";
        frasi_.push_back(std::move(f));
        fatti_.push_back({FattoCaccia::Tipo::confine, t, "KRUG", "è dei nostri: i caccia rientrano", p.id_vero});
    }
}

double ReazioneAerea::gci_patto_s() const { return gci_patto_q_ > 0.0 ? gci_patto_q_ : GCI_PATTO_S; }

void ReazioneAerea::gci(Pratica& p, double t) {
    // 0.99 (regola forbici_099): per il Patto la cadenza della sua qualità (10–60 s, dossier 23 §5.8 [B]); di linea GCI_PATTO_S. La NATO resta
    // fissa: il suo 10–30 s non ha fonte (dossier 38 P8)
    const double ogni = p.patto ? gci_patto_s() : GCI_NATO_S;
    if (t - p.t_gci < ogni) return;
    Caccia* capo = nullptr;
    for (auto& c : caccia_)
        if (c->capo && &pratiche_[static_cast<std::size_t>(c->pratica)] == &p) capo = c.get();
    if (!capo || capo->fase != Fase::vettore) return;
    p.t_gci = t;
    const double dx = p.x - capo->x, dy = p.y - capo->y, d = std::hypot(dx, dy);
    const double rilevamento = std::atan2(dx, dy) / G, prua_b = std::atan2(p.vx, p.vy) / G;
    FraseCaccia f;
    f.da_terra = true;
    if (p.patto) {
        // in metri e km/h: l'unità dice chi parla. Comandi secchi, un elemento per volta: §5.7, §5.12
        f.canale = "GCI_PATTO";
        f.testo = capo->nominativo + ", ROTTA " + a_tre(rilevamento) + ", QUOTA " + std::to_string(static_cast<int>(std::lround((p.ha_quota ? p.z : capo->z) / 100.0)) * 100) + ", DISTANZA " + std::to_string(static_cast<int>(std::lround(d / 1000.0)));
    } else {
        // BOGEY e ANGELS restano in inglese: §5.6, scelta dell'utente del 7/11/2026
        f.canale = "GCI_NATO";
        f.testo = capo->nominativo + ", BOGEY, RILEVAMENTO " + a_tre(rilevamento) + ", DISTANZA " + std::to_string(static_cast<int>(std::lround(d / NM))) + " MIGLIA, " + (p.ha_quota ? "ANGELS " + std::to_string(static_cast<int>(std::lround(p.z / FT / 1000.0))) + ", " : "QUOTA IGNOTA, ") + "PRUA " + a_tre(prua_b);
    }
    frasi_.push_back(std::move(f));
}

void ReazioneAerea::muovi(Caccia& c, double hdg, double z_voluta, double v_voluta, double bank_max, double dt) {
    const TipoAereo& k = calendario_->tipi()[static_cast<std::size_t>(c.tipo)];
    const double roll_s = k.elicottero ? 15.0 : 60.0, acc = k.elicottero ? 2.5 : 10.0;
    const double vz_max = k.elicottero ? 8.0 : 120.0;
    const double errore = angolo(hdg - c.prua);
    const double bank = std::clamp(errore * 2.0, -bank_max, bank_max);
    c.rollio += std::clamp(bank - c.rollio, -roll_s * dt, roll_s * dt);
    c.prua = std::fmod(c.prua + G0 * std::tan(c.rollio * G) / std::max(c.v, 30.0) / G * dt + 360.0, 360.0);
    c.v += std::clamp(v_voluta - c.v, -acc * dt, acc * dt);
    const double suolo = terreno_->quota(c.x, c.y) + (k.elicottero ? 40.0 : 150.0);
    const double vz_vuole = std::clamp((std::max(z_voluta, suolo) - c.z) / 6.0, -vz_max, vz_max);
    c.vz += std::clamp(vz_vuole - c.vz, -25.0 * dt, 25.0 * dt);
    const double pr = c.prua * G;
    c.x += std::sin(pr) * c.v * dt, c.y += std::cos(pr) * c.v * dt, c.z += c.vz * dt;
    c.beccheggio = std::atan2(c.vz, std::max(c.v, 30.0)) / G + 3.0;
}

// 0.82: l'avvisatore radar e il missile visto. Vero se il caccia sta manovrando per difendersi (e allora in questo passo non fa altro)
bool ReazioneAerea::evade(Caccia& c, const Pratica& p, double t, double dt, const std::vector<BersaglioRadar>& tutti, bool notte, double v_lavoro) {
    const auto al_traverso = [&](double x, double y) {
        // mette la minaccia al traverso, dalla parte che chiede meno virata: è la tacca del Doppler per un radar, ed è la curva più stretta per un missile
        const double verso = std::atan2(x - c.x, y - c.y) / G;
        const double a = verso + 90.0, b = verso - 90.0;
        return std::abs(angolo(a - c.prua)) < std::abs(angolo(b - c.prua)) ? a : b;
    };
    // l'avvisatore: agganciato o illuminato dal radar del Prizrak
    const bool agganciato = std::find(agganciati_.begin(), agganciati_.end(), c.id) != agganciati_.end();
    if (agganciato && c.t_rwr < 0.0) c.t_rwr = t;
    if (!agganciato) c.t_rwr = -1.0;
    if (agganciato && t - c.t_rwr >= rwr_reazione_s_) {
        const BersaglioRadar* lui = nullptr;
        for (const BersaglioRadar& q : tutti)
            if (q.id == 1) lui = &q;
        if (!c.rwr_detto) {
            c.rwr_detto = true;
            fatti_.push_back({FattoCaccia::Tipo::rwr, t, c.nominativo, "avvisatore radar: agganciato da un radar di tiro che non conosce. Lo riferisce e manovra", p.id_vero});
            FraseCaccia f;
            f.canale = "GCI_NATO";
            f.x = c.x, f.y = c.y, f.z = c.z;
            f.testo = c.nominativo + ", SPIKED, UNKNOWN RADAR, DEFENDING";
            frasi_.push_back(std::move(f));
        }
        if (lui) {
            c.evade_prua = al_traverso(lui->x, lui->y);
            c.t_evade_fino = std::max(c.t_evade_fino, t + 2.0);
        }
    }
    // un missile contro di lui: lo vede (la fiamma di notte, il fumo di giorno), o glielo dice l'avvisatore se è un semiattivo che lo illumina
    for (const MissileVisto& m : missili_) {
        if (m.bersaglio != c.id) continue;
        // lo vede lui, o glielo dice il gregario che lo vede (la coppia della stessa pratica)
        bool visto = false;
        for (const auto& q : caccia_) {
            if (q->pratica != c.pratica || q->patto != c.patto || q->fase == Fase::in_attesa) continue;
            const double d = std::hypot(std::hypot(m.x - q->x, m.y - q->y), m.z - q->z);
            visto = visto || (notte ? (m.fiamma && d < visto_notte_m_) : d < visto_m_);
        }
        if (!visto && !(m.semiattivo && agganciato)) continue;
        if (!c.missile_detto) {
            c.missile_detto = true;
            fatti_.push_back({FattoCaccia::Tipo::missile_visto, t, c.nominativo, visto ? "vede un missile che gli arriva: rompe" : "l'avvisatore dice lancio: rompe", p.id_vero});
            FraseCaccia f;
            f.canale = "GCI_NATO";
            f.x = c.x, f.y = c.y, f.z = c.z;
            f.testo = c.nominativo + ", MISSILE IN THE AIR, BREAKING";
            frasi_.push_back(std::move(f));
        }
        c.evade_prua = al_traverso(m.x, m.y);
        c.t_evade_fino = std::max(c.t_evade_fino, t + evasione_s_ * 0.25);   // finché lo vede rinnova; poi tiene la virata ancora un poco
    }
    if (t >= c.t_evade_fino) return false;
    // la virata al carico della manovra: l'inclinazione di una virata livellata a quei g
    const double inclinazione = std::acos(1.0 / std::max(evasione_g_, 1.05)) / G;
    muovi(c, c.evade_prua, c.z, v_lavoro, inclinazione, dt);
    if (c.radar) c.radar->posiziona(c.x, c.y, c.z, c.prua);
    return true;
}

const ReazioneAerea::Caccia* ReazioneAerea::trova(int id) const {
    for (const auto& c : caccia_)
        if (c->id == id) return c.get();
    return nullptr;
}

bool ReazioneAerea::colpito(int id, bool abbattuto, double t) {
    for (auto it = caccia_.begin(); it != caccia_.end(); ++it) {
        Caccia& c = **it;
        if (c.id != id || c.fase == Fase::in_attesa) continue;
        const int vero = c.pratica >= 0 ? pratiche_[static_cast<std::size_t>(c.pratica)].id_vero : 0;
        if (abbattuto) {
            fatti_.push_back({FattoCaccia::Tipo::abbattuto, t, c.nominativo, "colpito: cade", vero});
            caccia_.erase(it);
        } else {
            c.danneggiato = true;
            c.fase = Fase::rientro;
            if (c.radar) c.radar->accendi(false);
            fatti_.push_back({FattoCaccia::Tipo::danneggiato, t, c.nominativo, "colpito: rientra danneggiato", vero});
            FraseCaccia f;
            f.canale = "GCI_NATO";
            f.x = c.x, f.y = c.y, f.z = c.z;
            f.testo = c.nominativo + ", MAYDAY, MAYDAY, I AM HIT, RETURNING TO BASE";
            frasi_.push_back(std::move(f));
        }
        return true;
    }
    return false;
}

void ReazioneAerea::rientra(int id, double t, const std::string& perche) {
    for (auto& c : caccia_)
        if (c->id == id && c->fase != Fase::rientro && c->fase != Fase::in_attesa) {
            c->fase = Fase::rientro;
            fatti_.push_back({FattoCaccia::Tipo::scorte, t, c->nominativo, perche, c->pratica >= 0 ? pratiche_[static_cast<std::size_t>(c->pratica)].id_vero : 0});
        }
}

void ReazioneAerea::passo_sam(double t, double dt, const std::vector<BersaglioRadar>& tutti, const FirmaRadar& firma) {
    if (patto_084_) return;   // 0.84: i SAM del Patto, con la traiettoria vera e la catena, stanno in app/patto
    for (RadarSam& q : radar_sam_) {
        const SitoSam& s = sam_[static_cast<std::size_t>(q.sito)];
        // chi deve guardare: un numero di combattimento a portata di quel che gli dice il KP
        const Pratica* scelta = nullptr;
        for (const Pratica& p : pratiche_)
            if (p.patto && p.aperta && p.id_vero == 1 && t >= p.t_ordine && t - p.t_visto < 30.0 && std::hypot(p.x - s.x, p.y - s.y) < s.portata_m * 1.2) scelta = &p;
        if (!scelta) {
            if (q.radar->acceso()) {
                q.radar->insegui(-1);
                q.radar->accendi(false);
            }
            q.t_agganciato = -1.0;
            continue;
        }
        if (!q.radar->acceso()) {
            q.radar->accendi(true);
            q.radar->insegui(scelta->id_vero);
            q.bersaglio = scelta->id_vero;
            q.t_acceso = t;
            fatti_.push_back({FattoCaccia::Tipo::sam_radar, t, s.nome, "accende il radar di tiro", scelta->id_vero});
        }
        q.radar->passo(t, dt, tutti, firma, *terreno_, seme_ ^ static_cast<std::uint64_t>(q.sito + 900));
        const BersaglioRadar* vero = nullptr;
        for (const BersaglioRadar& b : tutti)
            if (b.id == q.bersaglio) vero = &b;
        const bool traccia = vero && q.radar->traccia(q.bersaglio);
        if (traccia && q.t_agganciato < 0.0) q.t_agganciato = t;
        if (!traccia) q.t_agganciato = -1.0;
        // Un missile in volo: nessuna traiettoria, un tempo e un esito. Se il radar l'ha perso, è perso
        if (q.t_arrivo >= 0.0 && t >= q.t_arrivo) {
            q.t_arrivo = -1.0;
            const std::uint64_t n = static_cast<std::uint64_t>(q.lanciati);
            const bool colpito = traccia && caso(static_cast<std::uint64_t>(q.sito) + 2000, n) < s.p_colpo;
            if (colpito) ++colpi_;
            fatti_.push_back({colpito ? FattoCaccia::Tipo::sam_colpito : FattoCaccia::Tipo::sam_mancato, t, s.nome, colpito ? "il missile è arrivato" : "il missile è passato", q.bersaglio});
        }
        // Il lancio: serve l'ordine. In pace non parte mai per primo (§8.5, 4b): solo dopo che il caccia ha già sparato. In guerra sì
        const bool autorizzato = guerra_ || scelta->avvisi >= 3;
        if (autorizzato && traccia && t - q.t_agganciato >= SAM_DOPO_AGGANCIO_S && q.t_arrivo < 0.0 && t >= q.t_prossimo && q.lanciati < s.missili) {
            const double d = std::hypot(vero->x - s.x, vero->y - s.y);
            const double su = vero->z - s.z;
            if (d >= s.minima_m && d <= s.portata_m && su >= s.quota_min_m && su <= s.quota_max_m) {
                ++q.lanciati;
                q.t_arrivo = t + std::hypot(d, su) / s.missile_ms;
                q.t_prossimo = q.t_arrivo + SAM_INTERVALLO_S;
                fatti_.push_back({FattoCaccia::Tipo::sam_lancio, t, s.nome, "lancia", q.bersaglio});
                FraseCaccia f;
                f.da_terra = true;
                f.canale = "GCI_PATTO";
                f.testo = s.nome + ", LANCIO, BERSAGLIO " + std::to_string(scelta->numero);
                frasi_.push_back(std::move(f));
            }
        }
    }
}

void ReazioneAerea::passo(double t, double dt, const std::vector<BersaglioRadar>& tutti, const FirmaRadar& firma, double visibilita_m, bool notte, bool bersaglio_acceso) {
    passo_sam(t, dt, tutti, firma);
    for (auto it = caccia_.begin(); it != caccia_.end();) {
        Caccia& c = **it;
        Pratica& p = pratiche_[static_cast<std::size_t>(c.pratica)];
        const SitoAllarme& s = siti_[static_cast<std::size_t>(c.sito)];
        const TipoAereo& k = calendario_->tipi()[static_cast<std::size_t>(c.tipo)];
        const BaseMilitare& b = calendario_->basi()[static_cast<std::size_t>(s.base)];
        const double v_lavoro = k.elicottero ? k.tas_ms : k.tas_ms * 1.15;   // 450–540 kt: §3.10
        const double v_min = k.elicottero ? 20.0 : 90.0;
        const auto dalla_mia_parte = [&](double x, double y) { return calendario_->a_est(x, y) == c.patto; };
        if (c.fase == Fase::in_attesa) {
            if (t < c.t_via) {
                ++it;
                continue;
            }
            c.fase = Fase::decollo;
            fatti_.push_back({FattoCaccia::Tipo::decollo, t, c.nominativo, "decolla da " + b.nome, p.id_vero});
        }
        if (t > c.t_fine && c.fase != Fase::rientro) {
            c.fase = Fase::rientro;
            fatti_.push_back({FattoCaccia::Tipo::rientro, t, c.nominativo, "carburante: rientra", p.id_vero});
        }
        // Il decollo: col postbruciatore, o un elicottero che si alza
        if (c.fase == Fase::decollo) {
            if (k.elicottero) {
                muovi(c, c.prua, b.z + 100.0, 5.0, 0.0, dt);
                if (c.z > b.z + 60.0) c.fase = Fase::vettore;
            } else {
                c.v += 18.0 * dt;
                const double pr = c.prua * G;
                c.x += std::sin(pr) * c.v * dt, c.y += std::cos(pr) * c.v * dt;
                if (c.v > 90.0) c.vz = std::min(c.vz + 15.0 * dt, 80.0);
                c.z += c.vz * dt;
                c.beccheggio = c.v > 90.0 ? 15.0 : 0.0;
                if (c.z > b.z + 300.0) {
                    c.fase = Fase::vettore;
                    if (c.capo) {
                        FraseCaccia f;
                        f.canale = c.patto ? "GCI_PATTO" : "GCI_NATO";
                        f.x = c.x, f.y = c.y, f.z = c.z;
                        f.testo = c.patto ? c.nominativo + ", DECOLLO FATTO, COPPIA" : (s.nominativo + ", " + c.nominativo + ", AIRBORNE, ANGELS 5, WITH TWO");
                        frasi_.push_back(std::move(f));
                    }
                }
            }
            ++it;
            continue;
        }
        // 0.82: chi è agganciato o vede un missile si difende, e intanto non fa altro
        if (nato_082_ && !c.patto && evade(c, p, t, dt, tutti, notte, v_lavoro)) {
            ++it;
            continue;
        }
        // Il bersaglio vero: serve solo a sapere che cosa si vede quando ci si arriva
        const BersaglioRadar* vero = nullptr;
        for (const BersaglioRadar& q : tutti)
            if (q.id == p.id_vero) vero = &q;
        if (c.fase == Fase::vettore) {
            if (p.aperta && p.t_visto + VIVA_S > t) {
                // la guida è sulla traccia: dov'era, più dove andava. L'errore del quadro è quello che è
                double mira_x = p.x + p.vx * (t - p.t_visto), mira_y = p.y + p.vy * (t - p.t_visto), mira_z = p.ha_quota ? p.z : (k.elicottero ? 200.0 : 3000.0);
                bool radar_vicino = false;
                double v_va = v_lavoro;
                const double d0 = std::hypot(mira_x - c.x, mira_y - c.y);
                // il suo radar, se c'è e se serve: la fisica del radar a terra, col naso dell'aereo. Se ha una traccia che non risponde lì vicino, si fida di quella
                if (c.radar) {
                    const bool serve = d0 < 150000.0;
                    if (serve != c.radar->acceso()) c.radar->accendi(serve);
                    c.radar->posiziona(c.x, c.y, c.z, c.prua);
                    if (serve) {
                        c.radar->passo(t, dt, tutti, firma, *terreno_, seme_ ^ static_cast<std::uint64_t>(c.id));
                        std::vector<TracciaRadar> viste;
                        c.radar->tracce(viste);
                        const TracciaRadar* meglio = nullptr;
                        double dm = 15000.0;
                        for (const TracciaRadar& q : viste)
                            if (q.codice < 0 && std::hypot(q.x - mira_x, q.y - mira_y) < dm) dm = std::hypot(q.x - mira_x, q.y - mira_y), meglio = &q;
                        // 0.84.2: chi si stava avvicinando in coda col solo radar e resta senza il contatto per qualche secondo l'ha perso
                        if (segnali_0842_ && c.radar_vicino_detto) {
                            if (meglio) c.t_radar_perso = -1.0;
                            else if (c.t_radar_perso < 0.0) c.t_radar_perso = t;
                            else if (t - c.t_radar_perso > ns_.radar_perso_s) radar_fallito(c, p, t, "ha perso il contatto radar mentre si avvicinava in coda: lo riferisce e torna alla guida da terra", ", CONTATTO PERSO, NON L'HO VISTO", ", CONTACT LOST, NO VISUAL");
                        }
                        if (meglio) {
                            mira_x = meglio->x, mira_y = meglio->y, mira_z = meglio->z;
                            // 0.84.1 (D63): di notte, col solo contatto radar, il capo non gli passa accanto senza vederlo: si mette in coda alla traccia
                            // (0.84.2: non subito dopo un tentativo fallito)
                            if (segnali_ && notte && c.capo && !k.elicottero && std::hypot(meglio->x - c.x, meglio->y - c.y) < ns_.radar_vicino_m && !(segnali_0842_ && t < c.t_radar_riprova)) radar_vicino = true;
                            if (!c.contatto_radar && c.capo) {
                                c.contatto_radar = true;
                                fatti_.push_back({FattoCaccia::Tipo::radar, t, c.nominativo, "contatto sul radar di bordo a " + std::to_string(static_cast<int>(std::lround(std::hypot(meglio->x - c.x, meglio->y - c.y) / 1000.0))) + " km", p.id_vero});
                                FraseCaccia f;
                                f.canale = c.patto ? "GCI_PATTO" : "GCI_NATO";
                                f.x = c.x, f.y = c.y, f.z = c.z;
                                f.testo = c.nominativo + (c.patto ? ", BERSAGLIO SUL RADAR" : ", JUDY");
                                frasi_.push_back(std::move(f));
                            }
                        }
                    }
                }
                const double d = std::hypot(mira_x - c.x, mira_y - c.y);
                const double tempo = std::min(d / std::max(v_lavoro, 1.0), 45.0);
                double hdg = std::atan2(mira_x + p.vx * tempo - c.x, mira_y + p.vy * tempo - c.y) / G;
                // il gregario un po' indietro e di lato: non serve altro, finché non si vede niente
                if (!c.capo) hdg += 3.0;
                // in alto fino a 60 km, poi alla quota che si sa
                const double z_v = k.elicottero ? mira_z : d > 60000.0 ? std::max(mira_z, 6000.0) : mira_z;
                // Non si passa il confine: si resta di qua e si aspetta
                const double avanti_x = c.x + std::sin(hdg * G) * c.v * 40.0, avanti_y = c.y + std::cos(hdg * G) * c.v * 40.0;
                if (radar_vicino) {
                    // 0.84.1 (D63; dossier 37 §3.1, §4.2): ha il contatto radar e non la vista. Punta dritto sul contatto e regola la velocità sulla
                    // distanza (quella del bersaglio la sa da terra): finisce in coda a mezzo chilometro. Accende un faro e lo riferisce: da lì, se il
                    // bersaglio gli sta nel fascio, lo vede
                    hdg = std::atan2(mira_x - c.x, mira_y - c.y) / G;
                    // 0.84.2: il faro arriva fin dove la visibilità lo lascia arrivare, e in coda ci si mette più vicini di così; ma a un aereo
                    // che non si vede non ci si mette addosso: se il fascio è più corto di quel minimo, non si può fare
                    const double portata = segnali_0842_ ? std::min(ns_.vista_faro_m, ns_.faro_visibilita * visibilita_m) : ns_.vista_faro_m;
                    const double coda = segnali_0842_ ? std::min(ns_.radar_coda_m, 0.7 * portata) : ns_.radar_coda_m;
                    v_va = std::clamp(std::hypot(p.vx, p.vy) + (std::hypot(mira_x - c.x, mira_y - c.y) - coda) / 8.0, v_min, k.tas_ms * 1.3);
                    if (segnali_0842_ && coda < ns_.coda_minima_m) {
                        radar_fallito(c, p, t, "ha il contatto radar, ma con questa visibilità il faro non arriva a un aereo spento senza andargli addosso: non si avvicina, lo riferisce", ", CONTATTO RADAR, VISIBILITÀ SCARSA, NON POSSO AVVICINARMI", ", RADAR CONTACT, UNABLE TO CLOSE, POOR VISIBILITY");
                    } else if (segnali_0842_ && c.radar_vicino_detto && t - c.t_radar_vicino > ns_.radar_coda_s) {
                        radar_fallito(c, p, t, "in coda col solo radar da due minuti senza trovarlo nel fascio del faro: lo riferisce e torna alla guida da terra", ", NON LO TROVO, È SPENTO", ", NO VISUAL, HE IS BLACKED OUT");
                    } else if (!c.radar_vicino_detto) {
                        c.t_radar_vicino = t, c.t_radar_perso = -1.0;
                        c.radar_vicino_detto = true, c.faro = true;
                        fatti_.push_back({FattoCaccia::Tipo::radar, t, c.nominativo, "ha il contatto radar e non lo vede: accende il faro, si avvicina in coda e lo riferisce", p.id_vero});
                        FraseCaccia f;
                        f.canale = c.patto ? "GCI_PATTO" : "GCI_NATO";
                        f.x = c.x, f.y = c.y, f.z = c.z;
                        f.testo = c.nominativo + (c.patto ? ", CONTATTO RADAR, NON LO VEDO, MI AVVICINO COL FARO" : ", RADAR CONTACT, NO VISUAL, CLOSING");
                        frasi_.push_back(std::move(f));
                        if (p.id_vero == 1) nota_verbale(c, p, t, "di notte ha il contatto radar e non la vista: accende il faro e si avvicina in coda");
                    }
                }
                if (!dalla_mia_parte(avanti_x, avanti_y) || !dalla_mia_parte(c.x, c.y)) hdg = std::atan2(b.x - c.x, b.y - c.y) / G;
                muovi(c, hdg, z_v, v_va, k.elicottero ? 30.0 : 60.0, dt);
                // arrivato e non c'è niente: un eco falso, o se n'è andato
                if (!vero) {
                    if (d < 5000.0 && c.t_vicino < 0.0) c.t_vicino = t;
                    if (c.t_vicino >= 0.0 && t - c.t_vicino > 90.0) {
                        if (c.capo) fatti_.push_back({FattoCaccia::Tipo::niente, t, c.nominativo, "sul punto, niente in vista: rientra", p.id_vero});
                        c.fase = Fase::rientro;
                    }
                }
            } else {
                // persa: gira in cerchio dov'è, poi a casa (la pratica chiusa lo manda)
                muovi(c, c.prua + 40.0, c.z, v_lavoro * 0.8, 30.0, dt);
            }
            // gli occhi
            if (vero) {
                const double dx = vero->x - c.x, dy = vero->y - c.y, dz = vero->z - c.z, d = std::sqrt(dx * dx + dy * dy + dz * dz);
                const bool e_lui = vero->id == 1;
                double luce = !notte ? VISTA_GIORNO_M : (e_lui && !bersaglio_acceso ? VISTA_NOTTE_SPENTO_M : VISTA_NOTTE_ACCESO_M);
                // 0.84.1 (D63): nel fascio del faro lo si vede anche spento. E il gregario, di notte, sta col capo che lo vede
                if (segnali_ && !segnali_0842_ && notte && c.faro && std::abs(angolo(std::atan2(dx, dy) / G - c.prua)) < ns_.faro_gradi) luce = std::max(luce, ns_.vista_faro_m);
                if (segnali_0842_ && notte && c.faro) {
                    // 0.84.2: il fascio arriva fin dove la visibilità lo lascia arrivare (in foschia si disperde), e un aereo spento va tenuto nel
                    // fascio qualche secondo prima che l'occhio lo trovi
                    const double portata = std::min(ns_.vista_faro_m, ns_.faro_visibilita * visibilita_m);
                    const bool nel_fascio = std::abs(angolo(std::atan2(dx, dy) / G - c.prua)) < ns_.faro_gradi && d < portata && d >= luce;
                    if (!nel_fascio) c.t_faro_dentro = -1.0;
                    else if (c.t_faro_dentro < 0.0) c.t_faro_dentro = t;
                    else if (t - c.t_faro_dentro >= ns_.faro_trova_s) luce = portata;
                }
                bool col_capo = false;
                if (segnali_ && notte && !c.capo)
                    for (const auto& q : caccia_) col_capo = col_capo || (q->capo && q->pratica == c.pratica && q->patto == c.patto && q->fase == Fase::scorta && d < 3000.0);
                if (col_capo || (d < std::min(luce, visibilita_m) && std::abs(angolo(std::atan2(dx, dy) / G - c.prua)) < 80.0 && Radar::linea_di_vista(*terreno_, c.x, c.y, c.z, vero->x, vero->y, vero->z))) {
                    c.fase = Fase::scorta;
                    c.t_vista = t;
                    if (segnali_) c.atto = p.rifiuto ? Caccia::Atto::avvisi : Caccia::Atto::arrivo, c.t_atto = t, c.sul_posto = false;
                    if (c.capo) {
                        fatti_.push_back({FattoCaccia::Tipo::in_vista, t, c.nominativo, "lo vede a " + std::to_string(static_cast<int>(std::lround(d))) + " m", p.id_vero});
                        // 0.84.2: che un caccia l'abbia visto, il pilota del Prizrak lo può sapere solo se quel caccia lui lo vede
                        if (segnali_0842_ && e_lui) fatti_.back().visibile = dalla_cabina(c, *vero, {notte, bersaglio_acceso, visibilita_m}).visto;
                        FraseCaccia f;
                        f.canale = c.patto ? "GCI_PATTO" : "GCI_NATO";
                        f.x = c.x, f.y = c.y, f.z = c.z;
                        f.testo = c.nominativo + (c.patto ? ", BERSAGLIO IN VISTA" : ", TALLY ONE");
                        frasi_.push_back(std::move(f));
                    }
                }
            }
        } else if (c.fase == Fase::scorta) {
            if (!vero) {
                c.fase = Fase::vettore;
                ++it;
                continue;
            }
            if (segnali_ && !k.elicottero) {
                // 0.84.1: le tre fasi e lo scambio dei segnali (dossier 37). Gli elicotteri restano com'erano: affiancano e tirano i razzi
                scorta_0841(c, p, *vero, t, dt, {notte, bersaglio_acceso, visibilita_m});
                ++it;
                continue;
            }
            const double vb = std::hypot(vero->vx, vero->vy), prb = std::atan2(vero->vx, vero->vy);
            const double ax = std::sin(prb), ay = std::cos(prb), dx = std::cos(prb), dy = -std::sin(prb);
            // il capo di fianco, il gregario dietro. Il Patto, se deve sparare, si mette dietro
            const bool in_coda = c.capo && ((c.patto && p.avvisi >= 2) || (!c.patto && nato_082_ && fuoco_nato_ && vero->id == 1));
            const double slot_x = vero->x + (in_coda ? -ax * CODA_M : c.capo ? dx * SCORTA_FIANCO_M : -ax * SCORTA_DIETRO_M), slot_y = vero->y + (in_coda ? -ay * CODA_M : c.capo ? dy * SCORTA_FIANCO_M : -ay * SCORTA_DIETRO_M);
            const double d_slot = std::hypot(slot_x - c.x, slot_y - c.y), d = std::hypot(std::hypot(vero->x - c.x, vero->y - c.y), vero->z - c.z);
            const double avanti = (slot_x - c.x) * std::sin(c.prua * G) + (slot_y - c.y) * std::cos(c.prua * G);
            const double v_vuole = std::clamp(vb + avanti / 8.0, v_min, k.elicottero ? k.tas_ms : k.tas_ms * 1.3);
            const double hdg = d_slot > 400.0 ? std::atan2(slot_x + vero->vx * 5.0 - c.x, slot_y + vero->vy * 5.0 - c.y) / G : prb / G;
            muovi(c, hdg, vero->z, v_vuole, k.elicottero ? 30.0 : 70.0, dt);
            // chi ha la vista, se resta a portata la tiene
            const bool lui = vero->id == 1;
            const double luce = !notte ? VISTA_GIORNO_M : (lui && !bersaglio_acceso ? VISTA_NOTTE_SPENTO_M : VISTA_NOTTE_ACCESO_M);
            if (d > std::min(luce, visibilita_m) * 1.5) {
                if (c.t_perso < 0.0) c.t_perso = t;
                if (t - c.t_perso > 20.0) {
                    c.fase = Fase::vettore;
                    c.t_perso = -1.0;
                    if (c.capo) fatti_.push_back({FattoCaccia::Tipo::niente, t, c.nominativo, "l'ha perso di vista", p.id_vero});
                }
            } else {
                c.t_perso = -1.0;
            }
            // Oltre il confine non si insegue: si rientra. §4.5, e per la NATO la Buffer Zone
            if (!dalla_mia_parte(vero->x, vero->y)) {
                if (c.capo) fatti_.push_back({FattoCaccia::Tipo::confine, t, c.nominativo, "oltre il confine: non lo segue", p.id_vero});
                c.fase = Fase::rientro;
                ++it;
                continue;
            }
            if (c.capo && d < IDENTIFICA_M) {
                if (c.t_vicino < 0.0) c.t_vicino = t;
                if (!c.identificato && t - c.t_vicino > IDENTIFICA_S) {
                    c.identificato = true;
                    // un aereo vero che non ha il transponder: si capisce e si torna. Il Prizrak: un tipo che non è in nessun libro, e la foto
                    fatti_.push_back({FattoCaccia::Tipo::identificato, t, c.nominativo, lui ? "non sa dire che tipo sia: lo fotografa" : "un aereo noto: fine", p.id_vero});
                    FraseCaccia f;
                    f.canale = "SOCCORSO";
                    f.x = c.x, f.y = c.y, f.z = c.z;
                    f.evento = EventoRadio::intercetta;
                    f.testo = lui ? "AEREO NON IDENTIFICATO, QUI " + c.nominativo + ", SUL TUO FIANCO, CALL SIGN, CALL SIGN" : c.nominativo + ", NESSUN PROBLEMA";
                    if (segnali_0842_ && c.patto) {
                        // 0.84.2: dal lato del Patto nessuno usa 121,5 (37 §8, S8): l'elicottero, come il caccia, parla col suo posto di guida
                        f.canale = "GCI_PATTO", f.evento = EventoRadio::gci;
                        f.testo = c.nominativo + (lui ? ", TIPO SCONOSCIUTO, NON RISPONDE" : ", AEREO NOTO, NESSUN PROBLEMA");
                    }
                    frasi_.push_back(std::move(f));
                    if (!lui) {
                        // Un aereo noto. Se ha un guasto gli si sta accanto fino all'atterraggio (il MiG-23 del 1989, §4.6): se no, fine
                        bool nei_guai = false;
                        if (vero->id >= 1000)
                            for (const VoloCalendario& w : calendario_->voli())
                                if (w.coda == vero->id - 1000 && w.imprevisto != Imprevisto::niente && w.imprevisto != Imprevisto::guasto_a_terra && w.imprevisto != Imprevisto::uccello) nei_guai = true;
                        if (nei_guai) {
                            fatti_.push_back({FattoCaccia::Tipo::scorta, t, c.nominativo, "ha un guasto: lo accompagna", p.id_vero});
                        } else {
                            for (auto& a : caccia_)
                                if (a->pratica == c.pratica) a->fase = Fase::rientro;
                            p.aperta = false;
                        }
                    }
                }
            }
            // Il Patto a casa sua: prima il permesso, poi i razzi per farlo atterrare, una raffica di sbarramento, e se non basta si spara. Contro un civile no: lo escludono le regole (§3.13). Mai dalla NATO
            if (c.capo && c.patto && lui) {
                if (p.t_permesso < 0.0 && d < 2500.0) {
                    p.t_permesso = t + PERMESSO_S + PERMESSO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero) + 77, 3));
                    FraseCaccia f;
                    f.canale = "GCI_PATTO";
                    f.x = c.x, f.y = c.y, f.z = c.z;
                    f.testo = c.nominativo + ", SONO VICINO, NON RISPONDE, CHE COSA FACCIO";
                    frasi_.push_back(std::move(f));
                }
                if (p.t_permesso >= 0.0 && t >= p.t_permesso && t >= p.t_avviso && d < 2500.0) {
                    const bool dietro = std::abs(angolo(std::atan2(vero->x - c.x, vero->y - c.y) / G - c.prua)) < 25.0 && d < FUOCO_M;
                    const std::uint64_t n = static_cast<std::uint64_t>(p.avvisi) + 1;
                    FraseCaccia f;
                    f.da_terra = true;
                    f.canale = "GCI_PATTO";
                    if (p.avvisi == 0) {
                        fatti_.push_back({FattoCaccia::Tipo::razzi, t, c.nominativo, "razzi davanti a lui: atterra", p.id_vero});
                        f.testo = c.nominativo + ", LAVORO AUTORIZZO, RAZZI, FALLO ATTERRARE";
                        frasi_.push_back(f);
                        ++p.avvisi;
                        p.t_avviso = t + AVVISO_S + AVVISO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero), n));
                    } else if (p.avvisi == 1) {
                        fatti_.push_back({FattoCaccia::Tipo::raffica, t, c.nominativo, "raffica di sbarramento", p.id_vero});
                        f.testo = c.nominativo + ", RAFFICA, DAVANTI";
                        frasi_.push_back(f);
                        ++p.avvisi;
                        p.t_avviso = t + AVVISO_S + AVVISO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero), n));
                    } else if (patto_084_) {
                        // 0.84: niente esito estratto. Segnali, razzi e raffica sono stati ignorati: arriva l'ordine, e da qui il caccia usa le
                        // armi vere (app/patto), se la catena glielo lascia fare. Una volta sola
                        if (!p.fuoco_ordinato) {
                            p.fuoco_ordinato = true;
                            ++p.avvisi;
                            f.testo = c.nominativo + ", DISTRUGGA";
                            frasi_.push_back(f);
                            fatti_.push_back({FattoCaccia::Tipo::fuoco, t, c.nominativo, "ordine di fuoco: non ha risposto ai segnali, ai razzi né alla raffica", p.id_vero});
                        }
                    } else if (dietro) {
                        ++p.avvisi;
                        p.t_avviso = t + RAFFICA_S;
                        const bool colpito = caso(static_cast<std::uint64_t>(p.numero) + 1000, n) < P_COLPO;
                        if (colpito) ++colpi_;
                        if (p.avvisi == 3) {
                            f.testo = c.nominativo + ", DISTRUGGA";
                            frasi_.push_back(f);
                        }
                        fatti_.push_back({colpito ? FattoCaccia::Tipo::colpito : FattoCaccia::Tipo::fuoco, t, c.nominativo, colpito ? "fuoco mirato: a segno" : "fuoco mirato", p.id_vero});
                    }
                }
            }
        } else {
            // Rientro: alla sua base. Arrivato, è finita
            if (c.radar) c.radar->accendi(false);
            if (segnali_) c.luci = c.faro = c.carrello = false, c.rollio_gesto = 0.0;
            if (segnali_ && c.t_stacco >= 0.0 && t - c.t_stacco < ns_.stacco_s) {
                // 0.84.1, serie 2: lo stacco brusco, una virata in salita di 90° o più, dalla parte che non taglia la rotta dell'altro
                muovi(c, c.stacco_prua, c.z + ns_.stacco_su_m, std::max(c.v, v_min), 75.0, dt);
                ++it;
                continue;
            }
            const double d = std::hypot(b.x - c.x, b.y - c.y);
            // 0.82 (D49): danneggiato torna piano e più basso
            const double zoppo = c.danneggiato ? 0.7 : 1.0;
            muovi(c, std::atan2(b.x - c.x, b.y - c.y) / G, d > 30000.0 ? (k.elicottero ? b.z + 150.0 : 6000.0 * (c.danneggiato ? 0.5 : 1.0)) : b.z + std::max(d * 0.05, 50.0), k.elicottero ? k.tas_ms : std::clamp(d / 100.0, 80.0, k.tas_ms * zoppo), k.elicottero ? 30.0 : 45.0, dt);
            if (d < 800.0) {
                it = caccia_.erase(it);
                continue;
            }
        }
        ++it;
    }
    radio_ = 0;   // 0.84.2: la frase per radio valeva per questo passo
}

// 0.84.2 (regola segnali_0842; D63): l'avvicinamento in coda col solo radar a un aereo spento non è riuscito. Spegne il faro, lo riferisce,
// torna alla guida da terra e riprova più tardi; dopo tre volte rinuncia a trovarlo così
void ReazioneAerea::radar_fallito(Caccia& c, const Pratica& p, double t, const std::string& fatto, const std::string& frase_patto, const std::string& frase_nato) {
    ++c.radar_tentativi;
    const bool basta = c.radar_tentativi >= 3;
    c.faro = false, c.radar_vicino_detto = false, c.t_radar_perso = -1.0, c.t_faro_dentro = -1.0;
    c.t_radar_riprova = basta ? 1e18 : t + ns_.radar_riprova_s;
    fatti_.push_back({FattoCaccia::Tipo::niente, t, c.nominativo, fatto + (basta ? ". È la terza volta: rinuncia a cercarlo col faro" : ""), p.id_vero});
    FraseCaccia f;
    f.canale = c.patto ? "GCI_PATTO" : "GCI_NATO";
    f.x = c.x, f.y = c.y, f.z = c.z;
    f.testo = c.nominativo + (c.patto ? frase_patto : frase_nato);
    frasi_.push_back(std::move(f));
    if (p.id_vero == 1) nota_verbale(c, p, t, "di notte, " + fatto + (basta ? ". È la terza volta: rinuncia a cercarlo col faro" : ""));
}

// 0.95 (porta 3; 06 §3.3): il pilota ha visto giusto. Il suo «un aereo di linea» arriva a terra e chiude la pratica, o no: il canale lo perde, o
// la terra non lo crede; di notte, in coda, ha visto le luci e non il tipo. Vero se la pratica resta creduta
bool ReazioneAerea::porta_tre(Pratica& p, const Caccia& c, double t, bool notte) {
    if (!errore_ || !p.creduta || p.chiarita) return false;
    double pm = errore_->p_messaggio[static_cast<std::size_t>(std::clamp(gradino_errore_, 0, N_GRADINI - 1))];
    if (notte) pm = std::min(0.9, pm * errore_->notte_per);
    if (pm > 0.0 && caso(static_cast<std::uint64_t>(p.numero) + (p.patto ? 96000u : 96500u), 96) < pm) {
        p.porta = 3;
        fatti_.push_back({FattoCaccia::Tipo::messaggio_perso, t, c.nominativo, notte ? "di notte, in coda, vede le luci e non il tipo: a terra resta l'intruso che aspettavano" : "riferisce «un aereo di linea»: a terra la decisione non cambia", p.id_vero});
        return true;
    }
    p.creduta = false, p.chiarita = true;
    fatti_.push_back({FattoCaccia::Tipo::messaggio_arrivato, t, c.nominativo, "riferisce «un aereo di linea»: a terra lo credono", p.id_vero});
    return false;
}

std::vector<ReazioneAerea::Creduta> ReazioneAerea::credute() const {
    std::vector<Creduta> r;
    for (const Pratica& p : pratiche_)
        if (p.aperta && p.creduta && !p.chiarita) r.push_back({p.id_vero, p.porta, p.patto, p.nesso, p.t_creduta});
    return r;
}

void ReazioneAerea::prova_creduta(int id_vero, bool patto, double t) {
    Pratica q;
    q.numero = 90000 + static_cast<int>(pratiche_.size()), q.patto = patto, q.id_vero = id_vero;
    q.t_ordine = t, q.t_gci = t, q.t_visto = t;
    q.creduta = true, q.porta = 2, q.nesso = true, q.t_creduta = t;
    pratiche_.push_back(q);
}

std::vector<int> ReazioneAerea::ordinati_patto() const {
    std::vector<int> r;
    for (const auto& c : caccia_) {
        if (!c->patto || c->pratica < 0 || c->fase != Fase::scorta) continue;
        const Pratica& p = pratiche_[static_cast<std::size_t>(c->pratica)];
        if (p.aperta && p.id_vero == 1 && p.fuoco_ordinato) r.push_back(c->id);
    }
    return r;
}

std::vector<int> ReazioneAerea::ordinati_patto_contro(int id) const {
    std::vector<int> r;
    for (const auto& c : caccia_) {
        if (!c->patto || c->pratica < 0 || c->fase != Fase::scorta) continue;
        const Pratica& p = pratiche_[static_cast<std::size_t>(c->pratica)];
        if (p.aperta && p.id_vero == id && id != 1 && p.fuoco_ordinato) r.push_back(c->id);
    }
    return r;
}

bool ReazioneAerea::del_patto(const std::string& chi) const {
    for (const SitoAllarme& s : siti_)
        if (s.patto && s.nominativo == chi) return true;
    for (const auto& c : caccia_)
        if (c->patto && c->nominativo == chi) return true;
    return false;
}

std::vector<const Radar*> ReazioneAerea::radar_accesi() const {
    std::vector<const Radar*> f;
    for (const auto& c : caccia_)
        if (c->radar && c->radar->acceso() && c->fase == Fase::vettore) f.push_back(c->radar.get());
    for (const RadarSam& q : radar_sam_)
        if (q.radar->acceso()) f.push_back(q.radar.get());
    return f;
}

std::uint64_t ReazioneAerea::impronta() const {
    std::uint64_t h = static_cast<std::uint64_t>(pratiche_.size()) * 1099511628211ull;
    for (const auto& c : caccia_) {
        h = (h ^ static_cast<std::uint64_t>(std::llround(c->x))) * 1099511628211ull;
        h = (h ^ static_cast<std::uint64_t>(std::llround(c->y))) * 1099511628211ull;
    }
    return h;
}

}  // namespace prizrak
