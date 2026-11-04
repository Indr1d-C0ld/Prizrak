// Prizrak: le scene di prova del motore. Simulazione a passo fisso di 1/60 s, disegno a ogni fotogramma dello schermo
// con lo stato interpolato, presentazione a 640x480 indicizzati.
//   prizrak                                    finestra: il volo nel cockpit (F1–F3, F6–F9), F11 banco della torretta
//   prizrak --dati <cartella>                  altri dati (predefinita: data/ del progetto)
//   prizrak --istantanea <file.bmp>            senza finestra: 3 s di brandeggio sul banco, poi l'istantanea
//   prizrak --istantanea-volo <file.bmp> [s]   senza finestra: s secondi (predefiniti 20) di volo di prova
//   prizrak --da lat,lon,m,prua ...            partenza del volo (metri sul terreno, prua in gradi)
//   prizrak --vista <id> ...                   vista del cockpit dell'istantanea (frontale, alta, carta, sensore, basso,
//                                              console_s, console_d) o esterna (esterna, esterna1, esterna2)
//   prizrak --pagine <s>,<d> ...               pagine degli MFD nell'istantanea: 0–3 a sinistra (CART, NAV, PIAN, RCS) e a
//                                              destra (TV, ARMA, LASER, REG)
//   prizrak --zona <id>[,livello] ...          zona ingrandita nell'istantanea (mfd_d, volo, …; livello 2 o 3)
//   prizrak --attacco ...                      con --da: attacco con la KAB-500L sull'HPI della sezione A
//   prizrak --istantanea-missione <file> [s]   senza finestra: la missione «Porta aperta»; s = 0 il briefing, altrimenti
//                                              s secondi di volo col pilota di prova (o il debriefing, se è finita prima)
//   prizrak --istantanea-debriefing <file>     senza finestra: tutta la missione col pilota di prova, poi il debriefing

#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "banco_prova.hpp"
#include "grafica/tela.hpp"
#include "nucleo/orologio.hpp"
#include "piattaforma/comandi.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/ingressi.hpp"
#include "pilota_prova.hpp"
#include "scena_missione.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {

void salva(Scena& s, const std::string& file, const char* nota) {
    Tela t;
    const auto t0 = std::chrono::steady_clock::now();
    s.disegna(t, 0.0, {{nota}, 0.0});
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    t.salva_bmp(file, s.palette());
    std::printf("%s: %llu passi, impronta %016llX, disegno %.1f ms\n", file.c_str(),
                static_cast<unsigned long long>(s.passi()), static_cast<unsigned long long>(s.impronta()), ms);
}

// Cosa mostra l'istantanea: la vista, le pagine degli MFD, la zona ingrandita
struct SceltaVista {
    std::string vista, zona;
    int pagine[2] = {-1, -1}, livello = 2;
};

// --vista: un id del telaio, oppure «esterna», «esterna1», «esterna2» per le inquadrature della vista esterna
void scegli(VoloProva& v, const SceltaVista& s) {
    if (s.vista.rfind("esterna", 0) == 0) {
        const int n = s.vista.size() > 7 ? s.vista[7] - '0' : 0;
        for (int k = 0; k <= n; ++k) v.scegli_vista("esterna");
    } else if (!s.vista.empty()) {
        v.scegli_vista(s.vista);
    }
    for (int m = 0; m < 2; ++m)
        if (s.pagine[m] >= 0) v.scegli_pagina(m, s.pagine[m]);
    if (!s.zona.empty()) {
        const Rettangolo r = v.cockpit().zona(v.vista(), s.zona);
        for (int k = 2; k <= s.livello; ++k) v.ingrandisci(s.zona, r.x + r.w / 2, r.y + r.h / 2);
    }
}

// Senza finestra, banco: campo medio, un tocco a destra, poi mezzo secondo tenuto in basso
int istantanea_banco(const std::string& dati, const std::string& file) {
    BancoProva banco(dati);
    for (int i = 0; i < 180; ++i) {
        ComandiBanco c;
        c.campo_stretto = i == 0;
        if (i == 10) c.brandeggio.dir_x = 1;
        if (i >= 60 && i < 90) c.brandeggio.dir_y = -1;
        banco.passo(c, 1.0 / 60.0);
    }
    salva(banco, file, "ISTANTANEA SENZA FINESTRA: 180 PASSI DI BRANDEGGIO DI PROVA");
    return 0;
}

