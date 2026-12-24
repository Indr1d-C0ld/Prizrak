// Le guidate aria-superficie nel volo (nodo 77, regola guidate_077; docs/08_progetto_puntamento_e_cannone.md §3.7, §5.2, §6.1, §7 e la riga 77 del
// §8). Kh-29T e KAB-500Kr: AGG. ARMA passa il punto della torretta al cercatore TV, che aggancia solo con luce, contrasto, cardano, portata e linea
// libera, dalla baia aperta e dentro la sua apertura; dopo il lancio va da solo e perde il bersaglio con fumo, nubi o poca luce; la Kr è cieca negli
// ultimi 100 m, la Kh-29T fa la sua salita. La KAB-1500L va come la KAB-500L (volo_hud.cpp), con la sua finestra. La Kh-29L aggancia la macchia
// prima del lancio, dalla baia aperta, col codice giusto. I codici laser: per arma al carico, per il laser in volo dalla pagina LASER. Il
// localizzatore (FINZIONE) col modo ПРГ dell'HUD, la Kh-58 con la testa scelta a terra, il suo profilo di salita e la memoria di 15 s. Il missile in
// volo è un'eco per i radar e una fiamma per chi guarda. Cercatori e guida sono soglie e tempi dei dossier, al livello di gioco del piano 07 §2.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double PORTATA_LASER_M = 10000.0;   // il 24N1 della Kh-29L vede la macchia fin dove si lancia [A] (29 §5.4); STIMA che basti
constexpr double ROLLIO_MAX_DEG = 30.0, MACH_MAX = 1.2;   // i limiti di sgancio dalla baia (29 §13.5, 17 §1.5): ≤ 30° d'inclinazione, M ≤ 1,2
constexpr double VEDE_KH58_DEG = 50.0;   // il cercatore della Kh-58 sente il radar entro ±30° in rotta e fino a −47° [M]: un cono solo, STIMA
constexpr double SIGMA_MISSILE_M2 = 0.1;   // l'eco di un missile di 0,38 m di diametro: STIMA [B] (dossier 06 §4: 0,05–0,5 m² per i missili)
constexpr int ID_MISSILI = 900;            // i missili nel cielo: fra il Prizrak e i voli (1000 in su)
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

double angolo(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    const double na = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), nb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
    if (na < 1e-9 || nb < 1e-9) return 180.0;
    return std::acos(std::clamp((a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / (na * nb), -1.0, 1.0)) / G;
}

const char* nome_stato_cercatore(VoloProva::CercatoreArma::Stato s) {
    switch (s) {
        case VoloProva::CercatoreArma::Stato::cerca: return "CERCA";
        case VoloProva::CercatoreArma::Stato::aggancia: return "AGGANCIA";
        case VoloProva::CercatoreArma::Stato::agganciato: return "AGGANCIATO";
        default: return "SPENTO";
    }
}
}  // namespace

Famiglia VoloProva::famiglia_scelta() const {
    if (!regole_.guidate_077) return Famiglia::nessuna;
    const ArmaScelta a = arma_scelta();
    return a.v ? famiglia(a.v->d) : Famiglia::nessuna;
}

bool VoloProva::pagina_cercatore() const {
    return regole_.guidate_077 && cercatore_.stato != CercatoreArma::Stato::spento && famiglia_scelta() == Famiglia::tv;
}

int VoloProva::codice_baia(int baia) const {
    if (baia < 0 || baia >= 4 || !baie_dati_) return CODICE_DI_SERIE;
    return carico_montato_.baie[static_cast<std::size_t>(baia)].codice;
}

std::string VoloProva::testa_baia(int baia) const {
    if (baia < 0 || baia >= 4 || !baie_dati_) return {};
    return carico_montato_.baie[static_cast<std::size_t>(baia)].testa;
}

int VoloProva::localizzatore_acceso() const {
    if (!regole_.guidate_077 || !avionica_.bus()) return 0;
    return std::clamp(pannello("localizz", 0), 0, 3);
}

std::array<std::string, 2> VoloProva::sottobande_localizzatore(const CaricoMissione& c) const {
    if (const auto v = c.localizzatore.find(','); !c.localizzatore.empty() && v != std::string::npos) return {c.localizzatore.substr(0, v), c.localizzatore.substr(v + 1)};
    return dati_loc_.di_serie;
}

double VoloProva::massima_lancio() const {
    if (famiglia_scelta() != Famiglia::antiradar) return 0.0;
    const auto& s = aereo_.stato();
    return massima_kh58_m(s.z - terreno_.quota(s.x, s.y));
}

std::array<double, 3> VoloProva::punto_mezzo(int mezzo, const std::array<double, 3>& se_no) const {
    if (mezzo < 0 || !colonne_ || mezzo >= static_cast<int>(colonne_->istanze().size())) return se_no;
    const Istanza& i = colonne_->istanze()[static_cast<std::size_t>(mezzo)];
    return {i.x, i.y, i.z + 1.0};
}

double VoloProva::contrasto_cercatore(double x, double y, double dist, bool su_strada) const {
    // il contrasto del punto sul suo fondo, con la foschia (Koschmieder), come la torretta in TV ma senza il suo canale: la luce il cercatore la
    // guarda da sé (luce_min_lux)
    const double vista = std::min(45000.0, meteo_ora_.visibilita_m);
    return contrasto_fondo(x, y, su_strada) * std::exp(-3.912 * dist / std::max(vista, 100.0));
}

