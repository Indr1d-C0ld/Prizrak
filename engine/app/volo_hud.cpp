// L'HUD (nodo 12; tavola 3, concept 02 §4.1, dossier 10 §4.3). A fosforo verde nella sua zona, collimato: scala di beccheggio, asse,
// vettore velocità, punto di rotta e obiettivo sono proiettati col mondo. Due modi, che decide il sistema d'arma: NAV, e ATT con la
// torretta fuori, che aggiunge il quadrato sulla linea di mira (o la freccia, se è fuori dal campo), il riquadro coi dati dell'obiettivo e
// l'indice di sgancio. Qui si legge soltanto: niente di questo file tocca la simulazione, neppure il consenso, che è una previsione. La forma dei simboli dell'ILS-31 non è stata
// trovata (dossier 10 §4.3): è una PROPOSTA, con le sigle italiane e le unità sovietiche.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "avvisi_hud.hpp"
#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr int NASTRO_PX = 59;            // mezza altezza dei nastri: dai valori del volo alle righe basse. Fino alla 1.7.0 erano 37, col vetro alto 226
constexpr double NASTRO_SCALA = 0.5;     // pixel per unità: 100 km/h, o 100 m, ogni 50 pixel
constexpr double PRUA_PX = 4.0;           // punti per grado della fascia delle prue (3 fino alla 1.7.0)
// La scala di beccheggio va da 1,5° a 4° per parte: 43 punti dall'asse, dove cominciano le colonne delle scritte. Fino alla 1.7.0 erano 5° a 512 punti di
// focale, 45 punti, e le righe basse le stavano sopra
constexpr double SCALA_BUCO = 1.5, SCALA_LARGA = 4.0, ORIZZONTE_LARGO = 14.0;

// la manetta in percentuale e il postbruciatore, per l'HUD e i valori
std::string manetta_testo(const Aereo& a) {
    return numero(a.giri() * 100.0, 0) + "%" + (a.postbruciatore() > 0.02 ? " PB" : "");
}

// quanto si è in ritardo (+) o in anticipo (−) sul piano
std::string ritardo_testo(double s) {
    return (s < 0.0 ? "−" : "+") + minuti_secondi(std::abs(s));
}

// uno scarto col segno: in metri, oltre il chilometro in km
std::string scarto_testo(double m) {
    return std::abs(m) < 1000.0 ? numero(m, 0, true) : numero(m / 1000.0, 1, true) + "K";
}

// un nastro verticale centrato sul valore: una tacca ogni 50 unità, il numero ogni 100, dalla parte `fuori` (−1 a sinistra, +1 a destra); i
// numeri si fermano prima del riquadro, che copre il valore di adesso
void scala_nastro(Tela& t, const Carattere& f, int x, int yc, double v, int fuori, std::uint8_t verde) {
    t.linea_verticale(x, yc - NASTRO_PX, yc + NASTRO_PX, verde);
    const double campo = NASTRO_PX / NASTRO_SCALA;
    for (int u = static_cast<int>(std::floor((v - campo) / 50.0)) * 50; u <= v + campo; u += 50) {
        if (u < 0) continue;
        const int y = yc - static_cast<int>(std::lround((u - v) * NASTRO_SCALA));
        if (y < yc - NASTRO_PX || y > yc + NASTRO_PX) continue;
        const int fine = x + fuori * (u % 100 == 0 ? 5 : 3);
        t.linea_orizzontale(std::min(x, fine), std::max(x, fine), y, verde);
        if (u % 100 == 0 && std::abs(y - yc) > 12 && std::abs(y - yc) <= NASTRO_PX - 6)   // 0.78: non oltre i capi del nastro, così il nastro finisce dove finisce la sua linea
            f.disegna(t, x + fuori * 7, y - 3, std::to_string(u), verde, fuori < 0 ? Allinea::destra : Allinea::sinistra);
    }
}

// il rettangolo di un nastro: la linea, le tacche e i numeri, fino a cinque cifre (0.78, D30: le scritte non ci stanno sopra)
Rettangolo rettangolo_nastro(const Carattere& f, int x, int yc, int fuori) {
    const int largo = 7 + f.misura("00000");
    return {fuori < 0 ? x - largo : x, yc - NASTRO_PX, largo + 1, 2 * NASTRO_PX + 1};
}

}  // namespace

Rettangolo VoloProva::rettangolo_scritta(const Carattere& f, int x, int y, const std::string& s, Allinea al) {
    const int w = f.misura(s);
    return {al == Allinea::sinistra ? x : al == Allinea::centro ? x - w / 2 : x - w, y, w, f.altezza()};
}

bool VoloProva::scritta_libera(const Rettangolo& q) const {
    // libera se non entra nella fascia della prua né in un'altra scritta: toccarsi va bene, sovrapporsi no
    auto urta = [&q](const Rettangolo& o) { return q.x < o.x + o.w && o.x < q.x + q.w && q.y < o.y + o.h && o.y < q.y + q.h; };
    if (urta(fascia_prue_)) return false;
    // né sopra una scala (0.78, D30): i nastri di velocità e quota, la scala del ПРГ
    if (std::any_of(scale_hud_.begin(), scale_hud_.end(), [&](const ScalaHud& o) { return urta(o.r); })) return false;
    return std::none_of(scritte_hud_.begin(), scritte_hud_.end(), [&](const ScrittaHud& o) { return urta(o.r); });
}

void VoloProva::scritta_hud(Tela& t, const Carattere& f, int x, int y, const std::string& s, std::uint8_t c, Allinea al) const {
    scritte_hud_.push_back({rettangolo_scritta(f, x, y, s, al), s, &f, x, y, c, al});
    f.disegna(t, x, y, s, c, al);
}

std::vector<std::string> VoloProva::righe_avviso_hud(const std::string& s) const {
    // 0.85 (regola conflitto_085, D65): la riga corta scritta apposta per quella frase, una o due righe (avvisi_hud.cpp), invece dell'a capo
    // automatico. A regola spenta, per i nastri di prima, l'a capo di sempre
    if (regole_.conflitto_085) return avviso_corto(s);
    return righe_avviso(s, AVVISO_LETTERE, AVVISO_RIGHE);   // 0.80.1: uguale in ogni modo
}

VoloProva::ZoneHud VoloProva::zone_hud(const Rettangolo& r) {
    // Le zone fisse dell'HUD (0.80.1), dai bordi del vetro. Le righe basse cominciano a 75 punti dal fondo, un punto sotto la fine dei nastri, e
    // sono otto, a nove punti l'una dall'altra; le colonne sono larghe sedici lettere e lasciano in mezzo un canale di 86 punti, dove passano
    // la scala di beccheggio, la fascia di ВС (32 punti) e il cursore
    ZoneHud z;
    const int y0 = r.y + r.h - 75;
    z.modo = {r.x + 3, r.y + 3, 62, 33};
    z.rotta = {r.x + r.w - 65, r.y + 3, 62, 33};
    z.dati_s = {r.x + 3, r.y + 37, 39, 27};
    z.dati_d = {r.x + r.w - 47, r.y + 37, 44, 37};   // con la quota impostata del SAU, in cima al nastro
    z.tiro = {r.x + 1, y0, 100, 27};
    z.avvisi = {r.x + 1, y0 + 27, 100, 45};
    z.stato = {r.x + r.w - 101, y0, 98, 63};
    z.voce = {r.x + 115, y0 + 63, r.w - 118, 9};
    z.centro = {r.x + 44, r.y + 36, r.w - 91, r.h - 112};
    z.canale = {r.x + 101, y0 - 1, r.w - 202, 64};
    return z;
}

void VoloProva::icona_settore_radar(Tela& t, int x, int y) const {
    // Il settore del radar disegnato (0.80.1): 25 punti per ±90°. La base, la tacca dell'asse, il settore come un blocco largo quanto l'azimut che
    // spazza e alto quanto le barre (una, due o quattro), dov'è il centro della ricerca; il fascio, una riga chiara che lo percorre
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const DatiRadarBordo& d = dati_rb_;
    const auto px = [&](double az) { return x + 12 + static_cast<int>(std::lround(std::clamp(az / d.az_max_deg, -1.0, 1.0) * 12.0)); };
    t.linea_orizzontale(x, x + 24, y + 6, verde);
    const auto f = radar_bordo_.settore_ora();
    const int nb = d.quante_barre(rb_barre_), alto = nb + 1;
    const int x0 = px(f[0]), x1 = std::max(px(f[1]), x0 + 1);
    t.cornice(x0, y + 6 - alto, x1 - x0 + 1, alto + 1, verde);
    const double corsa = radar_bordo_.fase() * nb;
    const int kb = std::min(static_cast<int>(corsa), nb - 1);
    double q = corsa - kb;
    if (kb % 2 == 1) q = 1.0 - q;
    const int xf = x0 + static_cast<int>(std::lround((x1 - x0) * q));
    t.linea_verticale(xf, y, y + 6, chiaro);
}