// Senza finestra, volo: virata a destra con una tirata, torretta spostata e poi lasciata (si stabilizza sul terreno)
// Con --attacco: SAU in quota, torretta sull'HPI della sezione A, a 5 s laser e baie, sgancio della prima KAB quando
// l'indice di sgancio arriva sul bersaglio, baie chiuse un secondo dopo
int istantanea_volo(const std::string& dati, const std::string& file, double secondi, const std::vector<double>& da,
                    const SceltaVista& vista, bool attacco) {
    VoloProva volo(dati);
    if (da.size() == 4) volo.imposta_partenza(da[0], da[1], da[2], da[3]);
    scegli(volo, vista);
    const int n = static_cast<int>(secondi * 60.0);
    int sganciata = -1;
    for (int i = 0; i < n; ++i) {
        ComandiBanco c;
        c.torretta = i == 0;   // fuori: dopo 4 s l'immagine
        if (da.size() == 4) {
            // dritti verso il punto scelto, torretta sul primo oggetto della difesa (il centro della batteria) o sull'HPI A
            if (i == 1 && volo.difesa() && !volo.difesa()->istanze().empty()) {
                const Istanza* o = &volo.difesa()->istanze().front();
                if (attacco)
                    for (const auto& e : volo.difesa()->elementi())
                        if (e.nome == "HPI della sezione A") o = &volo.difesa()->istanze()[e.istanza];
                volo.punta_torretta_su(o->x, o->y, o->z + (attacco ? 0.0 : 2.0));
            }
            if (i == 2) c.campo_stretto = true;
            if (attacco) {
                c.volo.quota = i == 0;
                if (i == 5 * 60) c.laser = c.baie = true;
                if (sganciata < 0 && volo.kab_rimaste() < 2) sganciata = i;
                const auto sc = volo.scarto_sgancio();
                if (sganciata < 0 && volo.baie_aperte() && sc && *sc >= 0.0) c.sgancio = true;
                if (sganciata >= 0 && i == sganciata + 60) c.baie = true;
            }
        } else {
            c.campo_stretto = i == 0;
            if (i < 40) c.volo.dir_x = 1;
            if (i >= 60 && i < 200) c.volo.dir_y = 1;
            if (i < 90) c.brandeggio.asse_x = 0.6;
            if (i >= 90 && i < 150) c.brandeggio.asse_y = -0.5;
        }
        volo.passo(c, 1.0 / 60.0);
    }
    salva(volo, file, "ISTANTANEA SENZA FINESTRA");
    for (const auto& r : volo.registro()) std::printf("  %5.1f S · %s\n", r.t, r.testo.c_str());
    // tempi di disegno su 60 fotogrammi di volo (vista dal muso e torretta)
    Tela t;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 60; ++i) {
        volo.passo({}, 1.0 / 60.0);
        volo.disegna(t, 0.5, {});
    }
    std::printf("disegno medio su 60 fotogrammi: %.1f ms\n",
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 60.0);
    return 0;
}

