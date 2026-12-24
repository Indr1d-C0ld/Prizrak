// I missili aria-aria nel volo (nodo 81, regola aria_aria_081; docs/08_progetto_puntamento_e_cannone.md §3.1–§3.6, §5.1–§5.6, §6, §7 e la riga 81
// del §8; dossier 29 §4, §13 e 33 §3.3–§3.6; app/aria_aria.*, data/sensori/aria_aria.toml). R-27R dalla baia principale con l'eiettore AKU-470,
// R-73 e R-60M dalle laterali sul trapezio a rotaia (FINZIONE dichiarata). Un gesto solo: il pulsante di lancio porta fuori il trapezio (porta,
// uscita), il cercatore guarda dove gli dicono IRST, radar, casco o l'asse (Фи0) e aggancia sulla rotaia; col cercatore agganciato lo stesso
// pulsante lancia, e il trapezio rientra. L'R-27R vuole il radar in РНП, che illumina dal lancio all'impatto: se l'illuminazione manca, va dritto.
// Le zone di lancio (Dр макс, Dр2 макс, Dр мин) si misurano nel passo facendo volare il missile del gioco contro il designato, un limite ogni
// terzo di secondo; ПР e ОТВ sono stato. L'aereo colpito cade, resta danneggiato o è mancato; rottami e missile restano a terra e sono prove.
// Chi è agganciato o illuminato lo «sa», come dato. Dal nodo 82 (regola nato_082) un caccia NATO della reazione lo sente col suo avvisatore e
// manovra, vede arrivare il missile e ha il diritto di rispondere (VoloProva::nato_prepara_caccia); dal nodo 83 lancia bengala e chaff contro il
// missile (volo_contromisure.cpp), e i bengala possono sedurre il cercatore infrarosso (Contromisure::cercatore, qui sotto). Un aereo del
// calendario vola il suo piano.
// Al livello di gioco del piano 07 §2. Il disegno non tocca lo stato; le estrazioni vengono dal seme della sortita con un contatore.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double TRAPEZIO_SCENDE_M = 0.8;      // quanto il trapezio porta il missile sotto la baia: STIMA
constexpr double MEMORIA_IR_S = 0.5;           // un cercatore infrarosso che non vede per tanto ha perso il bersaglio: STIMA
constexpr double VAMPATA_LANCIO_S = 2.0;       // per quanto la fiamma d'un lancio sta accanto all'aereo, per chi guarda di notte: STIMA
constexpr double VAMPATA_LANCIO_M2 = 30.0;     // quanto vale come luce, come la vampata del cannone (data/armi/gsh301.toml): STIMA

double estrai(std::uint64_t seme, std::uint64_t k) {
    std::uint64_t z = (seme ^ 0x0810AAull) + k * 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return static_cast<double>((z ^ (z >> 31)) >> 11) / 9007199254740992.0;
}
double punto3(const std::array<double, 3>& a, const std::array<double, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double angolo_fra(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    const double na = std::sqrt(punto3(a, a)), nb = std::sqrt(punto3(b, b));
    if (na < 1e-9 || nb < 1e-9) return 180.0;
    return std::acos(std::clamp(punto3(a, b) / (na * nb), -1.0, 1.0)) / G;
}
const char* lettera(Sorgente s) { return s == Sorgente::irst ? "Л" : s == Sorgente::radar ? "Р" : s == Sorgente::casco ? "Ш" : "Ф"; }
}  // namespace

FamigliaAA VoloProva::famiglia_aa_scelta() const {
    if (!aria_aria_c_e()) return FamigliaAA::nessuna;
    const ArmaScelta a = arma_scelta();
    return a.v && dati_aa_.trova(a.v->id) ? famiglia_aa(a.v->d) : FamigliaAA::nessuna;
}

const DatiArma& VoloProva::missile_in_volo(const Armeria::Voce& v) const {
    const auto it = aa_volo_.find(v.id);
    return it == aa_volo_.end() ? v.d : *it->second;
}

void VoloProva::azzera_aria_aria() {
    for (auto& t : trapezi_) t.azzera();
    trapezio_rientra_tra_ = {-1.0, -1.0};
    trapezio_usi_ = 0;
    cerc_aa_ = {};
    zona_aa_ = {};
    zona_solutore_ = {};
    zona_arma_.clear();
    zona_c_e_ = false;
    des_ha_prima_ = des_ha_vel_ = false;
    pr_aa_ = otv_aa_ = false;
    lancio_aa_chiesto_ = {};
    rapporto_aa_ = {};
    aa_illuminati_.clear();
    rottami_aerei_.clear(), missili_a_terra_.clear();
    aerei_aa_.clear();
    aa_vampata_fino_s_ = -1e9;
    aa_tono_passo_ = 0;
}

void VoloProva::aerei_aa_aggiorna() {
    // Gli aerei del mondo in questo passo, gli stessi che vedono l'IRST e il radar: servono ai cercatori e alle spolette anche a sensori spenti
    aerei_aa_.clear();
    if (!aria_aria_c_e()) return;
    const bool in_volo = std::any_of(guide_.begin(), guide_.end(), [](const GuidaOrdigno& g) { return g.f == Famiglia::aria_ir || g.f == Famiglia::aria_sar; });
    if (!in_volo && !trapezio_aperto() && famiglia_aa_scelta() == FamigliaAA::nessuna) return;
    sorgenti_ir_aggiorna();
    aerei_aa_ = sorgenti_ir_;
    if (!irst_acceso() && pul() == 0) sorgenti_ir_.clear(), sorgenti_parol_.clear();   // come lo lascia passo_sensori a sensori spenti
}

const SorgenteIR* VoloProva::aereo_aa(int id) const {
    for (const SorgenteIR& s : aerei_aa_)
        if (s.id == id) return &s;
    return nullptr;
}

bool VoloProva::aereo_grande(const SorgenteIR& s) const {
    return s.classe >= 0 && s.classe < static_cast<int>(firme_ir_.classi.size()) && firme_ir_.classi[static_cast<std::size_t>(s.classe)].filtro == "grandi";
}

int VoloProva::baia_trapezio(const ArmaScelta& a) const {
    if (a.baia < 2) return a.baia;
    // fra le laterali, quella che ne ha di più (L1 a pari), come le bombe
    const bool l1 = carico_montato_.baie[2].arma == a.v->id && vive_[2] > 0, l2 = carico_montato_.baie[3].arma == a.v->id && vive_[3] > 0;
    if (l1 && l2) return vive_[3] > vive_[2] ? 3 : 2;
    return l2 ? 3 : 2;
}

std::array<double, 3> VoloProva::posto_rotaia(int baia) const {
    const auto& s = aereo_.stato();
    const DatiBaia& b = baie_.baie[static_cast<std::size_t>(std::clamp(baia, 0, 3))];
    const auto d = aereo_.verso_mondo({baie_.baricentro_x - b.x, b.y, b.z + TRAPEZIO_SCENDE_M});
    return {s.x + d[0], s.y + d[1], s.z + d[2]};
}

