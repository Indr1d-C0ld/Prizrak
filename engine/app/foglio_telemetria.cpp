#include "foglio_telemetria.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>

#include "fogli.hpp"
#include "luoghi.hpp"
#include "nucleo/terreno.hpp"
#include "tavolo.hpp"

namespace prizrak {

namespace {

namespace z = telemetria;
using fogli::tinta8;
using grafici::Asse;
using grafici::Scala;

constexpr double NIENTE = std::numeric_limits<double>::quiet_NaN();
// la prima a matita rossa e continua, la seconda a matita blu e tratteggiata
constexpr int ROSSA = tinta::MATITA_ROSSA, BLU = tinta::MATITA_BLU;

constexpr GrandezzaTel GRANDEZZE[N_GRANDEZZE_TEL] = {
    {"QUOTA", "M", 0, 100.0, 0.0, false, static_cast<int>(CampoTel::quota)},
    {"SUL SUOLO", "M", 0, 50.0, 0.0, true, static_cast<int>(CampoTel::sul_suolo)},
    {"VELOCITÀ IND.", "KM/H", 0, 50.0, 0.0, false, static_cast<int>(CampoTel::vi)},
    {"MACH", "", 2, 0.1, 0.0, false, static_cast<int>(CampoTel::mach)},
    {"VARIOMETRO", "M/S", 1, 10.0, 0.0, false, static_cast<int>(CampoTel::vario)},
    {"CARICO", "G", 1, 1.0, 0.0, false, static_cast<int>(CampoTel::carico)},
    {"INCIDENZA", "°", 1, 4.0, 0.0, false, static_cast<int>(CampoTel::incidenza)},
    {"ROLLIO", "°", 0, 20.0, 360.0, false, static_cast<int>(CampoTel::rollio)},
    {"BECCHEGGIO", "°", 1, 10.0, 0.0, false, static_cast<int>(CampoTel::beccheggio)},
    {"PRUA", "°", 0, 10.0, 360.0, false, static_cast<int>(CampoTel::prua)},
    {"GIRI", "%", 1, 5.0, 0.0, false, static_cast<int>(CampoTel::giri)},
    {"POSTBRUC.", "%", 0, 100.0, 0.0, true, static_cast<int>(CampoTel::pb)},
    {"CARBURANTE", "KG", 0, 100.0, 0.0, false, static_cast<int>(CampoTel::carburante)},
    {"CONSUMO", "KG/MIN", 0, 20.0, 0.0, true, -1},
    {"IN TRACCIA", "RADAR", 0, 1.0, 0.0, true, static_cast<int>(CampoTel::tracce)},
    {"ILLUMINATO", "RADAR", 0, 1.0, 0.0, true, static_cast<int>(CampoTel::illuminato)},
    {"BERYOZA", "RADAR", 0, 1.0, 0.0, true, static_cast<int>(CampoTel::beryoza)},
};
// il nome per esteso, in testa al suo grafico
constexpr const char* IN_TESTA[N_GRANDEZZE_TEL] = {
    "QUOTA SUL MARE, METRI · SOTTO, IL SUOLO", "ALTEZZA SUL SUOLO, METRI", "VELOCITÀ INDICATA, KM/H", "MACH", "VARIOMETRO, METRI AL SECONDO", "FATTORE DI CARICO, G", "INCIDENZA, GRADI · DAI 60 KM/H IN SU", "ROLLIO, GRADI · A DESTRA È PIÙ",
    "BECCHEGGIO, GRADI · IN SU È PIÙ", "PRUA, GRADI", "GIRI, PER CENTO", "POSTBRUCIATORE, PER CENTO", "CARBURANTE, CHILI", "CONSUMO, CHILI NEL MINUTO PRIMA · SOTTO ZERO, SI RIFORNISCE", "RADAR CHE TI TENGONO IN TRACCIA", "RADAR DI TIRO CHE TI ILLUMINANO", "RADAR SENTITI DALLA BERYOZA"};

bool dentro(const Rettangolo& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

// Una scala per una grandezza: la prua ha i suoi quarti di giro quando li attraversa
Scala scala_di(Grandezza g, grafici::Estremi e, int alta) {
    const GrandezzaTel& d = dati_grandezza(g);
    if (d.da_zero && !e.vuoti) e.metti(0.0);
    if (g == Grandezza::prua && !e.vuoti && e.hi - e.lo > 180.0) return {0.0, 360.0, alta >= 48 ? 90.0 : 180.0};
    if (g == Grandezza::pb) return {0.0, 100.0, 50.0};
    Scala s = grafici::scala_tonda(e, std::clamp(alta / 14, 2, 5), d.minimo);
    // una linea ferma sul bordo di sopra si confonderebbe con la cornice
    if (!e.vuoti && g != Grandezza::giri && e.hi > s.hi - 0.04 * (s.hi - s.lo)) s.hi += s.tacca;
    if (g == Grandezza::giri && s.hi > 100.0 && e.hi <= 100.0) s.hi = 100.0, s.lo = std::min(s.lo, 100.0 - s.tacca);
    return s;
}

}  // namespace

const GrandezzaTel& dati_grandezza(Grandezza g) { return GRANDEZZE[static_cast<std::size_t>(g)]; }

std::string numero_tel(double v, int decimali) {
    char b[48];
    std::snprintf(b, sizeof b, "%.*f", decimali, v);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    if (s[0] != '-') return s;
    return s.find_first_not_of("-0,") == std::string::npos ? s.substr(1) : "−" + s.substr(1);
}

SerieTel::SerieTel(std::shared_ptr<const TelemetriaVolo> q) : t(std::move(q)) {
    const int n = t->campioni();
    for (int g = 0; g < N_GRANDEZZE_TEL; ++g) {
        auto& s = v[static_cast<std::size_t>(g)];
        s.assign(static_cast<std::size_t>(n), NIENTE);
        for (int i = 0; i < n; ++i) {
            const auto w = GRANDEZZE[g].campo < 0 ? consumo_al_minuto(*t, i) : t->valore(static_cast<CampoTel>(GRANDEZZE[g].campo), i);
            if (w) s[static_cast<std::size_t>(i)] = *w;
            if (static_cast<Grandezza>(g) == Grandezza::incidenza && t->valore(CampoTel::vi, i).value_or(0.0) < INCIDENZA_DA_KMH) s[static_cast<std::size_t>(i)] = NIENTE;
            if (GRANDEZZE[g].campo >= 0 && t->taglio(static_cast<CampoTel>(GRANDEZZE[g].campo), i) != 0) tagliata[static_cast<std::size_t>(g)] = true;
        }
    }
    suolo.assign(static_cast<std::size_t>(n), NIENTE);
    for (int i = 0; i < n; ++i) suolo[static_cast<std::size_t>(i)] = di(Grandezza::quota)[static_cast<std::size_t>(i)] - di(Grandezza::sul_suolo)[static_cast<std::size_t>(i)];
}

TrattoTel tratto_tel(const std::vector<double>& v, int da, int a) {
    TrattoTel o;
    double somma = 0.0;
    int n = 0;
    for (int i = std::max(da, 0); i <= std::min(a, static_cast<int>(v.size()) - 1); ++i) {
        const double q = v[static_cast<std::size_t>(i)];
        if (!std::isfinite(q)) continue;
        o.minimo = o.minimo ? std::min(*o.minimo, q) : q, o.massimo = o.massimo ? std::max(*o.massimo, q) : q;
        somma += q, ++n;
    }
    if (n) o.media = somma / n;
    return o;
}

// --- lo stato ---

const char* FoglioTelemetria::nome(Foglio f) {
    static constexpr const char* NOMI[N_FOGLI] = {"VOLO", "ASSETTO", "MOTORI", "ESPOSIZIONE", "ROTTA"};
    return NOMI[static_cast<std::size_t>(f)];
}

const char* FoglioTelemetria::dal(Momento q) {
    static constexpr const char* NOMI[N_ALLINEA] = {"DAL DECOLLO", "DAL CONFINE", "DAL PRIMO SGANCIO", "DALLA PRIMA TRACCIA", "DAL RITORNO A TERRA"};
    return NOMI[static_cast<std::size_t>(q)];
}

std::string FoglioTelemetria::da_quando() const {
    if (!a_confronto()) return "DALL'INIZIO";
    if (allinea_ == Momento::decollo) {   // chi comincia già in volo non decolla: si dice che cosa si è allineato davvero
        const auto decolla = [](const SerieTel& s) { return std::any_of(s.t->eventi.begin(), s.t->eventi.end(), [](const TelemetriaVolo::Evento& e) { return e.tipo == EventoTel::decollo; }); };
        const int n = decolla(*a_) + decolla(*b_);
        if (n < 2) return n == 0 ? "DALL'INIZIO" : "DAL DECOLLO O INIZIO";
    }
    return dal(allinea_);
}

std::vector<Grandezza> FoglioTelemetria::grandezze() const {
    using G = Grandezza;
    switch (foglio_) {
        case Foglio::volo: return {G::quota, G::sul_suolo, G::vi, G::carico};
        case Foglio::assetto: return {G::incidenza, G::rollio, G::beccheggio, G::prua, G::vario, G::mach};
        case Foglio::motori: return {G::giri, G::pb, G::carburante, G::consumo};
        case Foglio::esposizione: return {G::tracce, G::illuminato, G::beryoza};
        case Foglio::rotta: return {G::quota, G::sul_suolo, G::vi, G::carburante};
    }
    return {};
}

std::uint32_t FoglioTelemetria::passo_di(const TelemetriaVolo& t, Momento q, bool* c_e) {
    static constexpr EventoTel CHE[N_ALLINEA] = {EventoTel::decollo, EventoTel::oltre, EventoTel::sgancio, EventoTel::visto, EventoTel::atterraggio};
    if (c_e) *c_e = true;
    for (const auto& e : t.eventi)
        if (e.tipo == CHE[static_cast<std::size_t>(q)]) return e.passo;
    // una sortita che comincia in volo non ha il decollo: vale il suo inizio
    if (c_e) *c_e = q == Momento::decollo;
    return 1;
}

bool FoglioTelemetria::si_allinea(Momento q) const {
    bool a = false, b = false;
    if (!a_confronto()) return false;
    passo_di(*a_->t, q, &a), passo_di(*b_->t, q, &b);
    return a && b;
}

void FoglioTelemetria::segna_sposta() {
    sposta_ = 0;
    if (!a_confronto()) return;
    // un numero intero di campioni: ogni campione della seconda sta sopra uno della prima, senza interpolare
    const double ea = (static_cast<double>(passo_di(*a_->t, allinea_)) - 1.0) / 60.0, eb = (static_cast<double>(passo_di(*b_->t, allinea_)) - 1.0) / 60.0;
    sposta_ = static_cast<int>(std::lround(eb - ea));
}

void FoglioTelemetria::imposta(std::shared_ptr<const TelemetriaVolo> a, std::shared_ptr<const TelemetriaVolo> b, bool da_capo) {
    const bool prima_c_era = a_confronto();
    if (!a || a->vuota()) {
        a_.reset(), b_.reset();
        return;
    }
    // la stessa sortita riletta dal file (il quaderno riaperto, il ritorno dal replay) resta dov'era
    da_capo |= !a_ || a_->t->chiave() != a->chiave();
    if (!a_ || a_->t != a) a_ = std::make_shared<SerieTel>(std::move(a));
    if (!b || b->vuota()) b_.reset();
    else if (!b_ || b_->t != b) b_ = std::make_shared<SerieTel>(std::move(b));
    if (a_confronto() && !si_allinea(allinea_)) allinea_ = Momento::decollo;
    segna_sposta();
    cima_ = 0;
    if (da_capo) cursore_ = 0;
    cursore_ = std::clamp(cursore_, primo(), ultimo());
    if (da_capo || prima_c_era != a_confronto()) tutto();
    else finestra(f_.da, f_.quanti);
}

void FoglioTelemetria::terreno(const Terreno* t, const Luoghi* l, const std::vector<std::array<double, 2>>* confine) {
    if (terreno_ == t && luoghi_ == l && confine_ == confine) return;
    aspetta();
    terreno_ = t, luoghi_ = l, confine_ = confine;
    carta_.reset();
}

void FoglioTelemetria::allinea(Momento q) {
    if (!si_allinea(q)) return;
    const bool intero = tutto_in_vista();
    allinea_ = q;
    segna_sposta();
    cursore_ = std::clamp(cursore_, primo(), ultimo());
    if (intero) tutto();
    else finestra(f_.da, f_.quanti);
}

void FoglioTelemetria::allinea_dopo() {
    for (int k = 1; k <= N_ALLINEA; ++k) {
        const auto q = static_cast<Momento>((static_cast<int>(allinea_) + k) % N_ALLINEA);
        if (si_allinea(q)) return allinea(q);
    }
}

int FoglioTelemetria::primo() const { return a_confronto() ? std::min(0, -sposta_) : 0; }
int FoglioTelemetria::ultimo() const {
    if (!a_) return 0;
    return a_confronto() ? std::max(a_->campioni() - 1, b_->campioni() - 1 - sposta_) : a_->campioni() - 1;
}

void FoglioTelemetria::finestra(int da, int quanti) { f_ = grafici::finestra(da, quanti, primo(), ultimo()); }

void FoglioTelemetria::cursore(int u) {
    cursore_ = std::clamp(u, primo(), ultimo());
    // vicino al bordo la strisciata scorre
    const int bordo = std::min(f_.quanti / 10, 60);
    if (cursore_ < f_.da + bordo) finestra(cursore_ - bordo, f_.quanti);
    else if (cursore_ > a() - bordo) finestra(cursore_ + bordo - f_.quanti + 1, f_.quanti);
}

void FoglioTelemetria::ingrandisci(int verso, int fermo) {
    if (!vuoto()) f_ = grafici::ingrandita(f_, primo(), ultimo(), verso, fermo);
}

void FoglioTelemetria::scorri(int campioni) { finestra(f_.da + campioni, f_.quanti); }

std::vector<FoglioTelemetria::Segno> FoglioTelemetria::segni() const {
    std::vector<Segno> o;
    const auto di = [&](const SerieTel& s, bool seconda) {
        for (const auto& e : s.t->eventi) {
            int peso = 1;
            switch (e.tipo) {
                case EventoTel::decollo: case EventoTel::atterraggio: case EventoTel::schianto: peso = 4; break;
                case EventoTel::oltre: case EventoTel::di_qua: peso = 3; break;
                case EventoTel::sgancio: peso = 2; break;
                case EventoTel::inizio: case EventoTel::fine: peso = 0; break;
                default: break;
            }
            o.push_back({s.t->campione_a(e.passo) - (seconda ? sposta_ : 0), fogli::maiuscole(evento_in_chiaro(e)), fogli::maiuscole(nome_evento(e.tipo)), seconda, peso});
        }
    };
    if (a_) di(*a_, false);
    if (b_) di(*b_, true);
    std::stable_sort(o.begin(), o.end(), [](const Segno& p, const Segno& q) { return p.u < q.u; });
    return o;
}

void FoglioTelemetria::evento(int verso) {
    const std::vector<Segno> v = segni();
    if (verso > 0) {
        for (const Segno& s : v)
            if (s.u > cursore_) return cursore(s.u);
    } else {
        for (auto s = v.rbegin(); s != v.rend(); ++s)
            if (s->u < cursore_) return cursore(s->u);
    }
}

std::optional<double> FoglioTelemetria::al_cursore(Grandezza g, bool seconda) const {
    const SerieTel* s = seconda ? b_.get() : a_.get();
    if (!s) return {};
    const int i = cursore_ + (seconda ? sposta_ : 0);
    if (i < 0 || i >= s->campioni()) return {};
    const double v = s->di(g)[static_cast<std::size_t>(i)];
    return std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
}

TrattoTel FoglioTelemetria::nel_tratto(Grandezza g, bool seconda) const {
    const SerieTel* s = seconda ? b_.get() : a_.get();
    if (!s) return {};
    const int k = seconda ? sposta_ : 0;
    return tratto_tel(s->di(g), f_.da + k, a() + k);
}

std::uint32_t FoglioTelemetria::passo_al_cursore() const {
    if (!a_) return 0;
    const std::uint32_t p = static_cast<std::uint32_t>(std::clamp(cursore_, 0, a_->campioni() - 1)) * 60u + 1u;
    return std::min(p, a_->t->passi);
}

double FoglioTelemetria::zero_del_tempo() const { return a_confronto() ? std::floor((static_cast<double>(passo_di(*a_->t, allinea_)) - 1.0) / 60.0 + 0.5) : 0.0; }

// --- il mouse ---

namespace {
Asse asse_di(int da, int a) { return {z::X_GRAFICO, z::W_GRAFICO, static_cast<double>(da), static_cast<double>(std::max(a, da + 1))}; }
}  // namespace

bool FoglioTelemetria::clic(int x, int y) {
    if (vuoto()) return false;
    if (dentro(z::TUTTO, x, y)) {
        const Asse t = asse_di(primo(), ultimo());
        cursore_ = std::clamp(static_cast<int>(std::lround(t.u_di(x))), primo(), ultimo());
        finestra(cursore_ - f_.quanti / 2, f_.quanti);
        return true;
    }
    const Asse asse = asse_di(f_.da, a());
    if (dentro(z::EVENTI, x, y)) {
        // il nome toccato, se c'è; se no il segno più vicino
        const Segno* meglio = nullptr;
        const std::vector<Segno> v = segni();
        for (const Segno& s : v)
            if (s.u >= f_.da && s.u <= a() && (!meglio || std::abs(asse.x_di(s.u) - x) < std::abs(asse.x_di(meglio->u) - x))) meglio = &s;
        for (const Scritto& s : scritti_)
            if (dentro(s.r, x, y)) return cursore_ = std::clamp(s.u, primo(), ultimo()), true;
        if (meglio) cursore_ = std::clamp(meglio->u, primo(), ultimo());
        return true;
    }
    if (foglio_ == Foglio::rotta && dentro(z::FASCE, x, y)) {
        // il punto della traccia più vicino
        if (!carta_) return true;
        double meglio = 1e18;
        int u = cursore_;
        for (int s = 0; s < (a_confronto() ? 2 : 1); ++s) {
            const TelemetriaVolo& t = *(s ? b_ : a_)->t;
            for (int i = 0; i < t.campioni(); ++i) {
                const auto px = t.valore(CampoTel::x, i), py = t.valore(CampoTel::y, i);
                if (!px || !py) continue;
                int sx, sy;
                carta_->vista.schermo(*px, *py, sx, sy);
                const double d = std::hypot(sx - x, sy - y);
                if (d < meglio) meglio = d, u = i - (s ? sposta_ : 0);
            }
        }
        cursore(u);
        return true;
    }
    if (x >= z::X_GRAFICO - 4 && x < z::X_GRAFICO + z::W_GRAFICO + 4 && y >= z::FASCE.y && y < z::TEMPI.y + z::TEMPI.h) {
        cursore_ = std::clamp(static_cast<int>(std::lround(asse.u_di(x))), f_.da, a());
        return true;
    }
    return false;
}

bool FoglioTelemetria::rotella(int x, int y, int verso) {
    if (vuoto() || !dentro(z::STRISCIATA, x, y)) return false;
    if (dentro(z::TUTTO, x, y) || dentro(z::TEMPI, x, y)) scorri(-verso * std::max(f_.quanti / 8, 1));
    else ingrandisci(verso, foglio_ == Foglio::rotta ? cursore_ : static_cast<int>(std::lround(asse_di(f_.da, a()).u_di(x))));
    return true;
}

// --- la carta ---

void FoglioTelemetria::aspetta() {
    if (stesura_.valid()) carta_ = stesura_.get();
}

bool FoglioTelemetria::pronta() {
    if (!stesura_.valid() || stesura_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    carta_ = stesura_.get();
    return true;
}

void FoglioTelemetria::stendi_carta() {
    if (!terreno_ || !luoghi_ || stesura_.valid()) return;
    // il riquadro di quel che si vede: il tratto delle due tracce, con un po' d'aria attorno
    double xa = 1e18, ya = 1e18, xb = -1e18, yb = -1e18;
    for (int s = 0; s < (a_confronto() ? 2 : 1); ++s) {
        const TelemetriaVolo& t = *(s ? b_ : a_)->t;
        const int k = s ? sposta_ : 0;
        for (int i = std::max(f_.da + k, 0); i <= std::min(a() + k, t.campioni() - 1); ++i) {
            const auto x = t.valore(CampoTel::x, i), y = t.valore(CampoTel::y, i);
            if (x && y) xa = std::min(xa, *x), xb = std::max(xb, *x), ya = std::min(ya, *y), yb = std::max(yb, *y);
        }
    }
    if (xa > xb) return;
    VistaCarta v(terreno_->ovest(), terreno_->sud(), terreno_->est(), terreno_->nord(), z::FASCE);
    const double ax = std::max((xb - xa) * 0.06, 800.0), ay = std::max((yb - ya) * 0.08, 800.0);
    if (yb - ya + 2.0 * ay > v.scala() * z::FASCE.h) {
        // la carta larga taglierebbe un volo che attraversa il teatro da nord a sud: allora il teatro intero, più stretto, in mezzo alla strisciata
        const int w = std::min(static_cast<int>((terreno_->est() - terreno_->ovest()) / (terreno_->nord() - terreno_->sud()) * z::FASCE.h) / 4 * 4, z::FASCE.w);
        v = VistaCarta(terreno_->ovest(), terreno_->sud(), terreno_->est(), terreno_->nord(), {z::FASCE.x + (z::FASCE.w - w) / 8 * 4, z::FASCE.y, w, z::FASCE.h});
    }
    v.adatta(xa - ax, ya - ay, xb + ax, yb + ay);
    if (carta_ && carta_->vista.scala() == v.scala()) {
        // finché il tratto sta nella carta che c'è, la carta sta ferma
        int x0, y0, x1, y1;
        carta_->vista.schermo(xa, yb, x0, y0), carta_->vista.schermo(xb, ya, x1, y1);
        const Rettangolo& r = carta_->vista.area();
        if (x0 >= r.x + 6 && y0 >= r.y + 6 && x1 < r.x + r.w - 6 && y1 < r.y + r.h - 6) return;
        if (carta_->vista.cx() == v.cx() && carta_->vista.cy() == v.cy()) return;
    }
    const auto stendi = [v, ter = terreno_, luoghi = luoghi_] {
        const FoglioCarta::Tinte tinte{tinta::FOGLIO + 14, tinta::FOGLIO + 12, tinta::FOGLIO + 11, tinta::T_PRATO, tinta::T_PRATO_OMBRA, tinta::T_BOSCO, tinta::T_BOSCO_SCURO, tinta::T_BOSCO_BORDO,
                                       tinta::T_ACQUA, tinta::T_ACQUA_LINEA, tinta::T_CITTA, tinta::T_CITTA_SCURA, tinta::T_INDUSTRIA, tinta::S_GRIGIO, tinta::T_ROCCIA, tinta::T_CURVE, tinta::T_CURVE_FORTI, tinta::S_NERO};
        const double s = v.scala();
        auto c = std::make_shared<Carta>();
        c->vista = v;
        c->foglio.prepara(v, *ter, *luoghi, tinte, true, true, s > 500.0 ? 500.0 : s > 250.0 ? 200.0 : s > 120.0 ? 100.0 : s > 50.0 ? 40.0 : 20.0);   // come la carta di lavoro
        return c;
    };
    if (subito_) carta_ = stendi();
    else stesura_ = std::async(std::launch::async, stendi);
}

// --- il disegno ---

void FoglioTelemetria::disegna(Tela& t, const Caratteri& f) {
    if (vuoto()) return;
    const Rettangolo& r = z::STRISCIATA;
    fogli::foglio(t, r, 14.2, fogli::Carta::millimetrata, 121, true);
    // i fori del trascinamento, come sulla carta di un registratore, e la piega sopra la cucitura del quaderno
    for (int x = r.x + 8; x < r.x + r.w - 4; x += 12)
        for (const int y : {r.y + 1, r.y + r.h - 3}) t.rettangolo_pieno(x, y, 3, 2, tinta8(tinta::FOGLIO + 6)), t.linea_orizzontale(x, x + 2, y + 1, tinta8(tinta::FOGLIO + 8));
    fogli::piega_verticale(t, r, 480);
    const Asse asse = asse_di(f_.da, a());
    testate_.clear();
    // il fondo dietro ai nomi, ai tempi e alla legenda: la millimetrata vi si spegne, se no le lettere piccole non si leggono
    for (const Rettangolo& q : {Rettangolo{r.x + 6, z::EVENTI.y, r.w - 12, 20}, Rettangolo{r.x + 6, z::TEMPI.y, r.w - 12, 16}, z::LEGENDA}) t.rettangolo_pieno(q.x, q.y, q.w, q.h, tinta8(tinta::FOGLIO + 14));
    if (foglio_ == Foglio::rotta) disegna_rotta(t, f);
    else if (foglio_ == Foglio::esposizione) disegna_esposizione(t, f, asse);
    else disegna_fasce(t, f, asse);
    disegna_eventi(t, f, asse);
    const double zero = zero_del_tempo();
    t.linea_orizzontale(asse.x, asse.x + asse.w - 1, z::TEMPI.y, tinta8(tinta::S_NERO));
    grafici::tempi(t, f.b7, asse, z::TEMPI.y, zero, grafici::passo_del_tempo(asse, f.b7, zero), tinta8(tinta::S_NERO));
    f.b7.disegna(t, 36, z::TEMPI.y + 6, "MIN:S", tinta8(tinta::S_GRIGIO));
    if (foglio_ != Foglio::rotta) grafici::cursore(t, asse.x_di(cursore_), z::EVENTI.y + 20, z::TEMPI.y - 1, tinta8(tinta::S_NERO));
    for (const Testata& q : testate_) {
        const int w = f.b7.misura(q.testo), x = q.a_destra ? q.x - w : q.x;
        t.rettangolo_pieno(x - 2, q.y - 1, w + 4, 9, tinta8(tinta::FOGLIO + 14));
        f.b7.disegna(t, x, q.y, q.testo, tinta8(q.colore));
    }
    // l'indice sul bordo dell'asse
    for (int k = 0; k < 4; ++k) t.linea_orizzontale(asse.x_di(cursore_) - 3 + k, asse.x_di(cursore_) + 3 - k, z::TEMPI.y - k, tinta8(tinta::S_NERO));
    disegna_tutto_il_volo(t, asse_di(primo(), ultimo()));
    // la legenda
    int x = z::LEGENDA.x;
    const int y = z::LEGENDA.y + 5;
    const auto campione = [&](int colore, bool tratteggio, const std::string& testo) {
        for (int k = 0; k < 24; ++k)
            if (!tratteggio || (k & 7) < 5) t.pixel(x + k, y + 3, tinta8(colore)), t.pixel(x + k, y + 4, tinta8(colore));
        x = f.b7.disegna(t, x + 30, y, testo, tinta8(tinta::S_NERO)) + 14;
    };
    if (a_confronto()) campione(ROSSA, false, "1, A TRATTO PIENO"), campione(BLU, true, "2, TRATTEGGIATA");
    if (foglio_ != Foglio::esposizione) f.b7.disegna(t, z::LEGENDA.x + z::LEGENDA.w - 4, y, "UN CAMPIONE AL SECONDO", tinta8(tinta::S_GRIGIO), Allinea::destra);
    if (!a_confronto()) f.b7.disegna(t, x, y, tutto_in_vista() ? "TUTTA LA SORTITA" : "SOTTO, IN CHIARO, IL TRATTO CHE SI VEDE", tinta8(tinta::S_GRIGIO));
    disegna_numeri(t, f);
}

void FoglioTelemetria::disegna_eventi(Tela& t, const Caratteri& f, const Asse& a) {
    scritti_.clear();
    std::vector<Segno> v = segni();
    std::erase_if(v, [&](const Segno& s) { return s.u < f_.da || s.u > this->a(); });
    if (foglio_ != Foglio::rotta)
        for (const Segno& s : v) {
            if (s.peso == 0) continue;
            for (int y = z::FASCE.y; y < z::TEMPI.y; y += s.seconda ? 5 : 4) t.linea_verticale(a.x_di(s.u), y, y + (s.seconda ? 0 : 1), tinta8((s.seconda ? BLU : ROSSA) + 2));
        }
    // i nomi: prima i più importanti, per esteso o corti; quelli che non ci stanno hanno il segno, e il nome a destra quando ci passa il cursore
    std::vector<const Segno*> ordine;
    for (const Segno& s : v)
        if (s.peso > 0) ordine.push_back(&s);
    std::stable_sort(ordine.begin(), ordine.end(), [](const Segno* p, const Segno* q) { return p->peso > q->peso; });
    NomiSullaCarta posti;
    for (const Segno* s : ordine) {
        const int x = a.x_di(s->u);
        t.linea_verticale(x, z::EVENTI.y + 17, z::EVENTI.y + 19, tinta8(s->seconda ? BLU : ROSSA));
        bool fatto = false;
        for (const std::string* testo : {&s->testo, &s->corto}) {
            const int w = f.b7.misura(*testo), xt = std::clamp(x - w / 2, a.x, a.x + a.w - w);
            if (w > 200) continue;
            for (int riga = 0; riga < 2 && !fatto; ++riga) {
                if (a_confronto() && riga != (s->seconda ? 1 : 0)) continue;
                const int y = z::EVENTI.y + riga * 9;
                if (!posti.libero(xt - 4, y, w + 8, 8)) continue;
                f.b7.disegna(t, xt, y, *testo, tinta8(s->seconda ? BLU : ROSSA));
                scritti_.push_back({{xt - 2, y - 1, w + 4, 9}, s->u});
                fatto = true;
            }
            if (fatto) break;
        }
    }
}

void FoglioTelemetria::disegna_fasce(Tela& t, const Caratteri& f, const Asse& a) {
    const std::vector<Grandezza> g = grandezze();
    const bool strisce = foglio_ == Foglio::volo;
    const int alto_strisce = strisce ? 60 : 0, n = static_cast<int>(g.size()), base = (z::FASCE.h - alto_strisce) / n / 4 * 4, avanzo = (z::FASCE.h - alto_strisce - base * n) / 4;
    int y = z::FASCE.y;
    for (int k = 0; k < n; ++k) {
        // quello che avanza va ai primi, quattro punti per uno
        const int posto = base + (k < avanzo ? 4 : 0);
        disegna_fascia(t, f, a, g[static_cast<std::size_t>(k)], y, posto), y += posto;
    }
    if (strisce) disegna_strisce(t, f, a, y);
}

void FoglioTelemetria::disegna_fascia(Tela& t, const Caratteri& f, const Asse& a, Grandezza q, int y, int posto) {
    const GrandezzaTel& d = dati_grandezza(q);
    const double zero = zero_del_tempo();
    const Rettangolo r{z::X_GRAFICO, y + z::TESTA_FASCIA, z::W_GRAFICO, posto - z::TESTA_FASCIA - z::STACCO};
    t.rettangolo_pieno(z::STRISCIATA.x + 6, y, z::STRISCIATA.w - 12, posto, tinta8(tinta::FOGLIO + 14));
    grafici::Estremi e = grafici::estremi(a_->di(q), a.u0, a.u1);
    if (q == Grandezza::quota) e.unisci(grafici::estremi(a_->suolo, a.u0, a.u1));
    if (b_) {
        e.unisci(grafici::estremi(b_->di(q), a.u0, a.u1, sposta_));
        if (q == Grandezza::quota) e.unisci(grafici::estremi(b_->suolo, a.u0, a.u1, sposta_));
    }
    const Scala s = scala_di(q, e, r.h);
    grafici::riquadro(t, f.b7, r, a, s, d.decimali, zero, grafici::passo_del_tempo(a, f.b7, zero));
    if (q == Grandezza::quota) {
        grafici::suolo(t, r, a, s, a_->suolo);
        // il suolo dell'altra solo di profilo: due terreni pieni non si leggerebbero
        if (b_) grafici::curva(t, r, a, s, {&b_->suolo, sposta_, tinta8(BLU + 2), true, 0.0});
    }
    if (q == Grandezza::sul_suolo || q == Grandezza::pb || q == Grandezza::consumo) grafici::fascia(t, r, a, s, a_->di(q), 0, 0.0, tinta8(ROSSA + 3));
    if (b_) grafici::curva(t, r, a, s, {&b_->di(q), sposta_, tinta8(BLU), true, d.giro});
    grafici::curva(t, r, a, s, {&a_->di(q), 0, tinta8(ROSSA), false, d.giro});
    for (const bool seconda : {true, false})
        if (const auto v = al_cursore(q, seconda)) grafici::punto_al_cursore(t, r, a.x_di(cursore_), s.y_di(r, *v), tinta8(seconda ? BLU : ROSSA));
    std::string testa = IN_TESTA[static_cast<std::size_t>(q)];
    if (a_->tagliata[static_cast<std::size_t>(q)] || (b_ && b_->tagliata[static_cast<std::size_t>(q)])) testa += " · TAGLIATA AL FONDO SCALA";
    testate_.push_back({r.x + 4, r.y - 9, testa, tinta::S_NERO});   // staccata dal cursore, quando è all'inizio
}

void FoglioTelemetria::disegna_strisce(Tela& t, const Caratteri& f, const Asse& a, int y) {
    static constexpr struct { Grandezza g; const char* nome; } CHE[3] = {{Grandezza::tracce, "IN TRACCIA A UN RADAR"}, {Grandezza::illuminato, "ILLUMINATO DA UN RADAR DI TIRO"}, {Grandezza::beryoza, "LA BERYOZA SENTE UN RADAR"}};
    t.rettangolo_pieno(z::STRISCIATA.x + 6, y, z::STRISCIATA.w - 12, z::TEMPI.y - y, tinta8(tinta::FOGLIO + 14));
    for (int k = 0; k < 3; ++k) {
        const Rettangolo r{z::X_GRAFICO, y + k * 20 + 10, z::W_GRAFICO, 8};
        testate_.push_back({r.x + 4, r.y - 9, CHE[k].nome, tinta::S_NERO});
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 15));
        t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 7));
        for (int s = 0; s < (b_ ? 2 : 1); ++s) {
            const std::vector<double>& v = (s ? b_ : a_)->di(CHE[k].g);
            const Rettangolo q = b_ ? Rettangolo{r.x + 1, r.y + 1 + s * 3, r.w - 2, 3} : Rettangolo{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
            grafici::striscia(t, q, a, static_cast<int>(v.size()), s ? sposta_ : 0, [&](int i) { return v[static_cast<std::size_t>(i)] > 0.0; }, tinta8(s ? BLU : ROSSA), s == 1);
        }
        if (b_) f.b7.disegna(t, r.x - 4, r.y, "1/2", tinta8(tinta::S_GRIGIO), Allinea::destra);
    }
}