void VoloProva::impagina_hud(Tela& t, const Rettangolo& r, const std::string& modo, const std::string& arma, int quarti, const std::vector<std::string>& rotta,
                             const std::vector<std::string>& avviso, const std::string& pronta) {
    // Solo disegno. Ogni riga nella sua zona; una riga più larga della zona si accorcia dalla fine; le righe di stato che non stanno nelle sette
    // della loro zona passano nelle righe libere del tiro, e se non c'è posto nemmeno lì si contano (`righe_hud_scartate`) e non si scrivono
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const ZoneHud z = zone_hud(r);
    constexpr int PASSO = 9, COLONNA = 16 * 6, ANGOLO = 10 * 6, RIGHE_TIRO = 3, RIGHE_STATO = 7;   // sedici e dieci lettere da sei punti
    const int sx = r.x + 4, dx = r.x + r.w - 4, y0 = z.tiro.y;
    const auto metti = [&](char zona, const Carattere& f, int x, int y, std::string s, std::uint8_t c, Allinea al, int largo) {
        while (!s.empty() && f.misura(s) > largo) {
            // via l'ultimo carattere, senza spezzarne uno di più byte
            while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
            if (!s.empty()) s.pop_back();
        }
        if (s.empty()) return;
        scritta_hud(t, f, x, y, s, c, al);
        scritte_hud_.back().zona = zona;
    };
    // in alto a sinistra: il modo, l'arma se ci sta in dieci lettere (se no è la prima riga di stato), i colpi del cannone in quarti; sotto, il consenso
    metti('m', fosforo_, sx, r.y + 4, modo, verde, Allinea::sinistra, ANGOLO);
    std::vector<RigaHud> stato;
    if (!arma.empty() && fosforo_.misura(arma) <= (quarti >= 0 ? ANGOLO - 12 : ANGOLO)) {
        metti('m', fosforo_, sx, r.y + 4 + PASSO, arma, verde, Allinea::sinistra, ANGOLO);
        for (int i = 0; i < 4 && quarti >= 0; ++i) {
            const int x = sx + fosforo_.misura(arma) + 1 + i * 3;
            if (i < quarti) t.rettangolo_pieno(x, r.y + 4 + PASSO, 2, 7, verde);
            else t.rettangolo_pieno(x, r.y + 4 + PASSO + 6, 2, 1, verde);
        }
    } else if (!arma.empty()) {
        stato.push_back({arma, verde, 0});
    }
    // ПР lampeggia (lo decide chi lo chiede), ОТВ fisso, «SGANCIO» al posto di ПР per la bomba guidata: grandi, sotto l'arma
    const int yc = r.y + 4 + 2 * PASSO;
    if (hud_otv_) metti('m', a14_, sx, yc, "OTB", chiaro, Allinea::sinistra, ANGOLO);
    if (hud_sgancio_ && !hud_otv_) metti('m', a14_.misura("SGANCIO") <= ANGOLO ? a14_ : b10_.misura("SGANCIO") <= ANGOLO ? b10_ : fosforo_, sx, yc, "SGANCIO", verde, Allinea::sinistra, ANGOLO);
    else if (hud_pr_) metti('m', a14_, r.x + 3 + ANGOLO, yc, "ПP", chiaro, Allinea::destra, hud_otv_ ? ANGOLO - a14_.misura("OTB") - 4 : ANGOLO);
    // in alto a destra: la rotta, le righe che stanno in dieci lettere; le altre fra le righe di stato
    stato.insert(stato.end(), hud_stato_prima_.begin(), hud_stato_prima_.end());
    stato.insert(stato.end(), hud_stato_.begin(), hud_stato_.end());
    int k = 0;
    for (const std::string& s : rotta) {
        if (k < 3 && fosforo_.misura(s) <= ANGOLO) metti('r', fosforo_, dx, r.y + 4 + PASSO * k++, s, verde, Allinea::destra, ANGOLO);
        else stato.push_back({s, verde, 0});
    }
    // in basso a sinistra: il tiro, tre righe
    int tiro = 0;
    for (const RigaHud& q : hud_tiro_) {
        if (tiro < RIGHE_TIRO) metti('t', fosforo_, sx, y0 + PASSO * tiro++, q.testo, q.colore, Allinea::sinistra, COLONNA);
        else stato.push_back(q);
    }
    // in basso a destra: lo stato, sette righe; poi le righe libere del tiro
    int n = 0;
    for (const RigaHud& q : stato) {
        if (n < RIGHE_STATO) {
            const int y = y0 + PASSO * n++;
            // la riga più larga, «РЛС ИЗЛ ОБЗ» (11 lettere) col settore accanto e il segno davanti, prende tutti i 98 punti della zona
            const int a_destra = q.icona & 1 ? 27 : 0, a_sinistra = q.icona & 2 ? 4 : 0;
            if (q.icona & 1) hud_icone_.push_back({dx - 24, y});
            metti('s', fosforo_, dx - a_destra, y, q.testo, q.colore, Allinea::destra, z.stato.w - 1 - a_destra - a_sinistra);
            // l'emissione: un segno pieno davanti alla riga, che lampeggia due volte al secondo. Chi guarda il vetro non può non vederlo
            if ((q.icona & 2) && (passi_ / 15) % 2 == 0) hud_lampi_.push_back({dx - a_destra - fosforo_.misura(q.testo) - 4, y});
        } else if (tiro < RIGHE_TIRO) {
            metti('t', fosforo_, sx, y0 + PASSO * tiro++, q.testo, q.colore, Allinea::sinistra, COLONNA);
        } else {
            ++hud_scartate_;
        }
    }
    // gli avvisi: l'ultima riga in fondo, le altre sopra
    // (0.84.3: se c'è la frase pronta della radio di soccorso l'ultima riga è sua, e l'avviso sale d'una)
    const int na = static_cast<int>(avviso.size()), fondo = pronta.empty() ? 7 : 6;
    for (int i = 0; i < na; ++i) metti('w', fosforo_, sx, y0 + PASSO * (fondo - (na - 1 - i)), avviso[static_cast<std::size_t>(i)], verde, Allinea::sinistra, COLONNA);
    if (!pronta.empty()) metti('w', fosforo_, sx, y0 + PASSO * 7, pronta, chiaro, Allinea::sinistra, COLONNA);
    // una barra chiara sul bordo, alta quanto l'avviso: lo stacca dalle righe del tiro che gli stanno sopra (disegnata alla fine, con le icone)
    hud_barra_avviso_ = na > 0 ? Rettangolo{r.x + 1, y0 + PASSO * (fondo + 1 - na), 2, PASSO * na - 2} : Rettangolo{};
    // la frase della voce di bordo, finché si dice: l'ultima riga a destra, sotto la fine della fascia di ВС
    if (!hud_voce_.empty()) metti('v', fosforo_, dx, y0 + PASSO * 7, hud_voce_, chiaro, Allinea::destra, z.voce.w - 2);
}

std::optional<double> VoloProva::scarto_laterale() const {
    // impatto previsto meno bersaglio, di traverso alla rotta al suolo: positivo = la bomba cadrebbe a destra del bersaglio
    if (!impatto_ || !punto_ || !torretta_fuori()) return std::nullopt;
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(v[0], v[1]);
    if (vh < 1.0) return std::nullopt;
    return ((*impatto_)[0] - (*punto_)[0]) * v[1] / vh - ((*impatto_)[1] - (*punto_)[1]) * v[0] / vh;
}

double VoloProva::attesa_baie() const {
    if (baie_aperte()) return 0.0;
    return baie_aperte_ ? baie_moto_ : BAIE_S;   // si stanno aprendo, o si aprono adesso
}

