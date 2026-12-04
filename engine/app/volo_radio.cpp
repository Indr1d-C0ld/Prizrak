// Il Prizrak ascolta (nodo 52; dossier 23 §5.11): la sintonia del pannello R-862, più la guardia. Quel che si sente dipende da dove si è: basso, i piloti in alto sì e i controllori no.
// Fuori dalla simulazione: niente di qui entra nell'impronta. Rispondere emette, e chi ascolta lo sente: resta un fatto.

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <numbers>

#include "toml.hpp"
#include "voci_radio.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double RESTA_S = 7.0;      // quanto una frase resta sulla striscia, dopo che è finita
constexpr double P_APPELLO = 0.6;    // STIMA: non sempre chi ha una traccia chiama su 121,5. Dossier 23 §8.3
// Il goniometro VHF: nessuna fonte per l'R-862, è una scelta di progetto (docs/06, §8). Gli errori da un ±5–10° tipico di un cercatore VHF dell'epoca: STIMA
constexpr double GON_ERRORE_GRADI = 8.0, GON_RESTA_S = 3.0;
// Dove un occhio, sapendo dove guardare, trova l'aereo. Di giorno; di notte le luci di un civile, e un militare spento solo da vicino. STIMA, dossier 23 §6
constexpr double VISTA_CIVILE_M = 25000.0, VISTA_MILITARE_M = 12000.0, VISTA_LUCI_M = 30000.0, VISTA_SPENTO_M = 1500.0;
constexpr double APPELLO_MIN_S = 180.0, APPELLO_PIU_S = 300.0;   // dopo che il militare è stato avvisato: 8–15 minuti dalla traccia
}  // namespace

void VoloProva::etere_prepara() {
    if (etere_provato_) return;
    etere_provato_ = true;
    if (const std::string f = dati_ + "/traffico_aereo/radio.toml"; calendario_ && std::filesystem::exists(f))
        etere_ = std::make_unique<EtereRadio>(EtereRadio::carica(f, terreno_, *calendario_, difesa_ ? difesa_->seme() : 1986));
}

int VoloProva::radio_preimpostato() const {
    const auto it = posizioni_.find("canale");
    return std::clamp(it == posizioni_.end() ? 0 : it->second, 0, 19);
}

bool VoloProva::radio_accesa() const {
    const auto it = posizioni_.find("volume");
    return (it == posizioni_.end() || it->second > 0) && avionica_.comandi_vivi() && radio_guasto_ < 2;
}

bool VoloProva::radio_guardia() const {
    const auto it = posizioni_.find("soccorso");
    return it == posizioni_.end() || it->second != 0;
}

int VoloProva::radio_leva_soccorso() const {
    const auto it = posizioni_.find("soccorso");
    return std::clamp(it == posizioni_.end() ? 1 : it->second, 0, regole_.radio_0843 ? 2 : 1);
}

bool VoloProva::radio_silenzio() const {
    const auto it = posizioni_.find("silenzio");
    return it == posizioni_.end() || it->second != 0;
}

bool VoloProva::iff_acceso() const {
    const auto it = posizioni_.find("iff_modo");
    return it != posizioni_.end() && it->second > 0 && avionica_.comandi_vivi();
}

void VoloProva::radio_colpi(int quanti) {
    constexpr double P_RADIO = 0.02;   // STIMA [B], come gli altri apparati: dossier 16 §4.2. Un apparato su venti
    for (int i = 0; i < quanti; ++i) {
        const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(++radio_schegge_) << 24)) * 0x9E3779B97F4A7C15ull;
        if (static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 >= P_RADIO || radio_guasto_ >= 2) continue;
        ++radio_guasto_;
        annota(radio_guasto_ == 1 ? "RADIO COLPITA: SI SENTE MALE" : "RADIO COLPITA: MUTA");
    }
}

void VoloProva::etere_passo(double t_s, double t) {
    etere_prepara();
    if (!etere_) return;
    etere_->passo(t_s, meteo_ora_);
    // quel che gli equipaggi hanno ricevuto si esegue. Il piano cambia qui, una volta sola per ogni ordine
    auto& ordini = etere_->ordini();
    for (std::size_t i = 0; i < ordini.size();) {
        if (ordini[i].t > t_s) {
            ++i;
            continue;
        }
        const auto& v = calendario_->voli()[static_cast<std::size_t>(ordini[i].volo)];
        if (calendario_->devia(std::string(v.nominativo), t_s, ordini[i].gradi, ordini[i].durata_s)) calendario_toccato_ = true;
        ordini.erase(ordini.begin() + static_cast<std::ptrdiff_t>(i));
    }
    // ogni 10 s il controllore dice il traffico a chi ce l'ha vicino, se lo vede sul suo schermo
    if (passi_ % 600 == 0)
        for (auto& c : centri_)
            if (&c != &centri_.front() && !c->quadro.nome().empty() && !c->quadro.militare()) etere_->traffico(t_s, c->quadro);
    // la chiamata su 121,5: la traccia che il militare, o il civile, ha ancora sconosciuta. Se non ce l'ha più, tace
    for (std::size_t i = 0; i < appelli_.size();) {
        if (appelli_[i] > t) {
            ++i;
            continue;
        }
        appelli_.erase(appelli_.begin() + static_cast<std::ptrdiff_t>(i));
        const QuadroRadar* quadri[2] = {quadro_militare(), quadro_civile()};
        for (const QuadroRadar* q : quadri) {
            if (!q) continue;
            const TracciaQuadro* scelta = nullptr;
            for (const TracciaQuadro& k : q->tracce())
                if (k.stato == Correlazione::sconosciuta && (!scelta || k.t_prima < scelta->t_prima)) scelta = &k;
            if (!scelta) continue;
            constexpr double AVANTI_S = 300.0;
            const bool verso_est = calendario_->a_est(scelta->x + scelta->vx * AVANTI_S, scelta->y + scelta->vy * AVANTI_S) && !calendario_->a_est(scelta->x, scelta->y);
            etere_->appello(t_s, scelta->x, scelta->y, scelta->z, scelta->vx, scelta->vy, scelta->ha_quota, q->nome(), verso_est);
            fatti_cielo_.push_back({FattoCielo::Tipo::appello, t, q->nome(), "su 121,5, a un aereo non identificato", scelta->id_vero});
            break;
        }
    }
}