double VoloProva::coperto_da_fumo(const std::array<double, 3>& da, const std::array<double, 3>& a, double campo_deg) const {
    // Quanto del campo del cercatore coprono fumo, fuoco e polvere fra lui e il punto: ogni particella vicina alla linea copre il suo disco, col suo
    // retino, sul campo alla sua distanza. Solo le particelle dei 300 m prima del punto e dei 30 dopo (STIMA): è lì che stanno la polvere e il fumo
    // dell'attacco
    const double lx = a[0] - da[0], ly = a[1] - da[1], lz = a[2] - da[2], l = std::max(std::sqrt(lx * lx + ly * ly + lz * lz), 1.0);
    double coperto = 0.0;
    for (const Particella& p : effetti_.particelle()) {
        if (p.tipo == TipoParticella::fiamma || p.tipo == TipoParticella::scia) continue;
        const double px = p.x - da[0], py = p.y - da[1], pz = p.z - da[2];
        const double lungo = (px * lx + py * ly + pz * lz) / l;
        if (lungo < l - 300.0 || lungo > l + 30.0) continue;
        const double qx = px - lx / l * lungo, qy = py - ly / l * lungo, qz = pz - lz / l * lungo;
        const double fra = std::min(p.t / std::max(p.durata, 1e-3), 1.0), raggio = p.r0 + (p.r1 - p.r0) * fra;
        const double densita = p.densita * (1.0 - fra);
        const double campo_m = std::max(lungo, 1.0) * std::tan(campo_deg * 0.5 * G);
        if (std::sqrt(qx * qx + qy * qy + qz * qz) > campo_m + raggio) continue;
        coperto += densita * std::min(raggio * raggio / (campo_m * campo_m), 1.0);
        if (coperto >= 1.0) return 1.0;
    }
    return coperto;
}

VistaTv VoloProva::vista_tv(const DatiArma& d, int baia, const std::array<double, 3>& p) const {
    // Che cosa vede il cercatore nella baia di adesso: luce del giorno sul punto (senza bengala: niente scorciatoie), contrasto, asse dell'aereo, baia
    const auto& s = aereo_.stato();
    VistaTv v;
    const std::array<double, 3> l{p[0] - s.x, p[1] - s.y, p[2] - s.z};
    const double dist = std::max(std::sqrt(l[0] * l[0] + l[1] * l[1] + l[2] * l[2]), 1.0);
    v.lux = lux_;
    v.distanza_m = dist;
    v.visibilita_m = meteo_ora_.visibilita_m;
    v.contrasto = contrasto_cercatore(p[0], p[1], dist, cercatore_.mezzo >= 0);
    const auto c = aereo_.verso_corpo({l[0] / dist, l[1] / dist, l[2] / dist});
    v.fuori_asse_deg = std::acos(std::clamp(c[0], -1.0, 1.0)) / G;
    v.baia_aperta = baie_aperte();
    v.dalla_baia = baia >= 0 && baia < static_cast<int>(baie_.baie.size()) && vista_dalla_baia(baie_.baie[static_cast<std::size_t>(baia)], d.lunghezza, c);
    v.nube = (!meteo_ora_.strati.empty() || !meteo_ora_.celle.empty()) && nube_fra(s.x, s.y, s.z - 2.0, p[0], p[1], p[2]);
    v.coperto = coperto_da_fumo({s.x, s.y, s.z - 2.0}, p, campo_cercatore_deg(d)[0]);
    v.torretta_punto = torretta_fuori() && punto_ && (insegue_ == Insegue::punto || d.tipo == TipoArma::bomba_guidata);
    return v;
}

void VoloProva::comando_agg_arma() {
    // AGG. ARMA (08 §3.7.1): col cercatore spento passa il punto della torretta al cercatore TV dell'arma scelta; acceso, lo spegne
    if (!regole_.guidate_077) return;
    const ArmaScelta a = arma_scelta();
    if (!a.v || famiglia(a.v->d) != Famiglia::tv) {
        annota(a.v && famiglia(a.v->d) == Famiglia::laser_prima ? "AGG. ARMA: CERCATORE LASER, FA DA SÉ" : "AGG. ARMA: L'ARMA NON HA CERCATORE TV");
        return;
    }
    if (cercatore_.stato != CercatoreArma::Stato::spento) {
        cercatore_ = {};
        annota("AGG. ARMA: CERCATORE SPENTO");
        return;
    }
    if (!punto_) {
        annota("AGG. ARMA: LA TORRETTA NON HA UN PUNTO");
        return;
    }
    cercatore_ = {};
    cercatore_.stato = CercatoreArma::Stato::cerca;
    cercatore_.arma = a.v->id, cercatore_.baia = a.baia;
    cercatore_.x = (*punto_)[0], cercatore_.y = (*punto_)[1], cercatore_.z = (*punto_)[2];
    cercatore_.mezzo = insegue_ == Insegue::punto && oggetto_ ? oggetto_->mezzo : -1;
    annota("AGG. ARMA: PUNTO AL CERCATORE " + a.v->d.nome);
}

