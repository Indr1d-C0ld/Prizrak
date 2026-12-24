// Effetti e danno unificati nel volo (nodo 74, regola effetti_074; docs/07 §6 «Nodo 74»): l'arma che arriva porta la sua testata intera
// (nucleo/testate.hpp) ai siti, alle colonne e al mondo, con le schegge sulle sagome a componenti (app/danno_componenti.hpp); le incendiarie
// accendono una striscia; il fuoco dei campi va con Rothermel; le esplosioni secondarie hanno un solo processo; ogni evento ha il suo effetto
// grafico, che è solo disegno. Con la regola spenta niente di qui gira: il volo è quello della 0.73.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

std::uint64_t VoloProva::seme_danni() const { return difesa_ ? difesa_->seme() : 1986u; }

void VoloProva::colpi_prizrak(const EsitoComponenti& e) {
    const Sagoma* g = sagome_.trova("prizrak");
    if (!g) return;
    static const char* const SISTEMI[] = {"motore1", "motore2", "idraulica1", "idraulica2", "carburante", "rivestimento", "torretta", "baia"};
    for (std::size_t q = 0; q < g->componenti.size() && q < e.colpi.size(); ++q) {
        const Componente& p = g->componenti[q];
        const int n = std::min(e.colpi[q], 12);
        if (n <= 0) continue;
        if (p.effetto == EffettoComponente::pilota) {
            annota("PILOTA FERITO");   // perso, l'aereo è già abbattuto
            continue;
        }
        if (p.sistema == "struttura") {
            // un colpo diretto alla cellula: una zona dall'hash, quanto dall'hash (come struttura_colpi, ma senza la scrematura di uno su dodici)
            for (int j = 0; j < n; ++j) {
                const std::uint64_t z = (seme_danni() ^ (static_cast<std::uint64_t>(++struttura_schegge_) << 36)) * 0xC2B2AE3D27D4EB4Full;
                struttura_.colpo(static_cast<ZonaStruttura>((z >> 8) % N_ZONE_STRUTTURA), static_cast<double>((z >> 16) & 0xFFFFFF) * 0x1.0p-24);
                // 0.79: una scheggia su quattro nella radice dell'ala sinistra prende lo sportello del cannone (STIMA; dossier 27)
                if (cannone_attivo() && static_cast<ZonaStruttura>((z >> 8) % N_ZONE_STRUTTURA) == ZonaStruttura::ala_int_s && ((z >> 44) & 3u) == 0) sportello_colpito();
            }
            continue;
        }
        for (int s = 0; s < 8; ++s)
            if (p.sistema == SISTEMI[s])
                for (int j = 0; j < n; ++j) sistemi_.colpisci(static_cast<SistemiAereo::Sistema>(s), aereo_);
    }
}

void VoloProva::aggiungi_secondario(GenereSecondario genere, std::uint64_t id, double x, double y, double z, double kg, int scoppi, double tasso_min) {
    if (secondari_.size() >= 40 || scoppi <= 0) return;
    const double ora = static_cast<double>(passi_) / 60.0;
    Secondario q;
    q.x = x, q.y = y, q.z = z, q.kg = kg, q.rimasti = scoppi;
    q.processo = true;
    q.p.genere = genere;
    q.p.id = id;
    q.p.inizio_s = ora;
    q.p.tasso_min = tasso_min;
    q.p.massimo = scoppi;
    q.t = q.p.prossimo(ora, seme_danni());
    secondari_.push_back(q);
}

void VoloProva::effetto_scoppio(const Testata& te, double x, double y, double z, Superficie su, bool in_aria) {
    // Solo disegno (dossier 16 §7.6, §2.10, §2.11): palla di fuoco di circa 2·W^(1/3) m di diametro, più grande nel disegno a particelle; la colonna di
    // terra al suolo; la colonna d'acqua; il disco della nube e poi il lampo che la riempie; i punti bianchi dell'incendiaria
    const double w = std::max(te.w_aria, 1.0), r = std::clamp(3.4 * std::cbrt(w), 2.0, 40.0);
    switch (te.tipo) {
        case TipoTestata::combustibile_aria: {
            const Nube n = nube_combustibile(te.esplosivo_kg);
            for (int i = 0; i < 8; ++i) {
                const double a = 2.0 * std::numbers::pi * i / 8.0;
                effetti_.esplosione(x + 0.35 * n.diametro_m * std::sin(a), y + 0.35 * n.diametro_m * std::cos(a), z + 0.5 * n.alto_m, 0.3 * n.diametro_m, true);
            }
            effetti_.esplosione(x, y, z + n.alto_m, 0.6 * n.diametro_m, true);
            return;
        }
        case TipoTestata::incendiaria:
            for (int i = 0; i < 10; ++i) effetti_.fiamma(x + 6.0 * (i % 5 - 2), y + 8.0 * (i / 5 - 0.5), z + 0.5);
            for (int i = 0; i < 4; ++i) effetti_.scia(x + 4.0 * (i - 1.5), y, z + 2.0);   // fumo bianco della termite
            return;
        default:
            break;
    }
    if (su == Superficie::acqua) {
        effetti_.esplosione(x, y, z, 0.5 * r, false);
        for (int i = 0; i < 5; ++i) effetti_.scia(x, y, z + 4.0 * i);   // la colonna bianca
        return;
    }
    effetti_.esplosione(x, y, z, in_aria ? r : r, !in_aria);
}