void FoglioTelemetria::disegna_esposizione(Tela& t, const Caratteri& f, const Asse& a) {
    const Rettangolo& r = z::FASCE;
    t.rettangolo_pieno(z::STRISCIATA.x + 6, r.y, z::STRISCIATA.w - 12, r.h, tinta8(tinta::FOGLIO + 14));
    // i radar delle due, dal più a lungo
    struct Riga {
        std::string nome;
        const TelemetriaVolo::RadarTel* q[2] = {nullptr, nullptr};
        double s[2] = {0.0, 0.0};
    };
    std::vector<Riga> righe;
    for (int s = 0; s < (b_ ? 2 : 1); ++s) {
        const TelemetriaVolo& tel = *(s ? b_ : a_)->t;
        for (const auto& radar : tel.radar) {
            auto p = std::find_if(righe.begin(), righe.end(), [&](const Riga& q) { return q.nome == radar.nome && !q.q[s]; });
            if (p == righe.end()) righe.push_back({radar.nome, {}, {}}), p = righe.end() - 1;
            p->q[s] = &radar, p->s[s] = tel.secondi_di(radar.traccia);
        }
    }
    std::stable_sort(righe.begin(), righe.end(), [](const Riga& p, const Riga& q) { return std::max(p.s[0], p.s[1]) > std::max(q.s[0], q.s[1]); });
    const int n = static_cast<int>(righe.size());
    radar_ = radar_visti_ = 0;
    // dove i radar sono pochi, sotto ci sta il perché: quanto si era bassi, e che cosa sentiva la Beryoza
    const auto sotto_i_radar = [&](int y) {
        const int resta = r.y + r.h - y, quanti = resta >= 144 ? 2 : resta >= 72 ? 1 : 0;
        if (!quanti) return;
        const int posto = std::min(resta / quanti / 4 * 4, 124);
        y = r.y + r.h - quanti * posto;
        for (const Grandezza q : {Grandezza::sul_suolo, Grandezza::beryoza})
            if (y + posto <= r.y + r.h) disegna_fascia(t, f, a, q, y, posto), y += posto;
    };
    if (n == 0) {
        f.a14.disegna(t, r.x + r.w / 2, r.y + 32, b_ ? "NESSUN RADAR HA TENUTO IN TRACCIA NESSUNA DELLE DUE" : "NESSUN RADAR TI HA TENUTO IN TRACCIA", tinta8(tinta::S_NERO), Allinea::centro);
        sotto_i_radar(r.y + 76);
        return;
    }
    testate_.push_back({r.x + 4, r.y + 2, "UN RADAR PER RIGA, DA QUANDO A QUANDO · IL FILO SOPRA: TIENE IL TIRO", tinta::S_NERO});
    testate_.push_back({r.x + r.w - 2, r.y + 2, b_ ? "IN TRACCIA IN TUTTO: 1 · 2" : "IN TRACCIA IN TUTTO", tinta::S_GRIGIO, true});
    const int y0 = r.y + 14, alto = r.h - 14, passo = std::clamp(alto / n / 2 * 2, 20, 32), entrano = alto / passo;
    radar_ = n, radar_visti_ = entrano;
    cima_ = std::clamp(cima_, 0, std::max(n - entrano, 0));
    const double zero = zero_del_tempo();
    const int tacca = grafici::passo_del_tempo(a, f.b7, zero);
    for (int k = 0; k < std::min(entrano, n); ++k) {
        const Riga& q = righe[static_cast<std::size_t>(k + cima_)];
        const int y = y0 + k * passo;
        const Rettangolo s{r.x, y + 9, r.w, passo - 12};
        const auto totale = [&](int c) { return q.q[c] ? grafici::tempo_a_parole(q.s[c]) : std::string("—"); };
        const std::string in_tutto = b_ ? totale(0) + " · " + totale(1) : totale(0);
        testate_.push_back({r.x + r.w - 2, y, in_tutto, tinta::S_NERO, true});
        testate_.push_back({r.x + 4, y, fogli::entro(f.b7, fogli::maiuscole(q.nome), r.w - f.b7.misura(in_tutto) - 16), tinta::S_NERO});
        t.rettangolo_pieno(s.x, s.y, s.w, s.h, tinta8(tinta::FOGLIO + 15));
        for (double u = zero + std::ceil((a.u0 - zero) / tacca) * tacca; u <= a.u1 + 1e-9; u += tacca) t.linea_verticale(a.x_di(u), s.y, s.y + s.h - 1, tinta8(tinta::FOGLIO + 10));
        t.cornice(s.x, s.y, s.w, s.h, tinta8(tinta::FOGLIO + 7));
        for (int c = 0; c < 2; ++c) {
            if (!q.q[c]) continue;
            const int h = (s.h - 2) / (b_ ? 2 : 1);
            const Rettangolo corsia{s.x + 1, s.y + 1 + c * h, s.w - 2, h};
            const double via = c ? sposta_ : 0.0;
            // i tratti sono in passi: il campione u è al passo 60·u + 1
            for (const auto& x : q.q[c]->traccia) grafici::tratto_striscia(t, corsia, a, (x.da - 1.0) / 60.0 - via, x.a / 60.0 - via, tinta8(c ? BLU : ROSSA), c == 1);
            for (const auto& x : q.q[c]->tiro) grafici::tratto_striscia(t, {corsia.x, corsia.y, corsia.w, 1}, a, (x.da - 1.0) / 60.0 - via, x.a / 60.0 - via, tinta8(tinta::S_NERO), false);
        }
    }
    sotto_i_radar(y0 + n * passo + 2);
    if (n > entrano) f.b7.disegna(t, r.x - 4, y0, std::to_string(cima_ + 1) + "-" + std::to_string(std::min(cima_ + entrano, n)), tinta8(tinta::S_GRIGIO), Allinea::destra), f.b7.disegna(t, r.x - 4, y0 + 10, "DI " + std::to_string(n), tinta8(tinta::S_GRIGIO), Allinea::destra);
}