void VoloProva::passo_cercatore(double dt) {
    const ArmaScelta a = arma_scelta();
    const Famiglia f = a.v ? famiglia(a.v->d) : Famiglia::nessuna;
    // un cercatore è di un'arma: cambiata la stazione, o partita l'arma, si spegne
    if (cercatore_.stato != CercatoreArma::Stato::spento && (!a.v || cercatore_.arma != a.v->id || cercatore_.baia != a.baia)) cercatore_ = {};
    if (f == Famiglia::laser_prima && cercatore_.stato == CercatoreArma::Stato::spento) {
        // il 24N1 della Kh-29L guarda da sé, dalla baia, se c'è una macchia col suo codice (08 §3.7.2)
        cercatore_.stato = CercatoreArma::Stato::cerca;
        cercatore_.arma = a.v->id, cercatore_.baia = a.baia;
    }
    if (cercatore_.stato == CercatoreArma::Stato::spento || !a.v) return;
    const DatiArma& d = a.v->d;
    const auto& s = aereo_.stato();
    const bool prima = cercatore_.stato == CercatoreArma::Stato::agganciato;
    if (f == Famiglia::laser_prima) {
        std::string motivo;
        if (!macchia_) motivo = laser_ ? "MACCHIA COPERTA" : "LASER SPENTO";
        else if (!vede_codice(codice_baia(a.baia), codice_laser_)) motivo = "CODICE";
        else {
            const std::array<double, 3> p = *macchia_;
            const double lx = p[0] - s.x, ly = p[1] - s.y, lz = p[2] - s.z, l = std::max(std::sqrt(lx * lx + ly * ly + lz * lz), 1.0);
            const auto c = aereo_.verso_corpo({lx / l, ly / l, lz / l});
            if (!baie_aperte()) motivo = "BAIA CHIUSA";
            else if (!vista_dalla_baia(baie_.baie[static_cast<std::size_t>(a.baia)], d.lunghezza, c)) motivo = "FUORI DALLA BAIA";
            else if (std::acos(std::clamp(c[0], -1.0, 1.0)) / G > d.cono) motivo = "CARDANO";
            else if (l > PORTATA_LASER_M) motivo = "PORTATA";
            cercatore_.x = p[0], cercatore_.y = p[1], cercatore_.z = p[2];
        }
        cercatore_.motivo = motivo;
        cercatore_.stato = motivo.empty() ? CercatoreArma::Stato::agganciato : CercatoreArma::Stato::cerca;
    } else if (f == Famiglia::tv) {
        // prima dell'aggancio il punto è quello della torretta, che lo deve tenere; agganciato, il cercatore lo tiene da sé (il mezzo che si muove, lo segue)
        if (cercatore_.stato != CercatoreArma::Stato::agganciato && punto_) {
            cercatore_.x = (*punto_)[0], cercatore_.y = (*punto_)[1], cercatore_.z = (*punto_)[2];
            cercatore_.mezzo = insegue_ == Insegue::punto && oggetto_ ? oggetto_->mezzo : -1;
        }
        const auto p = punto_mezzo(cercatore_.mezzo, {cercatore_.x, cercatore_.y, cercatore_.z});
        cercatore_.x = p[0], cercatore_.y = p[1], cercatore_.z = p[2];
        VistaTv v = vista_tv(d, a.baia, p);
        if (cercatore_.stato == CercatoreArma::Stato::agganciato) v.torretta_punto = true;   // ormai tiene la scena da sé
        const EsitoCercatore e = vede_tv(d, v, true);
        cercatore_.motivo = e.motivo;
        if (!e.vede) {
            cercatore_.stato = CercatoreArma::Stato::cerca;
            cercatore_.aggancia_s = 0.0;
        } else if (cercatore_.stato != CercatoreArma::Stato::agganciato) {
            cercatore_.stato = CercatoreArma::Stato::aggancia;
            if ((cercatore_.aggancia_s += dt) >= AGGANCIO_TV_S) cercatore_.stato = CercatoreArma::Stato::agganciato;
        }
    }
    const bool dopo = cercatore_.stato == CercatoreArma::Stato::agganciato;
    if (dopo && !prima) annota("CERCATORE " + d.nome + ": AGGANCIATO");
    if (prima && !dopo) {
        annota("CERCATORE " + d.nome + ": PERSO (" + cercatore_.motivo + ")");
        voce_.chiedi(Frase::aggancio_perso, static_cast<double>(passi_) / 60.0);
    }
}

void VoloProva::passo_localizzatore() {
    // dieci volte al secondo: i radar della difesa, accesi o no, con la voce della lista che gli corrisponde
    if (passi_ % 6 != 0) return;
    std::vector<RadarSentibile> radar;
    const int acceso = localizzatore_acceso();
    if (difesa_ && acceso > 0) {
        const auto& lista = lista_bersagli();
        const auto& tutti = difesa_->radar();
        for (std::size_t i = 0; i < tutti.size(); ++i) {
            const Radar& r = *tutti[i];
            const DatiRadar& d = r.dati();
            RadarSentibile q;
            q.indice = static_cast<int>(i);
            q.x = r.x(), q.y = r.y(), q.z = r.z();
            q.f_ghz = d.f_ghz, q.potenza_kw = d.potenza_picco_kw, q.guadagno_dbi = d.guadagno_dbi, q.lobi_laterali_db = d.lobi_laterali_db;
            // un radar che gira passa col lobo principale a ogni giro e il localizzatore ne tiene la direzione fra un giro e l'altro (STIMA); un illuminatore
            // solo se guarda il Prizrak (il bersaglio 1), se no i lobi laterali
            q.acceso = r.acceso(), q.su_di_noi = d.tipo == TipoRadar::inseguimento ? r.emette_su(1) : true, q.onda_continua = d.elaborazione == Elaborazione::cw;
            // una voce della lista entro 300 m: la distanza da lì, con l'errore della lista (STIMA: il radar sta nella postazione)
            const auto& s = aereo_.stato();
            for (const VoceLista& b : lista)
                if (std::hypot(b.x - r.x(), b.y - r.y()) < 300.0) {
                    const double bx = b.x + b.err_x, by = b.y + b.err_y;
                    q.dist_lista_m = std::sqrt((bx - s.x) * (bx - s.x) + (by - s.y) * (by - s.y) + (r.z() - s.z) * (r.z() - s.z));
                    break;
                }
            radar.push_back(q);
        }
    }
    const auto& s = aereo_.stato();
    localizzatore_.passo(0.1, {s.x, s.y, s.z}, aereo_.verso_mondo({1, 0, 0}), aereo_.verso_mondo({0, 1, 0}), aereo_.verso_mondo({0, 0, 1}),
                         sottobande_localizzatore(carico_montato_), acceso, radar, terreno_);
    // prima del lancio un radar che tace sparisce: l'aggancio si perde (08 §3.7.3)
    if (emettitore_ >= 0 && !localizzatore_.trova(emettitore_)) {
        emettitore_ = -1;
        annota("ПРГ: IL RADAR TACE, AGGANCIO PERSO");
        voce_.chiedi(Frase::aggancio_perso, static_cast<double>(passi_) / 60.0);
    }
}

