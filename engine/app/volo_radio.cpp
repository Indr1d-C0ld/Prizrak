// Il Prizrak ascolta (nodo 52; dossier 23 §5.11): la sintonia del pannello R-862, più la guardia. Quel che si sente dipende da dove si è: basso, i piloti in alto sì e i controllori no.
// Fuori dalla simulazione: niente di qui entra nell'impronta. Rispondere emette, e chi ascolta lo sente: resta un fatto.

#include <cmath>
#include <filesystem>
#include <numbers>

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
        if (s.t_perso < 0.0 && t_s < s.t1 && (!accesa || (s.canale != sintonia && s.canale != guardia))) s.t_perso = t_s;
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
        s.numero = q.numero, s.testo = q.testo, s.t0 = q.t0, s.t1 = q.t1, s.canale = q.canale, s.da_terra = q.da_terra, s.doppia = q.doppia;
        s.soccorso = q.canale == etere_->canale_soccorso();
        s.stato = r.stato, s.perdita_db = r.perdita_db;
        s.voce = q.da_terra ? 110.0 + 25.0 * (q.canale % 4) : 105.0 + 7.0 * (q.volo % 11);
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
        if (t_s < s->t0 || t_s > (s->t_perso >= 0.0 ? s->t_perso : s->t1) + GON_RESTA_S || s->doppia) continue;
        const auto& st = aereo_.stato();
        out.x = s->x, out.y = s->y, out.z = s->z;
        bool militare = s->volo < 0;
        if (!s->da_terra && s->volo >= 0 && calendario_) {
            const PosaVolo p = posa_volo(s->volo, t_s, true);
            out.x = p.x, out.y = p.y, out.z = p.z;
            const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(s->volo)];
            militare = v.base >= 0 || v.patto;
            out.chi = v.nominativo;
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
        if (t_s < s.t0 || t_s >= s.t1 || s.t_perso >= 0.0) continue;
        q.aperta = true;
        q.fischio = q.fischio || s.doppia;
        q.voce_hz = s.voce;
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
    if (u < P_APPELLO) appelli_.push_back(t + APPELLO_MIN_S + APPELLO_PIU_S * v);
}

}  // namespace prizrak