void VoloProva::radio_ascolta(double t_s) {
    if (!etere_) return;
    const auto& st = aereo_.stato();
    const bool accesa = radio_accesa();
    const int sintonia = radio_preimpostato(), guardia = radio_guardia() ? etere_->canale_soccorso() : -1;
    const bool ricalcola = passi_ % 60 == 0;
    // colpita, perde 12 dB: quel che era pieno diventa sporco, quel che era sporco spesso si perde. STIMA
    const auto col_guasto = [this](Ricezione r) {
        if (radio_guasto_ == 0) return r;
        r.perdita_db += 12.0;
        r.stato = r.perdita_db < 20.0 ? Ricezione::Stato::sporca : Ricezione::Stato::niente;
        return r;
    };
    // chi non è più in sintonia, o la radio spenta: la frase si tronca
    for (SentitaRadio& s : sentite_)
        if (!s.dati && s.t_perso < 0.0 && t_s < s.t1 && (!accesa || (s.canale != sintonia && s.canale != guardia))) s.t_perso = t_s;
    if (!accesa) return;
    for (const Trasmissione& q : etere_->recenti()) {
        if (q.t0 > t_s || q.t1 < t_s || (q.canale != sintonia && q.canale != guardia)) continue;
        const auto dove = std::find_if(sentite_.rbegin(), sentite_.rend(), [&](const SentitaRadio& s) { return s.numero == q.numero; });
        if (dove != sentite_.rend()) {
            if (!ricalcola || dove->t_perso >= 0.0) continue;
            const Ricezione r = col_guasto(etere_->riceve(q, st.x, st.y, st.z));
            if (r.stato == Ricezione::Stato::niente) dove->t_perso = t_s;
            else dove->stato = r.stato, dove->perdita_db = r.perdita_db;
            continue;
        }
        const Ricezione r = col_guasto(etere_->riceve(q, st.x, st.y, st.z));
        if (r.stato == Ricezione::Stato::niente) continue;
        SentitaRadio s;
        s.numero = q.numero, s.testo = mostra(q.testo), s.t0 = q.t0, s.t1 = q.t1, s.canale = q.canale, s.da_terra = q.da_terra, s.doppia = q.doppia;
        s.soccorso = q.canale == etere_->canale_soccorso();
        s.stato = r.stato, s.perdita_db = r.perdita_db;
        s.voce = q.da_terra ? 110.0 + 25.0 * (q.canale % 4) : 105.0 + 7.0 * (q.volo % 11);
        {
            // chi parla, sempre con la stessa voce: la torre è la torre, il volo è il volo
            const CanaleRadio& ca = etere_->canali()[static_cast<std::size_t>(q.canale)];
            const std::uint64_t chi = q.da_terra ? 1000u + static_cast<std::uint64_t>(q.canale) : 5000u + static_cast<std::uint64_t>(q.volo + 1);
            s.parlato = VociRadio::di(dati_).componi(s.testo, static_cast<VociRadio::Lingua>(ca.lingua()), chi);
        }
        s.volo = q.volo;
        const AntennaRadio da = q.da_terra ? etere_->antenna_migliore(q, st.x, st.y, st.z) : AntennaRadio{q.x, q.y, q.z};
        s.x = da.x, s.y = da.y, s.z = da.z;
        // l'errore di questa rilevazione: sempre lo stesso per quella frase, e più largo se si sente male
        const std::uint64_t h = q.numero * 0x9E3779B97F4A7C15ull;
        const double somma = static_cast<double>((h >> 40) & 0xFFFFFF) * 0x1.0p-24 + static_cast<double>((h >> 8) & 0xFFFFFF) * 0x1.0p-24 - 1.0;
        s.errore_gradi = somma * GON_ERRORE_GRADI * (r.stato == Ricezione::Stato::sporca ? 2.0 : 1.0);
        sentite_.push_back(std::move(s));
        ++sentite_n_;
        if (q.canale == etere_->canale_soccorso()) ++sentite_soccorso_;
        if (sentite_.size() > 40) sentite_.pop_front();
    }
}