void VoloProva::calcola_pr_guidata() {
    pr_guidata_ = false;
    const ArmaScelta a = arma_scelta();
    if (!a.v || !armamento_ || aereo_.a_terra()) return;
    const DatiArma& d = a.v->d;
    const Famiglia f = famiglia(d);
    const auto& s = aereo_.stato();
    const double h = s.z - terreno_.quota(s.x, s.y);
    if (h < d.quota_min || h > d.quota_max) return;
    // i limiti di sgancio dalla baia (29 §13.5)
    if (std::abs(aereo_.rollio()) > ROLLIO_MAX_DEG || s.u / std::max(isa(s.z).a, 1.0) > MACH_MAX) return;
    if (f == Famiglia::tv || f == Famiglia::laser_prima) {
        if (cercatore_.stato != CercatoreArma::Stato::agganciato) return;
        const double dist = std::sqrt((cercatore_.x - s.x) * (cercatore_.x - s.x) + (cercatore_.y - s.y) * (cercatore_.y - s.y) + (cercatore_.z - s.z) * (cercatore_.z - s.z));
        pr_guidata_ = dist >= d.portata_min && dist <= d.portata_max;
    } else if (f == Famiglia::antiradar) {
        const Emettitore* e = emettitore_ >= 0 ? localizzatore_.trova(emettitore_) : nullptr;
        if (!e || !copre(dati_loc_.bande, testa_baia(a.baia), e->f_ghz) || e->distanza_m < 0.0) return;
        pr_guidata_ = e->distanza_m >= d.portata_min && e->distanza_m <= massima_kh58_m(h);
    }
}

void VoloProva::passo_guidate(double dt) {
    passo_localizzatore();
    passo_cercatore(dt);
    calcola_pr_guidata();
    // il missile in volo: la fiamma e la scia mentre il motore spinge, qualche secondo di fumo dopo (solo l'aspetto, ma è stato come ogni effetto)
    if (passi_ % 3 == 0)
        for (const Ordigno& b : bombe_) {
            if (b.d->fasi.empty()) continue;
            double motore = 0.0;
            for (const auto& q : b.d->fasi) motore += q.durata;
            const double acceso = b.t - b.d->ritardo_accensione;
            if (acceso >= 0.0 && acceso < motore) effetti_.fiamma(b.x, b.y, b.z);
            if (acceso >= 0.0 && acceso < motore + 3.0) effetti_.scia(b.x, b.y, b.z);
        }
}

void VoloProva::lancio_guidata(const ArmaScelta& a) {
    const DatiArma& d = a.v->d;
    const Famiglia f = famiglia(d);
    const auto& s = aereo_.stato();
    const double h = s.z - terreno_.quota(s.x, s.y);
    if (!armamento_) annota("LANCIO NEGATO: ARMAMENTO DISINSERITO");
    else if (aereo_.a_terra()) annota("LANCIO NEGATO: CARRELLO COMPRESSO");
    else if (lancio_chiesto_.attivo) return;
    else if (h < d.quota_min) annota("LANCIO NEGATO: QUOTA SOTTO " + numero(d.quota_min, 0) + " M");
    else if (h > d.quota_max) annota("LANCIO NEGATO: QUOTA SOPRA " + numero(d.quota_max, 0) + " M");
    // il lancio a cercatore non agganciato non esisteva nel 1983–89 (08 §3.7.1): non si lancia su coordinate
    else if ((f == Famiglia::tv || f == Famiglia::laser_prima) && cercatore_.stato != CercatoreArma::Stato::agganciato)
        annota("LANCIO NEGATO: CERCATORE NON AGGANCIATO" + (cercatore_.motivo.empty() ? std::string() : " (" + cercatore_.motivo + ")"));
    else if (f == Famiglia::antiradar && emettitore_ < 0) annota("LANCIO NEGATO: NESSUN RADAR AGGANCIATO");
    else if (f == Famiglia::antiradar && !copre(dati_loc_.bande, testa_baia(a.baia), localizzatore_.trova(emettitore_)->f_ghz))
        annota("LANCIO NEGATO: LA TESTA " + testa_baia(a.baia) + " NON COPRE LA BANDA DEL RADAR");
    else {
        lancio_chiesto_ = {true, a.baia, a.v->id};
        if (!baie_aperte_) {
            // l'antiradar aspetta le baie; TV e laser le hanno già aperte per agganciare
            baie_aperte_ = true;
            baie_moto_ = BAIE_S;
            chiudi_baie_tra_ = 1.0;
        }
    }
}