void FoglioTelemetria::disegna_rotta(Tela& t, const Caratteri& f) {
    stendi_carta();
    const Rettangolo r = carta_ ? carta_->vista.area() : z::FASCE;
    if (!carta_) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 14));
        t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::S_NERO));
        f.b10.disegna(t, r.x + r.w / 2, r.y + r.h / 2 - 5, terreno_ ? "SI STENDE LA CARTA..." : "LA CARTA QUI NON C'È", tinta8(tinta::S_GRIGIO), Allinea::centro);
        return;
    }
    const VistaCarta& v = carta_->vista;
    const double scala = v.scala();
    carta_->foglio.disegna(t, v);
    const Rettangolo prima = t.ritaglio();
    t.imposta_ritaglio(r);
    const auto alone = tinta8(tinta::FOGLIO + 14);
    NomiSullaCarta nomi;
    // il posto della scala e della rosa
    nomi.libero(r.x, r.y + r.h - 22, 150, 22);
    if (confine_) {
        // il confine interno: tratto lungo e punto
        int cammino = 0;
        for (std::size_t i = 1; i < confine_->size(); ++i) {
            int ax, ay, bx, by;
            v.schermo((*confine_)[i - 1][0], (*confine_)[i - 1][1], ax, ay), v.schermo((*confine_)[i][0], (*confine_)[i][1], bx, by);
            const int n = std::max({std::abs(bx - ax), std::abs(by - ay), 1});
            for (int k = 0; k < n; ++k, ++cammino) {
                const int m = cammino % 14, x = ax + (bx - ax) * k / n, y = ay + (by - ay) * k / n;
                if (m < 8 || m == 11) t.pixel(x, y, tinta8(tinta::S_NERO)), t.pixel(x + 1, y, tinta8(tinta::S_NERO));
            }
        }
    }
    // le tracce: fuori dal tratto che si guarda sottili e chiare, dentro grosse; la seconda a tratti
    std::vector<std::array<int, 2>> percorso;
    for (const int s : {1, 0}) {
        if (s == 1 && !b_) continue;
        const TelemetriaVolo& tel = *(s ? b_ : a_)->t;
        const int via = s ? sposta_ : 0, colore = s ? BLU : ROSSA;
        int px = 0, py = 0, cammino = 0;
        bool c_e = false;
        for (int i = 0; i < tel.campioni(); ++i) {
            const auto x = tel.valore(CampoTel::x, i), y = tel.valore(CampoTel::y, i);
            if (!x || !y) {
                c_e = false;
                continue;
            }
            int sx, sy;
            v.schermo(*x, *y, sx, sy);
            if (c_e) {
                const bool visto = i - via > f_.da && i - via <= a();
                const int n = std::max({std::abs(sx - px), std::abs(sy - py), 1});
                for (int k = 0; k < n; ++k, ++cammino) {
                    const int qx = px + (sx - px) * k / n, qy = py + (sy - py) * k / n;
                    if ((cammino & 1) == 0) percorso.push_back({qx, qy});
                    if (s == 1 && (cammino & 7) >= 5) continue;
                    if (visto) t.rettangolo_pieno(qx, qy, 2, 2, tinta8(colore));
                    else if ((cammino & 1) == 0) t.pixel(qx, qy, tinta8(colore + 1));
                }
                if (sx == px && sy == py && visto) t.rettangolo_pieno(sx, sy, 2, 2, tinta8(colore));
            }
            px = sx, py = sy, c_e = true;
        }
    }
    // i segni degli eventi, e poi le tracce, tengono il loro posto: un nome non ci va sopra
    std::vector<Segno> eventi = segni();
    std::erase_if(eventi, [](const Segno& e) { return e.peso == 0; });
    std::stable_sort(eventi.begin(), eventi.end(), [](const Segno& p, const Segno& q) { return p.peso > q.peso; });
    const auto dove = [&](const Segno& e, int& sx, int& sy) {
        const TelemetriaVolo& tel = *(e.seconda ? b_ : a_)->t;
        const int i = e.u + (e.seconda ? sposta_ : 0);
        const auto x = tel.valore(CampoTel::x, i), y = tel.valore(CampoTel::y, i);
        if (!x || !y) return false;
        v.schermo(*x, *y, sx, sy);
        return v.contiene(sx, sy);
    };
    for (const Segno& e : eventi)
        if (int sx, sy; dove(e, sx, sy)) nomi.libero(sx - 3, sy - 3, 7, 7);
    for (const auto& p : percorso) nomi.libero(p[0], p[1], 1, 1);
    // gli eventi, dov'erano: un segno, e il nome se ci sta. Lo stesso nome a due passi non si ripete
    std::vector<std::pair<const std::string*, std::array<int, 2>>> scritti;
    for (const Segno& e : eventi) {
        int sx, sy;
        if (!dove(e, sx, sy)) continue;
        // la prima un quadretto, la seconda un rombo: si distinguono anche senza colore
        if (e.seconda)
            for (int k = -4; k <= 4; ++k) {
                const int l = 4 - std::abs(k);
                t.linea_orizzontale(sx - l, sx + l, sy + k, tinta8(tinta::FOGLIO + 15)), t.pixel(sx - l, sy + k, tinta8(BLU)), t.pixel(sx + l, sy + k, tinta8(BLU));
            }
        else t.rettangolo_pieno(sx - 2, sy - 2, 5, 5, tinta8(tinta::FOGLIO + 15)), t.cornice(sx - 3, sy - 3, 7, 7, tinta8(ROSSA));
        const int w = f.b7.misura(e.corto);
        if (std::any_of(scritti.begin(), scritti.end(), [&](const auto& q) { return *q.first == e.corto && std::hypot(q.second[0] - sx, q.second[1] - sy) < 40.0; })) continue;
        for (const auto& q : {std::array<int, 2>{sx + 7, sy - 4}, {sx - 7 - w, sy - 4}, {sx + 7, sy + 5}, {sx + 7, sy - 13}, {sx - 7 - w, sy - 13}, {sx - 7 - w, sy + 5}, {sx - w / 2, sy - 14}, {sx - w / 2, sy + 7}}) {
            if (q[0] < r.x + 3 || q[1] < r.y + 3 || q[0] + w > r.x + r.w - 3 || q[1] + 8 > r.y + r.h - 3 || !nomi.libero(q[0] - 2, q[1] - 2, w + 4, 11)) continue;
            scrivi_con_alone(t, f.b7, q[0], q[1], e.corto, tinta8(e.seconda ? BLU : ROSSA), alone);
            scritti.push_back({&e.corto, {sx, sy}});
            break;
        }
    }
    // i minuti: una tacca per traverso, e il numero dove ci sta
    const double zero = zero_del_tempo();
    for (int s = 0; s < (b_ ? 2 : 1); ++s) {
        const TelemetriaVolo& tel = *(s ? b_ : a_)->t;
        const int via = s ? sposta_ : 0, colore = s ? BLU : ROSSA;
        const double tutto = (a() - f_.da + 1) / 60.0;
        const int ogni = tutto > 90 ? 600 : tutto > 40 ? 300 : tutto > 15 ? 120 : 60;
        for (int u = static_cast<int>(zero + std::ceil((f_.da - zero) / ogni) * ogni); u <= a(); u += ogni) {
            const int i = u + via;
            const auto x = tel.valore(CampoTel::x, i), y = tel.valore(CampoTel::y, i), x1 = tel.valore(CampoTel::x, i + 1), y1 = tel.valore(CampoTel::y, i + 1);
            if (!x || !y) continue;
            int sx, sy;
            v.schermo(*x, *y, sx, sy);
            double dx = x1 && y1 ? *x1 - *x : 0.0, dy = x1 && y1 ? *y1 - *y : 1.0;
            const double l = std::max(std::hypot(dx, dy), 1e-6);
            dx /= l, dy /= l;
            const int tx = static_cast<int>(std::lround(dy * 4.0)), ty = static_cast<int>(std::lround(dx * 4.0));
            t.linea(sx - tx, sy - ty, sx + tx, sy + ty, tinta8(tinta::S_NERO));
            const std::string testo = std::to_string(static_cast<int>(std::lround((u - zero) / 60.0))) + "'";
            const int w = f.b7.misura(testo);
            for (const int verso : {1, -1}) {
                const int nx = sx + verso * static_cast<int>(std::lround(dy * 12.0)) - w / 2, ny = sy + verso * static_cast<int>(std::lround(dx * 10.0)) - 3;
                if (nx < r.x + 3 || ny < r.y + 3 || nx + w > r.x + r.w - 3 || ny + 8 > r.y + r.h - 3 || !nomi.libero(nx - 2, ny - 2, w + 4, 11)) continue;
                scrivi_con_alone(t, f.b7, nx, ny, testo, tinta8(colore), alone);
                break;
            }
        }
    }
    // le città e gli aeroporti, dove resta posto
    std::vector<const Luogo*> visti;
    for (const Luogo& l : luoghi_->tutti()) {
        int px, py;
        if (l.tipo != Luogo::Tipo::citta && l.tipo != Luogo::Tipo::aeroporto) continue;
        if (!Luoghi::si_vede(l, scala)) continue;
        v.schermo(l.x, l.y, px, py);
        if (v.contiene(px, py)) visti.push_back(&l);
    }
    std::stable_sort(visti.begin(), visti.end(), [](const Luogo* p, const Luogo* q) { return p->rango < q->rango; });
    for (const Luogo* l : visti) {
        int px, py;
        v.schermo(l->x, l->y, px, py);
        const int w = f.b7.misura(l->nome);
        for (const auto& q : {std::array<int, 2>{px + 7, py - 4}, {px - 7 - w, py - 4}, {px - w / 2, py - 14}, {px - w / 2, py + 7}})
            if (q[0] > r.x + 2 && q[1] > r.y + 2 && q[0] + w < r.x + r.w - 2 && q[1] + 9 < r.y + r.h - 2 && nomi.libero(q[0] - 2, q[1] - 2, w + 4, 12)) {
                disegna_simbolo(t, *l, px, py, tinta8(tinta::S_NERO), alone);
                scrivi_con_alone(t, f.b7, q[0], q[1], l->nome, tinta8(tinta::S_NERO), alone);
                break;
            }
    }
    // dov'è al cursore: la freccia nella direzione della prua
    for (const int s : {1, 0}) {
        if (s == 1 && !b_) continue;
        const TelemetriaVolo& tel = *(s ? b_ : a_)->t;
        const int i = cursore_ + (s ? sposta_ : 0);
        const auto x = tel.valore(CampoTel::x, i), y = tel.valore(CampoTel::y, i), prua = tel.valore(CampoTel::prua, i);
        if (!x || !y) continue;
        int sx, sy;
        v.schermo(*x, *y, sx, sy);
        const double g = prua.value_or(0.0) * 3.14159265358979323846 / 180.0;
        const auto punto = [&](double avanti, double lato) { return std::array<int, 2>{sx + static_cast<int>(std::lround(std::sin(g) * avanti + std::cos(g) * lato)), sy - static_cast<int>(std::lround(std::cos(g) * avanti - std::sin(g) * lato))}; };
        const std::array<std::array<int, 2>, 4> sagoma{punto(10, 0), punto(-7, 6), punto(-3, 0), punto(-7, -6)};
        // piena, riga per riga, e col contorno
        for (int yy = sy - 12; yy <= sy + 12; ++yy) {
            int da = 1 << 20, fino = -(1 << 20);
            std::vector<double> tagli;
            for (std::size_t k = 0; k < 4; ++k) {
                const auto& p = sagoma[k];
                const auto& q = sagoma[(k + 1) % 4];
                if ((p[1] <= yy) != (q[1] <= yy)) tagli.push_back(p[0] + static_cast<double>(yy - p[1]) * (q[0] - p[0]) / (q[1] - p[1]));
            }
            std::sort(tagli.begin(), tagli.end());
            for (std::size_t k = 0; k + 1 < tagli.size(); k += 2) {
                da = static_cast<int>(std::ceil(tagli[k])), fino = static_cast<int>(std::floor(tagli[k + 1]));
                for (int xx = da; xx <= fino; ++xx) t.pixel(xx, yy, tinta8(s ? BLU + 1 : ROSSA + 1));
            }
        }
        for (std::size_t k = 0; k < 4; ++k) t.linea(sagoma[k][0], sagoma[k][1], sagoma[(k + 1) % 4][0], sagoma[(k + 1) % 4][1], tinta8(tinta::S_NERO));
    }
    // la scala
    const double km = scala > 400.0 ? 50.0 : scala > 120.0 ? 20.0 : scala > 50.0 ? 10.0 : scala > 20.0 ? 5.0 : 2.0;
    const int l = static_cast<int>(km * 1000.0 / scala), xs = r.x + 8, ys = r.y + r.h - 8;
    t.rettangolo_pieno(xs - 3, ys - 13, l + 7, 17, tinta8(tinta::FOGLIO + 14));
    t.linea_orizzontale(xs, xs + l, ys, tinta8(tinta::S_NERO)), t.linea_verticale(xs, ys - 3, ys, tinta8(tinta::S_NERO)), t.linea_verticale(xs + l, ys - 3, ys, tinta8(tinta::S_NERO));
    f.b7.disegna(t, xs + l / 2 + 1, ys - 10, std::to_string(static_cast<int>(km)) + " KM", tinta8(tinta::S_NERO), Allinea::centro);
    t.imposta_ritaglio(prima);
    t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::S_NERO));
}

