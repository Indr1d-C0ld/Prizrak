#include "ricognizione.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;

std::string num(double v, int cifre) {
    char b[32];
    std::snprintf(b, sizeof b, "%.*f", cifre, v);
    std::string s = b;
    for (char& c : s)
        if (c == '.') c = ',';
    return s;
}

bool dentro_ellisse(const AnalisiElint& a, double x, double y) {
    if (a.a_km <= 0.0 || a.b_km <= 0.0) return false;
    const double dx = (x - a.ex) / 1000.0, dy = (y - a.ey) / 1000.0, c = std::cos(a.asse_gradi * G), s = std::sin(a.asse_gradi * G);
    const double u = dx * s + dy * c, v = dx * c - dy * s;
    return (u * u) / (a.a_km * a.a_km) + (v * v) / (a.b_km * a.b_km) <= 1.0;
}

double peso_categoria(const std::string& c, const DatiTavolo& d) {
    if (c == "nucleari") return d.peso_nucleari;
    if (c == "aeroporti") return d.peso_aeroporti;
    if (c == "difese") return d.peso_difese;
    if (c == "riserve") return d.peso_riserve;
    return 0.0;
}

int conta(const std::vector<std::pair<std::string, int>>& v, const std::vector<std::string>& modelli) {
    int n = 0;
    for (const auto& [m, k] : v)
        if (modelli.empty() || std::find(modelli.begin(), modelli.end(), m) != modelli.end()) n += k;
    return n;
}

}  // namespace

const char* nome_compito(CompitoEei c) {
    switch (c) {
        case CompitoEei::rilevare: return "RILEVARE";
        case CompitoEei::riconoscere: return "RICONOSCERE";
        case CompitoEei::identificare: return "IDENTIFICARE";
        case CompitoEei::contare: return "CONTARE";
        case CompitoEei::ascoltare: return "ASCOLTARE";
    }
    return "?";
}

bool compito_da_chiave(const std::string& k, CompitoEei& c) {
    static constexpr const char* CHIAVI[] = {"rilevare", "riconoscere", "identificare", "contare", "ascoltare"};
    for (int i = 0; i < 5; ++i)
        if (k == CHIAVI[i]) {
            c = static_cast<CompitoEei>(i);
            return true;
        }
    return false;
}

int livello_del_compito(CompitoEei c) {
    switch (c) {
        case CompitoEei::rilevare: return 1;
        case CompitoEei::riconoscere: return 2;
        case CompitoEei::identificare: return 3;
        case CompitoEei::contare: return 1;
        case CompitoEei::ascoltare: return 0;
    }
    return 2;
}

std::array<double, 2> SpostamentoMissione::dxy() const { return {metri * std::sin(verso_gradi * G), metri * std::cos(verso_gradi * G)}; }

std::string DatiRicognizione::in_toml() const {
    if (!attivo) return {};
    static constexpr const char* CHIAVI[] = {"rilevare", "riconoscere", "identificare", "contare", "ascoltare"};
    const auto lista = [](const std::vector<std::string>& v) {
        std::string s = "[";
        for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", \"" : "\"") + v[i] + "\"";
        return s + "]";
    };
    std::string t = "\n[ricognizione]\n";
    if (!tipo.empty()) t += "tipo = \"" + tipo + "\"\n";
    char b[96];
    if (traccia_massima_s > 0.0) {
        std::snprintf(b, sizeof b, "traccia_massima_s = %.3f\n", traccia_massima_s);
        t += b;
    }
    std::snprintf(b, sizeof b, "soglie = [%.3f, %.3f, %.3f]\nellisse_buona_km = %.3f\n", soglie[0], soglie[1], soglie[2], ellisse_buona_km);
    t += b;
    if (!esche.empty()) t += "esche = " + lista(esche) + "\n";
    for (const SpostamentoMissione& s : sposta) {
        std::snprintf(b, sizeof b, "\n[[ricognizione.sposta]]\nposto = \"%s\"\nverso_gradi = %.3f\nmetri = %.3f\n", s.posto.c_str(), s.verso_gradi, s.metri);
        t += b;
    }
    for (const Eei& e : eei) {
        t += "\n[[ricognizione.eei]]\nnome = \"" + e.nome + "\"\ncompito = \"" + CHIAVI[static_cast<int>(e.compito)] + "\"\n";
        if (!e.modelli.empty()) t += "modelli = " + lista(e.modelli) + "\n";
        if (!e.radar.empty()) t += "radar = \"" + e.radar + "\"\n";
        if (!e.categoria.empty()) t += "categoria = \"" + e.categoria + "\"\n";
        if (e.dichiarata) t += "dichiarata = true\n";
        if (e.peso > 0.0) {
            std::snprintf(b, sizeof b, "peso = %.3f\n", e.peso);
            t += b;
        }
    }
    return t;
}