void VoloProva::lancio_passo(const std::array<double, 3>& vel, const std::array<double, 3>& giu) {
    if (!lancio_chiesto_.attivo || !baie_aperte() || schianto_) return;
    const LancioChiesto q = lancio_chiesto_;
    lancio_chiesto_ = {};
    int baia = q.baia;
    if (baia >= 2) baia = vive_[3] > vive_[2] ? 3 : 2;
    const auto i = static_cast<std::size_t>(baia);
    const Armeria::Voce* v = armeria_.trova(q.arma);
    if (!v || carico_montato_.baie[i].arma != q.arma || vive_[i] <= 0) return;
    const DatiArma& d = v->d;
    const Famiglia f = famiglia(d);
    const auto& s = aereo_.stato();
    Ordigno b;
    b.d = &d;
    b.id = ++bombe_lanciate_;
    armi_sganciate_.push_back(d.nome);   // 1.9.0
    b.seme = static_cast<std::uint64_t>(b.id);
    b.massa = d.massa;
    // dall'AKU-58 o dalla trave: l'eiettore, come le bombe (STIMA: la spinta dell'AKU-58 non è pubblicata, dossier 29 §13.4)
    b.x = s.x + giu[0] * BAIA_M, b.y = s.y + giu[1] * BAIA_M, b.z = s.z + giu[2] * BAIA_M;
    b.vx = vel[0] + giu[0] * eiettore_m_s(d), b.vy = vel[1] + giu[1] * eiettore_m_s(d), b.vz = vel[2] + giu[2] * eiettore_m_s(d);
    GuidaOrdigno g;
    g.id = b.id, g.f = f, g.codice = codice_baia(baia);
    if (f == Famiglia::tv) g.x = cercatore_.x, g.y = cercatore_.y, g.z = cercatore_.z, g.mezzo = cercatore_.mezzo;
    if (f == Famiglia::antiradar)
        if (const Emettitore* e = localizzatore_.trova(emettitore_)) {
            g.radar = e->indice, g.x = e->x, g.y = e->y, g.z = e->z;
            g.testa = testa_baia(baia);
            g.segno = (b.seme * 0x9E3779B97F4A7C15ull ^ seme_sortita_) & 1u ? 1.0 : -1.0;
        }
    bombe_.push_back(b);
    guide_.push_back(g);
    --vive_[i];
    applica_carico();
    if (f == Famiglia::tv) cercatore_ = {};   // un aggancio per arma: la prossima si aggancia da capo
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    annota("LANCIO " + d.nome + " N. " + std::to_string(b.id) + " · " + baie_.baie[i].nome + " · QUOTA " + numero(sul_terreno, 0) + " M" +
           (f == Famiglia::antiradar ? " · TESTA " + g.testa : f == Famiglia::laser_prima ? " · K" + std::to_string(g.codice) : ""));
    segna("LANCIO");
    if (chiudi_baie_tra_ >= 0.0) chiudi_baie_tra_ = 1.0;
}