double VoloProva::simula_sgancio(bool a_t12, bool& perso, double arretra_m) const {
    // Lo sgancio di adesso, con lo stesso modello che fa volare la bomba e con un sottopasso più largo. Dopo: la cloche lasciata, cioè 1 g senza virare, quindi la
    // salita si incurva e la velocità cala; baie richiuse un secondo dopo lo sgancio; laser dallo sgancio, oppure a T−12. Dentro il brandeggio e sotto la sua velocità
    // massima la macchia sta sul punto, o sul primo rilievo se la linea di mira è radente. Chi dopo lo sgancio scende o vira fa un'altra cosa, e qui non si può sapere.
    // Col SAU che segue il suolo invece si sa: il profilo del Relyef ogni mezzo secondo, con la sua salita, i suoi carichi e la velocità tenuta
    constexpr double DT = 0.05, SOTTOPASSO_PREVISIONE = 1.0 / 60.0, RADENTE = 0.25, COPERTA_FINO_S = 1.0 + BAIE_S;
    const auto& s = aereo_.stato();
    const auto vel = aereo_.verso_mondo({s.u, s.v, s.w}), giu = aereo_.verso_mondo({0, 0, 1});
    // un mezzo in marcia: il punto va avanti con lui per tutto il volo della bomba
    double p_vx = 0.0, p_vy = 0.0;
    if (insegue_ == Insegue::punto && oggetto_ && oggetto_->mezzo >= 0 && colonne_) {
        const auto& mz = colonne_->mezzi()[static_cast<std::size_t>(oggetto_->mezzo)];
        p_vx = mz.vx, p_vy = mz.vy;
    }
    std::array<double, 3> p = *punto_;
    const LimitiTorretta& l = torretta_.limiti();
    const double vh = std::max(std::hypot(vel[0], vel[1]), 1.0), ex = vel[0] / vh, ey = vel[1] / vh, salita0 = std::atan2(vel[2], vh);
    double x = s.x - ex * arretra_m, y = s.y - ey * arretra_m, z = s.z, velocita = std::max(std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]), 30.0), salita = salita0;
    const bool su_suolo = suolo_automatico() && !suolo_cabrata_;
    // dalla 0.76 il vento che il calcolatore conosce, misurato da Doppler e inerziale: sposta l'aereo e la bomba (aggancio_076)
    const std::array<double, 2> w = regole_.aggancio_076 ? vento_mis_.vento() : std::array<double, 2>{0.0, 0.0};
    const Ambito misurato{&terreno_, &ambiente_misurato_, nullptr, SOTTOPASSO_PREVISIONE};
    SuoloPrevisto suolo{};
    double tra_suolo = 0.0;
    const auto vola = [&](double dt) {
        const double o = velocita * std::cos(salita);
        x += (ex * o + w[0]) * dt, y += (ey * o + w[1]) * dt, z += velocita * std::sin(salita) * dt;
        if (su_suolo) {
            if ((tra_suolo -= dt) <= 0.0) {
                tra_suolo = 0.5;
                suolo = suolo_previsto(x, y, z, ex, ey, o);
            }
            const double nz = std::clamp(1.0 + aereo_.sau_k_suolo() * (suolo.gamma - salita) * velocita / 9.81, suolo.nz_min, suolo.nz_max);
            salita += 9.81 * (nz - std::cos(salita)) / velocita * dt;
            return;
        }
        salita += 9.81 * (1.0 - std::cos(salita)) / velocita * dt;
        velocita = std::max(velocita - 9.81 * std::sin(salita) * dt, 30.0);
    };
    // premendo adesso a baie chiuse si parte quando sono aperte
    for (double t = attesa_baie(); t > 0.0; t -= DT) vola(std::min(t, DT));
    const double vs = velocita * std::cos(salita), vz = velocita * std::sin(salita);
    Ordigno b;
    const DatiArma* kp = bomba_laser_prudente();   // la KAB-500L, o dalla 0.77 la KAB-1500L
    b.d = kp;
    b.massa = kp->massa;
    b.x = x + giu[0] * BAIA_M, b.y = y + giu[1] * BAIA_M, b.z = z + giu[2] * BAIA_M;
    b.vx = ex * vs + w[0] + giu[0] * eiettore_m_s(*kp), b.vy = ey * vs + w[1] + giu[1] * eiettore_m_s(*kp), b.vz = vz + giu[2] * eiettore_m_s(*kp);
    // a T−12 un po' più tardi del vero: una macchia che il cercatore vede appena non si promette. Il calore: il laser si spegne da solo dopo 40 s in tutto
    constexpr double T12_PRUDENTE_S = 0.25;
    const double laser_da = a_t12 ? std::max(caduta_s_ - LASER_AUTO_S + T12_PRUDENTE_S, 1.0) : 0.0;   // subito è il caso peggiore per il calore: si spegne prima
    // premuto insieme al tasto a baie chiuse il laser scalda già mentre si aprono: conta anche quello (il caso di Lauda)
    const double laser_fino = laser_da + LASER_MAX_S - calore_s_ - (a_t12 ? 0.0 : attesa_baie());
    // seguendo il suolo il profilo previsto non è quello volato: un margine sulla velocità della torretta (misurato a 800 e 1000 m)
    const double vel_max = l.vel_max * (su_suolo ? 0.95 : 1.0);
    const Riferimento nessuno;
    Riferimento macchia;
    double az0 = 0.0, el0 = 0.0, tra_terreno = 0.0;
    bool primo = true;
    perso = false;
    for (double t = 0.0; t < kp->tempo_max; t += DT) {
        Riferimento rif;
        p[0] += p_vx * DT, p[1] += p_vy * DT;
        if (t >= laser_da && t < laser_fino && !perso) {
            const double dx = p[0] - x, dy = p[1] - y, dz = p[2] - z;
            const double n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            const auto c = aereo_.verso_corpo({dx / n, dy / n, dz / n});
            const double az = std::asin(std::clamp(c[1], -1.0, 1.0)) / G, el = -std::atan2(c[2], c[0]) / G - (salita - salita0) / G;
            perso = az < l.az_min || az > l.az_max || el < l.el_min || el > l.el_max ||
                    (!primo && std::max(std::abs(az - az0), std::abs(el - el0)) / DT > vel_max);
            az0 = az, el0 = el, primo = false;
            const bool coperta = t < COPERTA_FINO_S && std::abs(az) <= 20.0 && el >= -35.0 && el <= 0.0;
            if ((tra_terreno -= DT) <= 0.0) {
                tra_terreno = 1.0;
                macchia = {true, p[0], p[1], p[2], 0.0, 0.0, 0.0};
                if (-dz / n < RADENTE)
                    if (const auto a = punto_a_terra({x, y, z - 2.0}, {dx / n, dy / n, dz / n})) macchia.x = (*a)[0], macchia.y = (*a)[1], macchia.z = (*a)[2];
            }
            if (!perso && !coperta) rif = macchia;
        }
        if (regole_.aggancio_076) Balistica::avanza(b, DT, rif, nessuno, misurato);
        else Balistica::avanza(b, DT, rif, nessuno, terreno_, SOTTOPASSO_PREVISIONE);
        if (b.esito != EsitoOrdigno::in_volo) break;
        vola(DT);
    }
    return b.esito == EsitoOrdigno::in_volo ? 1e9 : std::hypot(b.ex - p[0], b.ey - p[1]);
}

void VoloProva::calcola_consenso() const {
    consenso_ = {true, false, false};
    if (!bomba_laser() || laser_rimaste() <= 0 || !punto_ || !impatto_ || raffredda_ || !torretta_fuori() || sistemi_.torretta_guasta()) return;
    if (regole_.aggancio_076 && !kab_scelta()) return;   // 0.76: la stazione scelta non è la KAB
    const auto sc = scarto_sgancio();
    const auto lat = scarto_laterale();
    // lontano dalla finestra non vale la pena di contare
    constexpr double FUORI_CORTO_M = 9000.0, FUORI_LUNGO_M = 6000.0, FUORI_LATO_M = 4000.0;
    if (!sc || !lat || *sc < -FUORI_CORTO_M || *sc > FUORI_LUNGO_M || std::abs(*lat) > FUORI_LATO_M) return;
    const auto vel = aereo_.verso_mondo({aereo_.stato().u, aereo_.stato().v, aereo_.stato().w});
    if (std::hypot(vel[0], vel[1]) < CONSENSO_V_MIN_M_S) return;
    bool perso_subito = false, perso_t12 = false;
    // su un mezzo in marcia la macchia si muove e la bomba le sta dietro di qualche metro: 5 m non si raggiungono quasi mai, e 15 bastano (data/danni/mezzi.toml; misurato, README)
    const bool in_marcia = insegue_ == Insegue::punto && oggetto_ && oggetto_->mezzo >= 0;
    const double soglia = in_marcia ? 15.0 : CONSENSO_M;
    bool buono = simula_sgancio(false, perso_subito) < soglia;
    buono = simula_sgancio(true, perso_t12) < soglia && buono;
    // al bordo corto la previsione è troppo sensibile: la prima luce cadeva a decine di metri (fino a 308, misurato dalla sessione dei post). Vale solo se sarebbe andata
    // bene anche premendo 200 m prima: così la luce si accende dentro la finestra
    if (buono && !perso_subito && !perso_t12) {
        bool p1 = false, p2 = false;
        buono = simula_sgancio(false, p1, CONSENSO_MARGINE_M) < soglia && simula_sgancio(true, p2, CONSENSO_MARGINE_M) < soglia && !p1 && !p2;
    }
    // persa la linea di mira la previsione smette di guidare, ma il laser vero resta acceso e la macchia cammina: la bomba le va dietro
    consenso_.pronto = buono && !perso_subito && !perso_t12;
    consenso_.torretta = perso_subito || perso_t12;
}

VoloProva::SituazioneAttacco VoloProva::situazione_attacco() const {
    using Sgancio = SituazioneAttacco::Sgancio;
    SituazioneAttacco o;
    o.attacco = torretta_fuori() && !sistemi_.torretta_guasta();
    if (!o.attacco || !punto_) return o;
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double dx = (*punto_)[0] - s.x, dy = (*punto_)[1] - s.y, dz = (*punto_)[2] - s.z;
    const double a_terra = std::hypot(dx, dy);
    o.obiettivo = true;
    o.distanza_m = std::sqrt(dx * dx + dy * dy + dz * dz);
    o.rilevamento_deg = std::fmod(std::atan2(dx, dy) / G + 360.0, 360.0);
    if (a_terra > 1.0) {
        const double chiude = (v[0] * dx + v[1] * dy) / a_terra;
        if (chiude > 5.0) o.sorvolo_s = a_terra / chiude;
    }
    const auto sc = scarto_sgancio();
    const auto lat = scarto_laterale();
    const DatiArma* kab = bomba_laser();   // la KAB-500L, o dalla 0.77 la KAB-1500L della stazione
    if (!kab || laser_rimaste() <= 0 || !sc || !lat || (regole_.aggancio_076 && !kab_scelta())) return o;
    o.scarto_m = *sc;
    o.laterale_m = *lat;
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    if (!armamento_) {
        o.sgancio = Sgancio::disinserito;
    } else if (sul_terreno < kab->quota_min) {
        o.sgancio = Sgancio::quota_bassa;
    } else if (sul_terreno > kab->quota_max) {
        o.sgancio = Sgancio::quota_alta;
    } else {
        const DatiArma::Finestra& f = kab->finestra;
        const double vh = std::hypot(v[0], v[1]);
        if (raffredda_) {
            // senza laser non si corregge niente: solo la caduta libera, attorno al cerchio
            if (std::abs(*lat) >= f.balistico) {
                o.sgancio = *sc > f.balistico ? Sgancio::oltre : *lat > 0.0 ? Sgancio::vira_sinistra : Sgancio::vira_destra;
            } else {
                const double k = std::sqrt(1.0 - *lat / f.balistico * (*lat / f.balistico)), mezza = f.balistico * k;
                if (*sc > mezza) {
                    o.sgancio = Sgancio::oltre;
                } else if (*sc < -mezza) {
                    o.sgancio = Sgancio::attendi;
                    o.tra_s = (-mezza - *sc) / std::max(vh, 1.0);
                } else {
                    o.sgancio = Sgancio::pronto;
                }
            }
        } else {
            // Il consenso è la simulazione. Senza, la tabella della finestra (kab500l.toml) serve solo a dire che cosa fare: premendo adesso a baie chiuse il cerchio sarà più avanti
            if (!consenso_.valido) calcola_consenso();
            const DatiArma::Finestra::Limiti l = f.limiti(caduta_s_, vh);
            const double avanti = *sc + vh * attesa_baie();
            if (consenso_.pronto) {
                o.sgancio = Sgancio::pronto;
            } else if (std::abs(*lat) >= l.laterale) {
                // troppo di lato: nessun punto di questa rotta è buono. Se il bersaglio è già indietro non c'è da virare, è passato
                o.sgancio = avanti > l.lungo ? Sgancio::oltre : *lat > 0.0 ? Sgancio::vira_sinistra : Sgancio::vira_destra;
            } else if (avanti > l.lungo) {
                o.sgancio = Sgancio::oltre;
            } else if (avanti < l.corto) {
                // in volo diritto l'impatto previsto avanza con la velocità al suolo
                o.sgancio = Sgancio::attendi;
                o.tra_s = (l.corto - avanti) / std::max(vh, 1.0);
            } else if (consenso_.torretta) {
                o.sgancio = Sgancio::torretta;
            } else if (avanti < 0.0) {
                o.sgancio = Sgancio::attendi;
                o.tra_s = 0.0;
            } else {
                o.sgancio = Sgancio::oltre;
            }
        }
    }
    return o;
}

