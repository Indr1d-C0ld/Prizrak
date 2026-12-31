// Il fotoregistratore della torretta, ФКП (1.1.0, nodo 105, regola fkp_105; docs/05 §2.1 e §3; dossier 40 §2.1, §4.3, R1–R4, R18;
// dossier 18 §8.2 e §10; data/sensori/fkp.toml). Le formule e i dati stanno in fkp.hpp; qui lo stato del volo.
//
// Lo scatto. Il ФКП-ЕУ del MiG-29 fotografa il collimatore; quello del Prizrak lo schermo della torretta (la pagina TV dell'MFD destro), con
// i dati che mostra in quel momento e niente a margine (R4). Quattro modi, uno scatto per passo al più, in quest'ordine:
//  - la raffica: quando un'arma parte (bomba, missile, colpo del cannone) 9 fotogrammi al secondo, fino a 2 s dopo l'ultima partenza;
//  - K o il * del tastierino: uno alla pressione, e tenendo uno al secondo (la serie). Il tasto tenuto è nel nastro (bit 62);
//  - l'automatico, acceso al decollo e spento dal tasto ФКП della pagina REG: con la torretta fuori e asservita, uno ogni 1,75 s; agganciata
//    (AREA, PUNTO, MEMORIA, DERIVA), uno al secondo. Libera o a riposo no: è il pilota che guarda (sul MiG-29, nei modi ottici, il ФКП lavora
//    solo col pulsante). La corrispondenza fra i modi del radar del MiG-29 e quelli della torretta è una PROPOSTA DI GIOCO.
// Senza corrente sulla barra non scatta. Senza pellicola non scatta, e lo dice. Ogni scatto lascia il suo segno sul nastro del registratore, se
// gira: il fotogramma tiene il punto del nastro, e la pagina REG lo disegna sotto la striscia.
//
// Il fotogramma. L'immagine è quella che disegna_torretta farebbe in un riquadro di 200 × 150 (lo stesso del registratore), presa a passo
// finito dalla posa e dalla torretta del passo, non dall'interpolazione del disegno: uguale nel volo e nel replay, con le stesse opzioni di
// grafica. Lo stato di solo disegno che disegna_torretta tocca si rimette com'era (come fa copia_pannelli). I conti (dettaglio, mosso,
// contrasto, grado, oggetti) vengono dallo stato del volo, non dai punti dell'immagine. Niente di questo entra nell'impronta, e il volo non
// lo legge: la regola non cambia il volo, cambia ciò che resta.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <numbers>

#include "grafica/camera.hpp"
#include "grafica/tela.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr int FKP_W = 200, FKP_H = 150;   // il riquadro del registratore (VoloProva::disegna)

// La dimensione critica di Johnson d'un modello: la più piccola delle tre (lunghezza, larghezza, altezza), come il «carro 2,3 m» del
// dossier 18 §10.5 (STIMA del gioco)
double dimensione_critica(const Modello& m) {
    if (m.vertici.size() < 3) return 0.0;
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3)
        for (int k = 0; k < 3; ++k) lo[k] = std::min(lo[k], m.vertici[i + static_cast<std::size_t>(k)]), hi[k] = std::max(hi[k], m.vertici[i + static_cast<std::size_t>(k)]);
    return std::max(0.0, static_cast<double>(std::min({hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]})));
}

// Le voci militari del censimento, come corpo_militare di volo_prova.cpp a regola sickels_104 accesa: i modelli generali (dei siti) e le
// voci 1–438 e 2000–2999 (tools/modelli/unita/voci.json)
bool militare_fkp(const std::string& file) {
    if (file.rfind("unita/u", 0) != 0) return true;
    const int id = std::atoi(file.c_str() + 7);
    return (id >= 1 && id <= 438) || (id >= 2000 && id < 3000);
}

}  // namespace

void VoloProva::fkp_riparti() {
    fkp_ = StatoFkp{};
    resa_fkp_.reset();
    fkp_.rimasti = dati_fkp().fotogrammi;
    fkp_.automatico = dati_fkp().automatico;
    fkp_.armi_viste = bombe_lanciate_;
    fkp_.colpi_visti = cannone_.sparati();
}