void VoloProva::colpo_incendiario(double x, double y, double z, double kg, double vx, double vy) {
    // La striscia del liquido gelificato: 20–40 × 80–150 m per una ZAB grande (16 §2.10 [B]); qui per 200 kg 30 × 115 m, con l'area che va con la massa.
    // Brucia 5–10 minuti. Il legno e chi ha carburante prendono fuoco come per una sottomunizione incendiaria (31 §4.2); la pioggia ne spegne i due terzi
    const double f = std::sqrt(std::max(kg, 1.0) / 200.0), lungo = 115.0 * f, largo = 30.0 * f;
    const double n = std::hypot(vx, vy), ux = n > 0.1 ? vx / n : 0.0, uy = n > 0.1 ? vy / n : 1.0;
    const auto dentro = [&](double px, double py) {
        const double a = (px - x) * ux + (py - y) * uy, b = -(px - x) * uy + (py - y) * ux;
        return (a * a) / (0.25 * lungo * lungo) + (b * b) / (0.25 * largo * largo) <= 1.0;
    };
    const double pioggia = meteo_ora_.pioggia_mm_h > 0.0 ? 0.3 : 1.0;
    ++colpi_mondo_;
    int accesi = 0;
    // il suolo: le celle della striscia
    const double lato = terreno_.lato();
    for (double a = -0.5 * lungo; a <= 0.5 * lungo; a += 0.5 * lato)
        for (double b = -0.5 * largo; b <= 0.5 * largo; b += 0.5 * lato) {
            const double px = x + a * ux - b * uy, py = y + a * uy + b * ux;
            const int c = static_cast<int>((px - terreno_.x(0)) / lato + 0.5), r = static_cast<int>((terreno_.y(0) - py) / lato + 0.5);
            if (c < 0 || r < 0 || c >= terreno_.colonne() || r >= terreno_.righe()) continue;
            if (!dati_fuoco_.di(static_cast<int>(terreno_.suolo_cella(c, r)))) continue;
            if (uniforme_danni(static_cast<std::uint64_t>(c) << 32 | static_cast<std::uint64_t>(r), static_cast<std::uint64_t>(colpi_mondo_) + 95u) < 0.9 * pioggia) accendi_cella(c, r);
        }
    for (int i = -2; i <= 2; ++i) accendi_fuoco(x + 0.2 * i * lungo * ux, y + 0.2 * i * lungo * uy, z, 300.0 + 300.0 * uniforme_danni(static_cast<std::uint64_t>(colpi_mondo_), 96u + static_cast<std::uint64_t>(i + 2)));
    // i corpi: chi brucia, e i mezzi e gli aerei col loro carburante
    if (mondo_) {
        mondo_->corpi_vicini(x, y, 0.5 * lungo + 20.0, vicini_mondo_);
        for (const auto& c : vicini_mondo_) {
            if (!dentro(c.x, c.y)) continue;
            const CorpoFisico fc{c.modello->nome, c.modello->categoria, c.modello->massa_kg, c.modello->volume_m3, c.alto, c.largo};
            const ClasseCorpo* k = danni_corpi_.classe(fc);
            if (!k) continue;
            const double p = k->brucia ? sagome_.p_innesco("gasolio", 0.0, true) : (k->nome == "aereo" ? sagome_.p_innesco("jp8", 0.0, true) : 0.0);
            const std::uint64_t id = static_cast<std::uint64_t>(c.blocco) << 32 | c.indice;
            if (p <= 0.0 || uniforme_danni(id, static_cast<std::uint64_t>(colpi_mondo_) + 97u) >= p * pioggia) continue;
            accendi_corpo(c, 300.0 + 300.0 * uniforme_danni(id, 98u));
            segna_corpo(c.blocco, c.indice, 2);
            impronta_strutture_ = (impronta_strutture_ ^ id ^ 0x1Bu) * 0x9E3779B97F4A7C15ull;
            ++accesi;
        }
    }
    annota("INCENDIARIA: STRISCIA DI " + numero(lungo, 0) + " M" + (accesi > 0 ? ", " + std::to_string(accesi) + " IN FIAMME" : ""));
}