VoloProva::RilevamentoRadio VoloProva::rilevamento_radio() const {
    RilevamentoRadio out;
    if (!etere_ || gon_modo_ == 0 || !radio_accesa() || radio_guasto_ > 0) return out;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    // l'ultima che si è sentita. Due insieme: l'ago non sa dove andare
    for (auto s = sentite_.rbegin(); s != sentite_.rend(); ++s) {
        if (s->dati || t_s < s->t0 || t_s > (s->t_perso >= 0.0 ? s->t_perso : s->t1) + GON_RESTA_S || s->doppia) continue;
        const auto& st = aereo_.stato();
        out.x = s->x, out.y = s->y, out.z = s->z;
        bool militare = s->volo < 0;
        if (!s->da_terra && s->volo >= 0 && calendario_) {
            const PosaVolo p = posa_volo(s->volo, t_s, true);
            out.x = p.x, out.y = p.y, out.z = p.z;
            const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(s->volo)];
            militare = v.base >= 0 || v.patto;
            out.chi = mostra(v.nominativo);   // 0.94: il nome che si mostra (regola civili_094)
        } else {
            out.chi = etere_->canali()[static_cast<std::size_t>(s->canale)].stazione;
        }
        if (s->stato == Ricezione::Stato::sporca) out.chi = "?";   // il nominativo si è perso nel fruscio
        out.attivo = true;
        out.gradi = std::fmod(std::atan2(out.x - st.x, out.y - st.y) / G + s->errore_gradi + 360.0, 360.0);
        if (gon_modo_ == 2 && !s->da_terra) {
            const bool notte = sole_el_ < 3.0;
            const double vista = std::min(notte ? (militare ? VISTA_SPENTO_M : VISTA_LUCI_M) : (militare ? VISTA_MILITARE_M : VISTA_CIVILE_M), meteo_ora_.visibilita_m);
            out.cornice = std::hypot(out.x - st.x, out.y - st.y, out.z - st.z) < vista;
        }
        return out;
    }
    return out;
}

void VoloProva::disegna_goniometro(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) const {
    const RilevamentoRadio g = rilevamento_radio();
    if (!g.attivo) return;
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const auto proietta = [&](double dx, double dy, double dz, int& sx, int& sy) {
        const V3 q = cam.in_camera({a.x + dx, a.y + dy, a.z + dz});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return sx >= r.x + 8 && sx < r.x + r.w - 8 && sy >= r.y + 8 && sy < r.y + r.h - 8;
    };
    // chi si può vedere: la sua cornice, solo agli angoli
    int sx = 0, sy = 0;
    if (g.cornice && proietta(g.x - a.x, g.y - a.y, g.z - a.z, sx, sy)) {
        constexpr int LATO = 8, ANGOLO = 3;
        for (const int ox : {-1, 1})
            for (const int oy : {-1, 1}) {
                t.linea_orizzontale(std::min(sx + ox * LATO, sx + ox * (LATO - ANGOLO)), std::max(sx + ox * LATO, sx + ox * (LATO - ANGOLO)), sy + oy * LATO, chiaro);
                t.linea_verticale(sx + ox * LATO, std::min(sy + oy * LATO, sy + oy * (LATO - ANGOLO)), std::max(sy + oy * LATO, sy + oy * (LATO - ANGOLO)), chiaro);
            }
        fosforo_.disegna(t, sx, sy + LATO + 2, g.chi, chiaro, Allinea::centro);
        return;
    }
    // Il rilevamento: una direzione e basta, quindi un tratto verticale sull'orizzonte a quella prua. Non dice né quota né distanza
    const double p = g.gradi * G, sopra = std::tan(5.0 * G), m = 1000.0;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    if (proietta(std::sin(p) * m, std::cos(p) * m, 0.0, sx, sy)) {
        const bool alto = proietta(std::sin(p) * m, std::cos(p) * m, sopra * m, x0, y0), basso = proietta(std::sin(p) * m, std::cos(p) * m, -sopra * m, x1, y1);
        if (alto && basso) t.linea(x0, y0, x1, y1, verde);
        fosforo_.disegna(t, alto ? x0 : sx, (alto ? y0 : sy) - 9, g.chi, verde, Allinea::centro);
        return;
    }
    // fuori dal vetro: una freccia sul lato, col nome e la prua da cui viene
    const double rel = std::remainder(g.gradi - a.prua, 360.0);
    const int y = r.y + 40, x = rel < 0.0 ? r.x + 12 : r.x + r.w - 12, verso = rel < 0.0 ? -1 : 1;
    t.linea(x - verso * 6, y, x, y, verde);
    t.linea(x, y, x - verso * 3, y - 3, verde);
    t.linea(x, y, x - verso * 3, y + 3, verde);
    char gradi[8];
    std::snprintf(gradi, sizeof gradi, "%03d", static_cast<int>(std::lround(g.gradi)) % 360);
    fosforo_.disegna(t, x - verso * 9, y - 3, g.chi + " " + gradi, verde, rel < 0.0 ? Allinea::sinistra : Allinea::destra);
}

int VoloProva::codice_ruote() const {
    const auto c = [this](const char* id) {
        const auto it = posizioni_.find(id);
        return it == posizioni_.end() ? 0 : it->second;
    };
    return c("aut_1") * 1000 + c("aut_2") * 100 + c("aut_3") * 10 + c("aut_4");
}

