#include "esercizio.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "missione.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

struct NomeCosa {
    MisuraEsercizio::Cosa c;
    const char *file, *scheda, *unita;
};
constexpr NomeCosa COSE[] = {
    {MisuraEsercizio::Cosa::quota, "quota", "quota", "m"},
    {MisuraEsercizio::Cosa::altezza, "altezza", "sul suolo", "m"},
    {MisuraEsercizio::Cosa::sulla_pista, "sulla_pista", "quota", "m"},
    {MisuraEsercizio::Cosa::velocita, "velocita", "velocità", "km/h"},
    {MisuraEsercizio::Cosa::inclinazione, "inclinazione", "inclinazione", "°"},
    {MisuraEsercizio::Cosa::prua, "prua", "prua", "°"},
    {MisuraEsercizio::Cosa::vz, "vz", "vz", "m/s"},
    {MisuraEsercizio::Cosa::asse, "asse", "asse", "m"},
    {MisuraEsercizio::Cosa::sentiero, "sentiero", "sentiero", "°"},
    {MisuraEsercizio::Cosa::course, "course", "direzione", "°"},
    {MisuraEsercizio::Cosa::contatto, "contatto", "contatto", "m/s"},
    {MisuraEsercizio::Cosa::soglia, "soglia", "dalla mira", "m"},
    {MisuraEsercizio::Cosa::tempo, "tempo", "tempo", "s"},
};

constexpr const char* FINI[] = {"in_aria", "quota", "sulla_pista", "virata", "durata", "punto", "korobochka", "finale_km", "contatto", "fermo"};

std::string maiuscolo(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    return s;
}

// i gradi del sentiero e della direzione e il contatto con un decimale, il resto intero; la virgola, come sugli strumenti
std::string numero(MisuraEsercizio::Cosa c, double x) {
    char b[24];
    const bool fine = c == MisuraEsercizio::Cosa::sentiero || c == MisuraEsercizio::Cosa::course || c == MisuraEsercizio::Cosa::contatto;
    std::snprintf(b, sizeof b, fine ? "%.1f" : "%.0f", x);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    return s == "-0" || s == "-0,0" ? s.substr(1) : s;
}

}  // namespace

const char* MisuraEsercizio::nome(Cosa c) {
    for (const auto& n : COSE)
        if (n.c == c) return n.scheda;
    return "?";
}

const char* MisuraEsercizio::nome_file(Cosa c) {
    for (const auto& n : COSE)
        if (n.c == c) return n.file;
    return "?";
}

const char* MisuraEsercizio::unita(Cosa c) {
    for (const auto& n : COSE)
        if (n.c == c) return n.unita;
    return "";
}

std::string MisuraEsercizio::con_unita(Cosa c, const std::string& numero) {
    const std::string u = unita(c);
    return u == "°" ? numero + u : numero + " " + u;
}

bool MisuraEsercizio::da_nome(const std::string& s, Cosa& c) {
    for (const auto& n : COSE)
        if (s == n.file) {
            c = n.c;
            return true;
        }
    return false;
}

bool FaseEsercizio::da_nome(const std::string& s, Fine& f) {
    for (std::size_t i = 0; i < std::size(FINI); ++i)
        if (s == FINI[i]) {
            f = static_cast<Fine>(i);
            return true;
        }
    return false;
}

const char* FaseEsercizio::nome_fine(Fine f) { return FINI[static_cast<std::size_t>(f)]; }

int Esercizio::Risultato::voto() const {
    int v = 5;
    for (const auto& e : elementi)
        if (e.voto > 0) v = std::min(v, e.voto);
    return v;
}

Esercizio::Esercizio(const DatiEsercizio& d, const std::vector<PuntoRotta>& rotta, double raggio_punto_m) : d_(d), raggio_punto_m_(raggio_punto_m) {
    for (const auto& f : d_.fasi) {
        std::array<double, 3> p{0.0, 0.0, -1.0};
        for (const auto& q : rotta)
            if (f.fine == FaseEsercizio::Fine::punto && q.nome == f.punto) p = {q.x, q.y, q.tempo_s};
        punti_.push_back(p);
        Risultato r;
        for (const auto& m : f.misure) r.elementi.push_back({m, -1.0, 0});
        ris_.push_back(std::move(r));
    }
}