void VoloProva::disegna_indice_sgancio(Tela& t, const Camera& cam, const Rettangolo& r, const SituazioneAttacco& o) {
    // indice di sgancio della KAB-500L (concept 02 §5): il cerchio dove cadrebbe ora la bomba senza guida, la linea fino al bersaglio
    // designato; in basso, caduta, scarti e quanto manca. «SGANCIO» lampeggia quando la simulazione dello sgancio di adesso cade sul punto
    // (manuale §9.5). Con la torretta dentro resta spento finché non si aprono le baie; con la torretta guasta resta il
    // cerchio, per lo sgancio senza guida
    using Sgancio = SituazioneAttacco::Sgancio;
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6);
    // 0.80.1: le righe (caduta, scarti, che cosa fare) sono della zona del tiro, in basso a sinistra; «SGANCIO» sta sotto l'arma, in alto a sinistra
    t.imposta_ritaglio(r);
    // le bombe in volo: i secondi all'impatto, G se il cercatore vede la macchia
    const bool in_volo = !bombe_.empty() && t_impatto_;
    if (in_volo) {
        const bool guidata = std::any_of(bombe_.begin(), bombe_.end(), [](const Ordigno& b) { return b.guidato; });
        riga_tiro("KAB T−" + numero(*t_impatto_, 0) + (guidata ? " G" : ""), verde);
    }
    const bool acceso = o.attacco || baie_aperte_ || baie_moto_ > 0.0 || sistemi_.torretta_guasta();
    if (!acceso || !bomba_laser() || laser_rimaste() <= 0 || !impatto_) {
        t.togli_ritaglio();
        return;
    }
    auto proietta = [&](const std::array<double, 3>& p, int& sx, int& sy) {
        const V3 q = cam.in_camera({p[0], p[1], p[2]});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    int ix = 0, iy = 0, bx = 0, by = 0;
    const bool vede_i = proietta(*impatto_, ix, iy);
    const bool vede_b = o.obiettivo && proietta(*punto_, bx, by);
    if (vede_i)
        for (int k = 0; k < 16; ++k) {
            const double a = k * std::numbers::pi / 8.0;
            t.pixel(ix + static_cast<int>(std::lround(5.0 * std::cos(a))), iy + static_cast<int>(std::lround(5.0 * std::sin(a))), verde);
        }
    if (vede_i && vede_b)
        for (int k = 1; k < 12; k += 2) {
            const int ax = ix + (bx - ix) * k / 12, ay = iy + (by - iy) * k / 12;
            const int qx = ix + (bx - ix) * (k + 1) / 12, qy = iy + (by - iy) * (k + 1) / 12;
            t.linea(ax, ay, qx, qy, verde);
        }
    riga_tiro("CADUTA " + numero(caduta_s_, 1) + " S", verde);
    if (o.sgancio != Sgancio::niente) {
        // sedici lettere: coi due scarti oltre il chilometro le sigle si accorciano
        std::string scarti = "LUN " + scarto_testo(o.scarto_m) + " LAT " + scarto_testo(o.laterale_m);
        if (conta_lettere(scarti) > AVVISO_LETTERE) scarti = "LU" + scarto_testo(o.scarto_m) + " LA" + scarto_testo(o.laterale_m);
        riga_tiro(scarti, verde);
    }
    if (!in_volo) {
        std::string riga;
        switch (o.sgancio) {
            case Sgancio::attendi: {
                // sedici lettere: sotto i dieci minuti «0:37» e non «00:37» (0.80.1)
                const std::string ms = minuti_secondi(o.tra_s);
                riga = "SGANCIO TRA " + (ms.size() == 5 && ms[0] == '0' ? ms.substr(1) : ms);
                break;
            }
            case Sgancio::vira_sinistra: riga = "VIRA A SINISTRA"; break;
            case Sgancio::vira_destra: riga = "VIRA A DESTRA"; break;
            case Sgancio::oltre: riga = "OLTRE"; break;
            case Sgancio::quota_bassa: riga = "SOTTO " + numero(bomba_laser()->quota_min, 0) + " M"; break;
            case Sgancio::quota_alta: riga = "SOPRA " + numero(bomba_laser()->quota_max, 0) + " M"; break;
            case Sgancio::disinserito: riga = "ARM. DISINSERITO"; break;   // 0.80.1: sedici lettere (era «ARMAMENTO DISINSERITO»)
            case Sgancio::torretta: riga = "TORRETTA: CABRA"; break;       // era «TORRETTA NON TIENE: CABRA»
            default: break;
        }
        if (!riga.empty()) riga_tiro(riga, verde);
    }
    if (o.sgancio == Sgancio::pronto && (passi_ / 10) % 2 == 0) hud_sgancio_ = true;
    t.togli_ritaglio();
}

void VoloProva::disegna_obiettivo(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a, const SituazioneAttacco& o) {
    // la linea di mira della torretta (concept 02 §4.1): il quadrato sul punto designato, con la macchia del laser al centro; solo gli
    // angoli se non è stabilizzata su niente. Fuori dal campo, una freccia verso la linea di mira con gli angoli dall'asse dell'aereo.
    // Poi il riquadro coi dati, in basso a sinistra
    if (!o.attacco) return;
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    std::array<double, 3> d = corpo_a_mondo(a.prua, a.becc, a.rollio, verso_torretta(torretta_.az(), torretta_.el()));
    if (punto_) {
        const double dx = (*punto_)[0] - a.x, dy = (*punto_)[1] - a.y, dz = (*punto_)[2] - a.z;
        const double n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        d = {dx / n, dy / n, dz / n};
    }
    const V3 q = cam.in_camera({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0});
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    int sx = cx, sy = cy;
    bool in_campo = false;
    if (q.z > 1.0) {
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        in_campo = sx >= r.x + 8 && sx < r.x + r.w - 8 && sy >= r.y + 8 && sy < r.y + r.h - 8;
    }
    t.imposta_ritaglio(r);
    if (in_campo) {
        if (punto_) {
            // agganciato: il quadrato pieno e quattro tacche fuori, in chiaro
            t.cornice(sx - 5, sy - 5, 11, 11, verde);
            t.linea_orizzontale(sx - 10, sx - 7, sy, chiaro);
            t.linea_orizzontale(sx + 7, sx + 10, sy, chiaro);
            t.linea_verticale(sx, sy - 10, sy - 7, chiaro);
            t.linea_verticale(sx, sy + 7, sy + 10, chiaro);
        } else {
            for (const int ox : {-1, 1})
                for (const int oy : {-1, 1}) {
                    t.linea_orizzontale(std::min(sx + ox * 5, sx + ox * 3), std::max(sx + ox * 5, sx + ox * 3), sy + oy * 5, verde);
                    t.linea_verticale(sx + ox * 5, std::min(sy + oy * 5, sy + oy * 3), std::max(sy + oy * 5, sy + oy * 3), verde);
                }
        }
        if (macchia_ && (passi_ / 10) % 2 == 0) t.rettangolo_pieno(sx - 1, sy - 1, 3, 3, verde);
    } else {
        double fx = q.z > 1.0 ? sx - cx : q.x, fy = q.z > 1.0 ? sy - cy : -q.y;
        const double n = std::max(std::hypot(fx, fy), 1e-6);
        fx /= n;
        fy /= n;
        const int ax = cx + static_cast<int>(std::lround(fx * 26.0)), ay = cy + static_cast<int>(std::lround(fy * 26.0));
        const int bx = cx + static_cast<int>(std::lround(fx * 46.0)), by = cy + static_cast<int>(std::lround(fy * 46.0));
        t.linea(ax, ay, bx, by, verde);
        t.linea(bx, by, bx - static_cast<int>(std::lround(fx * 5.0 - fy * 4.0)), by - static_cast<int>(std::lround(fy * 5.0 + fx * 4.0)), verde);
        t.linea(bx, by, bx - static_cast<int>(std::lround(fx * 5.0 + fy * 4.0)), by - static_cast<int>(std::lround(fy * 5.0 - fx * 4.0)), verde);
        const auto asse = corpo_a_mondo(a.prua, a.becc, a.rollio, {1.0, 0.0, 0.0});
        const double fuori = std::acos(std::clamp(asse[0] * d[0] + asse[1] * d[1] + asse[2] * d[2], -1.0, 1.0)) / G;
        fosforo_.disegna(t, cx + static_cast<int>(std::lround(fx * 58.0)), cy + static_cast<int>(std::lround(fy * 58.0)) - 3, numero(fuori, 0) + "°", verde,
                    Allinea::centro);
    }
    // i dati dell'obiettivo: il nome, la distanza inclinata in km col tempo al sorvolo alla velocità di adesso, gli angoli della torretta (limiti
    // ±35°, 0…−160°) con lo stato della linea di mira. Le stesse sigle della pagina TV, dove si ragiona col dettaglio.
    // 0.80.1: tre righe in testa alla zona di stato, in basso a destra (fino alla 0.80.0 un riquadro di cinque righe in basso a sinistra)
    std::string id = testo_identificazione().substr(0, 16);
    for (auto& ch : id) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    if (!id.empty()) hud_stato_prima_.push_back({id, identificazione_.stato == Identificazione::Stato::identificato ? chiaro : verde, 0});
    hud_stato_prima_.push_back({(o.obiettivo ? "D " + numero(o.distanza_m / 1000.0, o.distanza_m < 10000.0 ? 2 : 1) : std::string("D --")) + (o.sorvolo_s >= 0.0 ? " T " + minuti_secondi(o.sorvolo_s) : std::string(" T --:--")), verde, 0});
    hud_stato_prima_.push_back({"A" + numero(torretta_.az(), 0, true) + " E" + numero(torretta_.el(), 0, true) + " " + stato_torretta().substr(0, 5), punto_ ? chiaro : verde, 0});
    t.togli_ritaglio();
}