GiudizioRicognizione giudica_ricognizione(const FattiRicognizione& f, const DatiTavolo& d) {
    GiudizioRicognizione g;
    if (!f.dati || !f.dati->attivo) return g;
    const DatiRicognizione& dr = *f.dati;
    g.c_e = true;
    // la riga delle esche e la tempestività: dal valore al livello più basso, dove la prima ripresa buona c'è prima
    const ValoreInformazione& base = f.valore[0];
    for (const Eei& e : dr.eei) {
        RigaEei r;
        r.nome = e.nome, r.compito = e.compito;
        r.peso = e.peso > 0.0 ? e.peso : peso_categoria(e.categoria, d);
        if (e.compito == CompitoEei::ascoltare) {
            // l'ELINT: il radar sentito (le righe), l'ellisse dell'analisi a terra; la verità dentro o fuori
            const AnalisiElint* a = nullptr;
            for (const AnalisiElint& q : f.elint)
                if (!e.radar.empty() && q.nome.find(e.radar) != std::string::npos && q.righe > 0 && (!a || q.a_km < a->a_km)) a = &q;
            if (!a) {
                r.perche = "NON SENTITO";
            } else {
                r.sentito = true, r.dentro = a->dentro(), r.ellisse_km = a->a_km;
                r.copertura = 1.0;
                r.qualita = std::clamp(dr.ellisse_buona_km / std::max(a->a_km, 1e-6), 0.0, 1.0);
                r.giustezza = r.dentro ? d.giusta : d.tipo_sbagliato;   // un'ellisse che non ha dentro il radar è un'informazione falsa (PROPOSTA DI GIOCO)
                // un'ellisse che ha dentro il radar vero e lascia fuori il posto del fascicolo lo smentisce: vale il doppio (docs/05 §8.1, §10)
                if (r.dentro && f.fascicolo_spostato && std::hypot(a->rx - f.fascicolo_x, a->ry - f.fascicolo_y) < 1000.0 && !dentro_ellisse(*a, f.fascicolo_fx, f.fascicolo_fy))
                    r.nuovo = d.nuovo_contro_noto;
                r.perche = (r.dentro ? "SENTITO, ELLISSE DI " : "SENTITO, MA L'ELLISSE NON LO CONTIENE: ") + num(a->a_km, 1) + " KM";
            }
        } else {
            const int lv = livello_del_compito(e.compito);
            const ValoreInformazione& v = f.valore[static_cast<std::size_t>(std::clamp(lv, 1, 3) - 1)];
            double cop = 0.0, qual = 0.0, giu = 0.0, nuovo = 1.0;
            int pezzi = 0, coperti = 0, righe = 0;
            for (const RigaValore& q : v.voci) {
                if (!e.modelli.empty() && std::find(e.modelli.begin(), e.modelli.end(), q.voce) == e.modelli.end()) continue;
                ++righe;
                pezzi += q.pezzi, coperti += q.coperti;
                qual += q.qualita * q.pezzi, giu += q.giustezza * q.pezzi;
                nuovo = std::max(nuovo, q.nuovo);
            }
            if (righe == 0 || pezzi == 0) {
                r.perche = "NON NEL FASCICOLO";
            } else {
                r.pezzi = pezzi, r.coperti = coperti;
                cop = std::min(1.0, static_cast<double>(coperti) / pezzi);
                r.copertura = cop, r.qualita = qual / pezzi, r.giustezza = giu / pezzi, r.nuovo = nuovo;
                if (e.compito == CompitoEei::contare) {
                    // contare con le esche: metà del valore viene dal dirle (PROPOSTA DI GIOCO). Senza esche che si leggevano, pieno
                    r.esche_viste = conta(f.esche_viste, e.modelli), r.esche_dette = std::min(conta(f.esche_dette, e.modelli), r.esche_viste);
                    r.esche = r.esche_viste > 0 ? 0.5 + 0.5 * static_cast<double>(r.esche_dette) / r.esche_viste : 1.0;
                }
                r.perche = std::to_string(coperti) + " SU " + std::to_string(pezzi) + (coperti == 1 ? " RIPRESO" : " RIPRESI") +
                           (e.compito == CompitoEei::contare && r.esche_viste > 0 ? ", ESCHE DETTE " + std::to_string(r.esche_dette) + " SU " + std::to_string(r.esche_viste) : std::string{});
            }
        }
        r.valore = r.copertura * r.qualita * r.giustezza * r.peso * r.nuovo * r.esche;
        // identificare con la dichiarazione in volo: la migliore «è lui» giusta, se no la peggiore sbagliata. Vale se dà più delle foto
        if (e.compito == CompitoEei::identificare && e.dichiarata && !f.dichiarazioni.empty()) {
            double cop = 0.0, qual = 0.0, giu = 0.0;
            bool c_e = false;
            for (const auto& q : f.dichiarazioni) {
                if (!q.e_lui && q.verita != 3) continue;
                const double qq = q.criteri_tutti > 0 ? static_cast<double>(q.criteri) / q.criteri_tutti : 1.0;
                if (q.verita == 0 && (!c_e || giu < 0.0 || qq > qual)) cop = 1.0, qual = qq, giu = d.giusta, c_e = true;
                else if (q.verita != 0 && !c_e) cop = 1.0, qual = 1.0, giu = q.verita == 2 ? d.esca_per_vera : q.verita == 3 ? d.vero_per_esca : d.niente, c_e = true;
            }
            const double nuovo = giu > 0.0 && f.fascicolo_spostato ? d.nuovo_contro_noto : 1.0;
            const double val = cop * qual * giu * r.peso * nuovo;
            if (c_e && (val > r.valore || r.coperti == 0)) {
                r.copertura = cop, r.qualita = qual, r.giustezza = giu, r.nuovo = nuovo, r.esche = 1.0, r.valore = val, r.da_dichiarazione = true;
                r.perche = giu > 0.0 ? "DICHIARATO IN VOLO, GIUSTO, CRITERI " + num(qual * 100.0, 0) + " %" : "DICHIARATO IN VOLO, SBAGLIATO";
            }
        }
        g.pieno += r.peso;
        g.somma += r.valore;
        g.righe.push_back(std::move(r));
    }
    g.fuori = base.fuori.valore;
    g.somma += g.fuori;
    g.tempestivita = base.tempestivita, g.politico = base.politico;
    g.totale = g.somma * g.tempestivita * g.politico;
    g.parte = g.pieno > 0.0 ? g.totale / g.pieno : 0.0;
    g.visti = f.visti;
    g.traccia_s = f.traccia_s, g.traccia_massima_s = dr.traccia_massima_s;
    g.tracciato_oltre = dr.traccia_massima_s > 0.0 && f.traccia_s > dr.traccia_massima_s;
    g.visti_fallisce = (f.gradino == Gradino::guerra_fredda || f.gradino == Gradino::crisi) && f.visti >= Visti::identificati;
    g.aereo_perso = f.aereo_perso;
    // l'esito e il voto (PROPOSTA DI GIOCO): la parte del valore pieno contro le soglie del foglio; tracciati oltre la soglia, visti o
    // fotografati in guerra fredda e in crisi, la missione è fallita comunque siano le foto (docs/05 §6.3, dossier 18 §11.1)
    if (g.aereo_perso) g.esito = 3, g.voto_base = 1;
    else if (g.tracciato_oltre || g.visti_fallisce) g.esito = 3, g.voto_base = 2;
    else if (g.parte >= dr.soglie[1]) g.esito = 1, g.voto_base = g.parte >= dr.soglie[0] ? 5 : 4;
    else if (g.parte > 0.0) g.esito = 2, g.voto_base = g.parte >= dr.soglie[2] ? 3 : 2;
    else g.esito = 3, g.voto_base = 2;
    return g;
}