std::optional<std::array<double, 3>> VoloProva::direzione_designata(Sorgente& da) const {
    // Chi dice al cercatore dove guardare (08 §3.5, §5.3; 33 §3.3): in Фи0 nessuno, guarda sull'asse; col casco l'anello, qualunque cosa abbiano
    // agganciato IRST e radar; se no il bersaglio designato, se è d'aria
    if (modo_vicino_ == ModoVicino::fi0) {
        da = Sorgente::hud;
        return aereo_.verso_mondo({1, 0, 0});
    }
    if (modo_vicino_ == ModoVicino::shlem && vista_di_cabina()) {
        da = Sorgente::casco;
        const double ce = std::cos(anello_.el * G);
        return aereo_.verso_mondo({ce * std::cos(anello_.az * G), ce * std::sin(anello_.az * G), -std::sin(anello_.el * G)});
    }
    const Designato d = designato();
    if (!d.valido || d.genere != Genere::aria) return std::nullopt;
    da = d.da;
    const auto& s = aereo_.stato();
    const double dx = d.x - s.x, dy = d.y - s.y, dz = d.z - s.z, n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1e-6);
    return std::array<double, 3>{dx / n, dy / n, dz / n};
}

double VoloProva::distanza_designato_aria() const {
    const Designato d = designato();
    if (!d.valido || d.genere != Genere::aria || d.errore_m < 0.0) return -1.0;
    const auto& s = aereo_.stato();
    return std::sqrt((d.x - s.x) * (d.x - s.x) + (d.y - s.y) * (d.y - s.y) + (d.z - s.z) * (d.z - s.z));
}

std::string VoloProva::limite_lancio_aria() const {
    const ArmaScelta a = arma_scelta();
    const DatiMissileAA* m = a.v ? dati_aa_.trova(a.v->id) : nullptr;
    if (!m) return "NESSUN MISSILE";
    const auto& s = aereo_.stato();
    StatoLancio q;
    q.nz = aereo_.nz(), q.rollio_deg = aereo_.rollio(), q.rollio_deg_s = s.p / G;
    q.mach = s.u / std::max(isa(s.z).a, 1.0);
    q.quota_m = s.z - terreno_.quota(s.x, s.y);
    q.armamento = armamento_, q.a_terra = aereo_.a_terra();
    return limite_lancio(a.v->d, *m, dati_aa_, q);
}

std::optional<std::array<double, 3>> VoloProva::zona_lancio() const {
    if (!aria_aria_c_e() || !zona_c_e_ || !zona_aa_.valida || famiglia_aa_scelta() == FamigliaAA::nessuna) return std::nullopt;
    return std::array<double, 3>{zona_aa_.max_m, zona_aa_.max2_m, zona_aa_.min_m};
}

int VoloProva::tono_cercatore() const {
    if (famiglia_aa_scelta() != FamigliaAA::ir || !avionica_.bus()) return 0;
    if (cerc_aa_.stato == CercatoreAA::Stato::agganciato) return 2;
    return cerc_aa_.stato == CercatoreAA::Stato::spento ? 0 : 1;
}

void VoloProva::passo_cercatore_aa(double dt, const ArmaScelta& a) {
    const FamigliaAA fa = a.v && dati_aa_.trova(a.v->id) ? famiglia_aa(a.v->d) : FamigliaAA::nessuna;
    const int baia = fa == FamigliaAA::ir ? baia_trapezio(a) : a.baia;
    // un cercatore è di un missile: cambiata la stazione, o partito il missile, si spegne
    if (cerc_aa_.stato != CercatoreAA::Stato::spento && (fa == FamigliaAA::nessuna || cerc_aa_.arma != a.v->id || cerc_aa_.baia != baia)) cerc_aa_ = {};
    if (fa == FamigliaAA::nessuna) return;
    const DatiArma& d = a.v->d;
    const DatiMissileAA& m = *dati_aa_.trova(a.v->id);
    const bool prima = cerc_aa_.stato == CercatoreAA::Stato::agganciato;
    const auto perso = [&](const std::string& motivo) {
        cerc_aa_.stato = CercatoreAA::Stato::cerca;
        cerc_aa_.aggancia_s = 0.0;
        cerc_aa_.vero = 0;
        cerc_aa_.ha_prima = false;
        cerc_aa_.motivo = motivo;
    };
    cerc_aa_.arma = a.v->id, cerc_aa_.baia = baia;
    if (fa == FamigliaAA::sar) {
        // l'R-27R: il «cercatore» è il radar di bordo in РНП sul bersaglio, dentro il cono di designazione del missile (29 §4.1)
        const TracciaBordo* t = radar_c_e() ? radar_bordo_.agganciata() : nullptr;
        cerc_aa_.da = Sorgente::radar;
        cerc_aa_.designato = t != nullptr;
        if (!t || t->stato != StatoTraccia::agganciato) {
            perso(t ? "RADAR IN MEMORIA" : pul() == 0 ? "RADAR SPENTO" : "SERVE РНП");
        } else if (angolo_fra(aereo_.verso_mondo({1, 0, 0}), t->dir) > d.cono) {
            perso("FUORI ASSE");
        } else {
            cerc_aa_.stato = CercatoreAA::Stato::agganciato;
            cerc_aa_.vero = t->vero;
            cerc_aa_.dir = t->dir;
            cerc_aa_.motivo.clear();
        }
    } else {
        const Trapezio& tr = trapezi_[static_cast<std::size_t>(baia - 2)];
        if (!tr.fuori()) {
            // il cercatore nella baia non vede: aggancia solo sulla rotaia, col trapezio fuori (17 §1.2)
            if (cerc_aa_.stato != CercatoreAA::Stato::spento) cerc_aa_ = {};
            cerc_aa_.arma = a.v->id, cerc_aa_.baia = baia;
            cerc_aa_.motivo = tr.chiuso() ? "TRAPEZIO DENTRO" : "TRAPEZIO IN MOTO";
            if (prima) annota("CERCATORE " + d.nome + ": SPENTO, IL TRAPEZIO RIENTRA");
            return;
        }
        Sorgente da = Sorgente::hud;
        const auto dir = direzione_designata(da);
        const auto pos = posto_rotaia(baia);
        const auto asse = aereo_.verso_mondo({1, 0, 0});
        const AmbienteIrst amb = ambiente_irst();
        cerc_aa_.designato = dir.has_value();
        if (cerc_aa_.stato == CercatoreAA::Stato::agganciato) {
            // tiene il bersaglio da sé, finché resta nel campo di designazione, la linea di mira non corre troppo e lo vede
            const SorgenteIR* s = aereo_aa(cerc_aa_.vero);
            if (!s) {
                perso("SPARITO");
            } else {
                const VistaCercatore v = vede_ir(m, firme_ir_, dati_irst_, pos, asse, d.cono, *s, amb);
                const std::array<double, 3> l{(s->x - pos[0]) / std::max(v.distanza_m, 1.0), (s->y - pos[1]) / std::max(v.distanza_m, 1.0), (s->z - pos[2]) / std::max(v.distanza_m, 1.0)};
                const auto corpo = aereo_.verso_corpo(l);
                const double corsa = cerc_aa_.ha_prima && dt > 0.0 ? angolo_fra(corpo, cerc_aa_.prima) / dt : 0.0;
                cerc_aa_.prima = corpo, cerc_aa_.ha_prima = true;
                cerc_aa_.dir = l;
                if (!v.vede()) perso(testo_motivo(v.motivo));
                else if (d.inseguimento > 0.0 && corsa > d.inseguimento) perso("TROPPO VELOCE");
                else if (m.tieni_casco && cerc_aa_.da == Sorgente::casco && (!dir || angolo_fra(*dir, l) > dati_irst_.anello_raggio_deg + m.campo_deg)) perso("FUORI ANELLO");
            }
        } else if (!dir) {
            perso("NO DESIGNAZIONE");
        } else {
            // cerca attorno alla direzione che gli danno: il più vicino a quella, dentro il suo campo istantaneo e dentro il limite fuori asse
            cerc_aa_.da = da;
            cerc_aa_.dir = *dir;
            const SorgenteIR* meglio = nullptr;
            double d_meglio = 1e9;
            MotivoCercatore perche = MotivoCercatore::fuori_campo;
            bool qualcuno = false;
            for (const SorgenteIR& s : aerei_aa_) {
                const std::array<double, 3> l{s.x - pos[0], s.y - pos[1], s.z - pos[2]};
                const double sc = angolo_fra(*dir, l);
                if (sc > m.campo_deg) continue;
                const VistaCercatore v = vede_ir(m, firme_ir_, dati_irst_, pos, asse, d.cono, s, amb);
                if (!v.vede()) {
                    if (!qualcuno || v.motivo != MotivoCercatore::fuori_campo) perche = v.motivo;
                    qualcuno = true;
                    continue;
                }
                if (sc < d_meglio) meglio = &s, d_meglio = sc;
            }
            if (!meglio) {
                perso(qualcuno ? testo_motivo(perche) : angolo_fra(asse, *dir) > d.cono ? "FUORI CAMPO" : "NIENTE LÌ");
            } else {
                cerc_aa_.stato = CercatoreAA::Stato::aggancia;
                cerc_aa_.motivo.clear();
                if ((cerc_aa_.aggancia_s += dt) >= m.aggancio_s) {
                    cerc_aa_.stato = CercatoreAA::Stato::agganciato;
                    cerc_aa_.vero = meglio->id;
                    cerc_aa_.ha_prima = false;
                }
            }
        }
    }
    const bool dopo = cerc_aa_.stato == CercatoreAA::Stato::agganciato;
    if (dopo && !prima && fa == FamigliaAA::ir) annota("CERCATORE " + d.nome + ": AGGANCIATO · " + (cerc_aa_.da == Sorgente::hud ? std::string("ФИ0") : std::string(nome_sorgente(cerc_aa_.da))));
    if (prima && !dopo) {
        annota(fa == FamigliaAA::ir ? "CERCATORE " + d.nome + ": PERSO (" + cerc_aa_.motivo + ")" : d.nome + ": SENZA ILLUMINAZIONE (" + cerc_aa_.motivo + ")");
        voce_.chiedi(Frase::aggancio_perso, tempo());
    }
}

