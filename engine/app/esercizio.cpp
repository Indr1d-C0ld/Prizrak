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
    {MisuraEsercizio::Cosa::traccia_awacs, "traccia_awacs", "in traccia E-3", "s"},
    {MisuraEsercizio::Cosa::in_traccia, "in_traccia", "in traccia", "s"},
    {MisuraEsercizio::Cosa::emissioni, "emissioni", "emissioni", "s"},
    {MisuraEsercizio::Cosa::fuori_sau, "fuori_sau", "fuori modo SAU", "s"},
    {MisuraEsercizio::Cosa::fuori_corridoio, "fuori_corridoio", "fuori corridoio", "s"},
    {MisuraEsercizio::Cosa::configurazione, "configurazione", "baie o torretta", "s"},
    {MisuraEsercizio::Cosa::aspetto_awacs, "aspetto_awacs", "angolo E-3", "°"},
    {MisuraEsercizio::Cosa::errore_nav, "errore_nav", "errore nav.", "m"},
    {MisuraEsercizio::Cosa::scarto_bomba, "scarto_bomba", "bomba", "m"},
    {MisuraEsercizio::Cosa::dbz, "dbz", "pioggia", "dBZ"},
    {MisuraEsercizio::Cosa::distanza_radar, "distanza_radar", "dal radar", "m"},
    {MisuraEsercizio::Cosa::aspetto_radar, "aspetto_radar", "aspetto", "°"},
    {MisuraEsercizio::Cosa::ventre_radar, "ventre_radar", "ventre", "°"},
    {MisuraEsercizio::Cosa::baie_chiuse, "baie_chiuse", "baie chiuse", "s"},
    {MisuraEsercizio::Cosa::torretta_dentro, "torretta_dentro", "torretta dentro", "s"},
    {MisuraEsercizio::Cosa::iff_acceso, "iff_acceso", "IFF acceso", "s"},
    {MisuraEsercizio::Cosa::baie_aperte, "baie_aperte", "baie aperte", "s"},
    {MisuraEsercizio::Cosa::torretta_fuori, "torretta_fuori", "torretta fuori", "s"},
    {MisuraEsercizio::Cosa::cisterna_dietro, "cisterna_dietro", "dietro la cisterna", "m"},
    {MisuraEsercizio::Cosa::cisterna_lato, "cisterna_lato", "di lato", "m"},
    {MisuraEsercizio::Cosa::cisterna_sotto, "cisterna_sotto", "sotto", "m"},
    {MisuraEsercizio::Cosa::chiusura, "chiusura", "chiusura", "m/s"},
    {MisuraEsercizio::Cosa::tentativi, "tentativi", "tentativi", ""},
    {MisuraEsercizio::Cosa::fuori_verde, "fuori_verde", "fuori dal verde", "s"},
    {MisuraEsercizio::Cosa::arretramento, "arretramento", "arretramento", "m/s"},
    {MisuraEsercizio::Cosa::kg_ricevuti, "kg_ricevuti", "ricevuti", "kg"},
    {MisuraEsercizio::Cosa::luci, "luci", "luci accese", "s"},
    {MisuraEsercizio::Cosa::carburante, "carburante", "carburante", "kg"},
    {MisuraEsercizio::Cosa::radio, "radio", "chiamate radio", ""},
    {MisuraEsercizio::Cosa::contatti_sbagliati, "contatti_sbagliati", "contatti sbagliati", ""},
    {MisuraEsercizio::Cosa::kg_sortita, "kg_sortita", "travasati", "kg"},
};

// 0.91: i contatti sbagliati fino a qui (cestello strappato, punta spezzata, urti del cestello sul muso)
int sbagliati(const VoloProva& v) {
    if (!v.cestello_attivo()) return 0;
    const Cestello& c = v.cestello();
    return (c.strappato() ? 1 : 0) + (c.punta_spezzata() ? 1 : 0) + c.urti_muso();
}

constexpr const char* FINI[] = {"in_aria", "quota", "sulla_pista", "virata", "durata", "punto", "korobochka", "finale_km", "contatto", "fermo",
                                "fix", "ark", "sau", "torretta", "aggancio", "identificato", "impatto", "presenza", "entro_radar", "oltre_radar",
                                "attesa", "in_fila", "contatto_cestello", "distacco", "travaso_kg", "segui"};

double a_prua(const VoloProva& v) { return v.aereo().prua(); }