void VoloProva::fkp_passo(const ComandiBanco& c) {
    const double ora = static_cast<double>(passi_) / 60.0, eps = 1e-6;
    const bool premuto = c.scatto && !fkp_.tasto;
    fkp_.tasto = c.scatto;
    // un'arma partita in questo passo: la raffica parte ora, o si allunga
    if (bombe_lanciate_ != fkp_.armi_viste || cannone_.sparati() != fkp_.colpi_visti) {
        if (ora > fkp_.raffica_fino_s + eps) fkp_.raffica_s = ora;
        fkp_.raffica_fino_s = ora + dati_fkp().raffica_dopo_s;
        fkp_.armi_viste = bombe_lanciate_, fkp_.colpi_visti = cannone_.sparati();
    }
    // l'automatico: asservita ogni 1,75 s, agganciata ogni secondo; libera o dentro aspetta, e al primo momento buono scatta subito
    const bool agganciata = punto_.has_value(), asservita = asservito_.has_value();
    const bool automatico = fkp_.automatico && torretta_fuori() && !sistemi_.torretta_guasta() && (agganciata || asservita);
    if (!automatico) fkp_.auto_s = ora;
    if (premuto && fkp_.rimasti <= 0) {
        annota("ФКП: PELLICOLA FINITA");
        return;
    }
    if (ora <= fkp_.raffica_fino_s + eps && ora + eps >= fkp_.raffica_s) {
        fkp_scatta(ModoFkp::raffica);
        fkp_.raffica_s += 1.0 / dati_fkp().raffica_hz;
    } else if (premuto) {
        fkp_scatta(ModoFkp::singolo);
        fkp_.serie_s = ora + dati_fkp().serie_s;
    } else if (c.scatto && ora + eps >= fkp_.serie_s) {
        fkp_scatta(ModoFkp::serie);
        fkp_.serie_s += dati_fkp().serie_s;
    } else if (automatico && ora + eps >= fkp_.auto_s) {
        fkp_scatta(ModoFkp::automatico);
        fkp_.auto_s = ora + (agganciata ? dati_fkp().automatico_aggancio_s : dati_fkp().automatico_s);
    }
}

void VoloProva::fkp_scatta(ModoFkp modo) {
    if (!avionica_.bus()) return;   // senza corrente il ФКП è fermo
    if (fkp_.rimasti <= 0) {
        if (!fkp_.finita_detta) annota("ФКП: PELLICOLA FINITA");
        fkp_.finita_detta = true;
        return;
    }
    FotogrammaFkp f = fotogramma_fkp(modo, true);
    --fkp_.rimasti;
    f.numero = static_cast<int>(fkp_.fotogrammi.size()) + 1;
    f.nastro_s = nastro_acceso_ ? nastro_s_ : -1.0;   // il segno sul nastro del registratore, se gira
    fkp_.fotogrammi.push_back(std::move(f));
    if (fkp_.rimasti == 0 && !fkp_.finita_detta) {
        annota("ФКП: PELLICOLA FINITA");
        fkp_.finita_detta = true;
    }
}