void VoloProva::passo_zona_aa(const ArmaScelta& a, const std::array<double, 3>& vel, const std::array<double, 3>& giu) {
    // La zona di lancio (33 §3.6): c'è solo se del designato si sa la distanza. Una zona al secondo, sulle condizioni di quando parte; un volo di
    // previsione per passo, perché il gioco non si fermi: la zona esce una trentina di passi dopo
    const FamigliaAA fa = a.v && dati_aa_.trova(a.v->id) ? famiglia_aa(a.v->d) : FamigliaAA::nessuna;
    const double dist = fa == FamigliaAA::nessuna ? -1.0 : distanza_designato_aria();
    if (dist < 0.0 || !avionica_.funziona(Avionica::calcolatore) || schianto_) {
        zona_c_e_ = false;
        zona_aa_ = {};
        zona_solutore_.ferma();
        des_ha_prima_ = des_ha_vel_ = false;
        return;
    }
    if (zona_arma_ != a.v->id) {
        // cambiato il missile: la zona di prima non vale più
        zona_arma_ = a.v->id;
        zona_solutore_.ferma();
        zona_c_e_ = false;
        zona_aa_ = {};
    }
    const int n = dati_aa_.zona_ogni_passi;
    if (passi_ % static_cast<std::uint64_t>(n) == 0) {
        const Designato des = designato();
        const auto& s = aereo_.stato();
        // la velocità del bersaglio: dal radar se la misura; se no dalla posizione di un periodo fa (IRST col telemetro)
        const TracciaBordo* t = radar_c_e() ? radar_bordo_.agganciata() : nullptr;
        if (t && des.da == Sorgente::radar && t->ha_velocita) {
            des_vel_ = {t->vx, t->vy, 0.0};
            des_ha_vel_ = true;
        } else if (des_ha_prima_) {
            const double k = 60.0 / n;
            des_vel_ = {(des.x - des_prima_[0]) * k, (des.y - des_prima_[1]) * k, (des.z - des_prima_[2]) * k};
            des_ha_vel_ = true;
        }
        des_prima_ = {des.x, des.y, des.z};
        des_ha_prima_ = true;
        if (des_ha_vel_ && !zona_solutore_.in_corso()) {
            const std::array<double, 3> dir{(des.x - s.x) / dist, (des.y - s.y) / dist, (des.z - s.z) / dist};
            std::array<double, 3> pos{s.x, s.y, s.z}, v0 = vel;
            if (fa == FamigliaAA::ir) {
                pos = posto_rotaia(baia_trapezio(a));
            } else {
                pos = {s.x + giu[0] * BAIA_M, s.y + giu[1] * BAIA_M, s.z + giu[2] * BAIA_M};
                v0 = {vel[0] + giu[0] * dati_aa_.eiettore_m_s, vel[1] + giu[1] * dati_aa_.eiettore_m_s, vel[2] + giu[2] * dati_aa_.eiettore_m_s};
            }
            zona_solutore_.avvia(pos, v0, dir, des_vel_);
        }
    }
    if (zona_solutore_.in_corso() && zona_solutore_.passo(missile_in_volo(*a.v), dati_aa_, ambito_misurato())) {
        zona_aa_ = zona_solutore_.esito();
        zona_c_e_ = true;
    }
}