// Senza finestra, missione: il briefing (s = 0), il volo col pilota di prova fino a s secondi, o il debriefing (s < 0:
// fino alla fine della missione, al più 15 minuti)
int istantanea_missione(const std::string& dati, const std::string& file, double secondi, const SceltaVista& vista) {
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    scegli(m.volo(), vista);
    PilotaProva pilota;
    if (secondi != 0.0) {
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, 1.0 / 60.0);
        const int n = static_cast<int>((secondi > 0.0 ? secondi : 900.0) * 60.0);
        // il registratore prende l'immagine della torretta mentre si disegna: con una bomba in volo, 6 volte al secondo
        Tela t;
        for (int i = 0; i < n && m.fase() == ScenaMissione::Fase::volo; ++i) {
            m.passo(pilota.comandi(m.volo()), 1.0 / 60.0);
            const auto& im = m.volo().impatti();
            if (i % 10 == 0 && (!m.volo().bombe().empty() || (!im.empty() && m.volo().registrazione().t > m.volo().tempo() - 1.5)))
                m.disegna(t, 1.0, {});
        }
    }
    salva(m, file, "ISTANTANEA DELLA MISSIONE");
    const Missione& mi = m.missione();
    std::printf("fase %d, fine %d, esito %s, voto %d, tempo %.1f s\n", static_cast<int>(m.fase()), static_cast<int>(mi.fine()),
                nome_esito(mi.esito()), mi.voto(), mi.tempo());
    for (const auto& e : mi.cronologia(m.volo())) std::printf("  %s %s\n", mi.dati().orologio(e.t).c_str(), e.testo.c_str());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::string dati = PRIZRAK_DATI_PREDEFINITI, istantanea, istantanea_v, istantanea_m;
        SceltaVista vista;
        double secondi_m = 0.0;
        bool attacco = false;
        double secondi = 20.0;
        std::vector<double> da;   // --da lat,lon,metri_sul_terreno,prua
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--dati" && i + 1 < argc) dati = argv[++i];
            else if (a == "--istantanea" && i + 1 < argc) istantanea = argv[++i];
            else if (a == "--vista" && i + 1 < argc) vista.vista = argv[++i];
            else if (a == "--pagine" && i + 1 < argc) std::sscanf(argv[++i], "%d,%d", &vista.pagine[0], &vista.pagine[1]);
            else if (a == "--zona" && i + 1 < argc) {
                vista.zona = argv[++i];
                if (const auto k = vista.zona.find(','); k != std::string::npos) {
                    vista.livello = std::stoi(vista.zona.substr(k + 1));
                    vista.zona.resize(k);
                }
            } else if (a == "--attacco") attacco = true;
            else if (a == "--da" && i + 1 < argc) {
                std::string v = argv[++i];
                for (std::size_t p = 0; p <= v.size();) {
                    const std::size_t q = std::min(v.find(',', p), v.size());
                    da.push_back(std::stod(v.substr(p, q - p)));
                    p = q + 1;
                }
            } else if (a == "--istantanea-missione" && i + 1 < argc) {
                istantanea_m = argv[++i];
                secondi_m = 0.0;
                if (i + 1 < argc && argv[i + 1][0] != '-') secondi_m = std::stod(argv[++i]);
            } else if (a == "--istantanea-debriefing" && i + 1 < argc) {
                istantanea_m = argv[++i];
                secondi_m = -1.0;
            } else if (a == "--istantanea-volo" && i + 1 < argc) {
                istantanea_v = argv[++i];
                if (i + 1 < argc && argv[i + 1][0] != '-') secondi = std::stod(argv[++i]);
            }
        }
        if (!istantanea.empty()) return istantanea_banco(dati, istantanea);
        if (!istantanea_m.empty()) return istantanea_missione(dati, istantanea_m, secondi_m, vista);
        if (!istantanea_v.empty()) return istantanea_volo(dati, istantanea_v, secondi, da, vista, attacco);

        // i comandi: il file distribuito, o i predefiniti se manca (un file sbagliato invece ferma tutto, con il punto)
        const std::string file_comandi = dati + "/comandi/comandi.toml";
        Comandi comandi = std::filesystem::exists(file_comandi) ? Comandi::carica(file_comandi) : Comandi::predefiniti();
        const RegolazioniBrandeggio regolazioni = comandi.brandeggio;
        Finestra finestra("Prizrak — scene di prova del motore", 2);
        Ingressi ingressi(finestra, std::move(comandi));
        // la missione, se c'è il suo file; altrimenti il volo libero
        const std::string file_missione = dati + "/missioni/porta_aperta.toml";
        auto volo = [&]() -> std::unique_ptr<Scena> {
            if (std::filesystem::exists(file_missione)) return std::make_unique<ScenaMissione>(dati, file_missione, regolazioni);
            return std::make_unique<VoloProva>(dati, regolazioni);
        };
        std::unique_ptr<Scena> scena = volo();
        Orologio orologio(1.0 / 60.0);
        Tela tela;
        double prima = Finestra::secondi(), fps = 0.0;
        int n_istantanea = 0;
        for (;;) {
            const auto ev = ingressi.raccogli();
            if (ev.esci || (ev.indietro && !scena->ingrandita())) break;
            if (ev.cambia_uscita) finestra.cambia_uscita();
            if (ev.scena == 1) scena = std::make_unique<BancoProva>(dati, regolazioni);
            if (ev.scena == 2 && dynamic_cast<BancoProva*>(scena.get())) scena = volo();
            // il mouse a sfera afferra l'immagine della torretta dove la scena la mostra
            ingressi.area_sfera(scena->area_sfera());
            const double ora = Finestra::secondi();
            const double dt = ora - prima;
            prima = ora;
            if (dt > 0) fps += (1.0 / dt - fps) * 0.05;
            const int passi = orologio.avanza(dt);
            for (int i = 0; i < passi; ++i) scena->passo(ingressi.comandi_passo(), orologio.passo());
            scena->disegna(tela, orologio.alfa(), {ingressi.diagnostica(), fps});
            if (ev.istantanea) {
                std::filesystem::create_directories("istantanee");
                const std::string f = "istantanee/scena_" + std::to_string(++n_istantanea) + ".bmp";
                tela.salva_bmp(f, scena->palette());
                std::printf("istantanea: %s\n", f.c_str());
            }
            finestra.presenta(tela, scena->palette());
        }
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "prizrak: %s\n", e.what());
        return 1;
    }
}