void FoglioTelemetria::disegna_tutto_il_volo(Tela& t, const Asse& a) {
    const Rettangolo& r = z::TUTTO;
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 12));
    const Asse stretto{a.x + 1, a.w - 2, a.u0, a.u1};
    const int x0 = std::clamp(stretto.x_di(f_.da), r.x + 1, r.x + r.w - 2), x1 = std::clamp(stretto.x_di(this->a()), x0, r.x + r.w - 2);
    t.rettangolo_pieno(x0, r.y + 1, x1 - x0 + 1, r.h - 2, tinta8(tinta::FOGLIO + 15));
    const Rettangolo q{r.x + 1, r.y + 2, r.w - 2, r.h - 4};
    grafici::Estremi e = grafici::estremi(a_->di(Grandezza::quota), a.u0, a.u1);
    e.unisci(grafici::estremi(a_->suolo, a.u0, a.u1));
    if (b_) e.unisci(grafici::estremi(b_->di(Grandezza::quota), a.u0, a.u1, sposta_));
    if (e.vuoti) e = {0.0, 100.0, false};
    const Scala s{e.lo, std::max(e.hi, e.lo + 100.0), 100.0};
    grafici::suolo(t, q, stretto, s, a_->suolo);
    if (b_) grafici::curva(t, q, stretto, s, {&b_->di(Grandezza::quota), sposta_, tinta8(BLU), true, 0.0});
    grafici::curva(t, q, stretto, s, {&a_->di(Grandezza::quota), 0, tinta8(ROSSA), false, 0.0});
    t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 6));
    if (!tutto_in_vista()) t.cornice(x0, r.y, x1 - x0 + 1, r.h, tinta8(tinta::S_NERO));
    grafici::cursore(t, stretto.x_di(cursore_), r.y + 1, r.y + r.h - 2, tinta8(tinta::S_NERO));
}