void VoloProva::lancio_aria(const ArmaScelta& a) {
    const DatiArma& d = a.v->d;
    const FamigliaAA fa = famiglia_aa(d);
    if (lancio_aa_chiesto_.attivo) return;
    if (const std::string l = limite_lancio_aria(); !l.empty()) {
        annota("LANCIO NEGATO: " + l);
        return;
    }
    if (fa == FamigliaAA::sar) {
        // nessun aggancio dopo il lancio: il radar deve già tenere il bersaglio in РНП, e illuminare fino all'impatto
        if (cerc_aa_.stato != CercatoreAA::Stato::agganciato) {
            annota("LANCIO NEGATO: " + (cerc_aa_.motivo.empty() ? std::string("SERVE РНП") : cerc_aa_.motivo));
            return;
        }
        lancio_aa_chiesto_ = {true, a.baia, cerc_aa_.vero, a.v->id, distanza_designato_aria(), false};
        if (zona_c_e_ && !pr_aa_) annota("LANCIO FUORI ZONA");
        if (!baie_aperte_) {
            baie_aperte_ = true;
            baie_moto_ = BAIE_S;
            chiudi_baie_tra_ = -1.0;   // il secondo si conta dall'espulsione
            lancio_aa_chiesto_.chiudi = true;
        }
        return;
    }
    const int baia = baia_trapezio(a);
    Trapezio& tr = trapezi_[static_cast<std::size_t>(baia - 2)];
    if (!tr.fuori()) {
        // il primo gesto: fuori il trapezio. Il cercatore vede solo da lì
        if (tr.voluto_fuori()) return;   // sta già uscendo
        if (tr.guasto() == Trapezio::Guasto::nessuno && regole_.guasti_avionica && estrai(seme_sortita_, ++trapezio_usi_) < dati_aa_.trapezio.p_guasto) {
            const double q = estrai(seme_sortita_ ^ 0x7A9Eull, trapezio_usi_);
            tr.imposta_guasto(q < 1.0 / 3.0 ? Trapezio::Guasto::lento : q < 2.0 / 3.0 ? Trapezio::Guasto::bloccato_dentro : Trapezio::Guasto::bloccato_fuori);
        }
        tr.chiedi(true);
        trapezio_rientra_tra_[static_cast<std::size_t>(baia - 2)] = -1.0;
        annota(tr.guasto() == Trapezio::Guasto::bloccato_dentro ? "TRAPEZIO " + baie_.baie[static_cast<std::size_t>(baia)].nome + ": BLOCCATO, NON ESCE"
                                                                : "TRAPEZIO " + baie_.baie[static_cast<std::size_t>(baia)].nome + ": FUORI, IL CERCATORE GUARDA");
        return;
    }
    // il lancio a cercatore non agganciato non c'è: l'infrarosso aggancia sulla rotaia, prima
    if (cerc_aa_.stato != CercatoreAA::Stato::agganciato) {
        annota("LANCIO NEGATO: CERCATORE NON AGGANCIATO" + (cerc_aa_.motivo.empty() ? std::string() : " (" + cerc_aa_.motivo + ")"));
        return;
    }
    if (zona_c_e_ && !pr_aa_) annota("LANCIO FUORI ZONA");
    const auto& s = aereo_.stato();
    auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    vel[0] += aereo_.vento()[0], vel[1] += aereo_.vento()[1];
    const auto avanti = aereo_.verso_mondo({1, 0, 0});
    const double r = dati_aa_.trapezio.rotaia_m_s;
    parte_missile_aria(*a.v, baia, cerc_aa_.vero, distanza_designato_aria(), posto_rotaia(baia), {vel[0] + avanti[0] * r, vel[1] + avanti[1] * r, vel[2] + avanti[2] * r});
    trapezio_rientra_tra_[static_cast<std::size_t>(baia - 2)] = dati_aa_.trapezio.dopo_lancio_s;
    cerc_aa_ = {};   // un aggancio per missile: il prossimo si aggancia da capo
}

void VoloProva::prova_lancio_aria(int bersaglio) {
    const ArmaScelta a = arma_scelta();
    if (!a.v || !aria_aria_c_e() || famiglia_aa(a.v->d) == FamigliaAA::nessuna) return;
    const auto& s = aereo_.stato();
    auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    vel[0] += aereo_.vento()[0], vel[1] += aereo_.vento()[1];
    const int baia = famiglia_aa(a.v->d) == FamigliaAA::ir ? baia_trapezio(a) : a.baia;
    aerei_aa_.clear();
    sorgenti_ir_aggiorna();
    aerei_aa_ = sorgenti_ir_;
    double dist = -1.0;
    if (const SorgenteIR* q = aereo_aa(bersaglio)) dist = std::sqrt((q->x - s.x) * (q->x - s.x) + (q->y - s.y) * (q->y - s.y) + (q->z - s.z) * (q->z - s.z));
    parte_missile_aria(*a.v, baia, bersaglio, dist, posto_rotaia(baia), vel);
}

void VoloProva::parte_missile_aria(const Armeria::Voce& v, int baia, int bersaglio, double distanza_m, const std::array<double, 3>& pos, const std::array<double, 3>& vel) {
    const auto i = static_cast<std::size_t>(baia);
    if (carico_montato_.baie[i].arma != v.id || vive_[i] <= 0) return;
    const DatiArma& d = missile_in_volo(v);
    const FamigliaAA fa = famiglia_aa(v.d);
    Ordigno b;
    b.d = &d;
    b.id = ++bombe_lanciate_;
    armi_sganciate_.push_back(v.d.nome);   // 1.9.0
    b.seme = static_cast<std::uint64_t>(b.id);
    b.massa = d.massa;
    b.x = pos[0], b.y = pos[1], b.z = pos[2];
    b.vx = vel[0], b.vy = vel[1], b.vz = vel[2];
    GuidaOrdigno g;
    g.id = b.id;
    g.f = fa == FamigliaAA::sar ? Famiglia::aria_sar : Famiglia::aria_ir;
    g.bersaglio = bersaglio;
    bombe_.push_back(b);
    guide_.push_back(g);
    --vive_[i];
    applica_carico();
    LancioAria l;
    l.numero = b.id, l.arma = v.d.nome, l.baia = baie_.baie[i].nome;
    l.t = tempo(), l.distanza_m = distanza_m, l.bersaglio = bersaglio;
    if (bersaglio >= 1000 && calendario_)
        for (const auto& vc : calendario_->voli())
            if (1000 + vc.coda == bersaglio && vc.attivo((cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0)) l.chi = vc.nominativo;
    rapporto_aa_.lanci.push_back(l);
    const auto& s = aereo_.stato();
    annota("LANCIO " + v.d.nome + " N. " + std::to_string(b.id) + " · " + baie_.baie[i].nome + " · QUOTA " + numero(s.z - terreno_.quota(s.x, s.y), 0) + " M" +
           (distanza_m >= 0.0 ? " · D " + numero(distanza_m / 1000.0, 1) + " KM" : " · D --") + (fa == FamigliaAA::sar ? " · IL RADAR ILLUMINA" : ""));
    segna("LANCIO");
    aa_vampata_fino_s_ = tempo() + VAMPATA_LANCIO_S;
}

Riferimento VoloProva::riferimento_aria(const Ordigno& b, GuidaOrdigno& g, Riferimento& bersaglio, double dt) {
    // Che cosa vede il cercatore di questo missile in questo passo. La spoletta di prossimità lavora sull'aereo vero comunque
    g.illuminato = false;
    const SorgenteIR* s = aereo_aa(g.bersaglio);
    if (!s) return {};
    // 0.95 (regola errore_095, porta 1): un aereo civile nella cella illuminata, o nel campo del cercatore infrarosso, insieme al bersaglio. Il
    // cercatore lo prende una volta su due (estratto una volta per missile e civile); la guida resta la stessa
    if (regole_.errore_095 && g.mirato == 0 && !g.persa && b.t >= b.d->ritardo)
        if (const int terzo = porta_uno_nostra(b, g, *s); terzo != 0)
            if (const SorgenteIR* q = aereo_aa(terzo)) {
                g.mirato = g.bersaglio, g.bersaglio = terzo, s = q;
                annota(b.d->nome + " N. " + std::to_string(b.id) + ": IL CERCATORE HA PRESO UN ALTRO AEREO");
                porte_viste_.push_back("Porta 1 (" + d_ora(tempo()) + "): " + b.d->nome + " N. " + std::to_string(b.id) + ", il nostro cercatore ha preso un aereo civile al posto del bersaglio.");
            }
    bersaglio = {true, s->x, s->y, s->z, s->vx, s->vy, s->vz};
    if (g.persa) return {};
    const DatiArma& d = *b.d;
    // 0.83 (D56): a motore spento e sotto la velocità minima le alette non danno più il carico: non guida più
    if (cm_attive() && cm_.dati().v_guida_min_mach > 0.0) {
        double motore = d.ritardo_accensione;
        for (const auto& f : d.fasi) motore += f.durata;
        if (b.t > motore && std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz) < cm_.dati().v_guida_min_mach * isa(b.z).a) {
            g.persa = true;
            annota(d.nome + " N. " + std::to_string(b.id) + ": TROPPO LENTO, NON GUIDA PIÙ");
            return {};
        }
    }
    const std::array<double, 3> v{b.vx, b.vy, b.vz}, l{s->x - b.x, s->y - b.y, s->z - b.z};
    const double nv = std::max(std::sqrt(punto3(v, v)), 1.0), nl = std::max(std::sqrt(punto3(l, l)), 1.0);
    const std::array<double, 3> asse{v[0] / nv, v[1] / nv, v[2] / nv}, los{l[0] / nl, l[1] / nl, l[2] / nl};
    std::string motivo;
    if (g.f == Famiglia::aria_sar) {
        // semiattivo: serve il radar di bordo in РНП su quell'aereo, che emette; in memoria, spento, o su un altro, niente illuminazione
        const TracciaBordo* t = radar_c_e() ? radar_bordo_.agganciata() : nullptr;
        if (!t || !radar_bordo_.emette() || t->stato != StatoTraccia::agganciato || t->vero != (g.mirato != 0 ? g.mirato : g.bersaglio)) motivo = "SENZA ILLUMINAZIONE";   // 0.95: il radar illumina il bersaglio del lancio
        else g.illuminato = true;
    } else if (b.t >= d.ritardo) {
        const DatiMissileAA* m = nullptr;
        for (const auto& q : dati_aa_.missili)
            if (const auto it = aa_volo_.find(q.id); it != aa_volo_.end() && it->second.get() == b.d) m = &q;
        if (m) {
            const VistaCercatore vista = vede_ir(*m, firme_ir_, dati_irst_, {b.x, b.y, b.z}, asse, m->giroscopio_deg, *s, ambiente_irst());
            const double corsa = g.ha_los && dt > 0.0 ? angolo_fra(los, g.los) / dt : 0.0;
            if (cm_attive()) {
                // 0.83: il cercatore punta il baricentro d'intensità nel suo campo, fra l'aereo e i bengala che ha lanciato (31 §6.3)
                const VistaCM cm = cm_.cercatore(m->id, *m, dati_irst_, {b.x, b.y, b.z}, g.cerca, vista, bersaglio, ambiente_irst(), static_cast<std::uint64_t>(b.id));
                if (cm.sedotto && !g.cerca.detto) {
                    g.cerca.detto = true;
                    ++rapporto_cm_.nostri_sedotti;
                    annota(d.nome + " N. " + std::to_string(b.id) + ": SEGUE UN BENGALA");
                }
                if (cm.vede && !(d.inseguimento > 0.0 && corsa > d.inseguimento)) {
                    g.los = los, g.ha_los = true;
                    g.buio_s = 0.0;
                    return cm.rif;
                }
                motivo = !cm.vede ? (g.cerca.sedotto ? "BENGALA" : vista.vede() ? "FUORI CAMPO" : testo_motivo(vista.motivo)) : "TROPPO VELOCE";
            } else if (!vista.vede()) motivo = testo_motivo(vista.motivo);
            else if (d.inseguimento > 0.0 && corsa > d.inseguimento) motivo = "TROPPO VELOCE";
        }
    }
    g.los = los, g.ha_los = true;
    if (motivo.empty()) {
        g.buio_s = 0.0;
        return bersaglio;
    }
    g.buio_s += dt;
    const DatiMissileAA* m = nullptr;
    for (const auto& q : dati_aa_.missili)
        if (const auto it = aa_volo_.find(q.id); it != aa_volo_.end() && it->second.get() == b.d) m = &q;
    if (g.buio_s > (g.f == Famiglia::aria_sar ? (m ? m->memoria_s : 2.0) : MEMORIA_IR_S)) {
        g.persa = true;   // non riaggancia dopo il lancio
        annota(d.nome + " N. " + std::to_string(b.id) + ": BERSAGLIO PERSO (" + motivo + "), VA DRITTO");
    }
    return {};
}