bool VoloProva::in_corridoio() const {
    const auto& s = aereo_.stato();
    const auto dentro = [&](const std::vector<std::array<double, 2>>& linea, double largo) {
        for (std::size_t i = 0; i + 1 < linea.size(); ++i) {
            const double ax = linea[i][0], ay = linea[i][1], dx = linea[i + 1][0] - ax, dy = linea[i + 1][1] - ay, l2 = dx * dx + dy * dy;
            const double u = l2 > 0.0 ? std::clamp(((s.x - ax) * dx + (s.y - ay) * dy) / l2, 0.0, 1.0) : 0.0;
            if (std::hypot(s.x - ax - u * dx, s.y - ay - u * dy) < largo) return true;
        }
        return false;
    };
    // le vie sicure valgono sempre, sotto la loro quota: anche a radio muta
    for (const ViaSicura& v : vie_sicure_)
        if (s.z < v.quota_max && dentro(v.punti, v.largo)) return true;
    if (static_cast<double>(passi_) / 60.0 > corridoio_fino_s_) return false;
    for (const auto& linea : corridoi_)
        if (dentro(linea, corridoio_largo_m_)) return true;
    return false;
}

// 0.84: la sola geometria, senza l'orario: la finestra la guarda a parte la catena del Patto. `solo_vie`: le sole vie sicure, che valgono a
// qualunque ora (nodo 57); se no, anche i corridoi della missione
bool VoloProva::in_corridoio_geometria(bool solo_vie) const {
    const auto& s = aereo_.stato();
    const auto dentro = [&](const std::vector<std::array<double, 2>>& linea, double largo) {
        for (std::size_t i = 0; i + 1 < linea.size(); ++i) {
            const double ax = linea[i][0], ay = linea[i][1], dx = linea[i + 1][0] - ax, dy = linea[i + 1][1] - ay, l2 = dx * dx + dy * dy;
            const double u = l2 > 0.0 ? std::clamp(((s.x - ax) * dx + (s.y - ay) * dy) / l2, 0.0, 1.0) : 0.0;
            if (std::hypot(s.x - ax - u * dx, s.y - ay - u * dy) < largo) return true;
        }
        return false;
    };
    for (const ViaSicura& v : vie_sicure_)
        if (s.z < v.quota_max && dentro(v.punti, v.largo)) return true;
    if (solo_vie) return false;
    for (const auto& linea : corridoi_)
        if (dentro(linea, corridoio_largo_m_)) return true;
    return false;
}

void VoloProva::carica_vie_sicure() {
    vie_sicure_.clear();
    const std::string f = dati_ + "/aerei/prizrak/corridoi.toml";
    if (!std::filesystem::exists(f)) return;
    toml::table t;
    try {
        t = toml::parse_file(f);
    } catch (const toml::parse_error&) {
        return;
    }
    if (const auto* a = t["via"].as_array())
        for (const auto& e : *a) {
            const toml::node_view<const toml::node> q{e};
            ViaSicura v;
            v.nome = q["nome"].value_or(std::string{});
            v.largo = q["largo_m"].value_or(8000.0), v.quota_max = q["quota_max_m"].value_or(2000.0);
            if (const auto* pp = q["punti"].as_array())
                for (const auto& p : *pp)
                    if (const auto* c = p.as_array(); c && c->size() == 2) {
                        double x = 0.0, y = 0.0;
                        terreno_.metri((*c)[0].value_or(0.0), (*c)[1].value_or(0.0), x, y);
                        v.punti.push_back({x, y});
                    }
            vie_sicure_.push_back(std::move(v));
        }
}

void VoloProva::auth_prepara() {
    if (auth_giorno_ == cielo_giorno_) return;
    auth_giorno_ = cielo_giorno_;
    auth_.azzera(carta_data_ ? carta_missione_ : CartaDelGiorno::genera(difesa_ ? difesa_->seme() : 1986, std::max(cielo_giorno_, 0)), difesa_ ? difesa_->seme() : 1986);
    codice_noto_ = auth_.carta().codice_missione;
    auth_cambiato_ = auth_cambio_preso_ = false;
    // Una sortita su cinque il comando cambia il codice in volo: fra 2 e 7 minuti. STIMA
    const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ static_cast<std::uint64_t>(codice_noto_) << 20) * 0x9E3779B97F4A7C15ull;
    const double u = static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24, w = static_cast<double>((z >> 8) & 0xFFFFFF) * 0x1.0p-24;
    auth_cambio_t_ = u < 0.2 ? 120.0 + 300.0 * w : -1.0;
}

bool VoloProva::esercitazione_est() const {
    // Un giorno su otto i nostri sono in esercitazione: ognuno ha la testa altrove, come a Pskov nel 1987. STIMA, e i giorni sono inventati
    const std::uint64_t z = (static_cast<std::uint64_t>(std::max(cielo_giorno_, 0)) + 7777u) * 0x9E3779B97F4A7C15ull;
    return static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 < 0.125;
}

void VoloProva::auth_rigore() {
    // STIMA, tutti e tre. Prima di chiedere si aspetta un minuto; distratti tre e con più tempo; svegli quindici secondi e con meno
    const bool sveglio = stato_.tensione >= 2.0 || (difesa_ && difesa_->in_allerta());
    if (sveglio) auth_.rigore(15.0, 0.7);
    else if (esercitazione_est()) auth_.rigore(180.0, 1.5);
    else auth_.rigore(60.0, 1.0);
}

