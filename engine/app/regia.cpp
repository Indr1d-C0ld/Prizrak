#include "regia.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include <toml.hpp>

#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

namespace prizrak {

struct Riproduttore::Pilota {
    PilotaProva p;
};

namespace {

std::vector<double> numeri(const toml::node_view<const toml::node>& n) {
    std::vector<double> v;
    if (const auto* a = n.as_array())
        for (const auto& e : *a) v.push_back(e.value_or(0.0));
    return v;
}

}  // namespace

Regia Regia::carica(const std::string& percorso) {
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    Regia r;
    r.brano = t["brano"].value_or(std::string{});
    r.cinema = t["cinema"].value_or(false);
    if (const auto* a = t["scena"].as_array())
        for (const auto& e : *a) {
            const toml::node_view<const toml::node> n{e};
            Inquadratura q;
            q.tipo = n["tipo"].value_or(q.tipo);
            q.secondi = n["secondi"].value_or(q.secondi);
            q.da = numeri(n["da"]);
            q.ora = n["ora"].value_or(q.ora);
            q.kmh = n["kmh"].value_or(q.kmh);
            q.a_terra = n["a_terra"].value_or(false);
            q.visiera = n["visiera"].value_or(false);
            q.blocco = n["blocco"].value_or(false);
            q.guerra = n["guerra"].value_or(false);
            q.vista = n["vista"].value_or(std::string{});
            q.zona = n["zona"].value_or(std::string{});
            q.regola = n["regola"].value_or(std::string{});
            q.guasti = n["guasti"].value_or(std::string{});
            q.comandi = n["comandi"].value_or(std::string{});
            const auto pg = numeri(n["pagine"]);
            if (pg.size() == 2) q.pagine[0] = static_cast<int>(pg[0]), q.pagine[1] = static_cast<int>(pg[1]);
            q.livello = n["livello"].value_or(q.livello);
            q.foglio = n["foglio"].value_or(q.foglio);
            q.radio = n["radio"].value_or(0);
            q.carta_zoom = n["carta_zoom"].value_or(0);
            q.celle = numeri(n["celle"]);
            q.missione = n["missione"].value_or(q.missione);
            q.fase = n["fase"].value_or(std::string{});
            q.nastro = n["nastro"].value_or(std::string{});
            q.t = n["t"].value_or(0.0);
            q.velocita = n["velocita"].value_or(1.0);
            q.prima = n["prima"].value_or(0.0);
            q.pagina = n["pagina"].value_or(0);
            q.scheda = n["scheda"].value_or(-1);
            q.tubo = n["tubo"].value_or(-1);
            q.bordi_lisci = n["bordi_lisci"].value_or(true);
            q.titolo = n["titolo"].value_or(std::string{});
            q.sottotitolo = n["sottotitolo"].value_or(std::string{});
            q.testo = n["testo"].value_or(std::string{});
            q.didascalia = n["didascalia"].value_or(std::string{});
            q.intestazione = n["intestazione"].value_or(std::string{});
            r.scene.push_back(std::move(q));
        }
    return r;
}

double Regia::durata() const {
    double s = 0.0;
    for (const auto& q : scene) s += q.secondi;
    return s;
}

Riproduttore::Riproduttore(std::string dati, Regia r)
    : dati_(std::move(dati)),
      r_(std::move(r)),
      nera_(Palette::carica(dati_ + "/stile/palette_giorno.pal")),
      titolo_(Carattere::carica(dati_ + "/stile/caratteri/stampino24.fnt")),
      macchina_(Carattere::carica(dati_ + "/stile/caratteri/macchina.fnt")),
      piccolo_(Carattere::carica(dati_ + "/stile/caratteri/gost_b10.fnt")) {}

Riproduttore::~Riproduttore() = default;

const Palette& Riproduttore::palette() const { return scena_ ? scena_->palette() : nera_; }

OpzioniImmagine Riproduttore::immagine(const OpzioniImmagine& di_chi_guarda) const {
    if (indice_ < 0 || indice_ >= static_cast<int>(r_.scene.size())) return di_chi_guarda;
    const Inquadratura& q = r_.scene[static_cast<std::size_t>(indice_)];
    if (q.tubo < 0) return di_chi_guarda;
    OpzioniImmagine o;
    o.scegli_tubo(q.tubo);
    o.bordi_lisci = q.bordi_lisci;
    return o;
}

void Riproduttore::prepara(const Inquadratura& q) {
    scena_.reset();
    pilota_.reset();
    passi_scena_ = 0;
    const ComandiBanco nulla;
    if (q.tipo == "cartello") return;
    if (q.tipo == "replay") {
        auto s = std::make_unique<ScenaReplay>(dati_, RegistroComandi::carica(q.nastro.find('/') == std::string::npos ? dati_ + "/regia/" + q.nastro : q.nastro));
        s->completa();
        if (!q.vista.empty()) s->scegli_vista(q.vista);
        s->salta(q.t);
        s->completa();
        scena_ = std::move(s);
        return;
    }
    if (q.tipo == "missione" || q.tipo == "opzioni") {
        auto m = std::make_unique<ScenaMissione>(dati_, dati_ + "/missioni/" + q.missione + ".toml");
        if (q.tipo == "opzioni" || q.fase == "scelta" || q.fase == "rapida" || q.fase == "editor") {
            m->apri_scelta();
            if (collega_) collega_(*m);
            if (q.fase == "rapida" || q.fase == "editor") {
                ComandiBanco c;
                if (q.fase == "editor") {
                    // 0.87: la scheda si apre con la riga sul primo ordine della guerra fredda; l'editor della regia resta quello del primo ordine, com'era
                    c.mfd_tasto = 0;
                    m->passo(c, 1.0 / 60.0);
                }
                c.mfd_tasto = q.fase == "rapida" ? 8 : 9;
                m->passo(c, 1.0 / 60.0);
            }
            if (q.tipo == "opzioni") {
                ComandiBanco c;
                c.opzioni = true;
                m->passo(c, 1.0 / 60.0);
                if (q.scheda >= 0 && m->pagina_opzioni()) m->pagina_opzioni()->scegli_scheda(static_cast<PaginaOpzioni::Scheda>(q.scheda));
            }
        } else if (q.fase != "briefing") {
            // il volo col pilota di prova, saltando fino a t; oppure fino alla fine, per il debriefing
            ComandiBanco c;
            c.conferma = true;
            m->passo(c, 1.0 / 60.0);
            pilota_ = std::make_unique<Pilota>();
            const double fino = q.fase == "debriefing" ? 1e9 : q.t;
            for (int i = 0; i < static_cast<int>(std::min(fino, 1200.0) * 60.0) && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota_->p.comandi(m->volo()), 1.0 / 60.0);
            if (m->fase() == ScenaMissione::Fase::volo) {
                VoloProva& v = m->volo();
                if (!q.vista.empty()) {
                    const int n = q.vista.rfind("esterna", 0) == 0 && q.vista.size() > 7 ? q.vista[7] - '0' : -1;
                    if (n >= 0)
                        for (int k = 0; k <= n; ++k) v.scegli_vista("esterna");
                    else v.scegli_vista(q.vista);
                }
                for (int s = 0; s < 2; ++s)
                    if (q.pagine[s] >= 0) v.scegli_pagina(s, q.pagine[s]);
            }
            if (m->fase() == ScenaMissione::Fase::debriefing) m->pagina_debriefing(q.pagina);
        }
        scena_ = std::move(m);
        return;
    }
    // il volo libero, messo dove serve
    auto v = std::make_unique<VoloProva>(dati_);
    if (!q.regola.empty()) v->imposta_regole(RegoleVolo::da_testo(q.regola + "\n"));
    if (q.ora >= 0.0) v->imposta_ora(q.ora * 3600.0);
    if (q.da.size() == 4 && q.a_terra) v->imposta_partenza_a_terra(q.da[0], q.da[1], q.da[3], 7000.0);
    else if (q.da.size() == 4) v->imposta_partenza(q.da[0], q.da[1], q.da[2], q.da[3]);
    if (q.ora >= 0.0 && q.da.size() == 4) v->imposta_sole(290, q.ora, q.da[0], q.da[1]);
    if (q.visiera) v->cambia_visiera();
    if (q.guerra) v->guerra_aperta(true);
    if (q.kmh > 0.0) v->alla_velocita(q.kmh);
    if (q.blocco) v->cambia_blocco();
    if (q.foglio >= 0) v->foglio_blocco(q.foglio);
    if (q.celle.size() >= 4) {
        StatoMeteo m = v->meteo();
        for (std::size_t k = 0; k + 3 < q.celle.size(); k += 4) {
            CellaMeteo c;
            v->terreno().metri(q.celle[k], q.celle[k + 1], c.x0, c.y0);
            c.nascita_h = m.tempo_h - 0.25, c.vita_h = 2.0, c.raggio_m = q.celle[k + 2] * 1000.0, c.dbz = q.celle[k + 3];
            m.celle.push_back(c);
        }
        v->imposta_meteo(m);
    }
    if (!q.vista.empty()) {
        const int n = q.vista.rfind("esterna", 0) == 0 && q.vista.size() > 7 ? q.vista[7] - '0' : -1;
        if (n >= 0)
            for (int k = 0; k <= n; ++k) v->scegli_vista("esterna");
        else v->scegli_vista(q.vista);
    }
    for (int s = 0; s < 2; ++s)
        if (q.pagine[s] >= 0) v->scegli_pagina(s, q.pagine[s]);
    using K = SistemiAereo::Sistema;
    if (q.guasti.find("fuoco1") != std::string::npos) v->sistemi_prova().incendia(0);
    if (q.guasti.find("mot1") != std::string::npos) v->sistemi_prova().colpisci(K::motore1, v->aereo_prova());
    if (q.guasti.find("idr1") != std::string::npos) v->sistemi_prova().colpisci(K::idraulica1, v->aereo_prova());
    if (q.guasti.find("riv") != std::string::npos) v->sistemi_prova().colpisci(K::rivestimento, v->aereo_prova());
    for (int k = 0; k < q.carta_zoom; ++k) v->zoom_carta_controllo(1, CARTA_PROVA_X, CARTA_PROVA_Y);
    if (q.radio > 0) v->radio_sintonia(q.radio - 1);
    if (!q.zona.empty()) {
        const Rettangolo z = v->cockpit().zona(v->vista(), q.zona);
        for (int k = 2; k <= q.livello; ++k) v->ingrandisci(q.zona, z.x + z.w / 2, z.y + z.h / 2);
    }
    scena_ = std::move(v);
}

void Riproduttore::comandi_e_passo(const Inquadratura& q, double dt) {
    resto_ += dt * q.velocita * 60.0;
    while (resto_ >= 1.0) {
        resto_ -= 1.0;
        ComandiBanco c;
        if (auto* m = dynamic_cast<ScenaMissione*>(scena_.get())) {
            if (q.tipo == "opzioni" || q.fase == "briefing" || q.fase == "scelta" || q.fase == "rapida" || q.fase == "editor" || m->fase() != ScenaMissione::Fase::volo) {
                ++passi_scena_;
                continue;   // le pagine stanno ferme
            }
            m->passo(pilota_ ? pilota_->p.comandi(m->volo()) : c, 1.0 / 60.0);
        } else if (auto* v = dynamic_cast<VoloProva*>(scena_.get())) {
            const int i = passi_scena_;
            const auto ha = [&q](const char* s) { return q.comandi.find(s) != std::string::npos; };
            if (ha("quota")) c.volo.quota = i == 0;
            if (ha("rotta") && i == 0) v->comando_rotta();
            if (ha("torretta")) {
                c.torretta = i == 0;
                if (i == 1 && v->difesa() && !v->difesa()->istanze().empty()) {
                    const Istanza& o = v->difesa()->istanze().front();
                    v->punta_torretta_su(o.x, o.y, o.z + 2.0);
                }
                c.campo_stretto = i == 2;
            }
            if (ha("decollo")) {
                // pieno motore e postbruciatore, freni via; a 300 km/h si tira
                c.volo.manetta_analogica = true;
                c.volo.manetta = 1.0;
                c.volo.postbruciatore = i == 30;
                c.volo.cloche_analogica = true;
                c.volo.cloche_y = v->aereo().velocita_indicata() * 3.6 > 300.0 ? -0.35 : 0.0;
                if (v->aereo().a_terra() == false && v->aereo().stato().z - v->terreno().quota(v->aereo().stato().x, v->aereo().stato().y) > 30.0) c.volo.cloche_y = 0.05, c.carrello = i % 600 == 0;
            }
            if (ha("virata")) c.volo.dir_x = i < 50 ? 1 : 0;
            if (ha("tira")) {
                c.volo.cloche_analogica = true;
                c.volo.cloche_y = -0.9;
            }
            if (ha("eiezione")) c.eiezione = i == 120 || i == 140;
            if (ha("guida")) c.guida_atterraggio = i == 0;
            if (ha("carrello")) c.carrello = i == 0;
            v->passo(c, 1.0 / 60.0);
        } else if (scena_) {
            scena_->passo(c, 1.0 / 60.0);
        }
        ++passi_scena_;
    }
}

void Riproduttore::scritte(Tela& t, const Inquadratura& q) const {
    const auto bianco = static_cast<std::uint8_t>(blocco::SISTEMA + 15), ombra = static_cast<std::uint8_t>(blocco::SISTEMA + 0);
    // il cinema: due bande nere, e le scritte ci stanno dentro
    const int banda = r_.cinema ? 56 : 0;
    if (banda > 0) {
        t.rettangolo_pieno(0, 0, LARGHEZZA_TELA, banda, ombra);
        t.rettangolo_pieno(0, ALTEZZA_TELA - banda, LARGHEZZA_TELA, banda, ombra);
    }
    // in dissolvenza: un retino nero che cresce nel primo e nell'ultimo mezzo secondo
    const double entra = std::clamp(t_scena_ / 0.6, 0.0, 1.0), esce = std::clamp((q.secondi - t_scena_) / 0.6, 0.0, 1.0);
    const double luce = std::min(entra, esce);
    if (luce < 1.0) {
        static constexpr int BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
        const int soglia = static_cast<int>((1.0 - luce) * 16.0);
        for (int y = 0; y < ALTEZZA_TELA; ++y)
            for (int x = 0; x < LARGHEZZA_TELA; ++x)
                if (BAYER[y & 3][x & 3] < soglia) t.pixel(x, y, ombra);
    }
    if (!q.titolo.empty()) {
        const int y = mezzo_y(TELA) - (q.sottotitolo.empty() ? 10 : 30);
        titolo_.disegna(t, mezzo_x(TELA), y, q.titolo, bianco, Allinea::centro, ombra);
        if (!q.sottotitolo.empty()) piccolo_.disegna(t, mezzo_x(TELA), y + 40, q.sottotitolo, bianco, Allinea::centro, ombra);
    }
    if (!q.intestazione.empty()) piccolo_.disegna(t, 24, banda > 0 ? banda - 16 : 12, q.intestazione, bianco, Allinea::sinistra, ombra);
    if (!q.testo.empty()) {
        // a macchina, un carattere alla volta: 22 al secondo. Il testo va a capo dove c'è «|»
        const auto n = static_cast<std::size_t>(std::max(t_scena_ - 0.4, 0.0) * 22.0);
        std::size_t scritti = 0;
        int y = ALTEZZA_TELA - (banda > 0 ? banda - 18 : 60);
        std::vector<std::string> righe;
        std::string r;
        for (const char ch : q.testo) {
            if (ch == '|') righe.push_back(r), r.clear();
            else r += ch;
        }
        righe.push_back(r);
        y -= static_cast<int>(righe.size() - 1) * macchina_.interlinea();
        for (const auto& riga : righe) {
            std::string parte;
            for (std::size_t i = 0; i < riga.size() && scritti < n; ++i) {
                parte += riga[i];
                // non si conta il pezzo di dentro di un carattere UTF-8
                if ((static_cast<unsigned char>(riga[i]) & 0xC0) != 0x80) ++scritti;
            }
            macchina_.disegna(t, 40, y, parte, bianco, Allinea::sinistra, ombra);
            y += macchina_.interlinea();
        }
    }
}

bool Riproduttore::fotogramma(Tela& t, double dt) {
    if (indice_ < 0 || t_scena_ >= r_.scene[static_cast<std::size_t>(indice_)].secondi) {
        ++indice_;
        if (indice_ >= static_cast<int>(r_.scene.size())) return false;
        t_scena_ = 0.0, resto_ = 0.0;
        prepara(r_.scene[static_cast<std::size_t>(indice_)]);
        const Inquadratura& qp = r_.scene[static_cast<std::size_t>(indice_)];
        for (double s = 0.0; s < qp.prima; s += 1.0 / 60.0) comandi_e_passo(qp, 1.0 / 60.0 / std::max(qp.velocita, 1e-3));
    }
    const Inquadratura& q = r_.scene[static_cast<std::size_t>(indice_)];
    comandi_e_passo(q, dt);
    if (scena_) scena_->disegna(t, 0.0, {});
    else t.riempi(static_cast<std::uint8_t>(blocco::SISTEMA + 0));
    scritte(t, q);
    t_scena_ += dt, t_ += dt;
    return true;
}

}  // namespace prizrak