bool VoloProva::fine_missile_aria(Ordigno& b) {
    const auto it = std::find_if(guide_.begin(), guide_.end(), [&b](const GuidaOrdigno& g) { return g.id == b.id; });
    if (it == guide_.end() || (it->f != Famiglia::aria_ir && it->f != Famiglia::aria_sar)) return false;
    const GuidaOrdigno& g = *it;
    const DatiArma& d = *b.d;
    const double ora = tempo();
    LancioAria* l = nullptr;
    for (auto& q : rapporto_aa_.lanci)
        if (q.numero == b.id) l = &q;
    const std::string nome = d.nome + " N. " + std::to_string(b.id);
    const bool a_terra = b.esito == EsitoOrdigno::esploso_impatto || b.esito == EsitoOrdigno::inerte;
    const double fx = a_terra || b.esito == EsitoOrdigno::esploso_prossimita ? b.ex : b.x, fy = a_terra || b.esito == EsitoOrdigno::esploso_prossimita ? b.ey : b.y;
    const double fz = a_terra || b.esito == EsitoOrdigno::esploso_prossimita ? b.ez : b.z;
    const bool est = lato_colpo(fx, fy).est;
    const ParteProva parte = est ? ParteProva::patto : ParteProva::nato;
    const std::string pre = est ? "est_" : "";
    if (l) l->x = fx, l->y = fy, l->z = fz, l->durata_s = b.t, l->scarto_m = b.distanza_minima < 1e17 ? b.distanza_minima : -1.0;
    // quel che resta del missile arriva comunque a terra, con le sue marche: è una prova per chi lo trova (08 §6.2)
    missili_a_terra_.push_back({static_cast<float>(fx), static_cast<float>(fy)});
    ++rapporto_aa_.a_terra;
    if (!est) ++rapporto_aa_.a_ovest;
    const DatiMissileAA* m = nullptr;
    for (const auto& q : dati_aa_.missili)
        if (const auto iv = aa_volo_.find(q.id); iv != aa_volo_.end() && iv->second.get() == b.d) m = &q;
    switch (b.esito) {
        case EsitoOrdigno::esploso_prossimita: {
            effetti_.esplosione(b.ex, b.ey, b.ez, 5.0, false);
            suono_a("esplosione", b.ex, b.ey, b.ez, 1500.0, 0.8);
            const SorgenteIR* s = aereo_aa(g.bersaglio);
            const bool grande = s && aereo_grande(*s);
            const EsitoAereo e = m ? esito_aereo(d, *m, dati_aa_, b.distanza_minima, grande, estrai(seme_sortita_ ^ 0xE517ull, static_cast<std::uint64_t>(b.id))) : EsitoAereo::danneggiato;
            std::string chi = l ? l->chi : std::string();
            bool caduto = false;
            if (e == EsitoAereo::abbattuto) {
                const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
                if (g.bersaglio >= 1000 && calendario_) {
                    // un volo del calendario: cade (caduti_passo fa il resto quando tocca terra)
                    for (const auto& vc : calendario_->voli())
                        if (1000 + vc.coda == g.bersaglio && vc.attivo(t_s)) {
                            chi = vc.nominativo;
                            calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
                            calendario_toccato_ = true;
                            caduto = true;
                            registra_civile(g.bersaglio, ChiSpara::noi, g.mirato != 0 ? 1 : 0, true, d.nome, "Prizrak", true, g.mirato != 0 ? "il cercatore del nostro missile ha preso quell'aereo al posto del bersaglio" : "un nostro missile lanciato su quell'aereo");   // 0.95
                            break;
                        }
                } else if (const auto ap = std::find_if(aerei_prova_.begin(), aerei_prova_.end(), [&g](const AereoProva& q) { return q.s.id == g.bersaglio; }); ap != aerei_prova_.end()) {
                    aerei_prova_.erase(ap);
                    caduto = true;
                } else {
                    nato_aereo_colpito(g.bersaglio, true, chi, caduto);   // 0.82 (D49): un caccia della reazione o un E-3 in orbita cade
                }
            } else if (e == EsitoAereo::danneggiato && g.bersaglio >= 1000 && calendario_) {
                const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
                for (const auto& vc : calendario_->voli())
                    if (1000 + vc.coda == g.bersaglio && vc.attivo(t_s)) {
                        chi = vc.nominativo;
                        calendario_->danneggiato(vc.nominativo, t_s, regole_.nato_082);   // 0.82 (D49): devia e atterra al campo più vicino
                        calendario_toccato_ = true;
                        registra_civile(g.bersaglio, ChiSpara::noi, g.mirato != 0 ? 1 : 0, false, d.nome, "Prizrak", true, g.mirato != 0 ? "il cercatore del nostro missile ha preso quell'aereo al posto del bersaglio" : "un nostro missile lanciato su quell'aereo");   // 0.95
                        break;
                    }
            } else if (e == EsitoAereo::danneggiato) {
                bool giu = false;
                nato_aereo_colpito(g.bersaglio, false, chi, giu);   // 0.82 (D49): un caccia o un E-3 rientra danneggiato
            }
            const std::string quale = chi.empty() ? std::string("UN AEREO") : chi;
            if (e == EsitoAereo::abbattuto && caduto) {
                ++rapporto_aa_.abbattuti;
                if (l) l->esito = 'a';
                rottami_aerei_.push_back({static_cast<float>(b.ex), static_cast<float>(b.ey)});
                effetti_.esplosione(b.ex, b.ey, b.ez, 14.0, false);
                annota(nome + ": ABBATTUTO " + quale + " · A " + numero(b.distanza_minima, 1) + " M");
                segna("ABBATTUTO UN AEREO");
                prove_.aggiungi(8, parte, ora, pre + "rottami:missile:" + (chi.empty() ? std::to_string(g.bersaglio) : chi), "un aereo abbattuto da un missile aria-aria, coi rottami e le barre della testata");
            } else {
                // danneggiato; oppure un caccia della reazione o un E-3 in orbita, che non hanno ancora un loro danno (nodo 82): resta scritto
                ++rapporto_aa_.danneggiati;
                if (l) l->esito = 'd';
                annota(nome + ": A SEGNO, DANNEGGIATO " + quale + " · A " + numero(b.distanza_minima, 1) + " M" + (e == EsitoAereo::abbattuto ? " · NON CADE" : ""));
                prove_.aggiungi(7, parte, ora, pre + "frammenti:missile:" + (chi.empty() ? std::to_string(g.bersaglio) : chi), "un aereo rientrato con le schegge di una testata a barre");
            }
            prove_.aggiungi(7, parte, ora, pre + "missile:resti:" + std::to_string(b.id), "i resti di un " + d.nome + " a terra, con le marche");
            b.esito = EsitoOrdigno::autodistrutto;   // scoppiato in aria: niente scoppio a terra
            return true;
        }
        case EsitoOrdigno::esploso_impatto:
            if (l) l->esito = 't';
            annota(nome + ": A TERRA" + (l && l->scarto_m >= 0.0 ? " · MANCATO DI " + numero(l->scarto_m, 0) + " M" : ""));
            prove_.aggiungi(7, parte, ora, pre + "missile:resti:" + std::to_string(b.id), "i resti di un " + d.nome + " a terra, con le marche");
            return false;   // lo scoppio a terra lo fa il modello degli effetti, come per ogni altra arma
        case EsitoOrdigno::inerte:
            if (l) l->esito = 'i';
            annota(nome + ": A TERRA NON ARMATO, INTERO");
            prove_.aggiungi(8, parte, ora, pre + "missile:intero:" + std::to_string(b.id), "un " + d.nome + " intero a terra, non scoppiato");
            return true;
        default:
            // autodistrutto allo scadere del volo, o perso: i pezzi cadono
            if (l) l->esito = 'm';
            annota(nome + (b.esito == EsitoOrdigno::autodistrutto ? ": AUTODISTRUZIONE" : ": FINE DEL VOLO") + (l && l->scarto_m >= 0.0 ? " · MANCATO DI " + numero(l->scarto_m, 0) + " M" : " · MANCATO"));
            if (b.esito == EsitoOrdigno::autodistrutto) effetti_.esplosione(b.x, b.y, b.z, 3.0, false);
            prove_.aggiungi(7, parte, ora, pre + "missile:resti:" + std::to_string(b.id), "i resti di un " + d.nome + " a terra, con le marche");
            return true;
    }
}