std::vector<std::uint8_t> VoloProva::fkp_immagine(int w, int h) {
    // lo schermo della torretta come lo disegnerebbe la pagina TV, a passo finito. Lo stato di solo disegno torna com'era
    const auto gia = torretta_disegnata_;
    const auto luce = il_;
    auto tracce = bruciature_;
    const auto fine = abbaglio_fine_s_;
    auto registrazione = std::move(registrazione_);
    if (!resa_fkp_) resa_fkp_ = std::make_unique<ResaTerreno>(terreno_, luce_, nebbia_, precalcolo_resa_);
    resa_fkp_->pixel_per_cella = resa_->pixel_per_cella;
    std::swap(resa_, resa_fkp_);
    Tela fuori;
    disegna_torretta(fuori, {0, 0, w, h}, posa_, torretta_.az(), torretta_.el());
    std::swap(resa_, resa_fkp_);
    registrazione_ = std::move(registrazione);
    abbaglio_fine_s_ = fine;
    bruciature_ = std::move(tracce);
    il_ = luce;
    torretta_disegnata_ = gia;
    // in grigi: la pellicola è in bianco e nero. La luminanza della palette di adesso, riportata al bianco del fosforo
    const double bianco = std::max(luminanza_[static_cast<std::size_t>(blocco::AMBRA + 7)], 1e-6);
    std::vector<std::uint8_t> g(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    for (int y = 0; y < h; ++y) {
        const std::uint8_t* riga = fuori.riga(y);
        for (int x = 0; x < w; ++x)
            g[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] =
                static_cast<std::uint8_t>(std::lround(std::clamp(luminanza_[riga[x]] / bianco, 0.0, 1.0) * 15.0));
    }
    return g;
}

FotogrammaFkp VoloProva::fotogramma_fkp(ModoFkp modo, bool con_immagine) {
    const DatiFkp& d = dati_fkp();
    FotogrammaFkp f;
    f.t = static_cast<double>(passi_) / 60.0;
    f.passo = passi_;
    f.modo = modo;
    f.canale = canale_ == Canale::ir ? 2 : canale_ == Canale::bl ? 1 : 0;
    f.campo = torretta_.campo();
    f.campo_gradi = campo_vista();
    f.torretta_fuori = torretta_fuori();
    if (con_immagine) {
        f.w = FKP_W, f.h = FKP_H;
        f.grigi = fkp_immagine(FKP_W, FKP_H);
    }
    // Un fotogramma vale qualcosa solo se lo schermo mostra il mondo: la torretta fuori, intera, e l'MFD destro acceso
    if (!f.torretta_fuori || sistemi_.torretta_guasta() || !avionica_.funziona(Avionica::mfd_destro) || pagina_cercatore()) return f;
    // la linea di mira di adesso e di un passo fa: il mosso è quanto il mondo scorre nel campo durante la posa
    const auto d_ora = corpo_a_mondo(posa_.prua, posa_.becc, posa_.rollio, verso_torretta(torretta_.az(), torretta_.el()));
    const auto d_prima = corpo_a_mondo(posa_prec_.prua, posa_prec_.becc, posa_prec_.rollio, verso_torretta(precedente_.az(), precedente_.el()));
    const std::array<double, 3> o{posa_.x, posa_.y, posa_.z - 2.0}, o_prima{posa_prec_.x, posa_prec_.y, posa_prec_.z - 2.0};
    const double dt = 1.0 / 60.0;
    const auto mosso_verso = [&](double x, double y, double z, double dist) {
        // rateo angolare del punto rispetto alla linea di mira (piccoli angoli): (u − u') − (d − d'), per la posa e la distanza
        const double n1 = std::max(dist, 1.0), n0 = std::max(std::sqrt((x - o_prima[0]) * (x - o_prima[0]) + (y - o_prima[1]) * (y - o_prima[1]) + (z - o_prima[2]) * (z - o_prima[2])), 1.0);
        double w2 = 0.0;
        for (int k = 0; k < 3; ++k) {
            const double u1 = ((k == 0 ? x : k == 1 ? y : z) - o[static_cast<std::size_t>(k)]) / n1, u0 = ((k == 0 ? x : k == 1 ? y : z) - o_prima[static_cast<std::size_t>(k)]) / n0;
            const double q = (u1 - u0) - (d_ora[static_cast<std::size_t>(k)] - d_prima[static_cast<std::size_t>(k)]);
            w2 += q * q;
        }
        return std::sqrt(w2) / dt * d.posa_s * dist;
    };
    const double campo_v = canale_ == Canale::ir ? pl_.ir_campo_v : f.campo_gradi * 0.75;   // la TV e la BL a 4:3, il termico coi suoi 2°
    const double righe = righe_canale();
    // il centro: dove la linea di mira tocca il terreno
    const auto centro = punto_a_terra(o, d_ora);
    if (centro) {
        const auto& p = *centro;
        f.cielo = false;
        f.distanza_m = std::sqrt((p[0] - o[0]) * (p[0] - o[0]) + (p[1] - o[1]) * (p[1] - o[1]) + (p[2] - o[2]) * (p[2] - o[2]));
        f.depressione_gradi = std::asin(std::clamp(-d_ora[2], -1.0, 1.0)) / G;
        f.lux = lux_a(p[0], p[1], p[2]);
        f.grd_perp_m = grd_perpendicolare(f.distanza_m, campo_v, righe);
        f.grd_suolo_m = grd_suolo(f.grd_perp_m, f.depressione_gradi);
        f.mosso_m = mosso_verso(p[0], p[1], p[2], f.distanza_m);
        if (canale_ == Canale::ir) {
            // il termico: la scena col suo contrasto pieno, quanto ne lascia l'aria e lo stato del rivelatore (l'oggetto, poi, ha il suo)
            const bool nube = !meteo_ora_.strati.empty() && nube_fra(o[0], o[1], o[2], p[0], p[1], p[2]);
            f.contrasto = nube ? 0.0 : fattore_canale() * std::exp(-termica_ora_.beta_m * f.distanza_m);
        } else {
            f.contrasto = contrasto_a(p[0], p[1], f.distanza_m, false);
        }
        // il grado del fotogramma: la media geometrica del dettaglio lungo la vista e sul terreno (come la GIQE), col mosso e il contrasto
        f.grd_m = grd_efficace(std::sqrt(f.grd_perp_m * f.grd_suolo_m), f.mosso_m, f.contrasto, d);
        f.grado = grado_leggibilita(f.grd_m, d);
    }
    // gli oggetti: chi sta nel riquadro, non coperto dal terreno, con la sua lettura
    const Camera cam({o[0], o[1], o[2]}, std::atan2(d_ora[0], d_ora[1]) / G, std::asin(std::clamp(d_ora[2], -1.0, 1.0)) / G, 0.0, {0, 0, FKP_W, FKP_H}, f.campo_gradi);
    f.camera = {o[0], o[1], o[2], std::atan2(d_ora[0], d_ora[1]) / G, std::asin(std::clamp(d_ora[2], -1.0, 1.0)) / G, f.campo_gradi, true};   // 1.4.0
    if (centro) f.cx = (*centro)[0], f.cy = (*centro)[1];
    const double raggio = centro ? std::min(d.raggio_max_m, f.distanza_m * std::tan(f.campo_gradi * 0.625 * G) / std::sin(std::max(f.depressione_gradi, 2.0) * G)) : 0.0;
    using PezzoFkp = PezzoVisto;
    const std::vector<PezzoVisto> dentro = pezzi_nel_riquadro(cam, FKP_W, FKP_H, f.campo_gradi, centro, raggio);
    std::vector<std::array<double, 2>> reti;
    for (const PezzoFkp& q : dentro)
        if (q.rete) reti.push_back({q.x, q.y});
    using MT = ModelloTermico;
    for (const PezzoFkp& q : dentro) {
        if (q.rete) continue;
        ++f.oggetti_tutti;
        if (static_cast<int>(f.oggetti.size()) >= d.oggetti_max) continue;
        OggettoFkp ob;
        ob.nome = q.nome, ob.x = q.x, ob.y = q.y, ob.z = q.z, ob.esca = q.esca, ob.relitto = q.relitto;
        ob.u = q.sx, ob.v = q.sy, ob.px_m = q.px_m, ob.chi = q.chi, ob.modello = q.modello ? q.modello->nome : std::string{};
        const ClasseFkp& cl = d.classe(q.modello ? q.modello->nome : q.nome, q.modello ? q.modello->categoria : std::string{}, q.marcia);
        ob.classe = cl.nome;
        double dim = q.modello ? dimensione_critica(*q.modello) : 0.0;
        if (q.mezzo >= 0 && colonne_) dim = dim > 0.0 ? dim : colonne_->mezzi()[static_cast<std::size_t>(q.mezzo)].dimensione_m;
        ob.dimensione_m = dim;
        for (const auto& r : reti)
            if (std::hypot(r[0] - q.x, r[1] - q.y) <= d.rete_m) ob.mimetizzato = true;
        const double z = q.z + std::min(dim, 2.0) * 0.5;
        ob.distanza_m = std::sqrt((q.x - o[0]) * (q.x - o[0]) + (q.y - o[1]) * (q.y - o[1]) + (z - o[2]) * (z - o[2]));
        // il terreno fra la torretta e l'oggetto lo copre: si cammina sulla linea a passi di 25 m
        bool coperto = false;
        for (double s = 50.0; s < ob.distanza_m - 40.0 && !coperto; s += 25.0) {
            const double a = s / ob.distanza_m;
            const double x = o[0] + (q.x - o[0]) * a, y = o[1] + (q.y - o[1]) * a, zz = o[2] + (z - o[2]) * a;
            coperto = zz < terreno_.quota(x, y);
        }
        ob.mosso_m = mosso_verso(q.x, q.y, z, ob.distanza_m);
        if (coperto) {
            ob.contrasto = 0.0;
        } else if (canale_ == Canale::ir) {
            if (q.mezzo >= 0) ob.contrasto = contrasto_termico(q.x, q.y, ob.distanza_m, q.mezzo);
            else if (q.termico == 0) ob.contrasto = contrasto_termico(q.x, q.y, ob.distanza_m, -1);
            else if (q.termico == 1) ob.contrasto = contrasto_termico_t(q.x, q.y, ob.distanza_m, termico_.temperatura(MT::lamiera, cielo_ora_) + (q.relitto ? 10.0 : 0.0));
            else ob.contrasto = contrasto_termico_t(q.x, q.y, ob.distanza_m, termico_.temperatura(MT::cemento, cielo_ora_) + 3.0);
        } else {
            ob.contrasto = contrasto_a(q.x, q.y, ob.distanza_m, q.mezzo >= 0);
        }
        ob.grd_m = grd_efficace(grd_perpendicolare(ob.distanza_m, campo_v, righe), ob.mosso_m, ob.contrasto, d);
        ob.lettura = lettura_oggetto(dim, ob.grd_m, cl, ob.mimetizzato, d);
        f.oggetti.push_back(std::move(ob));
    }
    return f;
}

// Chi sta nel riquadro d'una camera, dal centro verso il bordo (1.2.0: dal ФКП, per il «Rakurs» anche): i pezzi della difesa, le esche, i mezzi
// delle colonne, le armi NATO e del Patto, i luoghi, e i corpi del mondo entro `raggio` dal centro (i militari, i velivoli, le reti). Gli stessi
// conti che il nodo 105 faceva dentro fotogramma_fkp, spostati qui uguali
std::vector<VoloProva::PezzoVisto> VoloProva::pezzi_nel_riquadro(const Camera& cam, int w, int h, double campo_gradi, const std::optional<std::array<double, 3>>& centro, double raggio) {
    using PezzoFkp = PezzoVisto;
    std::vector<PezzoFkp> dentro;
    const double tan_h = std::tan(campo_gradi * 0.5 * G);
    const auto prova = [&](PezzoFkp q) {
        const V3 c = cam.in_camera({q.x, q.y, q.z + 1.0});
        if (c.z <= 1.0) return;
        const double sx = cam.cx() + cam.focale() * c.x / c.z, sy = cam.cy() - cam.focale() * c.y / c.z;
        if (sx < 0.0 || sy < 0.0 || sx >= w || sy >= h) return;
        for (const PezzoFkp& g : dentro)
            if (std::abs(g.x - q.x) < 1.0 && std::abs(g.y - q.y) < 1.0 && g.rete == q.rete) return;   // lo stesso pezzo disegnato due volte
        q.ang = std::hypot(c.x / c.z, c.y / c.z) / std::max(tan_h, 1e-9);
        q.sx = sx, q.sy = sy, q.px_m = cam.focale() / c.z;   // 1.4.0: per il tavolo
        if (q.chi.empty()) {
            char b[48];
            std::snprintf(b, sizeof b, "p%.0f,%.0f", std::floor(q.x), std::floor(q.y));
            q.chi = b;
        }
        dentro.push_back(std::move(q));
    };
    const auto da_istanze = [&](const std::vector<Istanza>& v, int termico) {
        for (const Istanza& i : v) {
            if (!i.modello || i.modello->nome.find("pista") != std::string::npos) continue;
            PezzoFkp q;
            q.modello = i.modello, q.nome = i.modello->nome, q.x = i.x, q.y = i.y, q.z = i.z, q.relitto = i.relitto, q.termico = termico;
            prova(std::move(q));
        }
    };
    if (difesa_) {
        std::map<std::size_t, std::string> nomi;
        for (const auto& el : difesa_->elementi()) nomi[el.istanza] = el.nome;
        const auto& v = difesa_->istanze();
        for (std::size_t k = 0; k < v.size(); ++k) {
            const Istanza& i = v[k];
            if (!i.modello) continue;
            PezzoFkp q;
            const auto it = nomi.find(k);
            q.modello = i.modello, q.nome = it != nomi.end() ? it->second : i.modello->nome, q.x = i.x, q.y = i.y, q.z = i.z, q.relitto = i.relitto;
            q.chi = "d" + std::to_string(k);
            if (difesa_->esca_istanza(k)) q.esca = true, q.termico = 1;   // 1.5.0: un pezzo della batteria che è un'esca fredda (Occhio della Rhön)
            prova(std::move(q));
        }
    }
    for (std::size_t k = 0; k < esche_istanze_.size(); ++k) {
        const Istanza& i = esche_istanze_[k];
        if (!i.modello) continue;
        PezzoFkp q;
        q.modello = i.modello, q.nome = i.modello->nome, q.x = i.x, q.y = i.y, q.z = i.z, q.esca = true, q.termico = 1;
        q.chi = "e" + std::to_string(k);
        prova(std::move(q));
    }
    if (colonne_) {
        const auto& v = colonne_->istanze();
        for (std::size_t k = 0; k < v.size() && k < colonne_->mezzi().size(); ++k) {
            const auto& m = colonne_->mezzi()[k];
            PezzoFkp q;
            q.modello = v[k].modello, q.nome = m.nome, q.x = v[k].x, q.y = v[k].y, q.z = v[k].z, q.relitto = m.distrutto, q.mezzo = static_cast<int>(k);
            q.marcia = !m.distrutto && !m.immobilizzato && std::hypot(m.vx, m.vy) > 0.5;
            q.chi = "c" + std::to_string(k);
            prova(std::move(q));
        }
    }
    if (nato_) da_istanze(nato_->istanze(), 1);
    if (patto_) da_istanze(patto_->armi().istanze(), 1);
    da_istanze(istanze_luoghi(), 2);
    // i corpi del mondo attorno al centro: i militari, i velivoli e le reti mimetiche
    if (mondo_ && centro) {
        std::vector<Popolamento::CorpoVicino> corpi;
        mondo_->corpi_vicini((*centro)[0], (*centro)[1], raggio, corpi);
        for (const auto& k : corpi) {
            if (!k.modello || !k.file) continue;
            const bool rete = dati_fkp().e_rete(k.modello->nome);
            const bool militare = k.parte < 0 ? militare_fkp(*k.file) : k.parte == 0;   // un lotto dichiara la parte
            if (!rete && !militare && k.modello->categoria != "velivolo") continue;
            PezzoFkp q;
            q.modello = k.modello, q.nome = k.modello->nome, q.x = k.x, q.y = k.y, q.z = k.z, q.rete = rete;
            q.termico = k.modello->categoria == "struttura" ? 2 : 1;
            prova(std::move(q));
        }
    }
    // l'ordine: dal centro verso il bordo; a pari distanza dal centro, la posizione (niente che dipenda dall'ordine della memoria)
    std::stable_sort(dentro.begin(), dentro.end(), [](const PezzoFkp& a, const PezzoFkp& b) {
        if (a.ang != b.ang) return a.ang < b.ang;
        if (a.x != b.x) return a.x < b.x;
        return a.y < b.y;
    });
    return dentro;
}

}  // namespace prizrak