Riferimento VoloProva::riferimento_guida(const Ordigno& b, Riferimento& bersaglio, double dt) {
    // Che cosa vede il cercatore di questa arma in questo passo. Senza voce in guide_ (le bombe libere) la macchia, come prima: non la usano
    Riferimento macchia;
    if (macchia_) macchia = {true, (*macchia_)[0], (*macchia_)[1], (*macchia_)[2], 0.0, 0.0, 0.0};
    const auto it = std::find_if(guide_.begin(), guide_.end(), [&b](const GuidaOrdigno& g) { return g.id == b.id; });
    if (it == guide_.end()) return macchia;
    GuidaOrdigno& g = *it;
    const DatiArma& d = *b.d;
    const std::array<double, 3> v{b.vx, b.vy, b.vz};
    switch (g.f) {
        case Famiglia::laser_dopo:
        case Famiglia::laser_prima:
            // codice sbagliato, niente macchia (concept 02 §6)
            return vede_codice(g.codice, codice_laser_) ? macchia : Riferimento{};
        case Famiglia::tv: {
            if (g.persa) return {};
            const auto p = punto_mezzo(g.mezzo, {g.x, g.y, g.z});
            g.x = p[0], g.y = p[1], g.z = p[2];
            const std::array<double, 3> l{p[0] - b.x, p[1] - b.y, p[2] - b.z};
            const double dist = std::sqrt(l[0] * l[0] + l[1] * l[1] + l[2] * l[2]);
            // la Kr negli ultimi 100 m non vede più: cade senza correzioni [M]
            if (d.tipo == TipoArma::bomba_guidata && dist < CIECA_KR_M) return {};
            if (b.t < d.ritardo) return {};
            // perde il bersaglio con fumo e polvere oltre il 40% del campo, una nube, poca luce, o fuori dal cardano: poi va dritta (29 §5.1)
            VistaTv q;
            q.lux = lux_, q.distanza_m = dist, q.visibilita_m = meteo_ora_.visibilita_m;
            q.fuori_asse_deg = angolo(v, l);
            q.nube = (!meteo_ora_.strati.empty() || !meteo_ora_.celle.empty()) && nube_fra(b.x, b.y, b.z, p[0], p[1], p[2]);
            q.coperto = coperto_da_fumo({b.x, b.y, b.z}, p, campo_cercatore_deg(d)[0]);
            q.contrasto = 1.0;   // PROPOSTA DI GIOCO: dopo l'aggancio il contrasto non si rifà (avvicinandosi cresce); contano fumo, nube, luce e cardano
            if (const EsitoCercatore e = vede_tv(d, q, false); !e.vede) {
                g.persa = true;
                annota(d.nome + " N. " + std::to_string(b.id) + ": BERSAGLIO PERSO (" + e.motivo + "), VA DRITTA");
                return {};
            }
            Riferimento r{true, p[0], p[1], p[2], 0.0, 0.0, 0.0};
            if (g.mezzo >= 0 && colonne_) {
                const auto& mz = colonne_->mezzi()[static_cast<std::size_t>(g.mezzo)];
                r.vx = mz.vx, r.vy = mz.vy;
            }
            // la salita programmata della Kh-29T a 0,8 s [A]/[M]: per un attimo il punto sta più in alto (STIMA)
            if (d.tipo == TipoArma::missile && b.t < d.ritardo + SALITA_KH29T_S) r.z += SALITA_KH29T_FRAZ * dist;
            return r;
        }
        case Famiglia::antiradar: {
            // il radar sentito dalla testa: acceso, nella sua banda, nel cono della testa. Se tace, la memoria (15 s); oltre, l'ultimo punto con l'errore
            bool vede = false;
            if (difesa_ && g.radar >= 0 && g.radar < static_cast<int>(difesa_->radar().size()) && !g.persa) {
                const Radar& r = *difesa_->radar()[static_cast<std::size_t>(g.radar)];
                const std::array<double, 3> l{r.x() - b.x, r.y() - b.y, r.z() - b.z};
                vede = r.acceso() && copre(dati_loc_.bande, g.testa, r.dati().f_ghz) && angolo(v, l) <= VEDE_KH58_DEG;
                if (vede) {
                    if (g.buio_s > 0.0) annota(d.nome + " N. " + std::to_string(b.id) + ": IL RADAR È TORNATO, LO RIPRENDE");
                    g.x = r.x(), g.y = r.y(), g.z = r.z(), g.buio_s = 0.0, g.volato_buio_m = 0.0;
                }
            }
            if (!vede) {
                if (g.buio_s == 0.0 && !g.persa) annota(d.nome + " N. " + std::to_string(b.id) + ": IL RADAR TACE, MEMORIA");
                g.buio_s += dt;
                g.volato_buio_m += std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) * dt;
                if (!g.persa && g.buio_s > d.memoria) {
                    g.persa = true;   // finita la memoria: anche se si riaccende, la testa non lo riprende
                    annota(d.nome + " N. " + std::to_string(b.id) + ": MEMORIA FINITA, VA SULL'ULTIMO PUNTO");
                }
            }
            const std::array<double, 3> ultimo{g.x, g.y, g.z};
            const auto t = g.persa ? punto_al_buio(ultimo, {b.x, b.y, b.z}, g.volato_buio_m, g.segno) : ultimo;
            bersaglio = {true, t[0], t[1], t[2], 0.0, 0.0, 0.0};
            if (b.t < d.ritardo) return {};
            // il profilo (29 §5.5): sale a 20° finché il punto è 27° sotto la rotta, poi picchia in navigazione proporzionale
            const std::array<double, 3> l{t[0] - b.x, t[1] - b.y, t[2] - b.z};
            if (!g.tuffo && angolo(v, l) >= TUFFO_KH58_DEG) g.tuffo = true;
            if (g.tuffo) return {true, t[0], t[1], t[2], 0.0, 0.0, 0.0};
            const double lh = std::max(std::hypot(l[0], l[1]), 1.0);
            return {true, b.x + l[0] / lh * 10000.0, b.y + l[1] / lh * 10000.0, b.z + 10000.0 * std::tan(SALITA_KH58_DEG * G), 0.0, 0.0, 0.0};
        }
        // 0.81: i missili aria-aria (volo_aria_aria.cpp)
        case Famiglia::aria_ir:
        case Famiglia::aria_sar: return riferimento_aria(b, g, bersaglio, dt);
        default: return macchia;
    }
}

void VoloProva::missili_nel_cielo() {
    // il missile in volo è un'eco nuova per i radar che lo illuminano, che arriva dalla direzione del Prizrak (08 §6.1): la Kh-58 in salita si vede
    static const FirmaRadar firma = FirmaRadar::costante(SIGMA_MISSILE_M2);
    for (const Ordigno& b : bombe_) {
        if (b.d->tipo != TipoArma::missile) continue;
        BersaglioRadar q;
        q.id = ID_MISSILI + b.id % 100;
        q.x = b.x, q.y = b.y, q.z = b.z, q.vx = b.vx, q.vy = b.vy, q.vz = b.vz;
        const double v = std::max(std::hypot(b.vx, b.vy), 1.0);
        q.avanti = {b.vx / v, b.vy / v, 0.0};
        q.destra = {b.vy / v, -b.vx / v, 0.0};
        q.pioggia = &campo_pioggia_;
        q.firma = &firma;
        q.portata_strumentale = portata_strumentale();   // 0.102.1: oltre lo schermo, nessuna eco
        q.con_storia = false;
        bersagli_cielo_.push_back(q);
    }
}

std::vector<VoceHud> VoloProva::emettitori_hud() const {
    std::vector<VoceHud> r;
    // dove li disegna l'HUD: un radar fuori dal vetro sta sul bordo, e il cursore lo prende lì (PROPOSTA DI GIOCO)
    for (const Emettitore& e : localizzatore_.sentiti())
        r.push_back({e.indice, std::clamp(e.az, -CursoreHud::AZ_MAX, CursoreHud::AZ_MAX), std::clamp(e.el, PRG_EL_MIN_DEG, CursoreHud::EL_MAX), e.distanza_m > 0.0 ? e.distanza_m : 1e9, Genere::emettitore});
    return r;
}

// --- il disegno: solo lettura ---