void FoglioTelemetria::disegna_numeri(Tela& t, const Caratteri& f) {
    const Rettangolo& r = z::COLONNA;
    const int destra = r.x + r.w;
    const auto nero = tinta8(tinta::S_NERO), grigio = tinta8(tinta::S_GRIGIO);
    const double zero = zero_del_tempo();
    const auto testo = [&](Grandezza g, bool seconda) {
        const auto v = al_cursore(g, seconda);
        if (!v) return std::string("—");
        const int campo = dati_grandezza(g).campo;
        const int taglio = campo < 0 ? 0 : (seconda ? b_ : a_)->t->taglio(static_cast<CampoTel>(campo), cursore_ + (seconda ? sposta_ : 0));
        return (taglio > 0 ? "> " : taglio < 0 ? "< " : "") + numero_tel(*v, dati_grandezza(g).decimali);
    };
    // --- al cursore ---
    fogli::sezione(t, f.b10, r.x, r.y, destra - 2, "AL CURSORE");
    f.b7.disegna(t, r.x, r.y + 16, da_quando() + ":", grigio);
    f.b10.disegna(t, destra, r.y + 14, grafici::tempo_a_parole(cursore_ - zero, a_confronto()), nero, Allinea::destra);
    // le colonne: una sola col suo valore e l'unità, o le due e la differenza
    const int x1 = a_confronto() ? r.x + 122 : destra - 40, x2 = r.x + 164, x3 = destra;
    if (a_confronto()) {
        f.b7.disegna(t, x1, z::Y_VALORI - 12, "1", tinta8(ROSSA), Allinea::destra);
        f.b7.disegna(t, x2, z::Y_VALORI - 12, "2", tinta8(BLU), Allinea::destra);
        f.b7.disegna(t, x3, z::Y_VALORI - 12, "2 − 1", grigio, Allinea::destra);
    } else {
        // tutto quello che è successo in quel secondo: «PRIMA TRACCIA: CWAR, PAR». L'inizio e la fine solo se non c'è altro
        std::string che = "—", ultimo;
        for (const Segno& s : segni()) {
            if (s.u != cursore_ || (s.peso == 0 && che != "—")) continue;
            che = che == "—" ? s.testo : che + (s.corto == ultimo && s.testo.size() > s.corto.size() + 2 ? ", " + s.testo.substr(s.corto.size() + 2) : ", " + s.testo);
            ultimo = s.corto;
        }
        f.b7.disegna(t, r.x, z::Y_VALORI - 12, fogli::entro(f.b7, che == "—" ? "NESSUN EVENTO IN QUESTO SECONDO" : che, r.w), che == "—" ? grigio : tinta8(ROSSA));
    }
    const std::vector<Grandezza> sue = grandezze();
    for (int k = 0; k < N_GRANDEZZE_TEL; ++k) {
        const auto g = static_cast<Grandezza>(k);
        const GrandezzaTel& d = dati_grandezza(g);
        const int y = z::Y_VALORI + k * z::PASSO_VALORI;
        const bool sua = std::find(sue.begin(), sue.end(), g) != sue.end();
        if (sua) t.rettangolo_pieno(r.x - 2, y - 2, r.w + 4, z::PASSO_VALORI - 1, tinta8(tinta::FOGLIO + 15));   // quelle che si vedono nel foglio
        f.b7.disegna(t, r.x, y, d.nome, nero);
        f.b7.disegna(t, x1, y, testo(g, false), a_confronto() ? tinta8(ROSSA) : nero, Allinea::destra);
        if (a_confronto()) {
            f.b7.disegna(t, x2, y, testo(g, true), tinta8(BLU), Allinea::destra);
            const auto a = al_cursore(g, false), b = al_cursore(g, true);
            std::string diff = "—";
            if (a && b) {
                // la differenza dei due numeri che si leggono; della prua, per la via più corta
                const double p = std::pow(10.0, d.decimali);
                double q = (std::round(*b * p) - std::round(*a * p)) / p;
                if (d.giro > 0.0) q = std::remainder(q, d.giro);
                diff = (q > 0.0 ? "+" : "") + numero_tel(q, d.decimali);
            }
            f.b7.disegna(t, x3, y, diff, nero, Allinea::destra);
        } else {
            f.b7.disegna(t, x1 + 5, y, d.unita, grigio);
        }
        for (int x = r.x; x < destra; x += 3) t.pixel(x, y + 9, tinta8(tinta::FOGLIO + 9));
    }
    // --- il tratto che si vede ---
    fogli::sezione(t, f.b10, r.x, z::Y_TRATTO - 4, destra - 2, tutto_in_vista() ? "IN TUTTA LA SORTITA" : "TRATTO DA " + grafici::tempo_a_parole(f_.da - zero) + " A " + grafici::tempo_a_parole(a() - zero));
    const int c1 = r.x + 124, c2 = r.x + 164, c3 = destra;
    f.b7.disegna(t, c1, z::Y_RIGHE_TRATTO - 12, "MINIMO", grigio, Allinea::destra);
    f.b7.disegna(t, c2, z::Y_RIGHE_TRATTO - 12, "MASS.", grigio, Allinea::destra);
    f.b7.disegna(t, c3, z::Y_RIGHE_TRATTO - 12, "MEDIA", grigio, Allinea::destra);
    int y = z::Y_RIGHE_TRATTO;
    for (const Grandezza g : sue) {
        // di una direzione il minimo e la media non dicono niente
        if (g == Grandezza::prua) continue;
        const GrandezzaTel& d = dati_grandezza(g);
        for (int s = 0; s < (b_ ? 2 : 1); ++s) {
            const TrattoTel q = nel_tratto(g, s == 1);
            const auto colore = b_ ? tinta8(s ? BLU : ROSSA) : nero;
            const auto n = [&](const std::optional<double>& v, int piu) { return v ? numero_tel(*v, d.decimali + piu) : std::string("—"); };
            if (s == 0) f.b7.disegna(t, r.x, y, d.nome, nero);
            f.b7.disegna(t, c1, y, n(q.minimo, 0), colore, Allinea::destra), f.b7.disegna(t, c2, y, n(q.massimo, 0), colore, Allinea::destra);
            f.b7.disegna(t, c3, y, n(q.media, d.campo >= static_cast<int>(CampoTel::tracce) ? 1 : 0), colore, Allinea::destra);
            y += z::PASSO_TRATTO;
        }
    }
    if (b_) return;
    // che cosa può mancare
    y = r.y + r.h - 30;
    for (const std::string& riga : fogli::a_capo_punti(f.b7, "UN CAMPIONE AL SECONDO, GLI STESSI DEL LIBRETTO: QUELLO CHE DURA MENO DI UN SECONDO PUÒ MANCARE.", r.w)) f.b7.disegna(t, r.x, y, riga, grigio), y += 10;
}

}  // namespace prizrak