// il modo del SAU come numero dell'esercizio: 0 spento, 1 orizzonte, 2 quota, 3 circuito, 4 rotta, 5 sul suolo
int modo_sau(const VoloProva& v) { return v.segue_suolo() ? 5 : static_cast<int>(v.aereo().modo_sau()); }

// 0.88.1 (D68): anche le accentate, come maiuscole() di avvisi_hud.cpp. Fino alla 0.88.0 la striscia scriveva «VELOCITà»: in UTF-8 la «à» è
// C3 A0 e il confronto con 'a'…'z' non la vedeva. Il carattere a fosforo ha le maiuscole di à, è, é, ì, ò, ù (e ä, ö, ü); il «÷» (C3 B7) resta
std::string maiuscolo(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0 && static_cast<unsigned char>(s[i + 1]) <= 0xBC &&
                 static_cast<unsigned char>(s[i + 1]) != 0xB7)
            s[i + 1] = static_cast<char>(static_cast<unsigned char>(s[i + 1]) - 0x20), ++i;
    }
    return s;
}

// i gradi del sentiero e della direzione e il contatto con un decimale, il resto intero; la virgola, come sugli strumenti
std::string numero(MisuraEsercizio::Cosa c, double x) {
    char b[24];
    const bool fine = c == MisuraEsercizio::Cosa::sentiero || c == MisuraEsercizio::Cosa::course || c == MisuraEsercizio::Cosa::contatto || c == MisuraEsercizio::Cosa::chiusura ||
                      c == MisuraEsercizio::Cosa::arretramento;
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
    return u.empty() ? numero : u == "°" ? numero + u : numero + " " + u;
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

bool Esercizio::Risultato::valida() const {
    if (!fatta() || scaduta) return false;
    for (const auto& e : elementi)
        if (e.voto < 3) return false;   // non presa (0) o fuori dalla tolleranza (2)
    return true;
}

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
            if (!f.punto.empty() && q.nome == f.punto) p = {q.x, q.y, q.tempo_s};
        punti_.push_back(p);
        rif_.push_back({0.0, 0.0, 0.0});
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
        case C::traccia_awacs: return v.awacs_in_traccia() > 0 ? 1.0 : 0.0;
        case C::in_traccia: {
            int n = v.awacs_in_traccia();
            if (const DifesaAerea* d = v.difesa())
                for (const auto& r : d->radar()) n += r->traccia(1);
            return n > 0 ? 1.0 : 0.0;
        }
        case C::emissioni: return v.emette() ? 1.0 : 0.0;
        case C::fuori_sau: return modo_sau(v) != static_cast<int>(std::lround(m.valore)) ? 1.0 : 0.0;
        case C::fuori_corridoio: return v.nel_corridoio() ? 0.0 : 1.0;
        case C::configurazione: return v.baie_aperte() || v.baie_in_moto() || v.torretta_fuori() ? 1.0 : 0.0;
        case C::aspetto_awacs: {
            // l'angolo fra la prua e la linea verso l'E-3, piegato fra 0 (di fronte o di coda) e 90 (al traverso: nel notch se preciso)
            const VoloProva::Awacs* a = v.awacs_vicino();
            if (!a) {
                valida = false;
                return 0.0;
            }
            const double verso = std::atan2(a->x - s.x, a->y - s.y) * 180.0 / 3.14159265358979, d = std::abs(std::remainder(verso - a_prua(v), 360.0));
            return d > 90.0 ? 180.0 - d : d;
        }
        case C::errore_nav: return v.avionica().errore_nav_m();
        case C::scarto_bomba: {
            const auto k = static_cast<std::size_t>(fase_);
            if (static_cast<int>(v.impatti().size()) <= impatti_inizio_ || k >= punti_.size() || punti_[k][2] < -0.5) return 1e6;
            const auto& q = v.impatti().back();
            return std::hypot(q[0] - punti_[k][0], q[1] - punti_[k][1]);
        }
        case C::dbz: return std::max(v.meteo().dbz_a(s.x, s.y, s.z), 0.0);
        case C::distanza_radar:
        case C::aspetto_radar:
        case C::ventre_radar: {
            // rispetto al radar del tratto (nodo 87): se il volo non lo ha, la misura non si prende e il tratto non vale
            const auto k = static_cast<std::size_t>(fase_);
            if (k >= rif_.size() || rif_[k][2] < 0.5) {
                valida = false;
                return 0.0;
            }
            const double dx = rif_[k][0] - s.x, dy = rif_[k][1] - s.y;
            if (m.cosa == C::distanza_radar) return std::hypot(dx, dy);
            const double da = std::remainder(std::atan2(dx, dy) * 180.0 / 3.14159265358979 - a_prua(v), 360.0);   // dove sta il radar rispetto alla prua: positivo a destra
            if (m.cosa == C::aspetto_radar) return std::abs(da);
            return da >= 0.0 ? -a.rollio() : a.rollio();   // il radar a destra: inclinati a sinistra gli si mostra il ventre
        }
        case C::baie_chiuse: return v.baie_aperte() ? 0.0 : 1.0;
        case C::torretta_dentro: return v.torretta_fuori() ? 0.0 : 1.0;
        case C::iff_acceso: return v.iff_risponde() ? 1.0 : 0.0;
        case C::baie_aperte: return v.baie_aperte() || v.baie_in_moto() ? 1.0 : 0.0;   // 0.88: aperte o in moto, come le conta la tabella
        case C::torretta_fuori: return v.torretta_fuori() ? 1.0 : 0.0;
        // 0.90.1 (regola rifornimento_0901): rispetto alla cisterna, e i conti del cestello nella fase
        case C::cisterna_dietro:
        case C::cisterna_lato:
        case C::cisterna_sotto: {
            double dietro = 0.0, lato = 0.0, sotto = 0.0;
            Cestello::PosaCisterna cp;
            // in virata la posizione si tiene come si può: si misura sui tratti dritti (PROPOSTA DI GIOCO)
            if (!v.rispetto_cisterna(dietro, lato, sotto) || !v.posa_cisterna(cp) || std::abs(cp.destra[2]) > std::sin(10.0 * 3.14159265358979 / 180.0)) {
                valida = false;
                return 0.0;
            }
            return m.cosa == C::cisterna_dietro ? dietro : m.cosa == C::cisterna_lato ? lato : sotto;
        }
        case C::chiusura:
        case C::tentativi:
        case C::arretramento:
        case C::kg_ricevuti:
        case C::fuori_verde: {
            if (!v.cestello_attivo()) {
                valida = false;
                return 0.0;
            }
            const Cestello& c = v.cestello();
            const int n = c.tentativi() - tentativi_inizio_;
            if (m.cosa == C::tentativi) return n;
            if (m.cosa == C::chiusura) {
                if (n <= 0) valida = false;
                return n > 0 ? c.storia().back().chiusura : 0.0;
            }
            if (m.cosa == C::arretramento) {
                if (c.distacchi() <= distacchi_inizio_) valida = false;
                return c.ultimo_distacco_ms();   // positiva arretrando
            }
            if (m.cosa == C::kg_ricevuti) return c.kg_dati() - kg_inizio_;
            const auto& d = c.dati();
            return c.agganciato() && !(c.corda() >= d.tubo_m - d.corsa_m + d.verde_margine_m && c.corda() <= d.tubo_m - d.verde_margine_m) ? 1.0 : 0.0;
        }
        case C::luci: return v.luci_nav() > 0 ? 1.0 : 0.0;
        // 0.91 (regola rifornimento_091)
        case C::carburante: return v.aereo().carburante();
        case C::radio: return v.tasti_emessi() - tasti_inizio_;
        case C::contatti_sbagliati: return sbagliati(v) - sbagliati_inizio_;
        case C::kg_sortita:
            if (!v.cestello_attivo()) valida = false;
            return v.cestello_attivo() ? v.cestello().kg_dati() : 0.0;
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
        case F::fix: return v.fix_fatti() > fix_inizio_;
        case F::ark: return v.ark_khz() == static_cast<int>(std::lround(f.valore)) && v.faro_ark() >= 0;
        case F::sau: return modo_sau(v) == static_cast<int>(std::lround(f.valore));
        case F::torretta: return v.torretta_fuori();
        case F::aggancio: return v.oggetto_inseguito();
        case F::identificato: return v.identificazione().stato == VoloProva::Identificazione::Stato::identificato;
        case F::impatto: return static_cast<int>(v.impatti().size()) > impatti_inizio_;
        case F::presenza:
        case F::segui: return presenza_s_ >= f.valore;   // 0.96: i secondi di «segui» stanno nello stesso conto
        case F::attesa:
        case F::in_fila: return posizione_s_ >= f.valore;
        case F::contatto_cestello: return v.cestello_attivo() && v.cestello().agganci() > agganci_inizio_;
        case F::distacco: {
            if (!v.cestello_attivo() || v.cestello().agganciato() || v.cestello().distacchi() <= distacchi_inizio_) return false;
            const auto t = v.testa_sonda(), b = v.cestello().bocca();
            return std::hypot(t[0] - b[0], t[1] - b[1], t[2] - b[2]) >= f.valore;
        }
        case F::travaso_kg: return v.cestello_attivo() && v.cestello().kg_dati() - kg_inizio_ >= f.valore;
        case F::entro_radar:
        case F::oltre_radar: {
            if (k >= rif_.size() || rif_[k][2] < 0.5) return false;   // senza il radar il tratto non si chiude: scade, se ha un tempo
            const double d = std::hypot(rif_[k][0] - s.x, rif_[k][1] - s.y);
            return f.fine == F::entro_radar ? d <= f.valore : d >= f.valore;
        }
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
    const double dt = t_prima_ < 0.0 ? 0.0 : t - t_prima_;
    t_prima_ = t;
    if (fase_ >= static_cast<int>(d_.fasi.size())) return;
    const FaseEsercizio& f = d_.fasi[static_cast<std::size_t>(fase_)];
    Risultato& r = ris_[static_cast<std::size_t>(fase_)];
    if (r.inizio < 0.0) {
        r.inizio = t, girato_ = 0.0;
        fix_inizio_ = v.fix_fatti(), impatti_inizio_ = static_cast<int>(v.impatti().size());
        guasto_ = f.guasto;
        presenza_s_ = 0.0;
        posizione_s_ = 0.0;
        if (v.cestello_attivo()) {
            const Cestello& c = v.cestello();
            tentativi_inizio_ = c.tentativi(), agganci_inizio_ = c.agganci(), distacchi_inizio_ = c.distacchi(), kg_inizio_ = c.kg_dati();
        } else {
            tentativi_inizio_ = agganci_inizio_ = distacchi_inizio_ = 0, kg_inizio_ = 0.0;
        }
        tasti_inizio_ = v.tasti_emessi(), sbagliati_inizio_ = sbagliati(v);
    }
    // 0.90.1: i secondi di seguito nella posizione chiesta dalla fase, rispetto alla cisterna (STIMA le tolleranze: docs/11 §7.2)
    if (f.fine == FaseEsercizio::Fine::attesa || f.fine == FaseEsercizio::Fine::in_fila) {
        double dietro = 0.0, lato = 0.0, sotto = 0.0;
        bool ci_sono = v.rispetto_cisterna(dietro, lato, sotto);
        if (ci_sono && f.fine == FaseEsercizio::Fine::attesa) ci_sono = std::abs(dietro - 100.0) <= 40.0 && std::abs(lato - 100.0) <= 40.0 && std::abs(sotto - 50.0) <= 20.0;
        else if (ci_sono) ci_sono = std::abs(dietro - 100.0) <= 30.0 && std::abs(lato) <= 20.0 && std::abs(sotto - 50.0) <= 15.0;
        posizione_s_ = ci_sono ? posizione_s_ + dt : 0.0;
        char b[64];
        std::snprintf(b, sizeof b, "%s %.0f S (%.0f S)", f.fine == FaseEsercizio::Fine::attesa ? "IN ATTESA" : "IN FILA", posizione_s_, f.valore);
        letture_.push_back(b);
    }
    // nodo 87: il radar del tratto, cercato nel volo finché non c'è (i reparti e i centri nascono ai primi passi)
    if (auto& rif = rif_[static_cast<std::size_t>(fase_)]; !f.radar.empty() && rif[2] < 0.5) {
        double x = 0.0, y = 0.0;
        if (v.posto_del_radar(f.radar, x, y)) rif = {x, y, 1.0};
    }
    // nodo 87: la presenza. Sul punto, entro il raggio; oppure con la torretta fuori che guarda entro il raggio dal punto
    if (f.fine == FaseEsercizio::Fine::presenza) {
        const auto& q = punti_[static_cast<std::size_t>(fase_)];
        const double raggio = f.raggio_m > 0.0 ? f.raggio_m : raggio_punto_m_;
        bool ci_sono = false;
        if (q[2] >= -0.5) {
            if (!f.torretta) ci_sono = std::hypot(q[0] - s.x, q[1] - s.y) <= raggio;
            else if (v.torretta_fuori())
                if (const auto g = v.punto_guardato()) ci_sono = std::hypot((*g)[0] - q[0], (*g)[1] - q[1]) <= raggio;
        }
        if (ci_sono) presenza_s_ += dt;
        char b[64];
        std::snprintf(b, sizeof b, "%s %.0f S (%.0f S)", f.torretta ? "TORRETTA SUL PUNTO" : "SUL PUNTO", presenza_s_, f.valore);
        letture_.push_back(b);
    }
    // 0.96 (regola fascicolo_096, T13): segui e riferisci. I secondi col volo da seguire tenuto dall'IRST, fra le distanze dichiarate
    if (f.fine == FaseEsercizio::Fine::segui) {
        if (v.scorta_seguita()) presenza_s_ += dt;
        char b[64];
        std::snprintf(b, sizeof b, "SEGUITO %.0f S (%.0f S)", presenza_s_, f.valore);
        letture_.push_back(b);
    }
    for (auto& e : r.elementi) {
        if (MisuraEsercizio::alla_fine(e.m.cosa)) continue;
        bool valida = true;
        const double x = misura(e.m, v, t, f, valida);
        std::string n;
        if (MisuraEsercizio::accumula(e.m.cosa)) {
            // i secondi in cui è vero: lo scarto è il totale
            if (e.peggio < 0.0) e.peggio = 0.0;
            if (valida && t - r.inizio >= e.m.dopo_s) e.peggio += x * dt;
            n = MisuraEsercizio::con_unita(e.m.cosa, numero(e.m.cosa, e.peggio));
        } else {
            const double scarto = e.m.cosa == MisuraEsercizio::Cosa::prua ? std::abs(std::remainder(x - e.m.valore, 360.0)) : std::abs(x - e.m.valore);
            if (valida && t - r.inizio >= e.m.dopo_s) e.peggio = std::max(e.peggio, scarto);
            n = valida ? MisuraEsercizio::con_unita(e.m.cosa, numero(e.m.cosa, x)) : std::string("—");
            if (e.m.valore != 0.0 || e.m.cosa == MisuraEsercizio::Cosa::prua) n += " (" + MisuraEsercizio::con_unita(e.m.cosa, numero(e.m.cosa, e.m.valore)) + ")";
        }
        letture_.push_back(maiuscolo(MisuraEsercizio::nome(e.m.cosa)) + " " + maiuscolo(n));
    }
    const bool compiuta = chiusa(f, v, t);
    if (!compiuta && !(f.entro_s > 0.0 && t - r.inizio > f.entro_s)) return;   // nodo 87: un tratto che non si chiude nel suo tempo scade
    r.fine = t;
    r.scaduta = !compiuta;
    for (auto& e : r.elementi) {
        if (MisuraEsercizio::alla_fine(e.m.cosa)) {
            bool valida = true;
            double x = misura(e.m, v, t, f, valida);
            if (!valida && (MisuraEsercizio::della_cisterna(e.m.cosa) || e.m.cosa == MisuraEsercizio::Cosa::kg_sortita)) continue;   // 0.90.1: senza tentativi o distacchi nella fase, non presa
            // 0.91: il carburante è una riserva: sopra il valore non conta, sotto lo scarto è quanto manca. Le altre si leggono e si scrivono
            if (e.m.cosa == MisuraEsercizio::Cosa::carburante) {
                e.letto = x, e.peggio = std::max(0.0, e.m.valore - x);
                e.voto = e.peggio <= e.m.soglie[0] ? 5 : e.peggio <= e.m.soglie[1] ? 4 : e.peggio <= e.m.soglie[2] ? 3 : 2;
                continue;
            }
            if (e.m.cosa == MisuraEsercizio::Cosa::radio || e.m.cosa == MisuraEsercizio::Cosa::contatti_sbagliati) e.letto = x;
            if (e.m.cosa == MisuraEsercizio::Cosa::tempo) x -= e.m.valore < 0.0 ? punti_[static_cast<std::size_t>(fase_)][2] : e.m.valore;
            else if (e.m.cosa == MisuraEsercizio::Cosa::soglia) x -= e.m.valore;
            else if (MisuraEsercizio::della_cisterna(e.m.cosa) || e.m.cosa == MisuraEsercizio::Cosa::kg_sortita) e.letto = x, x -= e.m.valore;   // 0.90.1: lo scarto dal valore voluto (1,5 m/s, un tentativo, 3,5 m/s); 0.91: i kg della sortita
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
        // 0.90.1: delle misure della cisterna lette a fine fase si scrive il valore (1,6 m/s, 1 tentativo), non lo scarto
        const double x = e.letto > -1e8 ? e.letto : e.peggio;
        r += std::string(MisuraEsercizio::nome(e.m.cosa)) + " " + MisuraEsercizio::con_unita(e.m.cosa, numero(e.m.cosa, x));
    }
    return r;
}

}  // namespace prizrak