void VoloProva::disegna_prg(Tela& t, const Camera& cam, const Rettangolo& r) {
    // Il modo ПРГ (33 §2.3, 08 §3.7.3): un rombo per ogni radar che il localizzatore sente, col tipo della libreria se lo riconosce; il cursore; il
    // radar agganciato in un quadrato; a destra la scala della distanza con la massima di lancio e la distanza stimata. Senza localizzatore, lo dice
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const auto& s = aereo_.stato();
    const auto proietta_corpo = [&](double az, double el, int& sx, int& sy) {
        const double ce = std::cos(el * G);
        const auto d = aereo_.verso_mondo({ce * std::cos(az * G), ce * std::sin(az * G), -std::sin(el * G)});
        const V3 q = cam.in_camera({s.x + d[0] * 1000.0, s.y + d[1] * 1000.0, s.z + d[2] * 1000.0});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    t.imposta_ritaglio(r);
    const int acceso = localizzatore_acceso();
    if (acceso == 0) riga_tiro("LOCALIZZ. SPENTO", verde);   // 0.80.1: nella zona del tiro
    for (const Emettitore& e : localizzatore_.sentiti()) {
        int x = 0, y = 0;
        if (!proietta_corpo(std::clamp(e.az, -CursoreHud::AZ_MAX, CursoreHud::AZ_MAX), std::clamp(e.el, PRG_EL_MIN_DEG, CursoreHud::EL_MAX), x, y)) continue;
        // un radar ai bordi del campo del cursore resta tutto dentro il vetro: il rombo e il suo quadrato non si tagliano a metà
        x = std::clamp(x, r.x + 9, r.x + r.w - 10), y = std::clamp(y, r.y + 9, r.y + r.h - 10);
        const std::uint8_t c = e.indice == emettitore_ ? chiaro : verde;
        t.linea(x - 4, y, x, y - 4, c);
        t.linea(x, y - 4, x + 4, y, c);
        t.linea(x + 4, y, x, y + 4, c);
        t.linea(x, y + 4, x - 4, y, c);
        fosforo_.disegna(t, x + 6, y - 3, e.tipo == 'X' ? "Х" : "?", c, Allinea::sinistra);
        if (e.indice == emettitore_) t.cornice(x - 7, y - 7, 15, 15, chiaro);
    }
    // il cursore, come in ATT-ZEM
    int sx = 0, sy = 0;
    if (proietta_corpo(cursore_.az, cursore_.el, sx, sy)) {
        if (regole_.correzioni_0771) sx = std::clamp(sx, r.x + 7, r.x + r.w - 8), sy = std::clamp(sy, r.y + 7, r.y + r.h - 8);   // tutto nel vetro, come i rombi
        quadrato_cursore_ = {sx - 7, sy - 7, 15, 15};
        const std::uint8_t col = voce_cursore_ >= 0 ? chiaro : verde;
        for (const int ox : {-1, 1})
            for (const int oy : {-1, 1}) {
                t.linea_orizzontale(std::min(sx + ox * 7, sx + ox * 3), std::max(sx + ox * 7, sx + ox * 3), sy + oy * 7, col);
                t.linea_verticale(sx + ox * 7, std::min(sy + oy * 7, sy + oy * 3), std::max(sy + oy * 7, sy + oy * 3), col);
            }
    }
    // la scala della distanza: 0–80 km, la massima di lancio come una tacca lunga, la distanza stimata come un triangolo. Sta fra la scala di
    // beccheggio e il nastro della quota (che è a r.w − 45), sotto ПР: più a destra copriva la quota
    // 0.80.1: dodici punti più su, perché finisca sopra le righe basse (da r.y + 78)
    const int x0 = r.x + r.w - PRG_SCALA_DA_DESTRA, y0 = r.y + 66, h = 80;
    const double km_max = 80.0;
    scritte_hud_.push_back({{x0 - 6, y0 - 3, 13, h + 7}, "scala ПРГ"});
    scale_hud_.push_back({{x0 - 6, y0 - 3, 13, h + 7}, "scala del ПРГ"});   // il suo rettangolo: le scritte e i numeri della scala di beccheggio la evitano
    t.linea_verticale(x0, y0, y0 + h, verde);
    for (int k = 0; k <= 80; k += 20) t.linea_orizzontale(x0 - 2, x0, y0 + h - static_cast<int>(std::lround(k / km_max * h)), verde);
    const int ym = y0 + h - static_cast<int>(std::lround(std::min(massima_lancio() / 1000.0, km_max) / km_max * h));
    t.linea_orizzontale(x0 - 6, x0 + 4, ym, chiaro);
    if (const Emettitore* e = emettitore_ >= 0 ? localizzatore_.trova(emettitore_) : nullptr; e && e->distanza_m > 0.0) {
        const int yd = y0 + h - static_cast<int>(std::lround(std::min(e->distanza_m / 1000.0, km_max) / km_max * h));
        t.linea(x0 + 2, yd, x0 + 6, yd - 3, chiaro);
        t.linea(x0 + 2, yd, x0 + 6, yd + 3, chiaro);
    }
    t.togli_ritaglio();
}

void VoloProva::disegna_cercatore(Tela& t, const Rettangolo& r, const Posa& a) {
    // L'immagine del cercatore dell'arma (08 §3.7.1, §5.2): dalla baia, col suo campo stretto, in bianco e nero sull'ambra della pagina, con la sua
    // marca. Nella baia chiusa non vede niente. Solo disegno
    const ArmaScelta s = arma_scelta();
    const auto chiaro = static_cast<std::uint8_t>(blocco::AMBRA + 7), scuro = static_cast<std::uint8_t>(blocco::AMBRA);
    const bool grande = r.w >= 320;
    const Carattere& f = grande ? b10_ : fosforo_;
    const int riga_h = grande ? 14 : 9, m = grande ? 6 : 2;
    if (!s.v) return;
    const DatiArma& d = s.v->d;
    const auto campo = campo_cercatore_deg(d);
    const double dx = cercatore_.x - a.x, dy = cercatore_.y - a.y, dz = cercatore_.z - (a.z - 2.5), n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
    if (!baie_aperte()) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, scuro);
    } else {
        const Camera cam({a.x, a.y, a.z - 2.5}, std::atan2(dx, dy) / G, std::asin(std::clamp(dz / n, -1.0, 1.0)) / G, 0.0, r, campo[0]);
        disegna_mondo(t, cam);
        // il vidicon del cercatore: otto livelli d'ambra; sotto la sua luce è nero
        const double guadagno = lux_ >= d.luce_min_lux ? 1.0 : 0.0;
        for (int y = r.y; y < r.y + r.h; ++y) {
            std::uint8_t* riga = t.riga(y);
            for (int x = r.x; x < r.x + r.w; ++x) {
                const double q = std::clamp((luminanza_[riga[x]] - 0.08) * guadagno / 0.85, 0.0, 1.0) * 7.0;
                int g = static_cast<int>(q);
                if ((q - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
                riga[x] = static_cast<std::uint8_t>(blocco::AMBRA + std::min(g, 7));
            }
        }
    }
    t.imposta_ritaglio(r);
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2, k = grande ? 2 : 1;
    // la marca: una croce aperta; agganciato un quadrato, mentre aggancia lampeggia
    for (const int sgn : {-1, 1}) {
        t.linea_orizzontale(cx + sgn * 5 * k, cx + sgn * 14 * k, cy, chiaro);
        t.linea_verticale(cx, cy + sgn * 5 * k, cy + sgn * 12 * k, chiaro);
    }
    const bool lampo = (passi_ / 8) % 2 == 0;
    if (cercatore_.stato == CercatoreArma::Stato::agganciato || (cercatore_.stato == CercatoreArma::Stato::aggancia && lampo))
        t.cornice(cx - 6 * k, cy - 6 * k, 12 * k + 1, 12 * k + 1, chiaro);
    f.disegna(t, r.x + r.w / 2, r.y + m, d.nome + " " + numero(campo[0], 1) + "°×" + numero(campo[1], 1) + "°", chiaro, Allinea::centro, scuro);
    f.disegna(t, r.x + m, r.y + r.h - m - riga_h + 2, nome_stato_cercatore(cercatore_.stato), chiaro, Allinea::sinistra, scuro);
    if (!cercatore_.motivo.empty()) {
        const int w = f.misura(cercatore_.motivo) + 4;
        t.rettangolo_pieno(r.x + r.w - m - w, r.y + r.h - m - riga_h, w, riga_h, chiaro);
        f.disegna(t, r.x + r.w - m - 2, r.y + r.h - m - riga_h + 2, cercatore_.motivo, scuro, Allinea::destra, blocco::AMBRA + 7);
    }
    f.disegna(t, r.x + r.w - m, r.y + m + riga_h, "D " + numero(n / 1000.0, 1), chiaro, Allinea::destra, scuro);
    if (pr_) f.disegna(t, r.x + m, r.y + m + riga_h, "ПР", chiaro, Allinea::sinistra, scuro);
    t.togli_ritaglio();
}

void VoloProva::pagina_laser_077() {
    // La pagina LASER coi codici (08 §3.7.2): il codice del laser, C− e C+; per ogni baia con un'arma laser il suo codice, OK se è lo stesso
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    scrivi(4, 3, "CODICE LASER K" + std::to_string(codice_laser_), 7);
    int y = 12, righe = 0;
    for (int i = 0; i < 4 && baie_dati_; ++i) {
        const CaricoBaia& b = carico_montato_.baie[static_cast<std::size_t>(i)];
        const Armeria::Voce* v = b.arma.empty() ? nullptr : armeria_.trova(b.arma);
        if (!v || v->d.guida != TipoGuida::laser || vive_[static_cast<std::size_t>(i)] <= 0 || righe >= 2) continue;
        const bool ok = vede_codice(b.codice, codice_laser_);
        scrivi(4, y, baie_.baie[static_cast<std::size_t>(i)].nome + " " + v->d.nome + " K" + std::to_string(b.codice) + (ok ? " OK" : " NO"), ok ? 6 : 7);
        y += 9, ++righe;
    }
    if (righe == 0) scrivi(4, y, "NESSUNA ARMA LASER", 3), y += 9;
    const std::string stato = raffredda_ ? "RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0) + " S"
                              : laser_   ? "ACCESO"
                              : torretta_fuori() ? "PRONTO" : "TORRETTA DENTRO";
    scrivi(4, 32, stato, raffredda_ || laser_ ? 7 : 5);
    scrivi(4, 43, "CICLO", 5);
    t.cornice(40, 42, 84, 8, static_cast<std::uint8_t>(C + 5));
    const int pieno = static_cast<int>(std::lround((1.0 - calore_s_ / LASER_MAX_S) * 82.0));
    if (pieno > 0) t.rettangolo_pieno(41, 43, pieno, 6, static_cast<std::uint8_t>(C + 6));
    const double disp = raffredda_ ? 0.0 : LASER_MAX_S - calore_s_;
    const double serve = t_impatto_ ? *t_impatto_ : caduta_s_;
    const bool soluzione = t_impatto_ || (impatto_ && laser_rimaste() > 0);
    scrivi(4, 54, "SERVE " + (soluzione ? numero(serve, 0) : std::string("--")) + " DISP " + numero(disp, 0) + " S", soluzione && serve > disp ? 7 : 6);
    scrivi(4, 66, std::string("AUTO ") + (laser_auto_ ? "T-12 INSERITO" : "DISINSERITO"), laser_auto_ ? 7 : 5);
    const std::string av = avviso_termico();
    scrivi(4, 78, "IR " + (av.empty() ? std::string("PRONTO") : av), av == "GUASTO" || av == "CALDO" || av == "RISERVA" ? 7 : ir_acceso_ ? 6 : 4);
}

}  // namespace prizrak