double VoloProva::velocita_fronte(int c, int r, int nc, int nr, double secco) const {
    const int su = static_cast<int>(terreno_.suolo_cella(nc, nr));
    const ModelloFuoco* m = dati_fuoco_.di(su);
    if (!m) return 0.0;
    // il vento verso la cella nuova, a mezza fiamma; il pendio in salita. x cresce con la colonna, y cala con la riga
    const double dx = nc - c, dy = -(nr - r), d = std::hypot(dx, dy);
    const double vento = (dx * effetti_.vento_x + dy * effetti_.vento_y) / std::max(d, 1e-9) * dati_fuoco_.riduzione(su);
    const double lato = terreno_.lato();
    const double sale = (terreno_.quota(terreno_.x(nc), terreno_.y(nr)) - terreno_.quota(terreno_.x(c), terreno_.y(r))) / (lato * d);
    return velocita_fuoco_m_min(*m, dati_fuoco_.umidita(secco, meteo_ora_.pioggia_mm_h > 0.0), vento, sale);
}

void VoloProva::scoppio_ordigno(const Ordigno& b) {
    const Testata te = Testata::di(*b.d);
    Scoppio074 sc;
    sc.schegge.x = b.ex, sc.schegge.y = b.ey, sc.schegge.z = b.ez;
    const double v = std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz);
    if (v > 1.0) sc.schegge.asse = {b.vx, b.vy, b.vz};
    sc.schegge.v_asse = v;
    sc.schegge.rho = isa(b.ez).rho;
    sc.schegge.testata = te;
    sc.profondita = b.profondita, sc.dentro = b.dentro, sc.superficie = b.superficie;
    sc.vx = b.vx, sc.vy = b.vy;
    const bool in_aria = b.superficie == Superficie::nessuna;
    effetto_scoppio(te, b.ex, b.ey, b.ez, b.superficie, in_aria);
    if (te.tipo == TipoTestata::incendiaria) {
        suono_a("esplosione", b.ex, b.ey, b.ez, 1500.0, 0.6);
        lampo(b.ex, b.ey, b.ez, 1500.0, 14.0, 1.0);
    } else {
        suono_a("esplosione_grande", b.ex, b.ey, b.ez, 2500.0, 1.0);
        lampo(b.ex, b.ey, b.ez, 2500.0, 20.0, 0.4);
    }
    impatti_.push_back({b.ex, b.ey, b.ez});
    const ScriviImpatto diario(*this, b.d->nome, b.ex, b.ey);   // 1.9.0
    t_ultimo_impatto_ = static_cast<double>(passi_) / 60.0;
    std::string dove;
    if (punto_) dove = " · A " + numero(std::hypot(b.ex - (*punto_)[0], b.ey - (*punto_)[1]), 0) + " M DAL PUNTO";
    const bool guidata = std::find(guidate_.begin(), guidate_.end(), b.id) != guidate_.end();
    const std::string nome = b.d->nome == "KAB-500L" ? "KAB" : b.d->nome;
    annota("IMPATTO " + nome + " N. " + std::to_string(b.id) + (guidata ? " GUIDATA" : " BALISTICA") + dove);
    segna("IMPATTO");
    raccogli_schermi(b.ex, b.ey, 40.0 * std::cbrt(std::max(te.w_aria, 1.0)));
    if (difesa_) difesa_->colpo(sc.schegge, danni_corpi_, schermi_, lato_colpo(b.ex, b.ey));
    if (regole_.nato_082 && difesa_) nato_colpo(b.ex, b.ey, b.ez, te.w_aria);   // 0.82: per lo schema è un attacco
    allarme_bengala(b.ex, b.ey);
    colpo_strutture(b.ex, b.ey, b.ez, b.d->testata);
    colpo_mondo(b.ex, b.ey, b.ez, te.w_aria, &sc);
    if (te.tipo == TipoTestata::incendiaria) colpo_incendiario(b.ex, b.ey, b.ez, te.incendiario_kg, b.vx, b.vy);
    if (!colonne_) return;
    for (const auto& e : colonne_->colpo(sc.schegge, danni_corpi_, schermi_, sagome_)) {
        const auto& m = colonne_->mezzi()[static_cast<std::size_t>(e.mezzo)];
        const auto& col = colonne_->colonne()[static_cast<std::size_t>(m.colonna)];
        annota(std::string(e.distrutto ? "FUORI USO: " : "DANNEGGIATO: ") + m.nome + (col.fazione == "patto" ? " · FUOCO AMICO" : ""));
        const Istanza& i = colonne_->istanze()[static_cast<std::size_t>(e.mezzo)];
        if (!e.distrutto) {
            accendi_fuoco(i.x, i.y, i.z, 45.0);   // danneggiato: fuma per un po'
            continue;
        }
        effetti_.esplosione(i.x, i.y, i.z, 6.0, false);
        accendi_fuoco(i.x, i.y, i.z, riparazioni_.relitto_s);
        // le munizioni colpite, o il fuoco che le raggiunge in un corazzato: le cotture, irregolari (31 §4.3; 16 §3.2), 0,3 al minuto dopo la prima
        if (e.munizioni || (e.fuoco && m.ruolo != "camion")) aggiungi_secondario(GenereSecondario::mezzo, 0xC0100000ull + static_cast<std::uint64_t>(e.mezzo), i.x, i.y, i.z, 3.0, 3, 0.3);
    }
}

}  // namespace prizrak