void VoloProva::auth_scrivi(const std::string& testo) {
    annota(testo);
    // sulla striscia, dal collegamento dati: si legge e non emette niente
    const double t_s = ora_del_giorno() * 3600.0;
    SentitaRadio q;
    q.numero = 0xA000000000000000ull + static_cast<std::uint64_t>(++auth_righe_);
    q.testo = testo, q.t0 = t_s, q.t1 = t_s + 2.5, q.da_terra = true, q.dati = true, q.canale = -1;
    sentite_.push_back(std::move(q));
}

void VoloProva::auth_messaggio(double t) {
    if (auth_cambio_t_ < 0.0 || auth_cambiato_ || t < auth_cambio_t_) return;
    auth_cambiato_ = true;
    const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ static_cast<std::uint64_t>(auth_.carta().codice_missione)) * 0xC2B2AE3D27D4EB4Full;
    const int nuovo = static_cast<int>((z ^ (z >> 31)) % 9000u) + 1000;
    auth_.cambia_codice(nuovo);
    // Chi ha la radio spenta o muta non lo sa: col vecchio codice viene rifiutato, e gli resta quello d'emergenza
    if (radio_accesa() && radio_guasto_ < 2) {
        auth_cambio_preso_ = true;
        codice_noto_ = nuovo;
        char b[64];
        std::snprintf(b, sizeof b, "DAL COMANDO: CODICE NUOVO %04d, IL VECCHIO NON VALE", nuovo);
        auth_scrivi(b);
    }
}

void VoloProva::auth_rollio(double t) {
    if (!reazione_) return;
    // 0.84.1: il dondolio non è più «sono dei vostri» (dossier 37 §5: non ha fonte). È la risposta alla serie 1, la legge il caccia che la vede e
    // decide la terra: app/caccia_segnali.cpp. Il «sette su dieci» resta solo per i nastri di prima
    if (segnali_attivi()) return;
    const auto& s = aereo_.stato();
    if (!auth_.rollio(t, aereo_.rollio(), reazione_->caccia_patto_vicino(s.x, s.y, s.z), sole_el_ <= 0.0, luci_nav_ > 0 || luci_formazione_)) return;
    // Non sempre capisce: quel tipo d'aereo non l'ha mai visto. Sette volte su dieci, STIMA
    const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ static_cast<std::uint64_t>(++auth_righe_) << 16) * 0x9E3779B97F4A7C15ull;
    if (static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 >= 0.7) return;
    auth_.riconosciuto_a_vista(t);
    reazione_->richiama_prizrak(t);
}

void VoloProva::auth_passo(double t) {
    auth_prepara();
    auth_rigore();
    auth_messaggio(t);
    auth_rollio(t);
    bool visto = false;
    for (const auto& c : centri_) {
        if (!c->est || !c->quadro.militare()) continue;
        for (const TracciaQuadro& k : c->quadro.tracce())
            if (k.id_vero == 1 && k.stato == Correlazione::sconosciuta) visto = true;
    }
    // 0.84: con la catena del Patto «atteso» vuol dire dentro il piano della sortita: corridoio o zona della base, e dentro la finestra oraria
    auth_.passo(t, visto, patto_ ? nel_piano_patto() : in_corridoio(), stato_.tensione >= 2.0 || (difesa_ && difesa_->in_allerta()));
    if (auth_.fatti().empty()) return;
    for (const std::string& f : auth_.fatti()) auth_scrivi(f);
    auth_.fatti().clear();
    if (auth_.riconosciuto(t) && reazione_) reazione_->richiama_prizrak(t);
}

void VoloProva::auth_lampo(double t) {
    auth_prepara();
    if (!radio_accesa()) return;
    const bool ok = auth_.invia(t, ora_del_giorno(), codice_ruote());
    trasmette_fino_ = passi_ + 30;
    // 0.84.2: il codice accettato richiama subito i caccia che gli stanno addosso, e il capo lo lascia con la serie 2. Prima il richiamo non
    // partiva (i fatti dell'autenticazione si consumano qui sotto), e dalla 0.84.1 il capo che lo vedeva teneva viva la pratica: i caccia
    // continuavano l'intercettazione d'un aereo appena riconosciuto
    if (ok && regole_.segnali_0842 && segnali_attivi()) reazione_->richiama_prizrak(t);
    // Il lampo è un'emissione: chi ascolta dall'altra parte, sotto i 150 km dal confine, lo prende. STIMA
    if (calendario_) {
        constexpr double ASCOLTO_M = 150000.0;
        const auto& s = aereo_.stato();
        bool sentito = !calendario_->a_est(s.x, s.y);
        for (int a = 0; a < 8 && !sentito; ++a) sentito = !calendario_->a_est(s.x + std::sin(a * 0.7854) * ASCOLTO_M, s.y + std::cos(a * 0.7854) * ASCOLTO_M);
        if (sentito) prove_.aggiungi(3, ParteProva::nato, t, "elint:lampo", "un lampo di risposta, da oltre il confine");
    }
    for (const std::string& f : auth_.fatti()) annota(f);
    auth_.fatti().clear();
}