double Esercizio::misura(const MisuraEsercizio& m, const VoloProva& v, double t, const FaseEsercizio& f, bool& valida) const {
    using C = MisuraEsercizio::Cosa;
    const Aereo& a = v.aereo();
    const auto& s = a.stato();
    const LetturaGuida l = korobochka_.leggi(s.x, s.y, s.z);
    // in finale, sotto il marker interno, comincia la richiamata: quel che si tiene sul sentiero non vale più
    valida = !(f.fine == FaseEsercizio::Fine::contatto && !MisuraEsercizio::alla_fine(m.cosa) && l.lungo < 1050.0);
    switch (m.cosa) {
        case C::quota: return s.z;
        case C::altezza: return s.z - v.terreno().quota(s.x, s.y);
        case C::sulla_pista: return s.z - korobochka_.pista().z;
        case C::velocita: return a.velocita_indicata() * 3.6;
        case C::inclinazione:
            // l'uscita dalla virata, negli ultimi 30°, non conta
            if (f.fine == FaseEsercizio::Fine::virata && std::abs(girato_) > std::abs(f.valore) - 30.0) valida = false;
            return std::abs(a.rollio());
        case C::prua: return a.prua();
        case C::vz:
            // e neanche la richiamata, negli ultimi 200 m
            if (f.fine == FaseEsercizio::Fine::quota && std::abs(s.z - f.valore) < 200.0) valida = false;
            if (f.fine == FaseEsercizio::Fine::sulla_pista && std::abs(s.z - korobochka_.pista().z - f.valore) < 200.0) valida = false;
            return a.velocita_verticale();
        case C::asse: return l.lato;
        case C::sentiero:
        case C::course:
            if (l.lungo < 1050.0 || l.lungo > 12500.0) valida = false;
            return m.cosa == C::sentiero ? l.sentiero : l.course;
        case C::contatto: return v.contatto_ms();
        case C::soglia: return v.contatto_m();
        case C::tempo: return t;
    }
    return 0.0;
}

bool Esercizio::chiusa(const FaseEsercizio& f, const VoloProva& v, double t) const {
    using F = FaseEsercizio::Fine;
    const Aereo& a = v.aereo();
    const auto& s = a.stato();
    const std::size_t k = static_cast<std::size_t>(fase_);
    switch (f.fine) {
        case F::in_aria: return !a.a_terra() && s.z - v.terreno().quota(s.x, s.y) > f.valore;
        case F::quota: return std::abs(s.z - f.valore) <= 30.0;
        case F::sulla_pista: return std::abs(s.z - korobochka_.pista().z - f.valore) <= 30.0;
        case F::virata: return f.valore < 0.0 ? girato_ <= f.valore : girato_ >= f.valore;
        case F::durata: return t - ris_[k].inizio >= f.valore;
        case F::punto: return punti_[k][2] >= -0.5 && std::hypot(punti_[k][0] - s.x, punti_[k][1] - s.y) <= raggio_punto_m_;
        case F::korobochka: {
            const int n = std::clamp(static_cast<int>(f.valore), 1, 4);
            const auto q = korobochka_.punto_mondo(static_cast<GuidaAtterraggio::Fase>(n));
            return std::hypot(q[0] - s.x, q[1] - s.y) <= 2000.0;
        }
        case F::finale_km: {
            const LetturaGuida l = korobochka_.leggi(s.x, s.y, s.z);
            return l.lungo > 0.0 && l.lungo <= f.valore * 1000.0 && std::abs(l.lato) < 1500.0 && std::abs(std::remainder(a.prua() - korobochka_.pista().prua, 360.0)) < 30.0;
        }
        case F::contatto: return decollato_ && a.a_terra();
        case F::fermo: return v.fermo() != VoloProva::Fermo::no;
    }
    return false;
}