void VoloProva::passo_aria_aria(double dt, const std::array<double, 3>& vel, const std::array<double, 3>& giu) {
    const ArmaScelta a = arma_scelta();
    const FamigliaAA fa = a.v && dati_aa_.trova(a.v->id) ? famiglia_aa(a.v->d) : FamigliaAA::nessuna;
    // i trapezi: escono per il missile infrarosso scelto; cambiata l'arma, lanciato, o dopo troppa attesa, rientrano
    const int attivo = fa == FamigliaAA::ir ? baia_trapezio(a) - 2 : -1;
    for (int k = 0; k < 2; ++k) {
        Trapezio& tr = trapezi_[static_cast<std::size_t>(k)];
        double& tra = trapezio_rientra_tra_[static_cast<std::size_t>(k)];
        const bool era_fuori = tr.voluto_fuori();
        if (tra >= 0.0 && (tra -= dt) <= 0.0) tr.chiedi(false), tra = -1.0;
        if (tr.voluto_fuori() && k != attivo && tra < 0.0) tr.chiedi(false);   // (chi ha appena lanciato rientra col suo tempo)
        if (tr.voluto_fuori() && tr.fuori() && tr.fuori_da_s() > dati_aa_.trapezio.attesa_s) {
            tr.chiedi(false);
            annota("TRAPEZIO " + baie_.baie[static_cast<std::size_t>(k + 2)].nome + ": RIENTRA, NESSUN LANCIO");
        }
        if (era_fuori && !tr.voluto_fuori() && tr.guasto() == Trapezio::Guasto::bloccato_fuori) annota("TRAPEZIO " + baie_.baie[static_cast<std::size_t>(k + 2)].nome + ": BLOCCATO FUORI");
        tr.passo(dt, dati_aa_.trapezio);
        if (!tr.chiuso()) rapporto_aa_.trapezio_aperto_s += dt;
    }
    passo_cercatore_aa(dt, a);
    passo_zona_aa(a, vel, giu);
    // ПР e ОТВ (stato: decidono il lancio). Senza distanza non c'è zona: ПР vuol dire solo «il cercatore vede» (33 §3.6); l'R-27R la zona la vuole
    pr_aa_ = otv_aa_ = false;
    if (fa != FamigliaAA::nessuna && cerc_aa_.stato == CercatoreAA::Stato::agganciato) {
        const double dist = distanza_designato_aria();
        const bool in_zona = zona_c_e_ && zona_aa_.valida && dist >= zona_aa_.min_m && dist <= zona_aa_.max_m;
        const bool senza_zona = !zona_c_e_ && dist < 0.0 && fa == FamigliaAA::ir;
        pr_aa_ = (in_zona || senza_zona) && limite_lancio_aria().empty();
        otv_aa_ = zona_c_e_ && zona_aa_.valida && dist >= 0.0 && dist < zona_aa_.min_m;
    }
    // l'R-27R chiesto: quando le baie sono aperte l'AKU-470 lo espelle, e il motore si accende sotto l'aereo
    if (lancio_aa_chiesto_.attivo && baie_aperte() && !schianto_) {
        const LancioAaChiesto q = lancio_aa_chiesto_;
        lancio_aa_chiesto_ = {};
        if (const Armeria::Voce* v = armeria_.trova(q.arma)) {
            const auto& s = aereo_.stato();
            const double e = dati_aa_.eiettore_m_s;
            parte_missile_aria(*v, q.baia, q.bersaglio, q.distanza_m, {s.x + giu[0] * BAIA_M, s.y + giu[1] * BAIA_M, s.z + giu[2] * BAIA_M},
                               {vel[0] + giu[0] * e, vel[1] + giu[1] * e, vel[2] + giu[2] * e});
        }
        if (q.chiudi) chiudi_baie_tra_ = 1.0;
    }
    // l'illuminazione: finché un R-27R vola e il radar tiene il suo bersaglio, quell'aereo è illuminato, e lo «sa» (il gancio del nodo 82)
    for (const GuidaOrdigno& g : guide_)
        if (g.f == Famiglia::aria_sar && g.illuminato) {
            aa_illuminati_[g.bersaglio] += dt;
            rapporto_aa_.illuminazione_s += dt;
            break;
        }
    for (const Ordigno& b : bombe_)
        for (auto& l : rapporto_aa_.lanci)
            if (l.numero == b.id && l.esito == 'v') l.v_max = std::max(l.v_max, std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz));
    // la fiamma d'un lancio accanto all'aereo, di notte, è una luce per chi guarda, come la vampata del cannone (08 §6.1)
    // (col cannone la somma delle luci la fa firma_cannone; qui si legge chi ha visto, quando la luce era solo del missile)
    if (difesa_ && !cannone_attivo()) difesa_->vampata(tempo() < aa_vampata_fino_s_ ? VAMPATA_LANCIO_M2 : 0.0);
    const bool luce_cannone = cannone_attivo() && (tempo() < vampata_fino_s_ || traccianti_in_volo_ > 0);
    if (difesa_ && !luce_cannone && tempo() < aa_vampata_fino_s_ + 0.1 && difesa_->vampate_viste() > static_cast<int>(rapporto_aa_.visto.size() + rapporto_.visto.size())) {
        const auto& chi = difesa_->chi_ha_visto_la_vampata();
        for (const auto& c : chi)
            if (std::find(rapporto_aa_.visto.begin(), rapporto_aa_.visto.end(), c) == rapporto_aa_.visto.end() && std::find(rapporto_.visto.begin(), rapporto_.visto.end(), c) == rapporto_.visto.end()) {
                rapporto_aa_.visto.push_back(c);
                prove_.aggiungi(3, ParteProva::nato, tempo(), "occhi:lancio:" + c, "la fiamma di un missile nel cielo di notte, vista da " + c);
            }
    }
    // il tono del cercatore in cuffia: basso e rado mentre cerca, alto e fitto agganciato (PROPOSTA DI GIOCO)
    if (const int tono = tono_cercatore(); tono != 0 && passi_ >= aa_tono_passo_) {
        suono("cicalino", tono == 2 ? 0.16 : 0.07, tono == 2 ? 1.7 : 0.55);
        aa_tono_passo_ = passi_ + (tono == 2 ? 10 : 40);
    }
}