void VoloProva::disegna_autenticazione(Tela& t, const Rettangolo& r) const {
    if (!auth_.in_richiesta() || !radio_accesa()) return;
    const auto chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    char b[32];
    const int resta = std::max(0, static_cast<int>(auth_.scade_fra(static_cast<double>(passi_) / 60.0)));
    // 0.80.1: due righe di stato, in chiaro, in testa (fino alla 0.80.0 una riga sola sotto la fascia della prua, sopra l'arco dell'inclinazione)
    (void)t, (void)r;
    if (auth_.chiede_secondo()) std::snprintf(b, sizeof b, "SFIDA %d  %d:%02d", auth_.sfida(), resta / 60, resta % 60);
    else std::snprintf(b, sizeof b, "MISSIONE  %d:%02d", resta / 60, resta % 60);
    hud_stato_prima_.push_back({auth_.chiede_secondo() ? "AUT? EMERGENZA" : "AUT? CODICE DI", chiaro, 0});
    hud_stato_prima_.push_back({b, chiaro, 0});
}

namespace {
constexpr int BLOCCO_X = 372, BLOCCO_Y = 8, BLOCCO_W = 262, BLOCCO_H = 206;
// La lista: voci vere, da spuntare. Spuntare non cambia niente: chi legge guarda lo stato vero, e la spunta non lo sostituisce (dossier 25 §P5). La forma è un'invenzione nostra
constexpr const char* VOCI_LISTA[9] = {"CODICE DI MISSIONE SULLE RUOTE (F8)", "CARTA DEL GIORNO LETTA", "IFF SPENTO", "RADIO: CANALE, SOCCORSO, SILENZIO SU", "RADAR E RELYEF: COME DICE L'ORDINE",
                                        "BAIE CHIUSE, TORRETTA COME SERVE", "FLAP SU, CARRELLO SU E BLOCCATO", "LUCI SPENTE", "VIE SICURE GUARDATE SULLA CARTA"};
}  // namespace

// Il terzo foglio: il decollo dalla Sosna. Dossier 25 §C3
constexpr const char* VOCI_DECOLLO[9] = {"VISIERA COME SERVE (F), OSSIGENO APERTO", "FLAP 20: DUE VOLTE X", "CARRELLO: TRE VERDI", "ASPETTA IL VERDE DELLA TORRE. RADIO MUTA", "VIA IL FRENO DI STAZIONAMENTO (END)",
                                         "MANETTA A FONDO. LA PEDALIERA TIENE LA RIGA", "290 KM/H: TIRA PIANO FINO A 12 GRADI", "NON OLTRE 13 GRADI: LA CODA TOCCA", "IN SALITA: CARRELLO SU (C) ENTRO 500, FLAP SU"};

// Il quarto foglio: l'atterraggio. Dossier 25 §E1, §E3, §E4
constexpr const char* VOCI_ATTERRAGGIO[9] = {"; GUIDA SULLA SOSNA, SE NON C'È GIÀ", "SOTTO I 22 T. SE NO, SCARICA (')", "600 M, 600 KM/H, FINO ALLA VIRATA 3", "CARRELLO SOTTO I 500: TRE VERDI", "FLAP 20 A 450, FLAP 30 IN FINALE",
                                             "SENTIERO 2 40: 4 M/S, BARRE AL CENTRO", "10 M: TIRA PIANO, MANETTA GIÙ. BENE: 1,5 M/S", "SOTTO I 320: PARACADUTE (HOME)", "MUSO GIÙ, FRENI (BACKSPACE). FERMATI"};

bool VoloProva::lista_voce_fatta(int i) const {
    // che cosa dicono davvero gli apparati: lo sa il manuale e, se serve, il cartellino. Solo per chi vuol controllare
    switch (i) {
        case 0: return codice_ruote() == codice_noto_;
        case 2: return !iff_acceso();
        case 6: return flap_tacca_ == 0 && !conf_.carrello_fuori();
        case 7: return luci_nav_ == 0 && !luci_formazione_;
        default: return true;
    }
}

bool VoloProva::clic_blocco(int x, int y) {
    if (!blocco_aperto_ || x < BLOCCO_X || x >= BLOCCO_X + BLOCCO_W || y < BLOCCO_Y || y >= BLOCCO_Y + BLOCCO_H) return false;
    // i fogli, in alto
    if (y < BLOCCO_Y + 16) {
        blocco_foglio_ = std::clamp((x - BLOCCO_X) * 4 / BLOCCO_W, 0, 3);
        return true;
    }
    if (blocco_foglio_ != 1) {
        const int voce = (y - BLOCCO_Y - 22) / 18;
        const int base = blocco_foglio_ == 3 ? 18 : blocco_foglio_ == 2 ? 9 : 0;
        if (voce >= 0 && voce < 9) spunte_[static_cast<std::size_t>(base + voce)] = !spunte_[static_cast<std::size_t>(base + voce)];
    }
    return true;
}