void VoloProva::disegna_hud(Tela& schermo, const Camera& cam, const Rettangolo& r, const Posa& a) {
    // Su uno strato a parte, poi sopra il mondo con l'alone: il fosforo del collimatore è una luce, non un inchiostro
    Tela& t = hud_strato_;
    t.imposta_ritaglio(r);
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, 0);
    t.togli_ritaglio();
    scritte_hud_.clear();
    numeri_prue_.clear();
    numeri_becc_.clear();
    scale_hud_.clear();
    hud_tiro_.clear(), hud_stato_.clear(), hud_stato_prima_.clear(), hud_voce_.clear(), hud_icone_.clear(), hud_lampi_.clear();
    hud_pr_ = hud_otv_ = hud_sgancio_ = false;
    hud_scartate_ = 0;
    fascia_prue_ = {};
    vetro_hud_ = r, quadrato_cursore_ = {};
    if (!avionica_.funziona(Avionica::hud)) return;   // il vetro resta vuoto
    // i simboli proiettati, poi i nastri di velocità a sinistra e di quota a destra con i riquadri (unità sovietiche), la prua in alto con
    // il punto di rotta e l'obiettivo (tavola 3). Dalla 0.80.1 le scritte hanno zone fisse, uguali in ogni modo (`zone_hud`, D33 e D39):
    // in alto a sinistra il modo, l'arma e il consenso; in alto a destra la rotta; sopra i nastri i valori del volo; in basso a sinistra
    // il tiro e, sotto, gli avvisi; in basso a destra lo stato dei sensori e dell'arma e la frase della voce. Il centro, fra i nastri e
    // giù per il canale fra le due colonne, è della simbologia: lì non si scrive. Ogni parte dell'HUD lascia le sue righe e `impagina_hud`
    // le mette al loro posto, alla fine. I numeri della scala di beccheggio, che si muovono col mondo, saltano dove coprirebbero una scritta
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6);
    const SituazioneAttacco o = situazione_attacco();
    t.imposta_ritaglio(r);
    auto proietta_dir = [&](const std::array<double, 3>& d, int& sx, int& sy) {
        const V3 q = cam.in_camera({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    auto proietta = [&](double prua_deg, double elev_deg, int& sx, int& sy) {
        const double e = elev_deg * G, p = prua_deg * G;
        return proietta_dir({std::sin(p) * std::cos(e), std::cos(p) * std::cos(e), std::sin(e)}, sx, sy);
    };
    // scala di beccheggio: l'orizzonte lungo, poi ogni 5° (tratteggiate sotto l'orizzonte), numeri ogni 10° (scritti alla fine)
    struct NumeroScala {
        int x, y;
        std::string s;
        Allinea al;
    };
    std::vector<NumeroScala> numeri_becc;
    const int base = static_cast<int>(std::floor(a.becc / 5.0)) * 5;
    for (int pe = base - 15; pe <= base + 20; pe += 5) {
        if (pe < -85 || pe > 85) continue;
        const double largo = pe == 0 ? ORIZZONTE_LARGO : SCALA_LARGA, buco = SCALA_BUCO;
        for (const int lato : {-1, 1}) {
            int x0, y0, x1, y1;
            if (!proietta(a.prua + lato * buco, pe, x0, y0) || !proietta(a.prua + lato * largo, pe, x1, y1)) continue;
            if (pe < 0) {
                for (int k = 0; k < 6; k += 2) {
                    const int ax = x0 + (x1 - x0) * k / 6, ay = y0 + (y1 - y0) * k / 6;
                    const int bx = x0 + (x1 - x0) * (k + 1) / 6, by = y0 + (y1 - y0) * (k + 1) / 6;
                    t.linea(ax, ay, bx, by, verde);
                }
            } else {
                t.linea(x0, y0, x1, y1, verde);
            }
            if (pe != 0) t.linea_verticale(x1, std::min(y1, y1 + (pe > 0 ? 3 : -3)), std::max(y1, y1 + (pe > 0 ? 3 : -3)), verde);
            if (pe != 0 && pe % 10 == 0) numeri_becc.push_back({x1 + (lato > 0 ? 4 : -4), y1 - 3, std::to_string(pe), lato > 0 ? Allinea::sinistra : Allinea::destra});
        }
    }
    // asse dell'aereo e vettore velocità
    int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    proietta_dir(corpo_a_mondo(a.prua, a.becc, a.rollio, {1.0, 0.0, 0.0}), cx, cy);
    t.linea(cx - 12, cy, cx - 6, cy, verde);
    t.linea(cx - 6, cy, cx - 3, cy + 4, verde);
    t.linea(cx - 3, cy + 4, cx, cy, verde);
    t.linea(cx, cy, cx + 3, cy + 4, verde);
    t.linea(cx + 3, cy + 4, cx + 6, cy, verde);
    t.linea(cx + 6, cy, cx + 12, cy, verde);
    const auto& s = aereo_.stato();
    // il vettore velocità è quello sul terreno: col vento di traverso sta da una parte, e si vede la deriva
    auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    vel[0] += aereo_.vento()[0], vel[1] += aereo_.vento()[1];
    const double vn = std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]);
    int vx, vy;
    if (vn > 1.0 && proietta_dir({vel[0] / vn, vel[1] / vn, vel[2] / vn}, vx, vy)) {
        for (int k = 0; k < 16; ++k) {
            const double an = k * std::numbers::pi / 8.0;
            t.pixel(vx + static_cast<int>(std::lround(4.0 * std::cos(an))), vy + static_cast<int>(std::lround(4.0 * std::sin(an))), verde);
        }
        t.linea_orizzontale(vx - 11, vx - 5, vy, verde);
        t.linea_orizzontale(vx + 5, vx + 11, vy, verde);
        t.linea_verticale(vx, vy - 9, vy - 5, verde);
        // il direttore del Relyef, a SAU spento: una barra a V dove il vettore velocità deve stare
        if (suolo_attivo_ && !suolo_automatico()) {
            const double vhor = std::max(std::hypot(vel[0], vel[1]), 1.0), cg = std::cos(suolo_gamma_), sg = std::sin(suolo_gamma_);
            int dx, dy;
            if (proietta_dir({vel[0] / vhor * cg, vel[1] / vhor * cg, sg}, dx, dy)) {
                t.linea(dx - 14, dy + 5, dx, dy, verde);
                t.linea(dx + 14, dy + 5, dx, dy, verde);
            }
        }
    }
    // prua in alto, con le tacche ogni 5°, 15° per parte (fino alla 0.76.0 a sinistra si arrivava a 20°). La fascia tiene i numeri, le
    // tacche e, sotto, i segni fermi al bordo a 17°: le scritte non ci entrano
    const int py = r.y + 4, centro = r.x + r.w / 2;
    const double prua = std::fmod(a.prua + 360.0, 360.0);
    fascia_prue_ = {centro - 71, py, 143, 30};
    for (int g = static_cast<int>(std::ceil((prua - 15.0) / 5.0)) * 5; g <= prua + 15; g += 5) {
        const int x = centro + static_cast<int>(std::lround((g - prua) * PRUA_PX));
        t.linea_verticale(x, py + 10, py + (g % 10 == 0 ? 14 : 12), verde);
        if (g % 10 != 0) continue;
        const std::string n = numero(std::fmod(g / 10.0 + 36.0, 36.0), 0);
        numeri_prue_.push_back({rettangolo_scritta(fosforo_, x, py, n, Allinea::centro), n});
        fosforo_.disegna(t, x, py, n, verde, Allinea::centro);
    }
    t.linea_verticale(centro, py + 16, py + 19, verde);
    auto sul_nastro = [&](double ril) {
        return centro + static_cast<int>(std::lround(std::clamp(std::remainder(ril - prua, 360.0), -17.0, 17.0) * PRUA_PX));
    };
    // l'inclinazione: le tacche su un arco, col cappelletto che dice da che parte si è inclinati
    {
        const double raggio = r.h / 2.0 - 38.0;
        const int ax = centro, ay = r.y + r.h / 2;
        for (const int g : {-60, -45, -30, -20, -10, 0, 10, 20, 30, 45, 60}) {
            const double an = g * G, lung = g % 30 == 0 ? 6.0 : 3.0;
            t.linea(ax + static_cast<int>(std::lround(std::sin(an) * raggio)), ay - static_cast<int>(std::lround(std::cos(an) * raggio)),
                    ax + static_cast<int>(std::lround(std::sin(an) * (raggio + lung))), ay - static_cast<int>(std::lround(std::cos(an) * (raggio + lung))), verde);
        }
        const double an = std::clamp(-a.rollio, -70.0, 70.0) * G;
        const int kx = ax + static_cast<int>(std::lround(std::sin(an) * (raggio - 2.0))), ky = ay - static_cast<int>(std::lround(std::cos(an) * (raggio - 2.0)));
        t.linea(kx - 3, ky + 4, kx, ky, verde);
        t.linea(kx + 3, ky + 4, kx, ky, verde);
    }
    // il rilevamento dell'obiettivo: un rombo sul nastro della prua
    if (o.obiettivo) {
        const int x = sul_nastro(o.rilevamento_deg), y = py + 24;
        t.linea(x - 3, y, x, y - 3, verde);
        t.linea(x, y - 3, x + 3, y, verde);
        t.linea(x + 3, y, x, y + 3, verde);
        t.linea(x, y + 3, x - 3, y, verde);
    }
    // il prossimo punto di rotta: un cappelletto sul nastro, un triangolo sul terreno se è nel campo; in alto a destra la sigla, la distanza
    // in km, il tempo a questa velocità e il ritardo sul piano
    std::vector<std::string> a_destra;   // la colonna in alto a destra, scritta alla fine
    if (const auto guida = punto_guida()) {   // in RIT la base
        Punto pr = *guida;
        pr.x -= avionica_.errore_nav_x(), pr.y -= avionica_.errore_nav_y();   // l'HUD lo mette dove lo crede l'inerziale
        const double ril = std::fmod(std::atan2(pr.x - a.x, pr.y - a.y) / G + 360.0, 360.0);
        const int x = sul_nastro(ril);
        t.linea(x - 3, py + 23, x, py + 20, verde);
        t.linea(x, py + 20, x + 3, py + 23, verde);
        const V3 q = cam.in_camera({pr.x, pr.y, terreno_.quota(pr.x, pr.y)});
        if (q.z > 1.0) {
            const int sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
            const int sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
            t.linea(sx - 4, sy - 6, sx + 4, sy - 6, verde);
            t.linea(sx - 4, sy - 6, sx, sy, verde);
            t.linea(sx + 4, sy - 6, sx, sy, verde);
        }
        const double dist = std::hypot(pr.x - a.x, pr.y - a.y);
        a_destra.push_back("PR " + pr.nome + " " + numero(dist / 1000.0, 1));
        const double chiude = dist > 1.0 ? (vel[0] * (pr.x - a.x) + vel[1] * (pr.y - a.y)) / dist : 0.0;
        if (chiude > 5.0) {
            const double arrivo = dist / chiude;
            std::string riga = minuti_secondi(arrivo);
            if (pr.tempo_s >= 0.0) riga += " " + ritardo_testo(tempo() + arrivo - pr.tempo_s);
            a_destra.push_back(riga);
        }
    }
    // La guida d'atterraggio (dossier 25 §P6): dove andare, e sul finale le barre. Niente distanza misurata: quella che si legge è dell'inerziale
    if (guida_.accesa()) {
        const LetturaGuida gl = guida_.leggi(a.x, a.y, a.z);
        const auto vv = velocita_atterraggio(aereo_.massa(), aereo_.dati().superficie);
        const int gx = r.x + r.w / 2, gy = r.y + r.h / 2 - 20;
        using F = GuidaAtterraggio::Fase;
        char b[96];
        const F fa = guida_.fase();
        const char* TESTO = fa == F::virata1 ? "VIR 1 600 M 600 KM/H CARR SU" : fa == F::virata2 ? "VIR 2 600 M 600 KM/H" : fa == F::virata3 ? "VIR 3 CARRELLO 500 KM/H" : fa == F::virata4 ? "VIR 4 FLAP 450 KM/H" : "FINALE";
        std::snprintf(b, sizeof b, "%s %.1f", guida_.pista().prmg ? "PRMG" : "VISTA", std::hypot(gl.lungo, gl.lato) / 1000.0);
        // 0.80.1: nella zona del tiro, tre righe di sedici lettere (la fase su due); le velocità e la marca fra le righe di stato.
        // K e G, che dicono che c'è il segnale, stanno sulla prima riga (fino alla 0.80.0 ai lati delle barre, sopra la scala di beccheggio)
        riga_tiro(std::string(b) + (guida_.agganciata() ? " K G" : ""), verde);
        const std::string fase = TESTO;
        const std::size_t taglio = fa == F::virata1 || fa == F::virata2 ? 11 : fa == F::virata3 ? 14 : fa == F::virata4 ? 10 : fase.size();
        riga_tiro(fase.substr(0, taglio), verde);
        if (taglio < fase.size()) riga_tiro(fase.substr(taglio + 1), verde);
        std::snprintf(b, sizeof b, "V %.0f %.0f %.0f", vv[0], vv[1], vv[2]);
        riga_stato(b, verde);
        // il segno di dove andare
        const auto q = guida_.punto_mondo(fa == F::finale ? F::finale : fa);
        const double brg = std::atan2(q[0] - a.x, q[1] - a.y) / G;
        int sx = 0, sy = 0;
        if (proietta(brg, 0.0, sx, sy)) {
            sx = std::clamp(sx, r.x + 20, r.x + r.w - 20);
            t.linea(sx - 5, sy, sx, sy - 5, verde), t.linea(sx, sy - 5, sx + 5, sy, verde), t.linea(sx + 5, sy, sx, sy + 5, verde), t.linea(sx, sy + 5, sx - 5, sy, verde);
        }
        if (guida_.agganciata()) {
            // le barre: comando, vai verso la barra. ±2,5° e ±0,7° a fondo scala: oltre resta inchiodata e lampeggia
            const double ck = std::clamp(gl.course / 2.5, -1.0, 1.0), sk = std::clamp(gl.sentiero / 0.7, -1.0, 1.0);
            const bool lampeggia = passi_ % 30 < 15;
            if (std::abs(ck) < 1.0 || lampeggia) t.linea(gx - static_cast<int>(ck * 50.0), gy - 40, gx - static_cast<int>(ck * 50.0), gy + 40, verde);
            if (std::abs(sk) < 1.0 || lampeggia) t.linea(gx - 40, gy + static_cast<int>(sk * 40.0), gx + 40, gy + static_cast<int>(sk * 40.0), verde);
            t.cornice(gx - 3, gy - 3, 7, 7, verde);
            // 0.80.1: la marca è una riga di stato, in chiaro (0.78.1, D33: stava sotto le barre e scendeva se c'era un avviso)
            if (marker_ != 0) riga_stato(marker_ == 1 ? "ESTERNO" : "INTERNO", static_cast<std::uint8_t>(blocco::HUD + 7));
        }
    }
    // con un filtro scelto, i sei più vicini di quel tipo davanti a sé: un segno piccolo, dove la lista dice che stanno. Senza filtro sarebbero troppi
    if (filtro_lista_ != FILTRO_TUTTI) {
        int segnati = 0;
        for (const int i : vista_lista()) {
            const VoceLista& b = lista_bersagli()[static_cast<std::size_t>(i)];
            if (i == bersaglio_scelto_) continue;
            const double bx = b.x + b.err_x, by = b.y + b.err_y;
            if (segnati >= 6 || std::hypot(bx - a.x, by - a.y) > 40000.0) break;
            ++segnati;
            const V3 q = cam.in_camera({bx, by, terreno_.quota(bx, by)});
            if (q.z <= 1.0) continue;
            const int sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z)), sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
            t.linea(sx - 2, sy, sx, sy - 2, verde);
            t.linea(sx, sy - 2, sx + 2, sy, verde);
            t.linea(sx + 2, sy, sx, sy + 2, verde);
            t.linea(sx, sy + 2, sx - 2, sy, verde);
        }
    }
    // il bersaglio scelto dalla lista: dove la lista dice che sta, con l'errore di chi l'ha compilata. Un rombo aperto: non è una certezza
    if (bersaglio_scelto_ >= 0 && bersaglio_scelto_ < static_cast<int>(lista_bersagli().size())) {
        const VoceLista& b = lista_bersagli()[static_cast<std::size_t>(bersaglio_scelto_)];
        const double bx = b.x + b.err_x, by = b.y + b.err_y, dist = std::hypot(bx - a.x, by - a.y);
        const int x = sul_nastro(std::fmod(std::atan2(bx - a.x, by - a.y) / G + 360.0, 360.0));
        t.linea_verticale(x, py + 26, py + 29, verde);
        const V3 q = cam.in_camera({bx, by, terreno_.quota(bx, by)});
        if (q.z > 1.0) {
            const int sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
            const int sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
            for (const int ox : {-1, 1})
                for (const int oy : {-1, 1}) {
                    t.linea(sx + ox * 8, sy, sx + ox * 5, sy + oy * 3, verde);
                    t.linea(sx, sy + oy * 8, sx + ox * 3, sy + oy * 5, verde);
                }
        }
        a_destra.push_back("BER " + numero(dist / 1000.0, 1));
        std::string nome = b.nome.substr(0, 16);
        for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        a_destra.push_back(nome);
    }
    // velocità indicata (km/h) e quota (m), nastri e riquadri
    const int ym = r.y + r.h / 2 - 6, yc = ym + 5;
    // le stesse prese delle lancette
    const double kmh = avionica_.velocita_letta(aereo_.velocita_indicata()) * 3.6, h_letta = avionica_.quota_letta(a.z);
    const std::string v = numero(kmh, 0), h = numero(h_letta, 0);
    const int nv = r.x + NASTRO_VEL_X, nh = r.x + r.w - NASTRO_QUOTA_DA_DESTRA;
    scala_nastro(t, fosforo_, nv, yc, kmh, -1, verde);
    scala_nastro(t, fosforo_, nh, yc, h_letta, 1, verde);
    scale_hud_.push_back({rettangolo_nastro(fosforo_, nv, yc, -1), "nastro della velocità"});
    scale_hud_.push_back({rettangolo_nastro(fosforo_, nh, yc, 1), "nastro della quota"});
    t.cornice(r.x + 2, ym - 3, b10_.misura(v) + 8, 16, verde);
    b10_.disegna(t, r.x + 6, ym, v, verde, Allinea::sinistra);
    t.cornice(r.x + r.w - 10 - b10_.misura(h), ym - 3, b10_.misura(h) + 8, 16, verde);
    b10_.disegna(t, r.x + r.w - 6, ym, h, verde, Allinea::destra);
    scritte_hud_.push_back({{r.x + 2, ym - 3, b10_.misura(v) + 8, 16}, v});   // i riquadri, con la cornice
    scritte_hud_.push_back({{r.x + r.w - 10 - b10_.misura(h), ym - 3, b10_.misura(h) + 8, 16}, h});
    // la quota impostata del SAU: la marca sul nastro e il numero in cima
    const ModoSau sau = aereo_.modo_sau();
    if (sau == ModoSau::quota || sau == ModoSau::circuito || sau == ModoSau::rotta) {
        const double q = aereo_.quota_impostata();
        const int y = yc - static_cast<int>(std::lround(std::clamp((q - h_letta) * NASTRO_SCALA, -static_cast<double>(NASTRO_PX), static_cast<double>(NASTRO_PX))));
        t.linea(nh - 5, y - 3, nh - 1, y, verde);
        t.linea(nh - 5, y + 3, nh - 1, y, verde);
        t.linea_verticale(nh - 5, y - 3, y + 3, verde);
        // 0.80.1: dalla linea del nastro verso destra, sotto i valori del volo (fino alla 0.80.0 centrato sulla linea: entrava nel centro)
        scritta_hud(t, fosforo_, nh + 2, yc - NASTRO_PX - 9, numero(q, 0), verde, Allinea::sinistra);
        scritte_hud_.back().zona = 'b';
    }
    // in alto a sinistra: il modo e le armi, l'autopilota, le baie aperte (la firma sale), la torretta guasta, il laser, il radar che ci insegue
    // 0.80.1: il modo e l'arma in alto a sinistra; il resto sono le righe di stato, in basso a destra, col radar che emette per primo e in chiaro
    const auto chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    std::string modo_testo, arma_testo;
    int quarti = -1;   // i colpi del cannone in quarti, accanto all'arma
    auto stato = [&](const std::string& testo) { riga_stato(testo, verde); };
    if (regole_.aggancio_076) {
        // 0.76: il modo del sistema d'arma e l'arma della stazione scelta, con quante ne restano lì
        static constexpr const char* MODI[] = {"NAV", "ATT", "ATT-ZEM", "ATT-VOZ", "VPU", "СЕТКА", "ПРГ"};
        const ArmaScelta as = arma_scelta();
        if (as.cannone) arma_testo = "CANN " + std::to_string(baie_dati_ ? carico_montato_.colpi : 0), quarti = std::clamp(colpi_cannone() * 4 / 150, 0, 4);
        else if (as.v) arma_testo = as.v->d.nome + "×" + std::to_string(in_stazione(as));
        else if (kab_ && kab_rimaste_ > 0) arma_testo = "KAB×" + std::to_string(kab_rimaste_);
        modo_testo = MODI[static_cast<int>(modo_hud())];
        // in ВПУ lo dice già la riga del cannone («ВПУ ОТСЕЧКА 150»), e il conto alla rovescia sta in quella dello sportello
        if (vpu_ && modo_hud() != ModoHud::vpu) stato(vpu_pronto() ? "VPU" : "VPU " + numero(VPU_S - vpu_s_, 0));
        // 0.77: il cercatore dell'arma scelta, o il localizzatore in ПРГ con le sue sottobande
        const Famiglia f = famiglia_scelta();
        if ((f == Famiglia::tv || f == Famiglia::laser_prima) && cercatore_.stato != CercatoreArma::Stato::spento)
            stato(cercatore_.stato == CercatoreArma::Stato::agganciato ? "CERC AGG" : "CERC " + (cercatore_.motivo.empty() ? std::string("...") : cercatore_.motivo));
        if (f == Famiglia::antiradar) {
            const auto sb = sottobande_localizzatore(carico_montato_);
            const int acceso = localizzatore_acceso();
            stato(acceso == 0 ? "LOC SPENTO" : "LOC " + (acceso == 3 ? sb[0] + "+" + sb[1] : sb[static_cast<std::size_t>(acceso - 1)]));
        }
    } else {
        modo_testo = o.attacco ? "ATT" : "NAV";
        if (kab_ && kab_rimaste_ > 0) arma_testo = "KAB×" + std::to_string(kab_rimaste_);
    }
    if (regole_.sensori_078 && sensori_dati_) {
        // 0.78: il modo di combattimento vicino e l'IRST, quando è acceso: la finestra in cui cerca, l'aggancio, la memoria che resta
        if (modo_vicino_ == ModoVicino::shlem) stato("ШЛЕМ " + numero(anello_.az, 0, true) + " " + numero(anello_.el, 0, true));
        else if (modo_vicino_ == ModoVicino::fi0) stato(famiglia_aa_scelta() == FamigliaAA::ir ? "ФИ0" : "ФИ0 SENZA CERC.");
        else if (modo_vicino_ != ModoVicino::nessuno) stato(nome_modo_vicino(modo_vicino_));
        if (irst_acceso()) {
            const TracciaIrst* ag = irst_.agganciata();
            if (ag && ag->stato == StatoTraccia::memoria) stato("IRST MEM " + numero(std::max(dati_irst_.memoria_s - ag->eta_s, 0.0), 0));
            else if (ag) stato("IRST AGG");
            else if (irst_.in_aggancio()) stato("IRST ...");
            else if (modo_vicino_ != ModoVicino::vs) stato("IRST " + dati_irst_.finestre[static_cast<std::size_t>(std::clamp(irst_finestra_, 0, static_cast<int>(dati_irst_.finestre.size()) - 1))].nome);
            else stato("IRST");
        } else if (modo_vicino_ != ModoVicino::nessuno && modo_vicino_ != ModoVicino::fi0) {
            stato("IRST SPENTO");
        }
    }
    if (sau == ModoSau::orizzonte) stato("SAU ORIZZ");
    if (sau == ModoSau::quota) stato("SAU QUOTA");
    if (ippodromo_.attivo) stato("SAU IPPODROMO");
    else if (sau == ModoSau::circuito) stato("SAU CERCHIO " + numero(aereo_.circuito().raggio / 1000.0, 1));
    else if (sau == ModoSau::rotta) stato("SAU ROTTA");
    if (suolo_cabrata_) stato("CABRATA AUTOM.");
    else if (suolo_attivo_) stato("SUOLO " + numero(suolo_h_, 0) + (suolo_automatico() ? " " : " DIR. ") + (suolo_dura_ ? "DUR" : "MOR"));
    if (struttura_.sovraccarico()) stato("SOVRACCARICO");
    if (baie_moto_ > 0.0) stato("BAIE IN MOTO");
    else if (baie_aperte_) stato("BAIE APERTE");
    if (sportello_ > 0.0) stato("SPORTELLO APERTO");
    if (sistemi_.torretta_guasta()) stato("TV GUASTA");
    if (raffredda_) stato("LASER RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0));
    else if (laser_) stato("LASER " + numero(LASER_MAX_S - calore_s_, 0));
    if (difesa_ && beryoza_funziona()) {   // 0.104.1 (regola d93_01041): la riga viene dalla Beryoza; spenta, niente
        const Contatto* aggancio = nullptr;
        for (const auto& c : difesa_->beryoza())
            if (c.aggancio && (!aggancio || c.livello_db > aggancio->livello_db)) aggancio = &c;
        if (aggancio) stato("AGG " + numero(aggancio->rilevamento, 0, true) + "°");
    }
    if (radar_c_e() && pul() > 0) {
        // 0.80: il radar. Quando emette si legge: ИЗЛ, col modo, il settore e le barre; in ГОТ è zitto
        const DatiRadarBordo& rd = dati_rb_;
        const TracciaBordo* ag = radar_bordo_.agganciata();
        const StatoRadar st = radar_bordo_.stato();
        // in testa alle righe di stato; in chiaro quando emette, col settore disegnato accanto quando cerca (0.80.1)
        const bool emette = radar_bordo_.emette();
        // icona: 1 il settore accanto; 2 il segno che lampeggia davanti alla riga, finché il radar emette
        const auto radar_riga = [&](const std::string& testo, int icona = 0) { hud_stato_.insert(hud_stato_.begin(), {testo, emette ? chiaro : verde, icona | (emette ? 2 : 0)}); };
        if (rb_salute_ == SaluteRadar::fuori_uso) radar_riga("РЛС FUORI USO");
        else if (ag && ag->stato == StatoTraccia::memoria) radar_riga("РЛС ИЗЛ MEM " + numero(std::max(rd.memoria_s - ag->eta_s, 0.0), 0));
        else if (ag) radar_riga(std::string("РЛС ИЗЛ ") + (radar_atk() ? "АТК" : "РНП"));
        else if (st == StatoRadar::aggancia) radar_riga("РЛС ИЗЛ ...");
        else if (st == StatoRadar::scoperta && comando_radar().vs) radar_riga("РЛС ИЗЛ ВС");
        else if (st == StatoRadar::scoperta)
            radar_riga(std::string("РЛС ИЗЛ ") + nome_modo_radar(rb_modo_), 1);   // settore e barre: disegnati accanto (fino alla 0.80.0 scritti, «50/4»; i numeri sono sulla pagina ВОЗД.)
        else if (st == StatoRadar::pronto) radar_riga("РЛС ГОТ");
        else if (st == StatoRadar::riscalda) radar_riga("РЛС " + numero(std::max(rd.riscaldamento_s - radar_bordo_.caldo_s(), 0.0), 0) + " S");
        else radar_riga("РЛС SENZA CORR.");
    }
    // i valori del volo. 0.80.1: sopra i due nastri, tre righe per parte (fino alla 0.80.0 in fondo al vetro, dove ora stanno gli avvisi e lo
    // stato): a sinistra la manetta, Mach e il fattore di carico; a destra il carburante, la velocità verticale e l'altezza sul suolo
    const ZoneHud zone = zone_hud(r);
    const auto dato = [&](char zona, int x, int y, const std::string& testo, Allinea al) {
        scritta_hud(t, fosforo_, x, y, testo, verde, al);
        scritte_hud_.back().zona = zona;
    };
    const int yd = zone.dati_s.y + 1;
    dato('a', r.x + 4, yd, manetta_testo(aereo_), Allinea::sinistra);
    dato('a', r.x + 4, yd + 9, "M " + numero(avionica_.mach_letto(aereo_.mach(), aereo_.velocita_indicata()), 2), Allinea::sinistra);
    dato('a', r.x + 4, yd + 18, "G " + numero(avionica_.g_letti(aereo_.nz()), 1), Allinea::sinistra);
    const double suolo = a.z - terreno_.quota(a.x, a.y);
    dato('b', r.x + r.w - 4, yd, "C " + numero(aereo_.carburante(), 0), Allinea::destra);
    dato('b', r.x + r.w - 4, yd + 9, "VY " + numero(avionica_.variometro_letto(aereo_.velocita_verticale()), 0, true), Allinea::destra);
    dato('b', r.x + r.w - 4, yd + 18, avionica_.funziona(Avionica::radioaltimetro) ? "R " + numero(suolo, 0) : std::string("R --"), Allinea::destra);
    // avvisi; «TERRA» lampeggia, e così la bomba che cade negli ultimi secondi senza una macchia da seguire
    std::string avviso;
    if (!bombe_.empty() && t_impatto_ && *t_impatto_ <= LASER_AUTO_S && !macchia_ && (passi_ / 10) % 2 == 0) avviso = "KAB SENZA LASER";
    // vista persa: quanto manca a perdere l'aggancio. Le baie aperte da lontano la coprono tutto il tempo (manuale §7.3.2)
    if (memoria_s_ > 0.0 && punto_) avviso = (mascherata() ? "BAIE: MEMORIA " : nube_mira_ ? "NUBE: MEMORIA " : "LIMITE: MEMORIA ") + numero(std::max(8.0 - memoria_s_, 0.0), 0) + " S";
    if (aereo_.limite_g()) avviso = "SOVRACCARICO";
    if (aereo_.limite_alfa()) avviso = "ANGOLO CRITICO";
    if (avviso_s_ > 0.0) avviso = avviso_;
    if (avviso.empty() && limite_vicino_ && (passi_ / 30) % 2 == 0) avviso = "LIMITE ZONA";
    if (sistemi_.fuoco() && (passi_ / 20) % 2 == 0) avviso = ekran_;   // il fuoco lampeggia sopra tutto
    if (suolo < 150.0 && aereo_.velocita_verticale() < -5.0 && (passi_ / 15) % 2 == 0) avviso = "TERRA";
    // 0.77.1: un avviso lungo va a capo invece di uscire dai lati del vetro. 0.78 (D30): fra i due nastri. 0.80.1 (D33): nella sua zona, in basso
    // a sinistra, sedici lettere per riga e fino a cinque righe; l'ultima sta sull'ultima riga del vetro e le altre salgono. Lì non c'è la croce,
    // né il cerchio di ОПТ, né la fascia di ВС. Solo disegno, anche per i nastri di prima: il registro ha il testo intero
    // 0.84.3 (regola radio_0843): chi annota può dare le sue righe corte, una o due (i segnali riconosciuti, la radio di soccorso), invece
    // dell'a capo automatico che ne faceva quattro; e con la leva SOCCORSO su trasmissione l'ultima riga della zona è la frase pronta
    // («121,5: WILCO»): l'avviso le sta sopra, in quattro righe al più
    const std::string pronta = frase_pronta_hud();
    const bool corte = regole_.radio_0843 && avviso_s_ > 0.0 && avviso == avviso_ && !avviso_breve_.empty();
    // 0.85 (regola conflitto_085, D65): nessun avviso va più a capo da sé. Ogni frase ha il suo testo corto scritto apposta, una o due righe
    // di sedici lettere (avvisi_hud.cpp): vale per le frasi del registro e per gli avvisi scritti qui sopra («LIMITE: MEMORIA 8 S» ne ha
    // diciannove). Chi annota con le sue righe corte le tiene, strette alla zona se un nome le allunga. Con due righe al più l'avviso sta
    // sempre sopra la frase pronta. Solo disegno; a regola spenta, per i nastri di prima, il vetro fa quello che faceva
    const bool scritte = regole_.conflitto_085;
    const std::vector<std::string> righe_dell_avviso = avviso.empty() ? std::vector<std::string>{}
                                                       : corte ? (scritte ? stringi_avviso(avviso_breve_) : avviso_breve_)
                                                       : scritte ? avviso_corto(avviso)
                                                       : pronta.empty() ? righe_avviso_hud(avviso)
                                                       : righe_avviso(avviso, AVVISO_LETTERE, AVVISO_RIGHE - 1);
    t.togli_ritaglio();
    disegna_obiettivo(t, cam, r, a, o);
    t.imposta_ritaglio(r);
    disegna_goniometro(t, cam, r, a);
    disegna_autenticazione(t, r);
    t.togli_ritaglio();
    disegna_indice_sgancio(t, cam, r, o);
    if (regole_.aggancio_076) disegna_puntamento(t, cam, r, a, o);
    // tutte le righe al loro posto, zona per zona
    t.imposta_ritaglio(r);
    impagina_hud(t, r, modo_testo, arma_testo, quarti, a_destra, righe_dell_avviso, pronta);
    for (const NumeroScala& n : numeri_becc)
        if (const Rettangolo q = rettangolo_scritta(fosforo_, n.x, n.y, n.s, n.al); scritta_libera(q)) {
            fosforo_.disegna(t, n.x, n.y, n.s, verde, n.al);
            numeri_becc_.push_back({q, n.s});
        }
    // le scritte sopra tutto: dietro, con un punto di margine, le linee che le attraversano si tolgono
    for (const ScrittaHud& q : scritte_hud_)
        if (q.f) t.rettangolo_pieno(q.r.x - 1, q.r.y - 1, q.r.w + 2, q.r.h + 2, 0);
    for (const ScrittaHud& q : scritte_hud_)
        if (q.f) q.f->disegna(t, q.x, q.y, q.testo, q.colore, q.al);
    for (const auto& q : hud_icone_) icona_settore_radar(t, q[0], q[1]);
    for (const auto& q : hud_lampi_) t.rettangolo_pieno(q[0], q[1], 3, 7, static_cast<std::uint8_t>(blocco::HUD + 7));
    if (hud_barra_avviso_.w > 0) t.rettangolo_pieno(hud_barra_avviso_.x, hud_barra_avviso_.y, hud_barra_avviso_.w, hud_barra_avviso_.h, static_cast<std::uint8_t>(blocco::HUD + 7));
    t.togli_ritaglio();
    // il bordo: attorno a ogni tratto il mondo si scurisce verso un verde cupo, di più accanto, di meno in diagonale, uguale su tutto l'HUD
    if (!alone_pronto_ || !(alone_palette_ == pal_)) {
        // per ogni colore, il più vicino della palette alla sua mescolanza col verde. Si rifà quando la palette cambia: giorno, crepuscolo, notte e le mescolanze fra loro. Solo disegno
        alone_pronto_ = true;
        alone_palette_ = pal_;
        for (int i = 0; i < 256; ++i) {
            const auto c = pal_.rgb(i);
            // lo stesso bordo scuro dappertutto, sul cielo e sul terreno: l'HUD ha un solo stile (richiesta dell'utente). Non è la luce vera, è per leggere
            const std::array<int, 3> verso{10, 50, 20};
            for (int livello = 0; livello < 2; ++livello) {
                const double f = livello == 0 ? 0.45 : 0.18;
                int meglio = i, minimo = 1 << 30;
                for (int k = 0; k < 256; ++k) {
                    const auto q = pal_.rgb(k);
                    int d = 0;
                    for (int ch = 0; ch < 3; ++ch) {
                        const int e = static_cast<int>(c[ch] + (verso[static_cast<std::size_t>(ch)] - c[ch]) * f) - q[ch];
                        d += e * e;
                    }
                    if (d < minimo) minimo = d, meglio = k;
                }
                alone_[livello][static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(meglio);
            }
        }
    }
    // 0.80.1: la manopola della luminosità e il filtro di notte sull'unità dell'HUD. Solo disegno: ogni gradino sotto la piena toglie un gradino
    // al fosforo; col filtro di notte un altro, e niente bordo scuro, che al buio non serve
    const bool notte = pannello("hud_filtro", 0) != 0;
    const int meno = (3 - std::clamp(pannello("hud_lum", 3), 0, 3)) + (notte ? 1 : 0);
    const auto fosforo = [meno](std::uint8_t c) { return meno == 0 ? c : static_cast<std::uint8_t>(std::max<int>(blocco::HUD + 2, c - meno)); };
    const int x1 = r.x + r.w, y1 = r.y + r.h;
    for (int y = r.y; y < y1; ++y) {
        const std::uint8_t* da = t.riga(y);
        const std::uint8_t* su = y > r.y ? t.riga(y - 1) : nullptr;
        const std::uint8_t* giu = y + 1 < y1 ? t.riga(y + 1) : nullptr;
        std::uint8_t* a_schermo = schermo.riga(y);
        for (int x = r.x; x < x1; ++x) {
            if (da[x]) {
                a_schermo[x] = fosforo(da[x]);
                continue;
            }
            if (notte) continue;
            const bool sx = x > r.x, dx = x + 1 < x1;
            if ((sx && da[x - 1]) || (dx && da[x + 1]) || (su && su[x]) || (giu && giu[x])) a_schermo[x] = alone_[0][a_schermo[x]];
            else if ((su && ((sx && su[x - 1]) || (dx && su[x + 1]))) || (giu && ((sx && giu[x - 1]) || (dx && giu[x + 1])))) a_schermo[x] = alone_[1][a_schermo[x]];
        }
    }
}

}  // namespace prizrak