std::uint64_t VoloProva::impronta_aria() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto mix = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    for (const Trapezio& t : trapezi_) mix(static_cast<std::uint64_t>(t.stato())), mix(std::bit_cast<std::uint64_t>(t.porta() + t.uscita() + t.aperto_s()));
    mix(static_cast<std::uint64_t>(cerc_aa_.stato)), mix(static_cast<std::uint64_t>(cerc_aa_.vero + 100000));
    mix(std::bit_cast<std::uint64_t>(zona_aa_.max_m + zona_aa_.max2_m + zona_aa_.min_m));
    mix(static_cast<std::uint64_t>(pr_aa_) | static_cast<std::uint64_t>(otv_aa_) << 1);
    for (const LancioAria& l : rapporto_aa_.lanci) {
        mix(static_cast<std::uint64_t>(l.numero)), mix(static_cast<std::uint64_t>(l.esito)), mix(static_cast<std::uint64_t>(l.bersaglio + 100000));
        mix(std::bit_cast<std::uint64_t>(l.x + l.y + l.z + l.scarto_m + l.v_max + l.durata_s));
    }
    for (const auto& [id, sec] : aa_illuminati_) mix(static_cast<std::uint64_t>(id + 100000)), mix(std::bit_cast<std::uint64_t>(sec));
    return h;
}

// --- il disegno: solo lettura ---