void VoloProva::disegna_blocco(Tela& t) const {
    if (!blocco_aperto_) return;
    const int x = BLOCCO_X, y = BLOCCO_Y, w = BLOCCO_W, h = BLOCCO_H;
    const auto foglio = static_cast<std::uint8_t>(blocco::NERI + 7), inchiostro = static_cast<std::uint8_t>(blocco::NERI + 1), matita = static_cast<std::uint8_t>(blocco::ROSSI + 3);
    t.rettangolo_pieno(x + 3, y + 3, w, h, blocco::NERI);
    t.rettangolo_pieno(x, y, w, h, foglio);
    t.cornice(x, y, w, h, inchiostro);
    // la spirale in cima, e i due fogli
    for (int k = x + 8; k < x + w - 4; k += 14) t.rettangolo_pieno(k, y - 3, 4, 7, blocco::NERI + 3);
    static constexpr const char* FOGLI[4] = {"LISTA", "CARTA", "DECOLLO", "ATTERRA"};
    for (int f = 0; f < 4; ++f) b7_.disegna(t, x + w * (2 * f + 1) / 8, y + 6, FOGLI[f], blocco_foglio_ == f ? inchiostro : static_cast<std::uint8_t>(blocco::NERI + 4), Allinea::centro);
    t.linea_orizzontale(x + 4, x + w - 5, y + 16, inchiostro);
    if (blocco_foglio_ != 1) {
        const int base = blocco_foglio_ == 3 ? 18 : blocco_foglio_ == 2 ? 9 : 0;
        for (int i = 0; i < 9; ++i) {
            const int ry = y + 22 + i * 18;
            t.cornice(x + 8, ry, 9, 9, inchiostro);
            if (spunte_[static_cast<std::size_t>(base + i)]) {
                t.linea(x + 9, ry + 4, x + 12, ry + 8, matita);
                t.linea(x + 12, ry + 8, x + 18, ry - 1, matita);
            }
            b7_.disegna(t, x + 22, ry + 1, base == 18 ? VOCI_ATTERRAGGIO[i] : base == 9 ? VOCI_DECOLLO[i] : VOCI_LISTA[i], inchiostro);
        }
    } else {
        const CartaDelGiorno& c = auth_.carta();
        char b[64];
        std::snprintf(b, sizeof b, auth_cambio_preso_ ? "CODICE DI MISSIONE: %04d, COL MESSAGGIO" : "CODICE DI MISSIONE: %04d", codice_noto_);
        b7_.disegna(t, x + 6, y + 21, b, matita);
        if (esercitazione_est()) b7_.disegna(t, x + w - 6, y + 21, "OGGI ESERCITAZIONE", matita, Allinea::destra);
        std::snprintf(b, sizeof b, "D'EMERGENZA: GRUPPO %02d (DOPO LE 24: %02d) E CASELLA", c.gruppo_oggi, c.gruppo_domani);
        b7_.disegna(t, x + 6, y + 32, b, inchiostro);
        b7_.disegna(t, x + 6, y + 43, "SFIDA", inchiostro);
        static constexpr const char* FASCE[4] = {"00-06", "06-12", "12-18", "18-24"};
        for (int f = 0; f < 4; ++f) b7_.disegna(t, x + 56 + f * 48, y + 43, FASCE[f], inchiostro);
        for (int s = 0; s < 10; ++s) {
            b7_.disegna(t, x + 18, y + 53 + s * 10, std::to_string(s), inchiostro);
            for (int f = 0; f < 4; ++f) {
                std::snprintf(b, sizeof b, "%02d", c.griglia[static_cast<std::size_t>(s)][static_cast<std::size_t>(f)]);
                b7_.disegna(t, x + 62 + f * 48, y + 53 + s * 10, b, inchiostro);
            }
        }
        t.linea_orizzontale(x + 4, x + w - 5, y + 155, inchiostro);
        b7_.disegna(t, x + 6, y + 159, "LE RUOTE (RADIO, F8), POI D: IL LAMPO. EMETTE", inchiostro);
        b7_.disegna(t, x + 6, y + 170, "NEL CORRIDOIO E SULLE VIE SICURE NESSUNO CHIEDE", inchiostro);
        b7_.disegna(t, x + 6, y + 181, "RADIO MUTA: SULLA VIA SICURA, SOTTO I 2000 M", inchiostro);
    }
    b7_.disegna(t, x + w - 6, y + h - 10, "V: CHIUDE", static_cast<std::uint8_t>(blocco::NERI + 4), Allinea::destra);
}

void VoloProva::radio_tasto(double t_s, double t) {
    // Il tasto, con la leva SILENZIO abbassata: emette. Chi è in frequenza lo sente, e resta un fatto: che qualcuno ha premuto, su quale frequenza, a che ora. Dossier 23 §8.5, §8.3
    if (!etere_ || !radio_accesa()) return;
    const auto& st = aereo_.stato();
    if (etere_->tasto(t_s, radio_preimpostato(), st.x, st.y, st.z))
        fatti_cielo_.push_back({FattoCielo::Tipo::tasto, t, etere_->canali()[static_cast<std::size_t>(radio_preimpostato())].stazione, "ha sentito qualcuno premere il tasto su " + etere_->canali()[static_cast<std::size_t>(radio_preimpostato())].frequenza(), 1});
}