std::vector<std::string> GiudizioRicognizione::righe_testo() const {
    std::vector<std::string> o;
    if (!c_e) return o;
    o.push_back("Ricognizione: valore " + num(totale, 2) + " su " + num(pieno, 1) + " pieno, il " + num(parte * 100.0, 0) + " %.");
    for (const RigaEei& r : righe)
        o.push_back("EEI «" + r.nome + "», " + nome_compito(r.compito) + ": " + r.perche + "; " + num(r.valore + 0.0, 2) + (r.nuovo > 1.0 ? " (smentisce il fascicolo)." : "."));
    if (fuori != 0.0) o.push_back("Esche prese per vere e marche senza oggetto: " + num(fuori, 2) + ".");
    o.push_back(std::string("Visti: ") + nome_visti(visti) + ", fattore politico " + num(politico, 1) + "; tempestività " + num(tempestivita, 2) + ".");
    if (traccia_massima_s > 0.0)
        o.push_back("Traccia tenuta dal centro di controllo: " + num(traccia_s, 0) + " s su " + num(traccia_massima_s, 0) + " ammessi" + (tracciato_oltre ? ": missione fallita." : "."));
    if (visti_fallisce) o.push_back("Identificati a vista o fotografati in tempo di pace: missione fallita.");
    return o;
}

}  // namespace prizrak