void VoloProva::disegna_zona_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) {
    // ATT-VOZ col missile scelto (08 §5.1, 33 §3.6): a destra la scala della distanza con Dр макс (tacca lunga), Dр2 макс (tacca corta), Dр мин
    // (tacca lunga col punto), la fascia fra minima e massima e il triangolo della distanza di adesso; la marca del bersaglio che il cercatore
    // tiene. Le scritte stanno nelle zone della 0.80.1: lo stato del trapezio e del cercatore a destra in basso, la zona in numeri nel tiro
    const FamigliaAA fa = famiglia_aa_scelta();
    if (fa == FamigliaAA::nessuna) return;
    const ArmaScelta as = arma_scelta();
    const DatiMissileAA& m = *dati_aa_.trova(as.v->id);
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    // lo stato, una riga sola: il trapezio finché si muove o è bloccato, poi il cercatore (che c'è solo col trapezio fuori); per l'R-27R solo quel
    // che manca (che il radar illumini lo dice già la riga «РЛС ИЗЛ РНП»). E una riga per l'ultimo missile in volo
    if (fa == FamigliaAA::ir) {
        const Trapezio& tr = trapezi_[static_cast<std::size_t>(baia_trapezio(as) - 2)];
        if (tr.guasto() == Trapezio::Guasto::bloccato_dentro || tr.guasto() == Trapezio::Guasto::bloccato_fuori) riga_stato("TRAP. BLOCCATO", chiaro);
        else if (cerc_aa_.stato == CercatoreAA::Stato::agganciato) riga_stato(std::string("CERC AGG ") + lettera(cerc_aa_.da), chiaro);
        else if (cerc_aa_.stato != CercatoreAA::Stato::spento) riga_stato(cerc_aa_.motivo.empty() ? std::string("CERC ...") : cerc_aa_.motivo.size() > 11 ? cerc_aa_.motivo : "CERC " + cerc_aa_.motivo, verde);
        else if (!tr.chiuso()) riga_stato(std::string("TRAP. ") + Trapezio::nome_stato(tr.stato()), verde);
    } else if (cerc_aa_.stato != CercatoreAA::Stato::agganciato) {
        riga_stato(cerc_aa_.motivo.empty() ? std::string("SERVE РНП") : cerc_aa_.motivo, verde);
    }
    for (auto g = guide_.rbegin(); g != guide_.rend(); ++g) {
        if (g->f != Famiglia::aria_ir && g->f != Famiglia::aria_sar) continue;
        const auto b = std::find_if(bombe_.begin(), bombe_.end(), [&g](const Ordigno& q) { return q.id == g->id; });
        if (b == bombe_.end()) continue;
        riga_stato(b->d->nome + " " + numero(b->t, 0) + " S" + (g->persa ? " PERSO" : g->f == Famiglia::aria_sar ? (g->illuminato ? " ИЛЛ" : " NO ILL") : ""), g->persa ? verde : chiaro);
        break;
    }
    if (const std::string l = cerc_aa_.stato == CercatoreAA::Stato::agganciato ? limite_lancio_aria() : std::string(); !l.empty()) riga_tiro(l, verde);
    // la scala: dove sta quella del ПРГ, fra la scala di beccheggio e il nastro della quota. Solo segni, nessuna scritta
    const int x0 = r.x + r.w - PRG_SCALA_DA_DESTRA, y0 = r.y + 66, h = 80;
    const double fondo = m.scala_km * 1000.0;
    const auto y_di = [&](double metri) { return y0 + h - static_cast<int>(std::lround(std::clamp(metri / fondo, 0.0, 1.0) * h)); };
    scritte_hud_.push_back({{x0 - 6, y0 - 3, 13, h + 7}, "scala ЗРП"});
    scale_hud_.push_back({{x0 - 6, y0 - 3, 13, h + 7}, "scala della ЗРП"});
    t.imposta_ritaglio(r);
    t.linea_verticale(x0, y0, y0 + h, verde);
    for (int k = 0; k <= 4; ++k) t.linea_orizzontale(x0 - 2, x0, y0 + h - k * h / 4, verde);
    if (zona_c_e_ && zona_aa_.valida) {
        const int ymax = y_di(zona_aa_.max_m), ymax2 = y_di(zona_aa_.max2_m), ymin = y_di(zona_aa_.min_m);
        t.linea_orizzontale(x0 - 6, x0 + 4, ymax, chiaro);
        t.linea_orizzontale(x0 - 4, x0, ymax2, chiaro);
        t.linea_orizzontale(x0 - 6, x0 + 4, ymin, chiaro);
        t.rettangolo_pieno(x0 - 6, ymin - 1, 2, 3, chiaro);
        t.linea_verticale(x0 + 2, std::min(ymax, ymin), std::max(ymax, ymin), chiaro);
        riga_tiro("ЗРП " + numero(zona_aa_.min_m / 1000.0, 1) + "-" + numero(zona_aa_.max_m / 1000.0, zona_aa_.max_m < 20000.0 ? 1 : 0), chiaro);
    } else if (zona_c_e_) {
        riga_tiro("ЗРП: NESSUNA", verde);
    } else if (cerc_aa_.stato == CercatoreAA::Stato::agganciato) {
        riga_tiro("D -- SENZA ЗРП", verde);
    }
    if (const double dist = distanza_designato_aria(); dist >= 0.0) {
        const int yd = y_di(dist);
        t.linea(x0 + 2, yd, x0 + 6, yd - 3, chiaro);
        t.linea(x0 + 2, yd, x0 + 6, yd + 3, chiaro);
    }
    // il bersaglio che il cercatore infrarosso tiene: un rombo piccolo, dov'è la sua linea di mira
    if (fa == FamigliaAA::ir && cerc_aa_.stato == CercatoreAA::Stato::agganciato) {
        const V3 q = cam.in_camera({a.x + cerc_aa_.dir[0] * 1000.0, a.y + cerc_aa_.dir[1] * 1000.0, a.z + cerc_aa_.dir[2] * 1000.0});
        if (q.z >= 1.0) {
            const int sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z)), sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
            if (sx >= r.x + 6 && sx < r.x + r.w - 6 && sy >= r.y + 6 && sy < r.y + r.h - 6) {
                t.linea(sx - 4, sy, sx, sy - 4, chiaro);
                t.linea(sx, sy - 4, sx + 4, sy, chiaro);
                t.linea(sx + 4, sy, sx, sy + 4, chiaro);
                t.linea(sx, sy + 4, sx - 4, sy, chiaro);
            }
        }
    }
    t.togli_ritaglio();
}

void VoloProva::pagina_arma_aria(const ArmaScelta& a) {
    // La pagina ARMA col missile aria-aria (08 §5.2): il lanciatore (trapezio o eiettore), il cercatore e chi lo designa, o perché non vede; la
    // distanza contro la zona; il limite di lancio che non va; ПР
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    const DatiArma& d = a.v->d;
    const FamigliaAA fa = famiglia_aa(d);
    static constexpr const char* STATI[4] = {"SPENTO", "CERCA", "AGGANCIA", "AGGANCIATO"};
    if (fa == FamigliaAA::ir) {
        const int baia = baia_trapezio(a);
        const Trapezio& tr = trapezi_[static_cast<std::size_t>(baia - 2)];
        static constexpr const char* GUASTI[4] = {"", " LEN", " BLC", " BLC"};
        scrivi(4, 27, "TRAP " + baie_.baie[static_cast<std::size_t>(baia)].nome + " " + Trapezio::nome_stato(tr.stato()) + GUASTI[static_cast<int>(tr.guasto())], tr.fuori() ? 7 : 6);
        scrivi(4, 37, std::string("CERC ") + STATI[static_cast<int>(cerc_aa_.stato)] + (cerc_aa_.stato == CercatoreAA::Stato::agganciato ? std::string(" ") + lettera(cerc_aa_.da) : std::string()),
               cerc_aa_.stato == CercatoreAA::Stato::agganciato ? 7 : 6);
    } else {
        scrivi(4, 27, std::string("AKU-470 BAIE ") + (baie_aperte() ? "APERTE" : baie_in_moto() ? "MOTO" : "CHIUSE"), 6);
        scrivi(4, 37, cerc_aa_.stato == CercatoreAA::Stato::agganciato ? "RADAR РНП: ILLUMINA" : "RADAR: SERVE РНП", cerc_aa_.stato == CercatoreAA::Stato::agganciato ? 7 : 6);
    }
    if (!cerc_aa_.motivo.empty()) scrivi(4, 47, cerc_aa_.motivo, 3);
    const double dist = distanza_designato_aria();
    if (zona_c_e_ && zona_aa_.valida)
        scrivi(4, 57, "D " + numero(dist / 1000.0, 1) + " ЗРП " + numero(zona_aa_.min_m / 1000.0, 1) + "-" + numero(zona_aa_.max_m / 1000.0, zona_aa_.max_m < 20000.0 ? 1 : 0), 7);
    else scrivi(4, 57, dist >= 0.0 ? "D " + numero(dist / 1000.0, 1) + (zona_c_e_ ? " ЗРП NESSUNA" : " ЗРП ...") : std::string("D -- SENZA ЗРП"), 5);
    if (zona_c_e_ && zona_aa_.valida) scrivi(4, 67, "D2 " + numero(zona_aa_.max2_m / 1000.0, 1) + " KM", 6);
    const std::string l = limite_lancio_aria();
    if (!l.empty()) scrivi(4, 77, l, 3);
    if (pr_) scrivi(124, 67, "ПР", 7, Allinea::destra);
    else if (otv_) scrivi(124, 67, "ОТВ", 7, Allinea::destra);
}

}  // namespace prizrak