std::string VoloProva::testo_sentito(const SentitaRadio& s, double t_s) const {
    // si scrive mentre si dice; se la perdi, si ferma lì
    const double fine = s.t_perso >= 0.0 ? s.t_perso : t_s;
    const double f = std::clamp((fine - s.t0) / std::max(s.t1 - s.t0, 0.1), 0.0, 1.0);
    const std::size_t quanti = static_cast<std::size_t>(f * static_cast<double>(s.testo.size()));
    std::string fuori;
    if (s.stato == Ricezione::Stato::sporca) {
        // una voce sporca perde le parole: più perde, più ne manca. Sempre le stesse, per quella frase
        const double manca = std::clamp((s.perdita_db - 6.0) / 14.0, 0.0, 1.0) * 0.7;
        std::uint64_t h = s.numero * 0x9E3779B97F4A7C15ull;
        std::string parola;
        const auto chiudi = [&]() {
            if (parola.empty()) return;
            h = (h ^ (h >> 29)) * 0xBF58476D1CE4E5B9ull;
            fuori += static_cast<double>(h >> 40) * 0x1.0p-24 < manca ? "···" : parola;
            parola.clear();
        };
        for (std::size_t i = 0; i < std::min(quanti, s.testo.size()); ++i) {
            if (s.testo[i] == ' ') {
                chiudi();
                fuori += ' ';
            } else {
                parola += s.testo[i];
            }
        }
        chiudi();
    } else {
        fuori = s.testo.substr(0, quanti);
        // non si taglia una lettera accentata a metà
        while (!fuori.empty() && (static_cast<unsigned char>(fuori.back()) & 0xC0) == 0xC0) fuori.pop_back();
    }
    if (s.doppia) fuori += " (FISCHIO)";
    if (s.t_perso >= 0.0) fuori += "···";
    return fuori;
}

void VoloProva::disegna_striscia_radio(Tela& t, int x, int y, int w) const {
    if (!etere_) return;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    // le ultime frasi che si sono sentite: al massimo tre righe, la più nuova in fondo
    struct Riga {
        std::string testo;
        std::uint8_t colore;
    };
    std::vector<Riga> righe;
    for (const SentitaRadio& s : sentite_) {
        if (t_s < s.t0 || t_s > (s.t_perso >= 0.0 ? s.t_perso : s.t1) + RESTA_S) continue;
        const std::uint8_t colore = static_cast<std::uint8_t>(s.soccorso ? blocco::ROSSI + 3 : s.da_terra ? blocco::AMBRA + 7 : blocco::HUD + 7);
        const std::string testo = testo_sentito(s, t_s);
        std::string riga;
        for (std::size_t p = 0; p <= testo.size();) {
            const std::size_t q = std::min(testo.find(' ', p), testo.size());
            const std::string parola = testo.substr(p, q - p);
            const std::string prova = riga.empty() ? parola : riga + " " + parola;
            if (!riga.empty() && b7_.misura(prova) > w - 4) {
                righe.push_back({riga, colore});
                riga = parola;
            } else {
                riga = prova;
            }
            p = q + 1;
        }
        if (!riga.empty()) righe.push_back({riga, colore});
    }
    const std::size_t da = righe.size() > 3 ? righe.size() - 3 : 0;
    for (std::size_t i = da; i < righe.size(); ++i) {
        b7_.disegna(t, x + 2, y, righe[i].testo, righe[i].colore, Allinea::sinistra, blocco::NERI);
        y += 10;
    }
}

SuonoRadio VoloProva::suono_radio() const {
    SuonoRadio q;
    if (!etere_ || !radio_accesa()) return q;
    const auto it = posizioni_.find("volume");
    q.volume = (it == posizioni_.end() ? 1 : it->second) / 3.0;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    for (const SentitaRadio& s : sentite_) {
        if (s.dati || t_s < s.t0 || t_s >= s.t1 || s.t_perso >= 0.0) continue;
        q.aperta = true;
        q.fischio = q.fischio || s.doppia;
        q.voce_hz = s.voce;
        q.parlato = s.parlato;
        q.numero = s.numero;
        if (s.parlato && s.t1 > s.t0) q.velocita = std::clamp(static_cast<double>(s.parlato->size()) / SintesiRadio::FREQUENZA / (s.t1 - s.t0), 1.0, 1.3);
        q.rumore = s.stato == Ricezione::Stato::sporca ? 0.4 + 0.6 * std::clamp((s.perdita_db - 6.0) / 14.0, 0.0, 1.0) : 0.15;
    }
    return q;
}

std::string VoloProva::radio_riga() const {
    char b[40];
    if (etere_ && radio_preimpostato() < etere_->preimpostati()) {
        const CanaleRadio& c = etere_->canali()[static_cast<std::size_t>(radio_preimpostato())];
        std::snprintf(b, sizeof b, "CAN %02d  %d,%03d", radio_preimpostato() + 1, c.khz / 1000, c.khz % 1000);
    } else {
        // senza traffico i canali non ci sono: la frequenza del selettore e basta
        const double khz = 118000.0 + 900.0 * (radio_preimpostato() + 1);
        std::snprintf(b, sizeof b, "CAN %02d  %d,%03d", radio_preimpostato() + 1, static_cast<int>(khz / 1000.0), static_cast<int>(std::fmod(khz, 1000.0)));
    }
    return b;
}

void VoloProva::appello_previsto(double t) {
    const std::uint64_t z = (difesa_->seme() ^ static_cast<std::uint64_t>(std::llround(t))) * 0x9E3779B97F4A7C15ull;
    const double u = static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24, v = static_cast<double>((z ^ (z >> 13)) & 0xFFFFFF) * 0x1.0p-24;
    // 0.92 (regola qualita_092): la stessa estrazione v, spostata dentro la forbice dalla qualità della NATO; di linea com'è
    if (u < P_APPELLO) appelli_.push_back(t + APPELLO_MIN_S + APPELLO_PIU_S * parte_qualita(false).ritardi.sposta(v));
}

}  // namespace prizrak