void Esercizio::passo(const VoloProva& v, double t) {
    letture_.clear();
    if (!d_.attivo() || d_.libero) return;
    const Aereo& a = v.aereo();
    const auto& s = a.stato();
    if (!pista_pronta_) {
        const PistaGuida p = v.pista_sosna();
        korobochka_.scegli(p, p.x, p.y);
        prua_prima_ = a.prua();
        pista_pronta_ = true;
    }
    if (d_.zona_raggio_m > 0.0 && std::hypot(s.x - d_.zona_x, s.y - d_.zona_y) > d_.zona_raggio_m) fuori_zona_ = true;
    if (!decollato_ && !a.a_terra() && s.z - v.terreno().quota(s.x, s.y) > 10.0) decollato_ = true;
    girato_ += std::remainder(a.prua() - prua_prima_, 360.0);
    prua_prima_ = a.prua();
    if (fase_ >= static_cast<int>(d_.fasi.size())) return;
    const FaseEsercizio& f = d_.fasi[static_cast<std::size_t>(fase_)];
    Risultato& r = ris_[static_cast<std::size_t>(fase_)];
    if (r.inizio < 0.0) r.inizio = t, girato_ = 0.0;
    for (auto& e : r.elementi) {
        if (MisuraEsercizio::alla_fine(e.m.cosa)) continue;
        bool valida = true;
        const double x = misura(e.m, v, t, f, valida);
        const double scarto = e.m.cosa == MisuraEsercizio::Cosa::prua ? std::abs(std::remainder(x - e.m.valore, 360.0)) : std::abs(x - e.m.valore);
        if (valida && t - r.inizio >= e.m.dopo_s) e.peggio = std::max(e.peggio, scarto);
        std::string n = numero(e.m.cosa, x);
        if (e.m.valore != 0.0 || e.m.cosa == MisuraEsercizio::Cosa::prua) n += " (" + numero(e.m.cosa, e.m.valore) + ")";
        letture_.push_back(maiuscolo(MisuraEsercizio::nome(e.m.cosa)) + " " + maiuscolo(MisuraEsercizio::con_unita(e.m.cosa, n)));
    }
    if (!chiusa(f, v, t)) return;
    r.fine = t;
    for (auto& e : r.elementi) {
        if (MisuraEsercizio::alla_fine(e.m.cosa)) {
            bool valida = true;
            double x = misura(e.m, v, t, f, valida);
            if (e.m.cosa == MisuraEsercizio::Cosa::tempo) x -= e.m.valore < 0.0 ? punti_[static_cast<std::size_t>(fase_)][2] : e.m.valore;
            else if (e.m.cosa == MisuraEsercizio::Cosa::soglia) x -= e.m.valore;
            e.peggio = std::abs(x);
        }
        e.voto = e.peggio < 0.0 ? 0 : e.peggio <= e.m.soglie[0] ? 5 : e.peggio <= e.m.soglie[1] ? 4 : e.peggio <= e.m.soglie[2] ? 3 : 2;
    }
    ++fase_;
}

int Esercizio::voto(bool aereo_perso) const {
    if (!d_.attivo() || d_.libero) return 0;
    if (aereo_perso || fuori_zona_ || !compiuto()) return 2;
    int n = 0, somma = 0, minimo = 5;
    for (const auto& r : ris_)
        for (const auto& e : r.elementi)
            if (e.voto > 0) {
                if (e.voto == 2) return 2;
                ++n, somma += e.voto, minimo = std::min(minimo, e.voto);
            }
    if (n == 0) return 5;
    const double media = static_cast<double>(somma) / n;
    return media >= 4.5 && minimo >= 4 ? 5 : media >= 3.5 ? 4 : 3;
}

std::string Esercizio::compito() const {
    if (!d_.attivo()) return {};
    if (d_.libero) return "VOLO LIBERO: E CHIUDE IL VOLO";
    const int n = static_cast<int>(d_.fasi.size());
    if (fase_ >= n) return "ESERCIZIO COMPIUTO";
    return "FASE " + std::to_string(fase_ + 1) + " DI " + std::to_string(n) + ": " + d_.fasi[static_cast<std::size_t>(fase_)].compito;
}

std::string Esercizio::riga_misure(int fase) const {
    if (fase < 0 || fase >= static_cast<int>(ris_.size())) return {};
    std::string r;
    for (const auto& e : ris_[static_cast<std::size_t>(fase)].elementi) {
        if (e.voto == 0) continue;
        if (!r.empty()) r += " · ";
        r += std::string(MisuraEsercizio::nome(e.m.cosa)) + " " + MisuraEsercizio::con_unita(e.m.cosa, numero(e.m.cosa, e.peggio));
    }
    return r;
}

}  // namespace prizrak
