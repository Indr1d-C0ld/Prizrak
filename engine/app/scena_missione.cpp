#include "scena_missione.hpp"
#include "prove.hpp"
#include "tavolo.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <sstream>

#include "grafica/tela.hpp"
#include "nucleo/terreno.hpp"
#include "scena_replay.hpp"
#include "sole.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {
constexpr double BASE_PISTA_PRUA = 60.0, BASE_PISTA_M = 2600.0, CARBURANTE_DECOLLO = 7000.0, DECOLLO_S = 90.0, CROCIERA_M_S = 236.0;   // in luoghi.toml; il resto STIMA
constexpr double BASE_LAT = 50.810, BASE_LON = 10.840;   // Oggetto «Sosna», nel poligono di Ohrdruf: dossier 26. Il volo parte ancora in aria: la pista viene col nodo 58
}  // namespace

namespace {

// la palette del tavolo (data/stile/palette_carta.pal, tools/stile/palette.py, costruisci_carta): sopra la giornata,
// le rampe del legno, del foglio, della foto, le matite, la penna e le tinte della carta


constexpr double G = std::numbers::pi / 180.0;

bool contiene_hpi(const std::vector<std::string>& v) { return std::find(v.begin(), v.end(), "hpi") != v.end(); }


// nel registro le parole sono maiuscole come sull'HUD; nell'analisi battuta a macchina vanno minuscole, tranne le sigle
std::string da_registro(const std::string& s) {
    std::string out, prima;
    std::size_t p = 0;
    while (p < s.size()) {
        std::size_t q = s.find(' ', p);
        if (q == std::string::npos) q = s.size();
        std::string w = s.substr(p, q - p);
        static const char* SIGLE[] = {"KAB-500L", "KAB", "MIM-23B", "HPI", "PAR", "CWAR", "BCC", "ICC", "M35", "A1", "A2", "A3", "B1", "B2", "B3"};
        bool sigla = prima == "SEZIONE" || prima == "sezione";   // «sezione A»
        for (const char* k : SIGLE) sigla = sigla || w == k;
        prima = w;
        if (!sigla)
            for (auto& ch : w) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        out += w;
        if (q < s.size()) out += ' ';
        p = q + 1;
    }
    return out;
}

}  // namespace

ScenaMissione::~ScenaMissione() = default;

ScenaMissione::ScenaMissione(const std::string& d, const std::string& missione, RegolazioniBrandeggio r, const std::string& testo_missione)
    : dati_(d),
      nome_missione_(std::filesystem::path(missione).stem().string()),
      testo_missione_(testo_missione),
      regolazioni_(r),
      impronta_dati_(impronta_dati(d, &impronta_dati_0730_)),
      volo_(std::make_unique<VoloProva>(d, r)),
      carta_(Palette::carica(d + "/stile/palette_carta.pal")),
      macchina_(Carattere::carica(d + "/stile/caratteri/macchina.fnt")),
      stampino_(Carattere::carica(d + "/stile/caratteri/stampino16.fnt")),
      b7_(Carattere::carica(d + "/stile/caratteri/gost_b7.fnt")),
      b10_(Carattere::carica(d + "/stile/caratteri/gost_b10.fnt")),
      b10i_(Carattere::carica(d + "/stile/caratteri/gost_b10i.fnt")),
      a14_(Carattere::carica(d + "/stile/caratteri/gost_a14.fnt")),
      cifre5_(Carattere::carica(d + "/stile/caratteri/gost_cifre5.fnt")) {
    opzioni_.brandeggio = r;
    rapida_.gradino = Gradino::guerra_limitata;   // 0.85: la partita veloce parte dal primo gradino a cui ha missioni
    opzioni_serie_ = opzioni_;
    pagina_opzioni_ = std::make_unique<PaginaOpzioni>(opzioni_, opzioni_serie_);
    dm_ = DatiMissione::carica(missione, volo_->terreno(), testo_missione_);
    if (testo_missione_.empty()) file_missione_ = missione;
    volo_->imposta_altri_siti(dm_.altri_siti);
    // il tavolo: venature del legno a retino (tavola 7)
    // copre tutta la tela; le venature partono dall'angolo della tavola, e sotto i fogli restano le stesse
    legno_.resize(static_cast<std::size_t>(TELA.w) * TELA.h);
    for (int yt = 0; yt < TELA.h; ++yt)
        for (int xt = 0; xt < TELA.w; ++xt) {
            const int x = xt - TAVOLA.x, y = yt - TAVOLA.y;
            const double v = 5.0 + 2.2 * std::sin(y / 7.0 + std::sin(x / 90.0) * 3.0) + (rumore(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y), 7) - 0.5);
            const int k = std::clamp(static_cast<int>(v), 0, 14);
            legno_[static_cast<std::size_t>(yt) * TELA.w + xt] =
                static_cast<std::uint8_t>(tinta::LEGNO + k + ((v - k) * 16.0 > BAYER4[y & 3][x & 3] ? 1 : 0));
        }
    prepara_missione();
}

void ScenaMissione::applica_partenza() {
    // Si parte dalla Sosna o già in aria: dipende dalla missione e dalla regola, e si sa solo decollando (il nastro le regole le mette dopo). Il piano si sposta del tempo per arrivarci
    if (!partenza_salvata_) {
        std::copy(std::begin(dm_.partenza), std::end(dm_.partenza), partenza_carta_);
        tempi_carta_.clear();
        for (const auto& p : dm_.rotta) tempi_carta_.push_back(p.tempo_s);
        finestra_carta_ = dm_.finestra_s;
        partenza_salvata_ = true;
    }
    std::copy(std::begin(partenza_carta_), std::end(partenza_carta_), dm_.partenza);
    da_base_ = dm_.decollo && (!opzioni_.regole.partenza_in_volo || dm_.esercizio.attivo());   // un esercizio che decolla, decolla
    dm_.atterra = da_base_ && !opzioni_.regole.fine_al_punto;
    double anticipo = 0.0;
    if (da_base_) {
        const double G_ = 3.14159265358979 / 180.0;
        double bx = 0.0, by = 0.0;
        volo_->terreno().metri(BASE_LAT, BASE_LON, bx, by);
        const double indietro = BASE_PISTA_M / 2.0 - 150.0;
        const double sx = bx - std::sin(BASE_PISTA_PRUA * G_) * indietro, sy = by - std::cos(BASE_PISTA_PRUA * G_) * indietro;
        volo_->terreno().gradi(sx, sy, dm_.partenza[0], dm_.partenza[1]);
        dm_.partenza[2] = 0.0;
        dm_.partenza[3] = BASE_PISTA_PRUA;
        if (!dm_.rotta.empty()) anticipo = std::max(0.0, std::hypot(dm_.rotta.front().x - sx, dm_.rotta.front().y - sy) / CROCIERA_M_S + DECOLLO_S - tempi_carta_.front());
    }
    for (std::size_t i = 0; i < dm_.rotta.size(); ++i) dm_.rotta[i].tempo_s = tempi_carta_[i] + anticipo;
    dm_.finestra_s = finestra_carta_ + anticipo;
    if (!piano_da_nastro_)
        for (auto& p : piano_)
            if (p.tempo_s >= 0.0) p.tempo_s += anticipo - anticipo_piano_;
    anticipo_piano_ = anticipo;
}

void ScenaMissione::prepara_missione() {
    if (!file_missione_.empty()) testo_missione_.clear();
    partenza_salvata_ = piano_da_nastro_ = false;
    anticipo_piano_ = 0.0;
    // la zona della carta: la rotta, la partenza e i radar della difesa, con un margine
    double px, py;
    volo_->terreno().metri(dm_.partenza[0], dm_.partenza[1], px, py);
    bx0_ = bx1_ = px;
    by0_ = by1_ = py;
    auto allarga = [&](double x, double y) {
        bx0_ = std::min(bx0_, x), bx1_ = std::max(bx1_, x), by0_ = std::min(by0_, y), by1_ = std::max(by1_, y);
    };
    for (const auto& p : piano_originale()) allarga(p.x, p.y);
    if (dm_.decollo) {
        double bx = 0.0, by = 0.0;
        volo_->terreno().metri(BASE_LAT, BASE_LON, bx, by);
        allarga(bx, by);
    }
    // un esercizio che misura qualcosa rispetto all'E-3: sulla carta anche le sue orbite (0.72.2)
    {
        bool awacs = false;
        for (const auto& f : dm_.esercizio.fasi)
            for (const auto& m : f.misure) awacs |= m.cosa == MisuraEsercizio::Cosa::traccia_awacs || m.cosa == MisuraEsercizio::Cosa::aspetto_awacs;
        if (awacs)
            for (const auto& l : volo_->orbite_awacs_a(std::max(stato_.tensione, pavimento_del_volo()), conflitto_acceso() ? guerra_aperta_del_gradino(gradino_del_volo()) : dm_.guerra_nel_foglio))
                for (const auto& q : l) allarga(q[0], q[1]);
    }
    if (volo_->difesa())
        for (const auto& e : volo_->difesa()->elementi())
            if (e.radar >= 0 && e.posto.empty() && !dm_.altri_siti) {
                const Radar& rd = *volo_->difesa()->radar()[static_cast<std::size_t>(e.radar)];
                allarga(rd.x(), rd.y());
            }
    const double m = 0.08 * std::max(bx1_ - bx0_, by1_ - by0_);
    bx0_ -= m, bx1_ += m, by0_ -= m, by1_ += m;
    limiti_carta_ = {bx0_, by0_, bx1_, by1_};
    vista_briefing_ = vista_iniziale(CARTA_BRIEFING);
    piano_ = piano_originale();
    // i tempi dei punti nuovi: la velocità media della rotta della missione
    double lung = 0.0, xp = px, yp = py;
    for (const auto& p : dm_.rotta) {
        lung += std::hypot(p.x - xp, p.y - yp);
        xp = p.x, yp = p.y;
    }
    if (!dm_.rotta.empty() && dm_.rotta.back().tempo_s > 0.0) volo_->imposta_velocita_piano(lung / dm_.rotta.back().tempo_s);
    if (!decollo_da_nastro_) carico_consigliato_di_serie();
    nuova();
}

double ScenaMissione::carburante_al_decollo() const {
    // 0.91 (regola rifornimento_091): il foglio può scrivere il carburante del decollo (es17 ed es18 partono con 3000 kg)
    if (da_base_ && opzioni_.regole.rifornimento_091 && opzioni_.regole.rifornimento_090 && dm_.carburante_partenza_kg > 0.0) return dm_.carburante_partenza_kg;
    return da_base_ ? CARBURANTE_DECOLLO : 4650.0;
}

void ScenaMissione::uscita_dei_nastri_vecchi() {
    if (dm_.uscita_vecchia[0] == 0.0 || dm_.rotta.empty()) return;
    PuntoRotta& u = dm_.rotta.back();
    u.lat = dm_.uscita_vecchia[0], u.lon = dm_.uscita_vecchia[1];
    volo_->terreno().metri(u.lat, u.lon, u.x, u.y);
    prepara_missione();
}

void ScenaMissione::apri_scelta() {
    ordini_.clear();
    std::vector<std::filesystem::path> file;
    for (const auto& e : std::filesystem::directory_iterator(dati_ + "/missioni"))
        if (e.path().extension() == ".toml") file.push_back(e.path());
    // le missioni dell'editor (non le partite veloci, che sono tante): dopo quelle del gioco. Dalla 0.89.1 tutte, a pagine
    const std::size_t del_gioco = file.size();
    if (std::filesystem::exists(cartella_missioni()))
        for (const auto& e : std::filesystem::directory_iterator(cartella_missioni()))
            if (e.path().extension() == ".toml" && e.path().stem().string().rfind("rapida_", 0) != 0) file.push_back(e.path());
    for (std::size_t k = 0; k < file.size(); ++k) {
        const std::filesystem::path& f = file[k];
        DatiMissione q;
        try {
            q = DatiMissione::carica(f.string(), volo_->terreno());
        } catch (const std::exception& e) {
            if (f.parent_path() == std::filesystem::path(dati_ + "/missioni")) throw;
            continue;   // un file messo a mano fra quelle dell'editor, e sbagliato: non è un ordine
        }
        if (q.compiti.attivo() && !opzioni_.regole.compiti_087) continue;   // 0.87: senza la regola quei fogli non hanno un obiettivo
        if (!q.compiti.voli.empty() && !opzioni_.regole.fascicolo_096) continue;   // 0.96: i fogli coi voli dichiarati (T11, T13) vogliono la regola
        if (q.ricognizione.attivo && !ricognizione_accesa()) continue;   // 1.5.0: i fogli di ricognizione vogliono la regola ricognizione_109
        VoceOrdine o;
        o.guerra = q.guerra_nel_foglio;
        o.dell_editor = k >= del_gioco;
        o.conflitto = q.conflitto;
        o.file = f.string(), o.nome = q.nome, o.sommario = q.sommario, o.difficolta = q.difficolta, o.ordine = q.ordine, o.altri_siti = q.altri_siti;
        o.posto = q.posto, o.colonna = q.colonna, o.luogo = q.luogo, o.primari = q.primari, o.mezzi = q.mezzi, o.strutture = q.strutture, o.punto = q.punto_raggio_m > 0.0;
        ordini_.push_back(std::move(o));
    }
    // per numero d'ordine; quelle dell'editor dopo tutte quelle del gioco, anche con un numero più basso (una copia di «Porta aperta» resta 9),
    // e fra loro per numero e poi per file, perché l'ordine della cartella non è sempre lo stesso. Fino alla 0.89.0 si tenevano le prime dieci
    std::sort(ordini_.begin(), ordini_.end(), [](const VoceOrdine& a, const VoceOrdine& b) {
        if (a.dell_editor != b.dell_editor) return b.dell_editor;
        if (a.ordine != b.ordine) return a.ordine < b.ordine;
        return a.file < b.file;
    });
    if (ordini_.size() < 2) {
        ordini_.clear();
        return;
    }
    ordine_scelto_ = std::clamp(ordine_scelto_, 0, static_cast<int>(ordini_.size()) - 1);   // una missione dell'editor tolta nel frattempo
    carica_stato();
    carica_opzioni();
    aggiorna_ordini();
    // 0.85: la situazione di partenza è quella dell'ordine scelto (il primo: «Porta aperta», guerra convenzionale), mai sotto lo stato del mondo;
    // se a quel gradino l'ordine scelto non c'è, il primo gradino più su a cui c'è. Così la scheda si apre sempre su un ordine che si può volare
    {
        const Conflitto& c = ordini_[static_cast<std::size_t>(std::clamp(ordine_scelto_, 0, static_cast<int>(ordini_.size()) - 1))].conflitto;
        Gradino g = c.di_serie;
        if (!c.piu_vicino(c.di_serie, situazione_minima(), g)) g = situazione_minima();
        situazione_ = std::max(g, situazione_minima());
    }
    // 0.87 (regola compiti_087; scelta dichiarata nella consegna del nodo): ora che la guerra fredda e la crisi hanno ordini loro, la scheda si
    // apre sulla situazione più bassa che il mondo lascia, se lì c'è almeno un ordine, e la riga scelta va sul primo ordine offerto. È dove il
    // gioco abita (docs/10 §6.1). Se lì non c'è niente (un teatro in guerra aperta, o la regola spenta) resta la scelta della 0.85
    if (opzioni_.regole.compiti_087) {
        const Gradino basso = situazione_minima();
        for (int i = 0; i < static_cast<int>(ordini_.size()); ++i)
            if (ordini_[static_cast<std::size_t>(i)].conflitto.ammette(basso)) {
                situazione_ = basso;
                ordine_scelto_ = i;
                break;
            }
    }
    fase_ = Fase::scelta;
}

Gradino ScenaMissione::gradino_del_volo() const {
    if (stato_.guerra_aperta || guerra_forzata_) return Gradino::guerra_convenzionale;
    if (dm_.gradino == Gradino::guerra_fredda && std::max(stato_.tensione, dm_.tensione_minima) >= 1.0) return Gradino::crisi;
    return dm_.gradino;
}

void ScenaMissione::cambia_avversario(int verso) {
    // 0.92: quattro livelli in fila, senza giro: dall'addestramento allo scelto
    imposta_avversario(static_cast<Qualita>(std::clamp(static_cast<int>(avversario_) + verso, 0, N_QUALITA - 1)));
}

void ScenaMissione::cambia_situazione(int verso) {
    const int minimo = static_cast<int>(situazione_minima());
    situazione_ = static_cast<Gradino>(std::clamp(static_cast<int>(situazione_) + verso, minimo, N_GRADINI - 1));
    // la riga scelta resta su un ordine offerto, se ce n'è uno: 0.89.1, prima sulla pagina che si vede, poi dal principio (e la pagina la segue)
    if (ordini_.empty() || ordine_offerto(ordine_scelto_)) return;
    const int n = static_cast<int>(ordini_.size()), da = pagina_ordini() * RIGHE_PAGINA_ORDINI, a = std::min(da + RIGHE_PAGINA_ORDINI, n);
    for (int i = da; i < a; ++i)
        if (ordine_offerto(i)) {
            ordine_scelto_ = i;
            return;
        }
    for (int i = 0; i < n; ++i)
        if (ordine_offerto(i)) {
            ordine_scelto_ = i;
            return;
        }
}

void ScenaMissione::volta_pagina_ordini(int verso) {
    if (ordini_.empty()) return;
    const int p = std::clamp(pagina_ordini() + verso, 0, pagine_ordini() - 1);
    if (p == pagina_ordini()) return;
    const int n = static_cast<int>(ordini_.size()), da = p * RIGHE_PAGINA_ORDINI, a = std::min(da + RIGHE_PAGINA_ORDINI, n);
    ordine_scelto_ = da;
    for (int i = da; i < a; ++i)
        if (ordine_offerto(i)) {
            ordine_scelto_ = i;
            break;
        }
}

std::string ScenaMissione::testo_riga_ordine(int i) const {
    const VoceOrdine& o = ordini_[static_cast<std::size_t>(i)];
    return std::to_string(i % RIGHE_PAGINA_ORDINI + 1) + ".  № " + std::to_string(o.ordine) + "  " + o.nome;
}

std::string ScenaMissione::etichetta_ordine(int i) const {
    const VoceOrdine& o = ordini_[static_cast<std::size_t>(i)];
    // la missione dell'editor lo dice sempre (l'editor scrive «DALL'EDITOR» solo se la difficoltà era vuota o della partita veloce)
    if (!o.dell_editor || o.difficolta.find("EDITOR") != std::string::npos) return o.difficolta;
    const std::string e = o.difficolta.empty() ? std::string("DALL'EDITOR") : "DALL'EDITOR · " + o.difficolta;
    // se col nome non ci sta (una copia d'un ordine con la difficoltà lunga), resta la sola provenienza
    return b10_.misura(testo_riga_ordine(i)) + 12 + b7_.misura(e) > riga_ordine(i).w - 12 ? std::string("DALL'EDITOR") : e;
}

std::string ScenaMissione::sommario_ordine(int i) const {
    // quelli del gioco ci stanno (lo misura una prova); uno scritto con l'editor può essere lungo: si taglia sulla larghezza vera, coi puntini
    std::string s = ordini_[static_cast<std::size_t>(i)].sommario;
    const int w = riga_ordine(i).w - 12;
    if (b10i_.misura(s) <= w) return s;
    while (!s.empty() && b10i_.misura(s + "...") > w) {
        unsigned char c = 0;
        do {   // un carattere intero, non un byte: si tolgono le continuazioni fino al primo byte
            c = static_cast<unsigned char>(s.back());
            s.pop_back();
        } while (!s.empty() && (c & 0xC0) == 0x80);
    }
    return s + "...";
}

void ScenaMissione::applica_quando() {
    if (stato_.sortite > 0) dm_.quando(stato_.orologio_h());
}

void ScenaMissione::imposta_stato(StatoTeatro s) {
    stato_ = std::move(s);
    applica_quando();
    volo_->imposta_stato(stato_);
    if (!ordini_.empty()) aggiorna_ordini();
}

void ScenaMissione::aggiorna_ordini() {
    using G = StatoTeatro::Genere;
    for (auto& o : ordini_) o.gia_fuori_uso = false, o.riparato_fra_h = 0.0;
    chiede_nuova_guerra_ = false;
    if (stato_.vuoto()) return;
    // per contare gli elementi di ogni obiettivo serve tutto il teatro acceso
    volo_->imposta_altri_siti(true);
    for (auto& o : ordini_) {
        if (o.punto) continue;   // un punto sul terreno non si rompe
        int servono = 0;
        if (!o.colonna.empty()) servono = o.mezzi;
        else if (!o.luogo.empty()) servono = o.strutture;
        else if (volo_->difesa())
            for (const auto& e : volo_->difesa()->elementi())
                if (e.posto == o.posto && std::find(o.primari.begin(), o.primari.end(), e.ruolo) != o.primari.end()) ++servono;
        const auto persi = [&](const StatoTeatro& st) {
            int n = 0;
            for (const auto& p : st.perdite) {
                if (!o.colonna.empty()) n += p.genere == G::mezzo && p.posto == o.colonna;
                else if (!o.luogo.empty()) n += p.genere == G::struttura && p.posto == o.luogo && p.ruolo != "leggero";
                else n += p.genere == G::elemento && p.posto == o.posto && std::find(o.primari.begin(), o.primari.end(), p.ruolo) != o.primari.end();
            }
            return n;
        };
        if (servono <= 0 || persi(stato_) < servono) continue;
        o.gia_fuori_uso = true;
        // fra quanto: si fa passare il tempo su una copia, con le squadre che ci sono. −1: non torna, senza ricambi o senza squadre
        o.riparato_fra_h = -1.0;
        StatoTeatro copia = stato_;
        for (int h = 1; h <= 1500; ++h) {
            copia.avanza(1.0);
            if (persi(copia) < servono) {
                o.riparato_fra_h = h;
                break;
            }
        }
    }
    volo_->imposta_altri_siti(dm_.altri_siti);
}

void ScenaMissione::salva_stato() const {
    if (cartella_replay_.empty()) return;
    try {
        std::filesystem::create_directories(cartella_replay_);
        std::ofstream f(cartella_replay_ + "/teatro.txt");
        f << PRIZRAK_VERSIONE << '\n' << stato_.in_testo();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "prizrak: %s\n", e.what());
    }
}

void ScenaMissione::carica_opzioni() {
    if (!cartella_replay_.empty()) opzioni_ = Opzioni::leggi(cartella_replay_ + "/opzioni.txt", opzioni_serie_);
    regolazioni_ = opzioni_.brandeggio;
    volo_->regolazioni_brandeggio(regolazioni_);
    volo_->grafica(opzioni_.grafica);
}

void ScenaMissione::applica_opzioni() {
    regolazioni_ = opzioni_.brandeggio;
    volo_->regolazioni_brandeggio(regolazioni_);
    volo_->grafica(opzioni_.grafica);
    if (cartella_replay_.empty()) return;
    try {
        opzioni_.scrivi(cartella_replay_ + "/opzioni.txt");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "prizrak: %s\n", e.what());
    }
}

void ScenaMissione::cambia_aiuti() {
    opzioni_.aiuti = !opzioni_.aiuti;
    avviso_aiuti_ = 120;
    applica_opzioni();
}

void ScenaMissione::usa_comandi(ServiziIngressi* s, const Comandi& attuali, const Comandi& serie) {
    comandi_ = attuali;
    servizi_ = s;
    pagina_opzioni_->collega(s, &comandi_, serie, cartella_replay_);
}

void ScenaMissione::comandi_pausa(const ComandiBanco& c) {
    static constexpr int RIGHE = 4;
    const auto scegli = [&](int riga) {
        if (riga == 0) {
            in_pausa_ = false;
        } else if (riga == 1) {
            pagina_opzioni_->apri();
            torna_da_opzioni_ = Fase::volo;
            fase_ = Fase::opzioni;
        } else if (riga == 2) {
            in_pausa_ = false;
            chiudi_volo_ = true;
        } else {
            chiede_uscita_ = true;
        }
    };
    if (c.pausa || c.indietro) {
        in_pausa_ = false;
        return;
    }
    if (c.opzioni) {
        scegli(1);
        return;
    }
    if (c.volo.dir_y != 0 && dir_pausa_ == 0) riga_pausa_ = std::clamp(riga_pausa_ + (c.volo.dir_y > 0 ? 1 : -1), 0, RIGHE - 1);
    dir_pausa_ = c.volo.dir_y;
    if (c.conferma) scegli(riga_pausa_);
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro && c.clic.x >= X_PAUSA && c.clic.x < X_PAUSA + L_PAUSA && c.clic.y >= Y_PAUSA)
        if (const int r = (c.clic.y - Y_PAUSA) / H_RIGA_PAUSA; r < RIGHE) scegli(r);
}

void ScenaMissione::disegna_pausa(Tela& t) {
    // Il volo resta sotto, velato: si vede dov'eri
    for (int y = 0; y < t.altezza(); ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = 0; x < t.larghezza(); ++x)
            if (BAYER4[y & 3][x & 3] < 9) riga[x] = static_cast<std::uint8_t>(blocco::NERI);
    }
    static constexpr const char* VOCI[4] = {"RIPRENDI", "OPZIONI", "CHIUDI IL VOLO", "ESCI DAL GIOCO"};
    t.rettangolo_pieno(X_PAUSA - 10, Y_PAUSA - 34, L_PAUSA + 20, 4 * H_RIGA_PAUSA + 44, blocco::NERI);
    t.cornice(X_PAUSA - 10, Y_PAUSA - 34, L_PAUSA + 20, 4 * H_RIGA_PAUSA + 44, blocco::AMBRA + 6);
    b10_.disegna(t, X_PAUSA + L_PAUSA / 2, Y_PAUSA - 24, "PAUSA", blocco::AMBRA + 7, Allinea::centro);
    for (int i = 0; i < 4; ++i) {
        const int y = Y_PAUSA + i * H_RIGA_PAUSA;
        if (i == riga_pausa_) t.cornice(X_PAUSA, y, L_PAUSA, H_RIGA_PAUSA - 3, blocco::AMBRA + 7);
        b7_.disegna(t, X_PAUSA + L_PAUSA / 2, y + 6, VOCI[i], blocco::NERI + 7, Allinea::centro);
    }
}

const char* ScenaMissione::brano() const {
    switch (fase_) {
        case Fase::scelta: case Fase::opzioni: case Fase::rapida: case Fase::editor: case Fase::addestramento: return "tema";
        case Fase::briefing: case Fase::carico: return "briefing";
        case Fase::replay: return nullptr;
        case Fase::debriefing: {
            if (!missione_) return "tema";
            const EsitoMissione e = missione_->esito();
            return e == EsitoMissione::riuscita ? "vittoria" : e == EsitoMissione::fallita ? "sconfitta" : "briefing";
        }
        case Fase::volo: {
            // Furtiva finché nessuno ti ha agganciato; poi azione, e resta per mezzo minuto: la musica non deve inseguire una spia che lampeggia
            const double ora = static_cast<double>(volo_->passi()) / 60.0;
            if (volo_->in_pericolo()) azione_fino_s_ = ora + 30.0;
            return ora < azione_fino_s_ ? "azione" : "furtivo";
        }
    }
    return nullptr;
}

void ScenaMissione::cambia_uscita() {
    opzioni_.uscita_nitida = !opzioni_.uscita_nitida;
    applica_opzioni();
}

void ScenaMissione::carica_stato() {
    // le voci del catalogo sono per indice: lo stato di un'altra versione non vale
    if (cartella_replay_.empty()) return;
    std::ifstream f(cartella_replay_ + "/teatro.txt");
    std::string versione;
    if (!f || !std::getline(f, versione) || versione != PRIZRAK_VERSIONE) return;
    std::ostringstream o;
    o << f.rdbuf();
    stato_ = StatoTeatro::da_testo(o.str());
}

void ScenaMissione::scegli_ordine(int i) {
    da_addestramento_ = false;
    const VoceOrdine& o = ordini_[static_cast<std::size_t>(i)];
    nome_missione_ = std::filesystem::path(o.file).stem().string();
    dm_ = DatiMissione::carica(o.file, volo_->terreno());
    if (dm_.conflitto.ammette(situazione_)) dm_.gradino = situazione_;   // 0.85: la situazione scelta sulla scheda
    dm_.avversario = avversario_;   // 0.92: e l'avversario scelto sulla scheda
    foglio_regole_ = false;
    file_missione_ = o.file;
    applica_quando();
    volo_->imposta_altri_siti(dm_.altri_siti);
    volo_->imposta_stato(stato_);
    foto_.clear();
    prepara_missione();
    fase_ = Fase::briefing;
}

void ScenaMissione::disegna_opzioni(Tela& t) {
    const Rettangolo& fo = FOGLIO_SCHEDA;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    ombra_e_foglio(t, FOGLIO_SCHEDA, tinta::FOGLIO + 13);
    a14_.disegna(t, mezzo_x(fo), fo.y + 10, "OPZIONI", tinta::S_NERO, Allinea::centro);
    const PaginaOpzioni& g = *pagina_opzioni_;
    static constexpr const char* LINGUETTE[PaginaOpzioni::N_SCHEDE] = {"GENERALE", "GRAFICA", "IMMAGINE", "VOLO", "MONDO", "TORRETTA", "TASTI", "JOYSTICK"};
    for (int k = 0; k < PaginaOpzioni::N_SCHEDE; ++k) {
        const Rettangolo r = PaginaOpzioni::linguetta(k);
        const bool qui = g.scheda() == k;
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, static_cast<std::uint8_t>(qui ? tinta::FOGLIO + 15 : tinta::FOGLIO + 8));
        t.cornice(r.x, r.y, r.w, r.h, qui ? tinta::MATITA_ROSSA : tinta::GRAFITE + 1);
        b7_.disegna(t, r.x + r.w / 2, r.y + 4, LINGUETTE[k], tinta::S_NERO, Allinea::centro);
    }
    const auto a_capo = [&](const std::string& testo, int y) {
        std::string riga;
        for (std::size_t p = 0; p <= testo.size();) {
            const std::size_t q = std::min(testo.find(' ', p), testo.size());
            const std::string parola = testo.substr(p, q - p), prova = riga.empty() ? parola : riga + " " + parola;
            if (!riga.empty() && b7_.misura(prova) > fo.w - 40) {
                b7_.disegna(t, fo.x + 20, y, riga, tinta::GRAFITE);
                y += 11;
                riga = parola;
            } else {
                riga = prova;
            }
            p = q + 1;
        }
        if (!riga.empty()) b7_.disegna(t, fo.x + 20, y, riga, tinta::GRAFITE);
    };
    const auto bottone = [&](const Rettangolo& r, const std::string& nome) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        t.cornice(r.x, r.y, r.w, r.h, tinta::S_NERO);
        b7_.disegna(t, r.x + r.w / 2, r.y + 5, nome, tinta::S_NERO, Allinea::centro);
    };
    bottone(PaginaOpzioni::TORNA, "TORNA: ESC");
    const bool sui_comandi = g.scheda() == PaginaOpzioni::comandi || g.scheda() == PaginaOpzioni::joystick;
    bottone(PaginaOpzioni::SERIE, "VALORI DI SERIE");
    if (sui_comandi) {
        bottone(PaginaOpzioni::PROFILO, "< " + g.nome_profilo() + " >");
        bottone(PaginaOpzioni::COPIA, "SALVA COPIA");
        bottone(PaginaOpzioni::MASCHERINA, "MASCHERINA");
    } else {
        b7_.disegna(t, mezzo_x(fo), fo.y + 413, "RESTANO PER LA PROSSIMA VOLTA", tinta::GRAFITE, Allinea::centro);
    }
    if (sui_comandi && !g.collegata()) {
        a_capo("I COMANDI SI CAMBIANO DAL GIOCO IN FINESTRA.", fo.y + 178);
        return;
    }
    if (g.scheda() == PaginaOpzioni::comandi) {
        // la lista di tutte le azioni, con due colonne
        const Rettangolo& lista = PaginaOpzioni::LISTA;
        const int xt = PaginaOpzioni::X_TASTO, xp = PaginaOpzioni::X_PULSANTE, y0 = PaginaOpzioni::Y_LISTA, h = PaginaOpzioni::ALTEZZA_RIGA;
        b7_.disegna(t, fo.x + 20, y0 - 12, "AZIONE", tinta::MATITA_ROSSA);
        b7_.disegna(t, xt, y0 - 12, "TASTO", tinta::MATITA_ROSSA);
        b7_.disegna(t, xp, y0 - 12, "PULSANTE", tinta::MATITA_ROSSA);
        const auto righe = g.righe_comandi();
        for (int i = g.prima_riga(); i < static_cast<int>(righe.size()) && i < g.prima_riga() + PaginaOpzioni::RIGHE_VISTE; ++i) {
            const auto& r = righe[static_cast<std::size_t>(i)];
            const int y = y0 + (i - g.prima_riga()) * h;
            if (i == g.riga_scelta()) {
                t.rettangolo_pieno(lista.x, y, lista.w, h - 1, tinta::FOGLIO + 15);
                t.cornice(lista.x, y, lista.w, h - 1, tinta::MATITA_ROSSA);
            }
            b7_.disegna(t, fo.x + 20, y + 3, r.nome, tinta::S_NERO);
            const bool attesa = i == g.riga_scelta() && g.in_cattura();
            const auto tasto = attesa && g.cattura() == PaginaOpzioni::Cattura::tasto ? std::string("PREMI...") : r.tasti.empty() ? std::string("-") : r.tasti;
            const auto puls = attesa && g.cattura() == PaginaOpzioni::Cattura::pulsante ? std::string("PREMI...") : r.pulsanti.empty() ? std::string("-") : r.pulsanti;
            b7_.disegna(t, xt, y + 3, tasto.size() > 22 ? tasto.substr(0, 21) + "." : tasto, attesa ? tinta::MATITA_ROSSA : tinta::S_NERO);
            b7_.disegna(t, xp, y + 3, puls.size() > 20 ? puls.substr(0, 19) + "." : puls, attesa ? tinta::MATITA_ROSSA : tinta::S_NERO);
        }
        // quanto della lista si vede
        const int n = std::max(static_cast<int>(righe.size()), 1), tot = PaginaOpzioni::RIGHE_VISTE * h;
        t.rettangolo_pieno(destra(lista) - 2, y0 + tot * g.prima_riga() / n, 2, std::max(tot * PaginaOpzioni::RIGHE_VISTE / n, 4), tinta::GRAFITE);
        a_capo(!g.messaggio().empty() ? g.messaggio() : g.in_cattura() ? "PREMI IL TASTO O IL PULSANTE. ESC ANNULLA, BACKSPACE TOGLIE QUELLI CHE HA." : "CLIC SU UNA RIGA: NELLA COLONNA TASTO PER LA TASTIERA, IN QUELLA PULSANTE PER IL JOYSTICK. ROTELLA O FRECCE PER SCORRERE.", fo.y + 370);
        b7_.disegna(t, fo.x + 20, fo.y + 394, "LA MASCHERINA DA STAMPARE SI RIFÀ DA SOLA: REPLAY/MASCHERINE/", tinta::GRAFITE);
        return;
    }
    const int sotto = g.sotto_il_puntatore(), scelta = sotto >= 0 ? sotto : g.scelta();
    for (std::size_t i = 0; i < g.voci().size(); ++i) {
        const auto& v = g.voci()[i];
        if (v.scheda != g.scheda()) continue;
        if (!v.sezione.empty()) {
            b7_.disegna(t, v.r.x + 2, v.r.y - 11, v.sezione, tinta::MATITA_ROSSA);
            t.rettangolo_pieno(v.r.x, v.r.y - 2, v.r.w, 1, tinta::GRAFITE + 1);
        }
        if (static_cast<int>(i) == scelta) {
            t.rettangolo_pieno(v.r.x, v.r.y, v.r.w, v.r.h - 1, tinta::FOGLIO + 15);
            t.cornice(v.r.x, v.r.y, v.r.w, v.r.h - 1, tinta::MATITA_ROSSA);
        }
        b7_.disegna(t, v.r.x + 6, v.r.y + 4, v.nome, tinta::S_NERO);
        b7_.disegna(t, PaginaOpzioni::X_VALORE + 5, v.r.y + 4, "<", tinta::GRAFITE);
        const bool attesa = g.cattura() == PaginaOpzioni::Cattura::asse && static_cast<int>(i) == g.scelta();
        b7_.disegna(t, (PaginaOpzioni::X_VALORE + PaginaOpzioni::X_FINE) / 2, v.r.y + 4, attesa ? std::string("MUOVI...") : v.valore(), attesa ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
        b7_.disegna(t, PaginaOpzioni::X_FINE - 10, v.r.y + 4, ">", tinta::GRAFITE);
    }
    const Rettangolo pr = PaginaOpzioni::PROVA, cu = PaginaOpzioni::CURVA;
    if (g.scheda() == PaginaOpzioni::volo || g.scheda() == PaginaOpzioni::mondo) {
        // che cosa vola adesso, e che cosa volerà: si vede a colpo d'occhio se il volo è standard
        b7_.disegna(t, pr.x, pr.y - 12, "IL PROSSIMO DECOLLO", tinta::MATITA_ROSSA);
        const std::string dif = g.opzioni().regole.standard() ? "REGOLE VERE." : "NON STANDARD: " + g.opzioni().regole.differenze() + ".";
        std::string riga;
        int yr = pr.y;
        for (std::size_t p = 0; p <= dif.size();) {
            const std::size_t q = std::min(dif.find(' ', p), dif.size());
            const std::string parola = dif.substr(p, q - p), prova = riga.empty() ? parola : riga + " " + parola;
            if (!riga.empty() && b7_.misura(prova) > pr.w) {
                b7_.disegna(t, pr.x, yr, riga, tinta::S_NERO);
                yr += 11;
                riga = parola;
            } else {
                riga = prova;
            }
            p = q + 1;
        }
        if (!riga.empty()) b7_.disegna(t, pr.x, yr, riga, tinta::S_NERO);
        b7_.disegna(t, pr.x, fo.y + 338, "UN VOLO NON STANDARD LO DICE", tinta::GRAFITE);
        b7_.disegna(t, pr.x, fo.y + 349, "IL DEBRIEFING, E IL NASTRO LO RIFÀ", tinta::GRAFITE);
    }
    if (g.scheda() == PaginaOpzioni::torretta) {
        // la prova del comando, con la legge vera: la mira si muove come in volo
        b7_.disegna(t, pr.x, pr.y - 12, "PROVA DEL COMANDO", tinta::MATITA_ROSSA);
        t.rettangolo_pieno(pr.x, pr.y, pr.w, pr.h, tinta::FOGLIO + 8);
        t.cornice(pr.x, pr.y, pr.w, pr.h, tinta::S_NERO);
        for (int k = 1; k < 4; ++k) {
            t.rettangolo_pieno(pr.x + pr.w * k / 4, pr.y + 1, 1, pr.h - 2, tinta::FOGLIO + 5);
            t.rettangolo_pieno(pr.x + 1, pr.y + pr.h * k / 4, pr.w - 2, 1, tinta::FOGLIO + 5);
        }
        const int rx = pr.x + pr.w / 2 + static_cast<int>(std::lround(g.prova_x() * pr.w)), ry = pr.y + pr.h / 2 - static_cast<int>(std::lround(g.prova_y() * pr.w));
        t.rettangolo_pieno(std::clamp(rx - 7, pr.x + 1, pr.x + pr.w - 2), std::clamp(ry, pr.y + 1, pr.y + pr.h - 2), std::min(15, pr.x + pr.w - 1 - std::clamp(rx - 7, pr.x + 1, pr.x + pr.w - 2)), 1, tinta::MATITA_ROSSA);
        t.rettangolo_pieno(std::clamp(rx, pr.x + 1, pr.x + pr.w - 2), std::clamp(ry - 7, pr.y + 1, pr.y + pr.h - 2), 1, std::min(15, pr.y + pr.h - 1 - std::clamp(ry - 7, pr.y + 1, pr.y + pr.h - 2)), tinta::MATITA_ROSSA);
        b7_.disegna(t, pr.x, pr.y + pr.h + 3, "TASTIERINO, STICK O MOUSE QUI DENTRO", tinta::S_NERO);
        b7_.disegna(t, pr.x, pr.y + pr.h + 13, "ADESSO " + numero(g.velocita_prova(), 2) + " CAMPI/S", tinta::S_NERO);
        // la curva dell'asse: la stessa legge, per ogni deflessione
        b7_.disegna(t, cu.x, cu.y - 12, "CURVA DELL'ASSE", tinta::MATITA_ROSSA);
        t.rettangolo_pieno(cu.x, cu.y, cu.w, cu.h, tinta::FOGLIO + 8);
        t.cornice(cu.x, cu.y, cu.w, cu.h, tinta::S_NERO);
        const double massimo = std::max(g.velocita_asse(1.0), 0.01);
        for (int x = 1; x < cu.w - 1; ++x) {
            const double v = g.velocita_asse(static_cast<double>(x) / (cu.w - 2)) / massimo;
            t.rettangolo_pieno(cu.x + x, cu.y + cu.h - 2 - static_cast<int>(std::lround(v * (cu.h - 4))), 1, 2, tinta::PENNA + 1);
        }
        b7_.disegna(t, cu.x, cu.y + cu.h + 3, "DEFLESSIONE 0-1, FINO A " + numero(massimo, 2) + " CAMPI/S", tinta::S_NERO);
    }
    if (g.scheda() == PaginaOpzioni::joystick) {
        // quel che il dispositivo dice in questo momento: si vede se l'asse è quello giusto
        b7_.disegna(t, fo.x + 20, fo.y + 50, g.profilo_del_joystick(), tinta::S_NERO);
        const auto d = g.dispositivi();
        b7_.disegna(t, pr.x, fo.y + 66, "ASSI, ADESSO", tinta::MATITA_ROSSA);
        if (!d.empty()) {
            const auto& q = d.front();
            for (std::size_t a = 0; a < q.assi.size() && a < 8; ++a) {
                const int y = fo.y + 78 + static_cast<int>(a) * 14;
                b7_.disegna(t, pr.x, y, std::to_string(a), tinta::S_NERO);
                t.rettangolo_pieno(pr.x + 12, y, 160, 9, tinta::FOGLIO + 8);
                t.cornice(pr.x + 12, y, 160, 9, tinta::GRAFITE + 1);
                const int v = static_cast<int>(std::lround(q.assi[a] * 79.0));
                t.rettangolo_pieno(pr.x + 92 + std::min(v, 0), y + 1, std::max(std::abs(v), 1), 7, tinta::PENNA + 1);
            }
            int y = fo.y + 78 + static_cast<int>(std::min<std::size_t>(q.assi.size(), 8)) * 14 + 8;
            b7_.disegna(t, pr.x, y, "PULSANTI, ADESSO", tinta::MATITA_ROSSA);
            y += 12;
            for (std::size_t b = 0; b < q.pulsanti.size() && b < 32; ++b) {
                const int bx = pr.x + static_cast<int>(b % 8) * 22, by = y + static_cast<int>(b / 8) * 14;
                if (q.pulsanti[b]) t.rettangolo_pieno(bx, by, 20, 12, tinta::MATITA_ROSSA);
                t.cornice(bx, by, 20, 12, tinta::GRAFITE + 1);
                b7_.disegna(t, bx + 10, by + 3, std::to_string(b + 1), q.pulsanti[b] ? tinta::FOGLIO + 15 : tinta::S_NERO, Allinea::centro);
            }
            y += 14 * static_cast<int>((std::min<std::size_t>(q.pulsanti.size(), 32) + 7) / 8) + 6;
            b7_.disegna(t, pr.x, y, "CAPPELLO " + std::string(q.cappello_y > 0 ? "SU" : q.cappello_y < 0 ? "GIÙ" : "") + std::string(q.cappello_x > 0 ? " DESTRA" : q.cappello_x < 0 ? " SINISTRA" : ""), tinta::S_NERO);
        }
    }
    a_capo(!g.messaggio().empty() ? g.messaggio() : g.cattura() == PaginaOpzioni::Cattura::asse ? "MUOVI L'ASSE FINO IN FONDO. ESC ANNULLA, BACKSPACE LO TOGLIE." : g.voci()[static_cast<std::size_t>(scelta)].descrizione, fo.y + 374);
}

void ScenaMissione::disegna_scelta(Tela& t) {
    const Rettangolo& fo = FOGLIO_SCHEDA;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    ombra_e_foglio(t, FOGLIO_SCHEDA, tinta::FOGLIO + 13);
    stampino_.disegna(t, mezzo_x(fo), fo.y + 12, dm_.timbro.empty() ? "SEGЯETISSIMO" : dm_.timbro, tinta::PENNA + 1, Allinea::centro);
    a14_.disegna(t, mezzo_x(fo), fo.y + 30, "ORDINI", tinta::S_NERO, Allinea::centro);
    {
        // 0.85: la situazione, battuta a macchina in testa al foglio. Si cambia con le frecce o con un clic a sinistra o a destra; sotto lo stato del
        // mondo non si scende, e quando il mondo non lascia scelta la riga lo mostra soltanto
        const Rettangolo& r = RIGA_SITUAZIONE;
        const int minimo = static_cast<int>(situazione_minima()), qui = static_cast<int>(situazione_);
        std::string nome = nome_gradino(situazione_);
        for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        int offerti = 0;
        for (int i = 0; i < static_cast<int>(ordini_.size()); ++i) offerti += ordine_offerto(i);
        scrivi(t, r.x + 22, r.y, "SITUAZIONE: " + nome, 85);
        // 0.92: le frecce rosse sono sulla riga che le frecce della tastiera cambiano (su e giù scelgono la riga); sull'altra a matita
        const std::uint8_t freccia_s = riga_testa_ == 0 ? tinta::MATITA_ROSSA : tinta::GRAFITE;
        if (qui > minimo) b10_.disegna(t, r.x + 6, r.y + 2, "<", freccia_s);
        if (qui < N_GRADINI - 1) b10_.disegna(t, r.x + r.w - 6, r.y + 2, ">", freccia_s, Allinea::destra);
        b7_.disegna(t, r.x + r.w - 20, r.y + 4, (minimo == N_GRADINI - 1 ? std::string("È LO STATO DEL MONDO · ") : minimo > 0 ? std::string("IL MONDO NON SCENDE SOTTO LA CRISI · ") : std::string()) + "ORDINI " + std::to_string(offerti) + " DI " + std::to_string(ordini_.size()),
                    offerti > 0 ? tinta::GRAFITE : tinta::MATITA_ROSSA, Allinea::destra);
    }
    {
        // 0.92 (docs/10 §3.9): l'avversario, battuto a macchina sotto la situazione. Quanto bene lavora la NATO stanotte; il Patto lo dice il foglio
        const Rettangolo& r = RIGA_AVVERSARIO;
        std::string nome = nome_qualita(avversario_);
        for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        scrivi(t, r.x + 22, r.y, "AVVERSARIO: " + nome, 92);
        const std::uint8_t freccia = riga_testa_ == 1 ? tinta::MATITA_ROSSA : tinta::GRAFITE;
        if (avversario_ != Qualita::in_addestramento) b10_.disegna(t, r.x + 6, r.y + 2, "<", freccia);
        if (avversario_ != Qualita::scelto) b10_.disegna(t, r.x + r.w - 6, r.y + 2, ">", freccia, Allinea::destra);
        const double coeff = volo_->dati_qualita().coefficiente_di(avversario_);
        char c[48];
        std::snprintf(c, sizeof c, "COEFFICIENTE DELLA SORTITA %s", testo_coefficiente(coeff).c_str());
        b7_.disegna(t, r.x + r.w - 20, r.y + 4, c, tinta::GRAFITE, Allinea::destra);
    }
    // 0.89.1: si vede una pagina, quella della riga scelta; i tasti 1–8 sono le sue righe
    const int prima = pagina_ordini() * RIGHE_PAGINA_ORDINI, dopo = std::min(prima + RIGHE_PAGINA_ORDINI, static_cast<int>(ordini_.size()));
    for (int i = prima; i < dopo; ++i) {
        const VoceOrdine& o = ordini_[static_cast<std::size_t>(i)];
        const Rettangolo q = riga_ordine(i);
        if (i == ordine_scelto_) {
            t.rettangolo_pieno(q.x, q.y, q.w, q.h - 2, tinta::FOGLIO + 15);
            t.cornice(q.x, q.y, q.w, q.h - 2, tinta::MATITA_ROSSA);
        }
        // la prima missione dell'editor ha sopra un tratto a matita: da lì in giù non sono ordini del gioco
        if (o.dell_editor && (i == 0 || !ordini_[static_cast<std::size_t>(i - 1)].dell_editor))
            for (int xx = q.x + 4; xx < q.x + q.w - 4; xx += 6) t.linea(xx, q.y - 2, std::min(xx + 3, q.x + q.w - 5), q.y - 2, tinta::GRAFITE);
        b10_.disegna(t, q.x + 6, q.y + 4, testo_riga_ordine(i), tinta::S_NERO);
        b7_.disegna(t, q.x + q.w - 6, q.y + 6, etichetta_ordine(i), tinta::MATITA_ROSSA, Allinea::destra);
        // 0.85: a questa situazione l'ordine non c'è, e la riga dice perché. Sulle righe strette lo dice al posto del sommario.
        // 0.90 (D74): lì il sommario non si scrive affatto. Fino alla 0.89.1 si scriveva e poi si copriva con la striscia del perché, alta
        // 12 punti: le code del corsivo (g, p, q, virgole) restavano fuori, sotto e a destra della riga rossa, come puntini. Solo disegno
        const std::string perche_no = o.conflitto.perche_no(situazione_);
        if (perche_no.empty() || q.h >= 50) b10i_.disegna(t, q.x + 6, q.y + 20, sommario_ordine(i), tinta::GRAFITE);
        if (!perche_no.empty()) {
            for (int yy = q.y + 1; yy < q.y + q.h - 3; ++yy)
                for (int xx = q.x + 1; xx < q.x + q.w - 1; ++xx)
                    if (BAYER4[yy & 3][xx & 3] < 6 && t.at(xx, yy) != tinta::FOGLIO + 13 && t.at(xx, yy) != tinta::FOGLIO + 15) t.pixel(xx, yy, tinta::FOGLIO + 13);
            if (q.h < 50) {
                t.rettangolo_pieno(q.x + 4, q.y + 18, q.w - 8, 12, i == ordine_scelto_ ? tinta::FOGLIO + 15 : tinta::FOGLIO + 13);
                b7_.disegna(t, q.x + 6, q.y + 21, perche_no, tinta::MATITA_ROSSA);
            } else {
                b7_.disegna(t, q.x + 6, q.y + 38, perche_no, tinta::MATITA_ROSSA);
            }
            continue;
        }
        if (q.h < 50) continue;   // strette: nome e sommario bastano
        if (o.gia_fuori_uso) b7_.disegna(t, q.x + 6, q.y + 38, o.riparato_fra_h < 0.0 ? "OBIETTIVO FUORI USO: NON LO RIPARANO, SENZA SQUADRE O RICAMBI" : "OBIETTIVO FUORI USO: LO RIPARANO FRA " + std::to_string(static_cast<int>(std::ceil(o.riparato_fra_h))) + " ORE", tinta::MATITA_ROSSA);
        else b7_.disegna(t, q.x + 6, q.y + 38, std::string(situazione_ == Gradino::guerra_convenzionale ? "GUERRA APERTA · " : situazione_ == Gradino::guerra_limitata ? "GUERRA LIMITATA: NON VA ALLARGATA · " : situazione_ == Gradino::crisi ? "CRISI: DA NEGARE · " : "IN PACE: DA NEGARE · ") + (o.altri_siti ? "TUTTO IL TEATRO ACCESO" : "SOLO LA DIFESA DELLA MISSIONE"), tinta::S_NERO);
    }
    if (pagine_ordini() > 1) {
        // 0.89.1: la riga della pagina, sotto l'ultima riga. PagSu e PagGiù, o un clic a sinistra o a destra; le frecce rosse dicono dove si può andare
        const Rettangolo& r = RIGA_PAGINA_ORDINI;
        const int p = pagina_ordini(), n = pagine_ordini();
        if (p > 0) b10_.disegna(t, r.x + 6, r.y, "<", tinta::MATITA_ROSSA);
        if (p < n - 1) b10_.disegna(t, r.x + r.w - 6, r.y, ">", tinta::MATITA_ROSSA, Allinea::destra);
        b7_.disegna(t, r.x + r.w / 2, r.y + 2, "PAGINA " + std::to_string(p + 1) + " DI " + std::to_string(n) + " · PAG SU E PAG GIÙ, O CLIC A SINISTRA E A DESTRA", tinta::S_NERO, Allinea::centro);
    }
    if (!stato_.vuoto()) {
        DatiMissione adesso = dm_;
        adesso.quando(stato_.orologio_h());
        char ora[16];
        std::snprintf(ora, sizeof ora, "%02d:%02d", adesso.ora[0], adesso.ora[1]);
        std::string data = adesso.data.substr(0, adesso.data.rfind(' '));
        for (auto& ch : data) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        b7_.disegna(t, mezzo_x(fo), fo.y + 400, data + ", ORE " + ora + " · SORTITE " + std::to_string(stato_.sortite) + " · PRIZRAK " + std::to_string(stato_.macchine_rimaste()) + " DI " + std::to_string(stato_.flotta.size()) + " · PEZZI FUORI USO " + std::to_string(stato_.perdite.size()), stato_.senza_macchine() ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
        b7_.disegna(t, mezzo_x(fo), fo.y + 410, chiede_nuova_guerra_ ? "R ANCORA UNA VOLTA: IL TEATRO TORNA INTATTO" : stato_.senza_macchine() ? "NON RESTA NESSUN PRIZRAK. R: DA CAPO" : "R: DA CAPO", chiede_nuova_guerra_ ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
    }
    if (stato_.tensione > 0.0 || stato_.guerra_aperta) {
        std::string tensione = stato_.guerra_aperta ? std::string("GUERRA APERTA") : std::string("TENSIONE: ") + nome_tensione(stato_.tensione);
        for (auto& ch : tensione) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        b7_.disegna(t, mezzo_x(fo), fo.y + 390, tensione, stato_.guerra_aperta || stato_.tensione >= 2.0 ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
    }
    if (!ed_messaggio_.empty()) b7_.disegna(t, mezzo_x(fo), fo.y + 405, ed_messaggio_.substr(0, 90), tinta::MATITA_ROSSA, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), fo.y + 420, "FRECCE O CLIC: SITUAZIONE E AVVERSARIO (SU E GIÙ: LA RIGA) · NUMERI: ORDINE · INVIO: BRIEFING · ESC: ESCE", tinta::S_NERO, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), RIGA_OPZIONI.y + 2, "OPZIONI: CLIC QUI O TASTO O", tinta::MATITA_ROSSA, Allinea::centro);
    for (const auto& [r, testo] : {std::pair{BOTTONE_VELOCE, "PARTITA VELOCE: 9"}, std::pair{BOTTONE_ADDESTRAMENTO, "ADDESTRAMENTO: A"}, std::pair{BOTTONE_EDITOR, "EDITOR DELL'ORDINE: 0"}}) {
        t.cornice(r.x, r.y, r.w, r.h, tinta::MATITA_ROSSA);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, testo, tinta::MATITA_ROSSA, Allinea::centro);
    }
}

VistaCarta ScenaMissione::vista_iniziale(const Rettangolo& r) const {
    // la carta del teatro: si apre sulla zona della missione, poi la si muove
    const Terreno& ter = volo_->terreno();
    VistaCarta v(ter.ovest(), ter.sud(), ter.est(), ter.nord(), r);
    v.adatta(bx0_, by0_, bx1_, by1_);
    return v;
}

std::optional<ScenaMissione::FotoFascicolo> ScenaMissione::foto_del_fascicolo() const {
    const FascicoloBersaglio& f = volo_->fascicolo_bersaglio();
    if (!f.c_e) return std::nullopt;
    for (const FonteFasc& q : f.fonti)
        if (q.genere == "satellite") return FotoFascicolo{f.pass_giorno * 24.0 + f.pass_ora, q.eta_giorni};
    return std::nullopt;
}

bool ScenaMissione::difese_dal_fascicolo() const {
    const auto& a = volo_->avversario();
    return volo_->regole().correzione_151 && a.attivo && !a.crisi && volo_->fascicolo_bersaglio().classe.chiave == "batteria_ihawk" && foto_del_fascicolo().has_value();
}

std::vector<std::string> ScenaMissione::righe_difese() const {
    // 0.97: «DIFESE: ELINT E FOTO DEL 15.10, 31 ORE.»; in crisi «SI SPOSTANO DI NOTTE.»; dopo la scoperta «CI HANNO VISTI IL 16.10.»
    std::vector<std::string> r;
    const auto& a = volo_->avversario();
    if (!a.attivo) return r;
    // 1.5.1 (regola correzione_151): col fascicolo del bersaglio sullo stesso tavolo. Se il bersaglio è una batteria, in guerra fredda, le due
    // informazioni sono la stessa foto del satellite: una data sola, quella del fascicolo. Altrimenti (un altro bersaglio, o in crisi, dove le
    // difese si sanno dall'ELINT) sono due, e le righe lo dicono: le difese del teatro e la foto del bersaglio
    const auto foto = volo_->regole().correzione_151 ? foto_del_fascicolo() : std::nullopt;
    if (foto && difese_dal_fascicolo()) {
        // senza «DEL»: con due cifre di giorni la riga arriva al numero dell'esemplare
        r.push_back("DIFESE: " + a.fonte + " " + data_teatro(foto->t) + ", " + numero(foto->giorni, 0) + (foto->giorni == 1.0 ? " GIORNO." : " GIORNI."));
        if (a.scoperti) r.push_back("CI HANNO VISTI IL " + data_teatro(a.scoperti_t) + ".");
        return r;
    }
    const int ore = static_cast<int>(std::lround(a.eta_h));
    r.push_back("DIFESE: " + a.fonte + " DEL " + data_teatro(a.info_t) + ", " + (ore < 48 ? std::to_string(ore) + " ORE." : std::to_string((ore + 12) / 24) + " GIORNI."));
    const std::string del_bersaglio = foto ? "BERSAGLIO: FOTO " + data_teatro(foto->t) + ", " + numero(foto->giorni, 0) + " GIORNI." : std::string{};
    if (a.crisi) r.push_back("IN CRISI SI SPOSTANO DI NOTTE." + (foto ? " " + del_bersaglio : del_bersaglio));   // la stessa riga: il margine è pieno
    else if (foto) r.push_back(del_bersaglio);
    if (a.scoperti) r.push_back("CI HANNO VISTI IL " + data_teatro(a.scoperti_t) + ".");
    return r;
}

std::vector<VoloProva::Punto> ScenaMissione::piano_originale() const {
    std::vector<VoloProva::Punto> r;
    int id = 0;
    for (const auto& p : dm_.rotta) r.push_back({p.nome, p.x, p.y, p.tempo_s, ++id});
    // il bersaglio in marcia: nelle ore passate è andata avanti, e il comando manda dove sarà quando si arriva
    if (!dm_.colonna.empty() && !stato_.vuoto() && volo_->colonne()) {
        const auto& cc = volo_->colonne()->colonne();
        for (int i = 0; i < static_cast<int>(cc.size()); ++i)
            if (cc[static_cast<std::size_t>(i)].nome == dm_.colonna)
                for (auto& p : r)
                    if (p.nome == "B") {
                        const auto q = volo_->colonne()->testa(i, p.tempo_s);
                        p.x = q[0], p.y = q[1];
                    }
    }
    // la batteria da colpire si è spostata: l'ordine lo sa, ha la sua ricognizione
    if (dm_.colonna.empty() && dm_.luogo.empty() && dm_.punto_raggio_m <= 0.0)
        if (const auto* q = stato_.spostamento(dm_.posto.empty() ? std::string("missione") : dm_.posto))
            for (auto& p : r)
                if (p.nome == "B") p.x += q->dx, p.y += q->dy;
    return r;
}

void ScenaMissione::comandi_briefing(const ComandiBanco& c) {
    // il piano si cambia sulla carta di lavoro, col volo ancora fermo: R torna a quello dell'ordine
    if (c.volo.riparti) {
        piano_ = piano_originale();
        volo_->imposta_rotta(piano_, dm_.raggio_punto_m);
    volo_->rientro_atteso(dm_.atterra);
        return;
    }
    if (c.togli_punto) volo_->togli_scelto();
    if (c.carta_dx != 0 || c.carta_dy != 0) vista_briefing_.trascina(c.carta_dx, c.carta_dy);
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        const auto dentro = [&](const Rettangolo& q) { return contiene(q, c.clic.x, c.clic.y); };
        if (foto_grande_) {
            foto_grande_ = false;
            return;
        }
        if (!legenda_aperta_ && dentro(FOTO_PICCOLA)) {
            foto_grande_ = true;
            return;
        }
        // 0.85: un clic sull'ordine volta il foglio: dietro ci sono le regole di quella notte
        if (conflitto_acceso() && dentro(FOGLIO_ORDINE)) {
            foglio_regole_ = !foglio_regole_;
            return;
        }
        if (legenda_aperta_ && dentro(FOGLIO_LEGENDA)) {
            bool preso = false;
            for (int i = 0; i < N_FILTRI && !preso; ++i)
                if (dentro(riga_legenda(i))) filtri_[static_cast<std::size_t>(i)] = !filtri_[static_cast<std::size_t>(i)], preso = true;
            if (!preso) legenda_aperta_ = false;
        } else if (!legenda_aperta_ && dentro(BOTTONE_LEGENDA)) {
            legenda_aperta_ = true;
        } else if (!legenda_aperta_ && dentro(BOTTONE_MATITA)) {
            matita_ = (matita_ + 1) % 5;
            volo_->annulla_tratto();
        }
    }
    if (c.clic.tipo == ClicSchermo::Tipo::rilascia) volo_->rilascia_piano();
    else if (c.clic.tipo == ClicSchermo::Tipo::trascina) {
        if (matita_ == 0 && vista_briefing_.contiene(c.clic.x, c.clic.y)) {
            double x, y;
            vista_briefing_.mondo(c.clic.x + 0.5, c.clic.y + 0.5, x, y);
            volo_->trascina_piano(x, y);
        }
    } else if (c.clic.tipo != ClicSchermo::Tipo::nessuno && vista_briefing_.contiene(c.clic.x, c.clic.y)) {
        if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
            double x, y;
            vista_briefing_.mondo(c.clic.x + 0.5, c.clic.y + 0.5, x, y);
            // con la matita in mano il clic scrive sulla carta e la rotta resta dov'è
            if (matita_ > 0) volo_->annota(static_cast<Annotazione::Genere>(matita_ - 1), x, y, 7.0 * vista_briefing_.scala());
            else volo_->clic_piano(x, y, 7.0 * vista_briefing_.scala());
        } else {
            vista_briefing_.zoom(c.clic.tipo == ClicSchermo::Tipo::ingrandisci ? 1 : -1, c.clic.x, c.clic.y);
        }
    }
    piano_ = volo_->rotta();
}

void ScenaMissione::decolla() {
    replay_.reset();
    nuova();
    fase_ = Fase::volo;
}

bool ScenaMissione::ingrandita() const {
    if (fase_ == Fase::opzioni || fase_ == Fase::volo || (fase_ == Fase::scelta && proposta_aperta())) return true;
    if (fase_ == Fase::debriefing && rientro_ != Rientro::chiuso) return true;   // 1.4.0: al tavolo Esc torna indietro d'un passo, non esce dal gioco   // Esc torna indietro o apre la pausa; si esce dalla pausa
    if (fase_ == Fase::rapida || fase_ == Fase::editor || fase_ == Fase::addestramento || fase_ == Fase::carico) return true;   // Esc torna agli ordini, come dicono quei fogli (0.71: prima usciva dal gioco)
    if (fase_ == Fase::replay) return !replay_->ripreso() || replay_->ingrandita();
    return fase_ == Fase::volo && volo_->ingrandita();
}

Rettangolo ScenaMissione::area_carta() const {
    if (fase_ == Fase::replay) return replay_->area_carta();
    if (fase_ == Fase::briefing) return CARTA_BRIEFING;
    if (fase_ == Fase::editor) return CARTA_EDITOR;
    return fase_ == Fase::volo ? volo_->area_carta() : Rettangolo{};
}

void ScenaMissione::puntatore(const Puntatore& q) {
    pagina_opzioni_->puntatore(q.x, q.y);
    if (in_pausa_) {
        volo_->puntatore({});   // in pausa niente cartellini sopra al menù
        return;
    }
    // coi cartellini spenti il puntatore non è mai «fermo». L'attesa scelta si ottiene col tempo in proporzione
    Puntatore p = q;
    p.fermo_s = opzioni_.aiuti ? q.fermo_s * VoloProva::AIUTO_DOPO_S / opzioni_.attesa_aiuto_s : 0.0;
    if (fase_ == Fase::replay) replay_->puntatore(p);
    else volo_->puntatore(p);
    // 1.4.0: sul tavolo la lente segue il mouse, dentro il fotogramma (solo disegno: il lavoro del tavolo lo fanno i clic)
    if (fase_ == Fase::debriefing && rientro_ == Rientro::tavolo && ingr_t_ > 0 && !menu_t_ && q.x >= 0) {
        const Rettangolo r = riquadro_foto_tavolo();
        if (q.x >= r.x && q.y >= r.y && q.x < r.x + r.w && q.y < r.y + r.h) lente_u_ = (q.x - r.x + 0.5) / scala_foto_tavolo(), lente_v_ = (q.y - r.y + 0.5) / scala_foto_tavolo();
    }
}

void ScenaMissione::fine_volo() {
    fase_ = Fase::debriefing;
    registro_.testa.impronta_finale = impronta();
    registro_.testa.fine = static_cast<std::uint8_t>(missione_->fine());
    bool allargata = false;
    std::optional<FattiVolo> fatti;   // 1.9.0: gli stessi del giudizio, per il libretto
    {
        const EsitoProve e = volo_->esito_prove();
        // 1.5.0 (regola ricognizione_109): una ricognizione ha il voto di base dal valore dell'informazione: si giudica prima del gradino. Il
        // tavolo è ancora da fare: lo rifà rigiudica() quando il lavoro del tavolo cambia
        tensione_giudizio_ = std::max(stato_.tensione, pavimento_del_volo());
        if (missione_di_ricognizione()) missione_->giudizio_ricognizione(giudizio_ricognizione());
        if (voto_acceso()) {
            // 0.86 (regola voto_086): il volo giudicato secondo il gradino. Le penalità col nome della regola, il passaggio di gradino, il coefficiente
            const Gradino g = gradino_del_volo();
            fatti = raccogli_fatti(*missione_, *volo_, g, tensione_giudizio_);
            const Giudizio q = giudica_volo(*fatti);
            missione_->prove_finali(e.negabilita, q.passaggio && !guerra_del_gradino(g));
            allargata = q.passaggio && g == Gradino::guerra_limitata;
            missione_->giudizio_del_gradino(q);
        } else {
            missione_->prove_finali(e.negabilita, !dm_.guerra && std::max(stato_.tensione, pavimento_del_volo()) + e.tensione >= TENSIONE_GUERRA);
        }
    }
    registro_.testa.esito = static_cast<std::uint8_t>(missione_->esito());   // dopo il giudizio: in guerra convenzionale la finestra mancata fa fallita la missione
    while (!scatti_attesi_.empty()) figurine_del_volo();   // quel che resta, col mondo di adesso che è quasi quello
    registro_.testa.voto = static_cast<std::uint8_t>(missione_->voto());
    debriefing_prepara();
    // 1.4.0 (regola tavolo_108): il lavoro del tavolo è di questo volo. Il rientro si apre da solo nel gioco in finestra, se c'è da leggere
    tavolo_ = LavoroTavolo{};
    tavolo_.versione = PRIZRAK_VERSIONE, tavolo_.impronta = registro_.testa.impronta_finale, tavolo_.passi = registro_.passi();
    rientro_ = Rientro::chiuso;
    if (rientro_al_tavolo_ && volo_->regole().tavolo_108 && materiale_del_volo() && !missione_->addestramento()) apri_rientro();
    ultimo_replay_.clear();
    raccogli_libretto(fatti);   // 1.9.0: prima che il teatro vada avanti, che cambia il gradino
    // fra le sortite passa il tempo: quel che si è rotto resta, le colonne vanno avanti, qualcosa viene riparato
    if (!ordini_.empty() && !missione_->addestramento()) {
        // la tensione delle forze della missione era un'ipotesi del volo: al teatro resta quel che il volo ha aggiunto
        const double aggiunta = std::max(pavimento_del_volo() - stato_.tensione, 0.0);
        stato_ = volo_->chiudi_sortita(registro_.secondi());
        stato_.tensione = std::max(stato_.tensione - aggiunta, 0.0);
        // 0.86: chi ha allargato la guerra limitata l'ha fatta diventare guerra aperta, come la crisi che precipita (docs/10 §3.6, §3.10)
        if (allargata && !stato_.guerra_aperta) {
            stato_.guerra_aperta = true;
            stato_.notizie.insert(stato_.notizie.begin(), "Mosca e Washington: la guerra non è più limitata");
            if (stato_.notizie.size() > 2) stato_.notizie.resize(2);
        }
        salva_stato();
    }
    if (cartella_replay_.empty()) return;
    // il nome viene dall'orologio del calcolatore; la simulazione non lo vede
    const std::time_t ora = std::time(nullptr);
    char quando[32] = "";
    if (const std::tm* l = std::localtime(&ora)) std::strftime(quando, sizeof quando, "%Y%m%d_%H%M%S", l);
    try {
        std::filesystem::create_directories(cartella_replay_);
        const std::string f = cartella_replay_ + "/" + nome_missione_ + "_" + quando + ".prz";
        registro_.salva(f);
        ultimo_replay_ = f;
        std::printf("replay: %s\n", f.c_str());
    } catch (const std::exception& e) {
        // un disco pieno non deve togliere il debriefing
        std::fprintf(stderr, "prizrak: %s\n", e.what());
    }
    scrivi_libretto(quando);   // 1.9.0
    segna_obiettivi(!giudizio_aperto());   // 1.10.0: con la pellicola da leggere, quando si lascia il debriefing
}

double ScenaMissione::quota_libera(int giorno, double ora_s, double q0) const {
    const Meteo& md = volo_->meteo_dati();
    const double ora = ora_s / 3600.0;
    const StatoMeteo m = dm_.regime.empty() || !md.ha_regime(dm_.regime) ? md.a(giorno, ora, opzioni_.regole.correzioni_0731) : md.fisso(dm_.regime, giorno, ora);
    // una nube alla quota: uno strato che copre almeno un terzo del cielo, con 300 m di margine sopra e sotto (STIMA: fuori dalle nubi, a vista)
    const auto in_nube = [&m](double q) {
        for (const auto& s : m.strati)
            if (s.copertura >= 0.33 && q >= s.base - 300.0 && q <= s.cima + 300.0) return true;
        return false;
    };
    for (const double d : {0.0, 500.0, -500.0, 1000.0, -1000.0, 1500.0, -1500.0, 2000.0, -2000.0}) {
        const double q = q0 + d;
        if (q < 2000.0 || q > 6000.0) continue;
        if (!in_nube(q)) return q;
    }
    return -1.0;
}

// 0.91 (regola rifornimento_091; docs/11 §4.5, §6.8): la cisterna del foglio col rifornimento, dalla sua serie (il genere 5), e l'appuntamento
// come ordine in volo. Guasti e ora spostata solo se il foglio li vuole ([rifornimento] guasti = true); di notte anche la luce spenta. Sopra,
// quel che è imposto (`forza_evento`). La quota cambiata per le nubi non è un caso: dal meteo del giorno all'ora dell'incontro. Il comando
// conferma, sposta, cambia la quota o annulla secondo ciò che la cisterna fa nel calendario; i tempi li fissa il volo (volo_appuntamento.cpp)
void ScenaMissione::prepara_cisterna(int giorno, int sortite, std::uint64_t seme_sortita, std::vector<OrdineVolo>& ordini) {
    const bool cisterna = opzioni_.regole.rifornimento_091 && opzioni_.regole.rifornimento_0901 && opzioni_.regole.rifornimento_090 && dm_.rifornimento.attivo;
    if (!cisterna) {
        eventi_.cisterna = {};
        return;
    }
    const double incontro_s = dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2] + dm_.rifornimento.dopo_s;
    EventiTeatro e;
    if (dm_.rifornimento.guasti) e.cisterna = genera_cisterna(dati_eventi_, seme_sortita, giorno, sortite, posizione_sole(giorno, incontro_s / 3600.0, 51.05, 12.12).el_gradi < -6.0);
    for (const std::string& q : eventi_forzati_) prizrak::forza_evento(e, q);   // gli altri eventi imposti non contano qui
    EventiCisterna c = e.cisterna;
    c.c_e = true;
    // le nubi alla quota del foglio: la cisterna sale o scende di 500 m fra 2000 e 6000 (docs/11 §4.3); se non trova un livello libero non svolge
    // il tubo, e il comando annulla
    const double q0 = dm_.rifornimento.quota_m > 0.0 ? dm_.rifornimento.quota_m : 4000.0;
    const double q = quota_libera(giorno, incontro_s, q0);
    if (q < 0.0) c.guasto = GuastoCisterna::tubo;
    else if (q != q0) c.quota_m = q;
    eventi_.cisterna = c;
    const auto ordine = [](OrdineVolo::Forma f, OrdineVolo::Appuntamento cosa) {
        OrdineVolo o;
        o.forma = f, o.appuntamento = true, o.cosa = cosa, o.t_s = 1e18;
        return o;
    };
    using A = OrdineVolo::Appuntamento;
    if (c.sposta_s > 0.0 && c.guasto != GuastoCisterna::non_parte) {
        OrdineVolo o = ordine(OrdineVolo::Forma::appuntamento, A::sposta);
        o.ora_s = incontro_s + c.sposta_s;
        ordini.push_back(o);
    }
    if (c.quota_m > 0.0 && c.guasto != GuastoCisterna::non_parte) {
        OrdineVolo o = ordine(OrdineVolo::Forma::appuntamento, A::quota);
        o.quota_m = c.quota_m;
        ordini.push_back(o);
    }
    const bool annullata = c.guasto == GuastoCisterna::non_parte || c.guasto == GuastoCisterna::rientra || c.guasto == GuastoCisterna::tubo;
    ordini.push_back(annullata ? ordine(OrdineVolo::Forma::richiamo, A::annulla) : ordine(OrdineVolo::Forma::appuntamento, A::conferma));
    if (c.annullo_falso) {
        OrdineVolo o = ordine(OrdineVolo::Forma::richiamo, A::annulla);
        o.autentico = false, o.senza_autentica = true;
        ordini.push_back(o);
    }
}

void ScenaMissione::prepara_eventi(int giorno, Gradino gradino, int sortite) {
    righe_evento_.clear();
    eventi_ = EventiTeatro{};
    if (!dati_eventi_letti_) {
        dati_eventi_letti_ = true;
        dati_eventi_ = DatiEventi::carica(dati_ + "/scenari/eventi_teatro.toml", &volo_->terreno());
    }
    const std::uint64_t seme = volo_->difesa() ? volo_->difesa()->seme() : 1986;
    const std::uint64_t seme_sortita = seme ^ seme_da_nome(dm_.nome);
    if (!eventi_accesi()) {
        volo_->imposta_eventi(false, {}, dati_eventi_, {});
        eventi_096_ = {};
        volo_->imposta_fascicolo(dati_fascicolo_, {}, {}, -1.0, false, -1, -1);   // 0.96: niente
        // 0.91 (regola rifornimento_091): in addestramento niente eventi di teatro, ma l'appuntamento con la cisterna sì (es17, es18): solo lui
        std::vector<OrdineVolo> ordini;
        prepara_cisterna(giorno, sortite, seme_sortita, ordini);
        if (eventi_.cisterna.c_e) volo_->imposta_appuntamento(eventi_.cisterna, std::move(ordini));
        return;
    }
    eventi_ = genera_eventi(dati_eventi_, seme, seme_sortita, giorno, sortite, gradino, true, firma_accesa());
    if (eventi_.rinviata()) {
        // rinviata d'una notte: si vola domani, col cielo e gli eventi di domani. Non si rinvia due volte
        EventiTeatro domani = genera_eventi(dati_eventi_, seme, seme_sortita, giorno + 1, sortite, gradino, true, firma_accesa());
        domani.falso_allarme = true, domani.forma_falso = EventiTeatro::Falso::rinvio, domani.agitate = EventiTeatro::Agitate::niente;
        domani.frazione_agitate = domani.attesa_s = 0.0, domani.falso_senza_autentica = false;
        eventi_ = domani;
    }
    // 0.89 (regola firma_089): il foglio che impone l'aereo smarrito (P18): passa il confine tanti secondi dopo la partenza
    const double partenza_s = dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2];
    if (firma_accesa() && dm_.compiti.evento == "aereo_smarrito") {
        eventi_.smarrito = true, eventi_.smarrito_dal_foglio = true;
        eventi_.smarrito_ora_s = partenza_s + dm_.compiti.evento_dopo_s;
        eventi_.smarrito_ingresso = dm_.compiti.evento_ingresso, eventi_.smarrito_u = 0.5;
    }
    // 0.96 (regola fascicolo_096): gli eventi del giorno nuovi, dalla loro serie (genere 7 e 8); si impongono con «incidente[:ora]» e «tempelhof[:ora]»
    eventi_096_ = {};
    if (!dati_fascicolo_letti_) {
        dati_fascicolo_letti_ = true;
        dati_fascicolo_ = DatiFascicolo::carica(dati_ + "/scenari/fascicolo_096.toml");
    }
    if (fascicolo_acceso()) eventi_096_ = genera_eventi_096(dati_fascicolo_, seme, giorno, gradino);
    for (const std::string& q : eventi_forzati_) {
        const std::string chiave = q.substr(0, q.find(':'));
        if (chiave == "incidente" || chiave == "tempelhof") {
            const double ora = q.find(':') == std::string::npos ? -1.0 : std::atof(q.substr(q.find(':') + 1).c_str()) * 3600.0;
            if (chiave == "incidente") eventi_096_.incidente = true, eventi_096_.incidente_ora_s = ora >= 0.0 ? ora : partenza_s + 600.0, eventi_096_.incidente_u = 0.0;
            else eventi_096_.tempelhof = true, eventi_096_.tempelhof_ora_s = ora >= 0.0 ? ora : partenza_s - 3600.0;
            continue;
        }
        if (!prizrak::forza_evento(eventi_, q)) throw std::runtime_error("evento sconosciuto «" + q + "» (annullata_pista, annullata_volo, richiamo_falso, richiamo_codice_sbagliato, attesa, rinvio, radio_agitate, allarme_generale, aereo_smarrito, senza_copertura, incidente, tempelhof, niente)");
    }
    if (!fascicolo_acceso()) eventi_096_ = {};
    if (!firma_accesa()) eventi_.smarrito = false;   // a regola spenta non c'è, nemmeno imposto
    if (eventi_.smarrito && eventi_.smarrito_ora_s < 0.0) eventi_.smarrito_ora_s = partenza_s + dm_.compiti.evento_dopo_s;
    const int giorno_volo = giorno + (eventi_.rinviata() ? 1 : 0);
    if (eventi_.allarme_generale && eventi_.allarme_ora_s < 0.0) eventi_.allarme_ora_s = alba_s(giorno_volo);
    // --- gli ordini in volo che ne vengono. Il tempo di riferimento è quello previsto fino all'obiettivo: il punto B, se c'è; se no la
    // finestra dell'ordine; se no metà della rotta ---
    double t_rif = dm_.rotta.empty() ? 300.0 : dm_.rotta.back().tempo_s * 0.5;
    if (dm_.finestra_s > 0.0 && !dm_.rotta.empty()) t_rif = std::min(dm_.finestra_s, dm_.rotta.back().tempo_s) * 0.6;
    for (const auto& p : dm_.rotta)
        if (p.nome == "B") t_rif = p.tempo_s;
    std::vector<OrdineVolo> ordini;
    const auto a_t = [t_rif](double frazione) { return std::max(frazione * t_rif, 25.0); };
    if (eventi_.radio_agitate()) {
        OrdineVolo o;
        o.forma = OrdineVolo::Forma::avviso, o.t_s = 45.0, o.testo = "A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA";
        ordini.push_back(o);
        if (eventi_.agitate == EventiTeatro::Agitate::attesa) {
            OrdineVolo a;
            a.forma = OrdineVolo::Forma::attesa, a.t_s = a_t(eventi_.frazione_agitate), a.durata_s = eventi_.attesa_s;
            ordini.push_back(a);
            OrdineVolo p;
            p.forma = OrdineVolo::Forma::prosegui, p.t_s = a.t_s + a.durata_s;
            ordini.push_back(p);
        } else if (eventi_.agitate == EventiTeatro::Agitate::richiamo_falso) {
            OrdineVolo r;
            r.forma = OrdineVolo::Forma::richiamo, r.t_s = a_t(eventi_.frazione_agitate), r.autentico = false, r.senza_autentica = eventi_.falso_senza_autentica;
            ordini.push_back(r);
        }
    }
    // l'annullata: in testata pista la lampada della torre (la dà il volo: volo_ordini.cpp); se si parte già in aria, o è «in volo», il richiamo
    if (eventi_.annullata && !(eventi_.in_pista && da_base_)) {
        OrdineVolo r;
        r.forma = OrdineVolo::Forma::richiamo, r.t_s = a_t(eventi_.frazione > 0.0 ? eventi_.frazione : 0.3);
        ordini.push_back(r);
    }
    // 0.89: l'aereo smarrito. Il comando ordina a chi è in volo d'attendere sul posto, poco dopo che l'aereo ha passato il confine, e quando sono
    // tutti a terra a Nohra lo richiama (P18, dal foglio) o lo lascia proseguire. I tempi li fissa il volo dal calendario (volo_firma.cpp)
    if (eventi_.smarrito) {
        OrdineVolo a;
        a.forma = OrdineVolo::Forma::attesa, a.t_s = 1e18, a.smarrito = true, a.durata_s = 600.0;
        ordini.push_back(a);
        OrdineVolo r;
        r.forma = eventi_.smarrito_dal_foglio ? OrdineVolo::Forma::richiamo : OrdineVolo::Forma::prosegui, r.t_s = 1e18, r.smarrito = true, r.scioglie_attesa = true;
        ordini.push_back(r);
    }
    // 0.96 (regola fascicolo_096): i voli dichiarati dal foglio (T11, T13), con l'ora assoluta; l'incidente del foglio o del giorno. Dopo
    // l'urto del foglio il comando lo dice e richiama (autenticato): rientrare senza lasciare niente. L'incidente del giorno non porta ordini
    {
        std::vector<EventiCalendario::VoloDichiarato> voli;
        int i_inc = -1, i_sco = -1;
        double ora_inc = -1.0;
        bool del_foglio = false;
        if (fascicolo_acceso()) {
            for (const DatiCompiti::VoloDelFoglio& v : dm_.compiti.voli) {
                EventiCalendario::VoloDichiarato q;
                q.nominativo = v.nominativo, q.tipo = v.tipo, q.patto = v.patto, q.quota_m = v.quota_m, q.via = v.via, q.atterra = v.atterra;
                q.ora_s = partenza_s + v.dopo_s;
                q.missione = v.ruolo == "incidente" ? "INCIDENTE" : "SCORTA";
                if (v.ruolo == "incidente" && i_inc < 0) i_inc = static_cast<int>(voli.size());
                if (v.ruolo == "scorta" && i_sco < 0) i_sco = static_cast<int>(voli.size());
                voli.push_back(std::move(q));
            }
            if (dm_.compiti.evento == "incidente" && i_inc >= 0) {
                ora_inc = partenza_s + dm_.compiti.evento_dopo_s, del_foglio = true;
                OrdineVolo a;
                a.forma = OrdineVolo::Forma::avviso, a.t_s = dm_.compiti.evento_dopo_s + dati_fascicolo_.avviso_dopo_s;
                a.testo = "TRASPORTO PERSO|NON CERCATELO";
                ordini.push_back(a);
                OrdineVolo r;
                r.forma = OrdineVolo::Forma::richiamo, r.t_s = a.t_s + 20.0;
                ordini.push_back(r);
            } else if (eventi_096_.incidente) {
                ora_inc = eventi_096_.incidente_ora_s;
            }
        }
        volo_->imposta_fascicolo(dati_fascicolo_, eventi_096_, std::move(voli), ora_inc, del_foglio, i_inc, i_sco);
    }
    // 0.91: l'appuntamento con la cisterna come ordine in volo (prepara_cisterna)
    prepara_cisterna(giorno, sortite, seme_sortita, ordini);
    std::stable_sort(ordini.begin(), ordini.end(), [](const OrdineVolo& a, const OrdineVolo& b) { return a.t_s < b.t_s; });
    volo_->imposta_eventi(true, eventi_, dati_eventi_, std::move(ordini));
    // --- le righe a matita sull'ordine: ciò che il pilota sa prima di partire ---
    const auto a_matita = [this](const std::string& r) {
        for (std::size_t i = 0; i <= r.size();) {
            const std::size_t j = std::min(r.find('|', i), r.size());
            righe_evento_.push_back(r.substr(i, j - i));
            i = j + 1;
        }
    };
    // dove il comando chiama in volo: va saputo prima, la radio si accende sul canale 1
    righe_evento_.push_back("COMANDO IN VOLO: CANALE " + std::to_string(dati_eventi_.preimpostato) + ".");
    if (const std::string r = eventi_.riga_briefing(); !r.empty()) a_matita(r);
    // 0.96 (T9): il volo dell'est verso Berlino Ovest, se è già successo all'ora della partenza: lo si sa
    if (eventi_096_.tempelhof && eventi_096_.tempelhof_ora_s <= partenza_s) a_matita("OGGI UN VOLO DELL'EST|VERSO BERLINO OVEST.");
    if (gradino != Gradino::guerra_convenzionale && !stato_.guerra_aperta && !eventi_.senza_copertura) {
        // quando vola il reparto di copertura fra mezz'ora prima del decollo e mezz'ora dopo la fine prevista (P20): le prime due finestre
        const double t0 = dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2], t1 = t0 + (dm_.rotta.empty() ? 900.0 : dm_.rotta.back().tempo_s);
        std::string riga;
        int quante = 0;
        for (const auto& q : volo_->copertura_in_volo(giorno_volo)) {
            if (q[1] < t0 - 1800.0 || q[0] > t1 + 1800.0 || quante >= 2) continue;
            char b[32];
            const int a = static_cast<int>(std::max(q[0], 0.0) / 60.0), z = static_cast<int>(std::max(q[1], 0.0) / 60.0);   // la coda del turno di ieri: dalla mezzanotte
            std::snprintf(b, sizeof b, "%s%02d:%02d-%02d:%02d", quante ? ", " : "", a / 60 % 24, a % 60, z / 60 % 24, z % 60);
            riga += b;
            ++quante;
        }
        a_matita(quante ? "COPERTURA IN VOLO:|" + riga + "." : "COPERTURA: A QUELL'ORA|IL REPARTO NON VOLA.");
    }
}

void ScenaMissione::nuova() {
    rientro_ = Rientro::chiuso;   // 1.4.0
    ripreso_ = false;   // 1.9.0
    segna_obiettivi(true);   // 1.10.0: se il debriefing si è lasciato per un'altra strada
    fatti_sortita_ = {};
    nel_libretto_ = false;
    giudizio_fermo_ = false;
    obiettivi_presi_.clear();
    applica_partenza();
    previsto_fatto_ = false;   // 0.94: il traffico previsto si rifà col decollo nuovo
    scatti_attesi_.clear();
    figurine_.clear();
    visti_missione_ = visti_registro_ = 0;
    impatti_visti_ = 0;
    // le regole del volo valgono da qui: cambiate in pausa, aspettano il decollo dopo. 1.5.0: in ricognizione l'assistenza «nome automatico» è
    // quella delle ricognizioni, spenta di serie (decisione C8)
    volo_->imposta_regole(regole_del_volo());
    // 1.5.0 (regola ricognizione_109): il mondo di questa sola missione, dal suo foglio. Per tutte le altre è vuoto
    {
        VoloProva::MondoMissione mm;
        if (missione_di_ricognizione()) {
            for (const SpostamentoMissione& q : dm_.ricognizione.sposta) mm.sposta.emplace_back(q.posto, q.dxy());
            mm.esche = dm_.ricognizione.esche;
        }
        volo_->imposta_mondo_missione(std::move(mm));
    }
    volo_->imposta_carico(carico_);   // prima della partenza, che rimonta l'aereo con questo (regola carico_075)
    // 0.104 (regola sickels_104, la guarda il volo): le difese che il foglio mette sul bersaglio. In addestramento niente
    volo_->imposta_reparti_foglio(dm_.esercizio.attivo() ? std::vector<DatiReparto>{} : dm_.reparti);
    volo_->imposta_altri_siti(dm_.altri_siti || opzioni_.regole.altri_siti);
    volo_->azzera_interfaccia(opzioni_.regole.carico_075 ? interfaccia_ : InterfacciaDecollo{});
    vista_briefing_ = vista_iniziale(CARTA_BRIEFING);
    if (da_base_) volo_->imposta_partenza_a_terra(dm_.partenza[0], dm_.partenza[1], dm_.partenza[3], carburante_al_decollo());
    else volo_->imposta_partenza(dm_.partenza[0], dm_.partenza[1], dm_.partenza[2], dm_.partenza[3]);
    volo_->imposta_rotta(piano_, dm_.raggio_punto_m);
    conta_.azzera(dati_, volo_->terreno());   // 1.9.0: il libretto conta dal decollo
    fissa_libretto();   // 1.9.0: la riga va nel libretto in uso al decollo
    grilletto_arma_tenuto_ = false;   // 1.9.0: il grilletto tenuto alla fine del volo di prima
    // l'addestramento non è una sortita: si vola nel teatro in pace, senza quel che la guerra ha già rotto, e il teatro non cambia
    const bool addestra = dm_.esercizio.attivo();
    const StatoTeatro vuoto{};
    const StatoTeatro& teatro = addestra ? vuoto : stato_;
    // 0.73.1: l'esercizio vola il giorno scritto nel suo file (il 14 d'estate, coi temporali); prima sempre quello della missione, il 17 ottobre
    data_del_foglio_ = addestra && opzioni_.regole.correzioni_0731;
    if (missione_di_ricognizione() && dm_.giorno_foglio > 0) data_del_foglio_ = true;   // 1.5.0: la ricognizione vola la notte del suo foglio (la Luna di quella notte)
    int giorno = dm_.giorno_del_volo(data_del_foglio_);
    // 0.85 (regola conflitto_085): `guerra`, la guerra aperta del volo, le armi ferme e il pavimento di tensione vengono dal gradino, e il volo sa il
    // gradino per dare il livello allo schema NATO e alla catena del Patto. A regola spenta, e in addestramento, decide il foglio com'era
    const bool r85 = conflitto_acceso();
    const Gradino gradino = gradino_del_volo();
    const bool guerra_aperta = r85 ? guerra_aperta_del_gradino(gradino) : (dm_.guerra_nel_foglio || stato_.guerra_aperta || guerra_forzata_);
    const double pavimento = addestra ? dm_.tensione_minima : pavimento_del_volo();
    dm_.guerra = !addestra && (r85 ? guerra_del_gradino(gradino) : guerra_aperta);
    volo_->gradino(r85 ? std::optional<Gradino>(gradino) : std::nullopt);
    // 0.93 (regola zona_093; la guarda il volo): la zona delle operazioni del foglio, se si vola in guerra limitata. In addestramento niente
    volo_->zona_operazioni(r85 && !addestra && gradino == Gradino::guerra_limitata ? dm_.conflitto.zona : std::vector<std::array<double, 2>>{});
    // 0.92 (regola qualita_092): la qualità della NATO scelta e quella del Patto dal foglio. In addestramento, e a regola spenta, di linea
    volo_->qualita(qualita_accesa() ? dm_.avversario : Qualita::di_linea, qualita_accesa() ? dm_.conflitto.qualita_patto : Qualita::di_linea);
    // 0.88 (regola eventi_088): gli eventi di teatro di questa sortita e gli ordini in volo che ne vengono. Una sortita rinviata per il falso
    // allarme (P17) vola la notte dopo: cambia il giorno del cielo, della carta e del calendario; il foglio dell'ordine resta quello battuto
    prepara_eventi(giorno, gradino, teatro.sortite);
    if (eventi_accesi() && eventi_.rinviata()) ++giorno;
    giorno_volo_ = giorno;
    {
        // la carta di questa sortita: col nome, il giorno e il numero. Sul foglio degli ordini, e sul blocco in cabina
        const CartaDelGiorno carta = CartaDelGiorno::genera((volo_->difesa() ? volo_->difesa()->seme() : 1986) ^ std::hash<std::string>{}(dm_.nome), giorno, teatro.sortite);
        volo_->carta_missione(carta);
        dm_.codice_missione = carta.codice_missione;
        dm_.scrivi_righe();
    }
    volo_->guerra_aperta(!addestra && guerra_aperta);
    {
        // Il corridoio concordato: dalla base all'inizio della rotta, e dall'ultimo punto alla base. La sortita è attesa fino a mezz'ora dopo la fine prevista. STIMA
        double bx = 0.0, by = 0.0;
        volo_->terreno().metri(BASE_LAT, BASE_LON, bx, by);
        double px = 0.0, py = 0.0;
        volo_->terreno().metri(partenza_carta_[0], partenza_carta_[1], px, py);
        std::vector<std::vector<std::array<double, 2>>> linee;
        if (!dm_.rotta.empty()) {
            linee.push_back({{bx, by}, {px, py}, {dm_.rotta.front().x, dm_.rotta.front().y}});
            linee.push_back({{dm_.rotta.back().x, dm_.rotta.back().y}, {bx, by}});
        }
        // 0.87 (regola compiti_087): un compito senza bombe si vola in casa e la difesa lo sa. Il piano della sortita copre tutta la rotta
        // prevista, non solo l'andata e il ritorno: dentro, la catena del Patto non spara e i caccia non si alzano (nodo 84)
        const bool compiti = compiti_accesi() && dm_.compiti.attivo();
        // 0.89 (regola firma_089, P12): una sortita fuori dal piano per ordine non ha la rotta nel piano: solo l'andata fino all'ingresso e il
        // ritorno dall'uscita. Fra l'uno e l'altra il piano è spento (VoloProva::imposta_piano_spento)
        const bool fuori_piano = compiti && firma_accesa() && dm_.compiti.fuori_piano;
        if (compiti && !fuori_piano && dm_.rotta.size() > 1) {
            std::vector<std::array<double, 2>> tutta;
            for (const auto& p : dm_.rotta) tutta.push_back({p.x, p.y});
            linee.push_back(std::move(tutta));
        }
        if (fuori_piano) {
            const auto punto = [this](const std::string& n) {
                for (const auto& p : dm_.rotta)
                    if (p.nome == n) return std::array<double, 2>{p.x, p.y};
                return std::array<double, 2>{0.0, 0.0};
            };
            volo_->imposta_piano_spento(true, punto(dm_.compiti.ingresso), punto(dm_.compiti.obiettivo), punto(dm_.compiti.uscita), dm_.compiti.fuori_piano_raggio_m);
        } else {
            volo_->imposta_piano_spento(false);
        }
        volo_->corridoio_largo(compiti && dm_.compiti.corridoio_m > 0.0 ? dm_.compiti.corridoio_m : VoloProva::CORRIDOIO_LARGO_M);
        volo_->imposta_corridoi(std::move(linee), (dm_.rotta.empty() ? 0.0 : dm_.rotta.back().tempo_s) + 1800.0);
    }
    volo_->armi_ferme(addestra || !guerra_aperta);
    volo_->imposta_ora(dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2]);
    // 0.90: il rifornimento dichiarato dal foglio (la regola la guarda il volo)
    volo_->imposta_rifornimento(dm_.rifornimento.attivo, dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2] + dm_.rifornimento.dopo_s, dm_.rifornimento.quota_m, dm_.rifornimento.velocita_kmh, dm_.rifornimento.kg);
    // 0.91 (regola rifornimento_091): l'ora spostata e la quota cambiata per le nubi, le luci della cisterna e la variante di guerra (docs/11 §7.4:
    // in guerra limitata e convenzionale a luci spente salvo il contenitore, e aspetta 10 minuti invece di 20). Senza la regola, la 0.90.1
    if (const EventiCisterna& c = eventi_.cisterna; c.c_e) {
        const bool guerra = gradino == Gradino::guerra_limitata || gradino == Gradino::guerra_convenzionale;
        volo_->imposta_rifornimento(true, dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2] + dm_.rifornimento.dopo_s + c.sposta_s, c.quota_m > 0.0 ? c.quota_m : dm_.rifornimento.quota_m,
                                    dm_.rifornimento.velocita_kmh, dm_.rifornimento.kg);
        volo_->imposta_cisterna_091(true, guerra ? 2 : dm_.rifornimento.luci_minime ? 1 : 0, guerra ? 600.0 : 0.0, dm_.rifornimento.radio && !guerra);
    } else {
        volo_->imposta_cisterna_091(false, 0, 0.0, false);
    }
    volo_->usa_meteo(dm_.regime, dm_.vento_076);
    volo_->imposta_sole(giorno, dm_.ora[0] + dm_.ora[1] / 60.0 + dm_.ora[2] / 3600.0, dm_.partenza[0], dm_.partenza[1]);
    volo_->turbolenza(dm_.regime.empty() ? volo_->meteo().vento_m_s : dm_.vento_m_s);
    {
        // 0.87: a regola spenta il foglio vola senza i suoi compiti (un nastro di prima non ne ha, e un foglio di prima neppure)
        DatiMissione d = dm_;
        if (!compiti_accesi()) d.compiti = {};
        missione_ = std::make_unique<Missione>(std::move(d));
    }
    fase_ = Fase::briefing;
    registro_.svuota();
    registro_.testa.versione = PRIZRAK_VERSIONE;
    registro_.testa.versione_regole = versione_regole_ == PRIZRAK_VERSIONE ? std::string{} : versione_regole_;
    registro_.testa.missione = nome_missione_;
    registro_.testa.dati = impronta_dati_;
    registro_.testa.seme = volo_->difesa() ? volo_->difesa()->seme() : 0;
    registro_.testa.piano = piano_;
    // le forze della missione: se si parte con più tensione di quella del teatro, vale per questo volo e va sul nastro
    StatoTeatro in_volo = teatro;
    if (addestra || stato_esercizio_ || pavimento > in_volo.tensione || tensione_alzata_) {
        in_volo.tensione = std::max(in_volo.tensione, pavimento);
        volo_->imposta_stato(in_volo);   // anche per tornare indietro, se l'editor l'ha abbassata, o dopo un esercizio
    }
    stato_esercizio_ = addestra;
    tensione_alzata_ = !addestra && pavimento > teatro.tensione;
    // 0.97 (regola avversario_097): gradino, giorno, ora e stato del teatro sono quelli del volo: la dispersione, l'informazione, le esche. Se
    // cambia qualcosa la difesa si rifà; a regola spenta niente
    volo_->aggiorna_avversario();
    registro_.testa.stato = in_volo.vuoto() && in_volo.tensione == 0.0 ? std::string{} : in_volo.in_testo();
    registro_.testa.testo_missione = testo_missione_;
    if (!file_missione_.empty()) {
        std::error_code e;
        const auto qui = std::filesystem::weakly_canonical(std::filesystem::path(file_missione_).parent_path(), e);
        if (qui != std::filesystem::weakly_canonical(dati_ + "/missioni", e)) {
            std::ifstream f(file_missione_, std::ios::binary);
            std::ostringstream o;
            o << f.rdbuf();
            registro_.testa.testo_missione = o.str();
        }
    }
    // 1.3.0: anche col solo nome automatico spento. 1.5.0: in ricognizione sempre, perché il nome automatico viene da un'altra opzione
    registro_.testa.regole = regole_del_volo().da_scrivere() || missione_di_ricognizione() ? regole_del_volo().in_testo() : std::string{};
    // 0.75: col carico e l'interfaccia di questo decollo il nastro si rivede uguale anche se domani i consigliati cambiano
    registro_.testa.carico = opzioni_.regole.carico_075 ? carico_.in_testo() : std::string{};
    registro_.testa.interfaccia = opzioni_.regole.carico_075 ? interfaccia_.in_testo() : std::string{};
    // 0.85: il gradino scelto; quello del mondo lo ridà lo stato. 0.92: dopo, la qualità della NATO se non è di linea («;avversario=esperto»)
    {
        const Qualita avv = qualita_accesa() ? dm_.avversario : Qualita::di_linea;
        registro_.testa.conflitto = r85 ? campo_conflitto(chiave_gradino(dm_.gradino), avv) : avv != Qualita::di_linea ? campo_conflitto(std::string{}, avv) : std::string{};
    }
    prepara_fascicolo();   // 1.3.0: il fascicolo del bersaglio, a ogni partenza (nel briefing, al decollo, nel replay)
    if (!foto_.empty()) return;   // la foto è la stessa a ogni decollo: il sito intatto
    // la foto di ricognizione: il sito dall'alto e di sbieco, coi colori della scena, poi in grigi a retino
    foto_w_ = 150;
    foto_h_ = 104;
    foto_.assign(static_cast<std::size_t>(foto_w_) * foto_h_, tinta::FOTO + 8);
    const DifesaAerea* d = volo_->difesa();
    double cx = 0, cy = 0, cz = 0;
    int n = 0;
    if ((addestra || dm_.compiti.attivo()) && !dm_.rotta.empty()) {
        // dell'esercizio, il primo punto: la pista, la zona. Lo stesso per un compito senza bombe (0.87): non ha un bersaglio da fotografare
        cx = dm_.rotta.front().x, cy = dm_.rotta.front().y, cz = volo_->terreno().quota(cx, cy);
    } else {
        if (!d || d->istanze().empty()) return;
        for (const auto& e : d->elementi())
            if (e.posto.empty() && (e.ruolo == "hpi" || e.ruolo == "par")) {
                const Istanza& ist = d->istanze()[e.istanza];
                cx += ist.x, cy += ist.y, cz += ist.z, ++n;
            }
        if (n == 0) return;
        cx /= n, cy /= n, cz /= n;
        // di una missione su un altro bersaglio la foto è sul suo punto B
        if (!dm_.posto.empty() || !dm_.colonna.empty() || dm_.punto_raggio_m > 0.0 || !contiene_hpi(dm_.primari))
            for (const auto& q : piano_)
                if (q.nome == "B") cx = q.x, cy = q.y, cz = volo_->terreno().quota(q.x, q.y);
    }
    Tela t;
    const Rettangolo r{0, 0, foto_w_, foto_h_};
    // la foto è di giorno, anche se si parte di notte: l'ha scattata la ricognizione
    volo_->fotografia(t, r, {cx - 260.0, cy - 320.0, cz + 480.0}, {cx, cy, cz}, 28.0);
    const Palette& pal = volo_->palette_giorno();
    for (int y = 0; y < foto_h_; ++y)
        for (int x = 0; x < foto_w_; ++x) {
            const auto c = pal.rgb(t.at(x, y));
            const double l = std::clamp(((0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0 - 0.05) / 0.8, 0.0, 1.0) * 14.0;
            const int k = static_cast<int>(l);
            foto_[static_cast<std::size_t>(y) * foto_w_ + x] =
                static_cast<std::uint8_t>(tinta::FOTO + k + ((l - k) * 16.0 > BAYER4[y & 3][x & 3] ? 1 : 0));
        }
}

const Palette& ScenaMissione::palette() const {
    if (fase_ == Fase::replay) return replay_->palette();
    return fase_ == Fase::volo ? volo_->palette() : carta_;
}

std::uint64_t ScenaMissione::impronta() const {
    return volo_->impronta() ^ (static_cast<std::uint64_t>(fase_) << 56) ^ static_cast<std::uint64_t>(missione_->fine());
}

Rettangolo ScenaMissione::area_sfera() const {
    if (fase_ == Fase::opzioni) return pagina_opzioni_->scheda() == PaginaOpzioni::torretta ? PaginaOpzioni::PROVA : Rettangolo{};
    if (fase_ == Fase::volo && in_pausa_) return {};
    if (fase_ == Fase::replay) return replay_->area_sfera();
    return fase_ == Fase::volo ? volo_->area_sfera() : Rettangolo{};
}

void ScenaMissione::passo(const ComandiBanco& c, double dt) {
    ++passi_;
    if (c.aiuti) cambia_aiuti();
    if (proposta_aperta() && fase_ == Fase::scelta) {
        comandi_proposta(c);
        return;
    }
    switch (fase_) {
        case Fase::briefing:
            // 1.3.0 (regola fascicolo_107): il fascicolo del bersaglio sul tavolo. Aperto, un clic a destra volta la pagina, a sinistra torna, fuori
            // dal foglio o sull'angolo lo chiude; Invio decolla come sempre
            if (fascicolo_b_ >= 0 && !c.conferma) {
                if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
                    const Rettangolo& r = FOGLIO_FASCICOLO;
                    const bool dentro = contiene(r, c.clic.x, c.clic.y);
                    if (!dentro || (contiene(fascicolo::CHIUDI, c.clic.x, c.clic.y))) fascicolo_b_ = -1;
                    else if (c.clic.x >= r.x + r.w / 2) fascicolo_b_ = (fascicolo_b_ + 1) % PAGINE_FASCICOLO_B;
                    else fascicolo_b_ = (fascicolo_b_ + PAGINE_FASCICOLO_B - 1) % PAGINE_FASCICOLO_B;
                }
                if (c.volo.dir_x != 0 && c.volo.dir_x != dir_x_d_) fascicolo_b_ = (fascicolo_b_ + PAGINE_FASCICOLO_B + c.volo.dir_x) % PAGINE_FASCICOLO_B;
                dir_x_d_ = c.volo.dir_x;
                break;
            }
            if (opzioni_.regole.fascicolo_107 && volo_->fascicolo_bersaglio().c_e && c.clic.tipo == ClicSchermo::Tipo::sinistro && !foto_grande_ && !legenda_aperta_ &&
                contiene(BOTTONE_FASCICOLO, c.clic.x, c.clic.y)) {
                fascicolo_b_ = 0;
                break;
            }
            // la schermata del carico (0.75): il bottone sul tavolo, o il tasto 0
            if (c.mfd_tasto == 9 || (c.clic.tipo == ClicSchermo::Tipo::sinistro && !foto_grande_ && !legenda_aperta_ && contiene(BOTTONE_CARICO, c.clic.x, c.clic.y))) {
                fase_ = Fase::carico;
                dir_carico_ = c.volo.dir_x * 3 + c.volo.dir_y;
                break;
            }
            comandi_briefing(c);
            if (c.conferma) {
                // si riparte pulito col piano scelto: quel che si è fatto sul tavolo non resta nel registro del volo
                nuova();
                fase_ = Fase::volo;
            }
            break;
        case Fase::volo: {
            if (!volo_->regole().passo_esatto) dt = PASSO_FINESTRA_FINO_0726;   // un nastro di prima registrato in finestra (0.72.7)
            // Esc, a meno che ci sia una zona ingrandita da richiudere, e il tasto della pausa fermano tutto: niente passi, niente nastro
            if (in_pausa_) {
                comandi_pausa(c);
                if (!chiudi_volo_) break;   // riprendere comincia dal passo dopo; chiudere il volo ne fa ancora uno, per il debriefing
            } else if (c.pausa || (c.indietro && !volo_->ingrandita())) {
                in_pausa_ = true;
                riga_pausa_ = 0;
                break;
            }
            // 1.9.0: il passo di chi chiude il volo dalla pausa ha i comandi fermi e la fine a comando, come il tasto E e come gioco_chiuso(), uguali per il
            // volo e per il nastro. Fino alla 1.8.0 la fine non andava sul nastro, che quindi non finiva allo stesso passo; e il clic sulla riga del menù
            // arrivava in cabina
            ComandiBanco fine;
            fine.fine_missione = true;
            const ComandiBanco& cc = chiudi_volo_ ? fine : c;
            chiudi_volo_ = false;
            // in missione R non riparte: la missione finisce da sola 4 s dopo lo schianto o l'abbattimento
            ComandiBanco cv = RegistroComandi::puliti(cc);
            RegistroComandi::risolvi_grilletto_arma(cv, volo_->vpu(), grilletto_arma_tenuto_);   // 0.79, B3: prima del volo e del nastro
            if (cc.visiera) volo_->cambia_visiera();   // come la lampada: non è sul nastro
            if (cc.luce_cabina) volo_->cambia_luce_cabina();   // non è sul nastro: non tocca la simulazione
            volo_->passo(cv, dt);
            missione_->passo(*volo_, dt, cc.fine_missione);
            conta_.passo(*missione_, *volo_);   // 1.9.0: legge soltanto
            if (const std::string g = missione_->prendi_guasto(); !g.empty()) volo_->guasto_esercizio(g);   // l'istruttore (nodo 72): dal passo dopo
            if (const std::string f = missione_->prendi_frase(); !f.empty()) volo_->radio_della_stazione(f);   // 0.87: la stazione dice del tratto appena chiuso, dal passo dopo
            figurine_del_volo();   // solo disegno: non tocca la simulazione
            ComandiBanco nastro = cv;
            nastro.cursore_hud = volo_->brandeggio_al_cursore();   // dove è andato il brandeggio (0.76): il nastro non sa più se veniva dai tasti o dal mouse
            // 1.6.0 (nodo 110): che cosa ha voluto dire il clic, non dov'era. Lo dice il volo, che l'ha tradotto nel passo; i punti li toglie il registro
            nastro.azione = volo_->ultima_azione(), nastro.azione_carta = volo_->ultima_azione_carta();
            registro_.aggiungi(nastro, volo_->ultimo_brandeggio());
            if (missione_->finita()) fine_volo();
            if (registro_.passi() % RegistroComandi::PASSI_CONTROLLO == 0) registro_.controllo(impronta());
            break;
        }
        case Fase::opzioni:
            if (pagina_opzioni_->in_cattura()) {
                pagina_opzioni_->passo(c, dt);
                break;
            }
            if (pagina_opzioni_->passo(c, dt)) applica_opzioni();
            if (c.indietro || pagina_opzioni_->da_chiudere()) fase_ = torna_da_opzioni_;
            break;
        case Fase::rapida:
            passo_rapida(c);
            break;
        case Fase::editor:
            passo_editor(c);
            break;
        case Fase::addestramento:
            passo_addestramento(c);
            break;
        case Fase::carico:
            passo_carico(c);
            break;
        case Fase::scelta:
            // 0.89: i tasti 1–8 scelgono gli ordini; il 9 e lo 0 sono la partita veloce e l'editor. 0.89.1: 1–8 sono le righe della pagina che si
            // vede; PagSu e PagGiù (bersaglio_prima e bersaglio_dopo, che sulla scheda non facevano niente) voltano pagina
            if (c.mfd_tasto >= 0 && c.mfd_tasto < RIGHE_PAGINA_ORDINI) {
                const int i = pagina_ordini() * RIGHE_PAGINA_ORDINI + c.mfd_tasto;
                if (i < static_cast<int>(ordini_.size())) ordine_scelto_ = i;
            }
            if (c.bersaglio != 0) volta_pagina_ordini(c.bersaglio);
            if (c.clic.tipo == ClicSchermo::Tipo::sinistro && pagine_ordini() > 1 && contiene(RIGA_PAGINA_ORDINI, c.clic.x, c.clic.y))
                volta_pagina_ordini(c.clic.x < RIGA_PAGINA_ORDINI.x + RIGA_PAGINA_ORDINI.w / 2 ? -1 : 1);
            // la partita veloce e l'editor: i due bottoni in basso, o i tasti 9 e 0
            if (c.mfd_tasto == 8 || (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(BOTTONE_VELOCE, c.clic.x, c.clic.y))) {
                ed_messaggio_.clear();
                fase_ = Fase::rapida;
                break;
            }
            if (c.asservire || (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(BOTTONE_ADDESTRAMENTO, c.clic.x, c.clic.y))) {
                ed_messaggio_.clear();
                apri_addestramento();
                break;
            }
            if (c.mfd_tasto == 9 || (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(BOTTONE_EDITOR, c.clic.x, c.clic.y))) {
                if (!ordini_.empty()) apri_editor(ordini_[static_cast<std::size_t>(ordine_scelto_)].file);
                break;
            }
            if (c.opzioni || (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(RIGA_OPZIONI, c.clic.x, c.clic.y))) {
                pagina_opzioni_->apri();
                torna_da_opzioni_ = Fase::scelta;
                fase_ = Fase::opzioni;
                break;
            }
            if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
                // le righe della pagina che si vede (la pagina si legge prima del ciclo: la scelta la cambia)
                const int prima = pagina_ordini() * RIGHE_PAGINA_ORDINI, dopo = std::min(prima + RIGHE_PAGINA_ORDINI, static_cast<int>(ordini_.size()));
                for (int i = prima; i < dopo; ++i) {
                    const Rettangolo q = riga_ordine(i);
                    if (contiene(q, c.clic.x, c.clic.y)) ordine_scelto_ = i;
                }
            }
            // 0.85: la situazione, con le frecce (un passo a ogni pressione) o con un clic a sinistra o a destra della sua riga
            // 0.92: le frecce su e giù scelgono quale delle due righe in testa cambiano le frecce a destra e a sinistra (come nella schermata
            // del carico: su e giù la riga, destra e sinistra il valore); il clic va sulla riga che tocca
            if (c.volo.dir_y != 0 && dir_riga_testa_ == 0) riga_testa_ = c.volo.dir_y > 0 ? 1 : 0;
            dir_riga_testa_ = c.volo.dir_y;
            if (c.volo.dir_x != 0 && dir_situazione_ == 0) {
                if (riga_testa_ == 1) cambia_avversario(c.volo.dir_x);
                else cambia_situazione(c.volo.dir_x);
            }
            dir_situazione_ = c.volo.dir_x;
            if (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(RIGA_SITUAZIONE, c.clic.x, c.clic.y))
                riga_testa_ = 0, cambia_situazione(c.clic.x < RIGA_SITUAZIONE.x + RIGA_SITUAZIONE.w / 2 ? -1 : 1);
            if (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(RIGA_AVVERSARIO, c.clic.x, c.clic.y))
                riga_testa_ = 1, cambia_avversario(c.clic.x < RIGA_AVVERSARIO.x + RIGA_AVVERSARIO.w / 2 ? -1 : 1);
            if (c.volo.riparti && !stato_.vuoto()) {
                // due volte, perché butta via la guerra
                if (chiede_nuova_guerra_) {
                    stato_ = {};
                    volo_->imposta_stato(stato_);
                    salva_stato();
                    aggiorna_ordini();
                    cambia_situazione(0);
                } else {
                    chiede_nuova_guerra_ = true;
                }
            }
            if (c.conferma && !ordini_[static_cast<std::size_t>(ordine_scelto_)].gia_fuori_uso && !stato_.senza_macchine() && ordine_offerto(ordine_scelto_)) scegli_ordine(ordine_scelto_);
            break;
        case Fase::debriefing:
            if (rientro_ != Rientro::chiuso) {   // 1.4.0: il rientro sta davanti al debriefing
                passo_rientro(c);
                break;
            }
            debriefing_comandi(c);
            if (c.conferma) {
                segna_obiettivi(true);   // 1.10.0: si lascia il debriefing, e il tavolo non si riapre più
                if (da_addestramento_) apri_addestramento();
                else if (ordini_.empty()) nuova();
                else {
                    aggiorna_ordini();
                    imposta_situazione(situazione_);   // il volo può aver cambiato il mondo: sotto il suo stato non si resta
                    cambia_situazione(0);
                    fase_ = Fase::scelta;
                }
            }
            else if (c.volo.riparti && registro_.passi() > 0) {
                // R: si rivede il volo appena finito
                replay_ = std::make_unique<ScenaReplay>(dati_, registro_, regolazioni_);
                replay_->salva_replay_in(cartella_replay_);
                fase_ = Fase::replay;
            }
            break;
        case Fase::replay:
            replay_->passo(c, dt);
            if (replay_->uscita()) {
                replay_.reset();
                fase_ = Fase::debriefing;
            }
            break;
    }
}

void ScenaMissione::disegna(Tela& t, double alfa, const Diagnostica& d) {
    if (fase_ == Fase::replay) replay_->disegna(t, alfa, d);
    else if (fase_ == Fase::volo) {
        volo_->disegna(t, in_pausa_ ? 1.0 : alfa, d);
        if (missione_->addestramento()) disegna_striscia_esercizio(t);
        else if (missione_->ha_compiti()) disegna_striscia_compiti(t);   // 0.87
        if (in_pausa_) disegna_pausa(t);
    }
    else if (fase_ == Fase::briefing) disegna_briefing(t);
    else if (fase_ == Fase::scelta) {
        disegna_scelta(t);
        if (proposta_aperta()) disegna_proposta(t);
    }
    else if (fase_ == Fase::rapida) disegna_rapida(t);
    else if (fase_ == Fase::editor) disegna_editor(t);
    else if (fase_ == Fase::addestramento) disegna_addestramento(t);
    else if (fase_ == Fase::carico) disegna_carico(t);
    else if (fase_ == Fase::opzioni) disegna_opzioni(t);
    else if (rientro_ != Rientro::chiuso) disegna_rientro(t);   // 1.4.0
    else disegna_debriefing(t);
    if (avviso_aiuti_ > 0) {
        --avviso_aiuti_;
        const std::string testo = opzioni_.aiuti ? "CARTELLINI DI AIUTO ACCESI" : "CARTELLINI DI AIUTO SPENTI";
        const int w = b7_.misura(testo) + 12;
        t.rettangolo_pieno(mezzo_x(TELA) - w / 2, 4, w, 13, blocco::NERI);
        t.cornice(mezzo_x(TELA) - w / 2, 4, w, 13, blocco::AMBRA + 6);
        b7_.disegna(t, mezzo_x(TELA), 7, testo, blocco::NERI + 7, Allinea::centro);
    }
}

void ScenaMissione::scrivi(Tela& t, int x, int y, const std::string& riga, std::uint64_t seme, bool penna) const {
    // macchina da scrivere coi difetti controllati: righe un po' alte o basse, il nastro che si scarica; a penna corsivo
    if (penna) {
        b10i_.disegna(t, x, y, riga, tinta::PENNA);
        return;
    }
    const auto cifre = decodifica_utf8(riga);
    int i = 0;
    std::string ch;
    for (std::size_t k = 0, b = 0; k < cifre.size(); ++k) {
        // il byte d'inizio del carattere k
        std::size_t e = b + 1;
        while (e < riga.size() && (static_cast<unsigned char>(riga[e]) & 0xC0) == 0x80) ++e;
        ch = riga.substr(b, e - b);
        b = e;
        if (ch != " ") {
            const double r = rumore(seme, static_cast<std::uint64_t>(i), 31);
            const int dy = r < 0.12 ? 1 : r < 0.24 ? -1 : 0;
            const auto inchiostro = static_cast<std::uint8_t>(blocco::NERI + (rumore(seme, static_cast<std::uint64_t>(i), 47) < 0.3 ? 2 : 1));
            macchina_.disegna(t, x + i * 8, y + dy, ch, inchiostro);
        }
        ++i;
    }
}

// le curve della carta di lavoro: la quinta è sempre più grossa, e a piena carta non diventano un groviglio
double ScenaMissione::curve_lavoro_m(const VistaCarta& v) {
    const double s = v.scala();
    return s > 500.0 ? 500.0 : s > 250.0 ? 200.0 : s > 120.0 ? 100.0 : s > 50.0 ? 40.0 : 20.0;
}

void ScenaMissione::disegna_carta(Tela& t, const VistaCarta& v, bool debriefing) {
    // la carta di lavoro dal terreno vero: foglio, boschi col bordo puntinato, acqua, abitati, curve più fitte man mano che si ingrandisce,
    // con la quinta ingrossata; poi a matita rossa la rotta (nel debriefing tratteggiata, «prevista») e a matita blu le minacce
    const Rettangolo& r = v.area();
    const double scala = v.scala();   // m per pixel
    auto carta = [&](double x, double y, int& px, int& py) { v.schermo(x, y, px, py); };
    const FoglioCarta::Tinte tinte{tinta::FOGLIO + 14, tinta::FOGLIO + 12, tinta::FOGLIO + 11, tinta::T_PRATO, tinta::T_PRATO_OMBRA, tinta::T_BOSCO, tinta::T_BOSCO_SCURO, tinta::T_BOSCO_BORDO,
                                   tinta::T_ACQUA, tinta::T_ACQUA_LINEA, tinta::T_CITTA, tinta::T_CITTA_SCURA, tinta::T_INDUSTRIA, tinta::S_GRIGIO, tinta::T_ROCCIA, tinta::T_CURVE, tinta::T_CURVE_FORTI, tinta::S_NERO};
    foglio_.prepara(v, volo_->terreno(), volo_->luoghi(), tinte, filtri_[F_RILIEVO], filtri_[F_RETE], curve_lavoro_m(v));
    foglio_.disegna(t, v);
    t.imposta_ritaglio(r);
    // reticolo chilometrico ogni 10 km, 50 a tutto il teatro
    const double vx0 = v.cx() - r.w * scala / 2.0, vx1 = v.cx() + r.w * scala / 2.0, vy0 = v.cy() - r.h * scala / 2.0, vy1 = v.cy() + r.h * scala / 2.0;
    if (filtri_[F_RETICOLO]) {
        const double passo_ret = scala > 400.0 ? 50000.0 : 10000.0;
        for (double gx = std::ceil(vx0 / passo_ret) * passo_ret; gx < vx1; gx += passo_ret) {
            int px, py;
            carta(gx, 0, px, py);
            for (int y = r.y; y < r.y + r.h; y += 2) t.pixel(px, y, tinta::FOGLIO + 5);
        }
        for (double gy = std::ceil(vy0 / passo_ret) * passo_ret; gy < vy1; gy += passo_ret) {
            int px, py;
            carta(0, gy, px, py);
            for (int x = r.x; x < r.x + r.w; x += 2) t.pixel(x, py, tinta::FOGLIO + 5);
        }
    }
    // i corridoi di questa sortita e le vie sicure: a tratteggio, con la matita blu dei nostri (dossier 26)
    {
        const auto tratteggio = [&](const std::vector<std::array<double, 2>>& linea, int pieno, int vuoto, std::uint8_t colore) {
            for (std::size_t i = 0; i + 1 < linea.size(); ++i) {
                int ax, ay, bx, by;
                carta(linea[i][0], linea[i][1], ax, ay);
                carta(linea[i + 1][0], linea[i + 1][1], bx, by);
                const int n = std::max(static_cast<int>(std::hypot(bx - ax, by - ay)) / (pieno + vuoto), 1);
                for (int k = 0; k < n; ++k) {
                    const double u0 = static_cast<double>(k) / n, u1 = (k + static_cast<double>(pieno) / (pieno + vuoto)) / n;
                    t.linea(ax + static_cast<int>((bx - ax) * u0), ay + static_cast<int>((by - ay) * u0), ax + static_cast<int>((bx - ax) * u1), ay + static_cast<int>((by - ay) * u1), colore);
                }
            }
        };
        for (const auto& l : volo_->corridoi()) tratteggio(l, 2, 3, tinta::MATITA_BLU + 1);
        for (const auto& v : volo_->vie_sicure()) tratteggio(*v.punti, 6, 2, tinta::MATITA_BLU + 1);
        // 0.93 (regola zona_093; docs/10 §3.9): la zona delle operazioni della guerra limitata, a matita rossa: il bordo pieno e doppio, coi
        // trattini verso l'interno ogni 8 pixel come si segna un limite su una carta militare. Dentro si spara, fuori è crisi. Solo disegno
        if (zona_sulla_carta()) {
            const auto& z = dm_.conflitto.zona;
            for (std::size_t i = 0; i < z.size(); ++i) {
                const auto& a = z[i];
                const auto& b = z[(i + 1) % z.size()];
                int ax, ay, bx, by;
                carta(a[0], a[1], ax, ay);
                carta(b[0], b[1], bx, by);
                t.linea(ax, ay, bx, by, tinta::MATITA_ROSSA);
                // verso l'interno: la normale che porta dentro il poligono, provata a un chilometro dal mezzo del lato
                const double lx = b[0] - a[0], ly = b[1] - a[1], l = std::max(std::hypot(lx, ly), 1.0);
                double nx = -ly / l, ny = lx / l;
                if (!dentro_zona(z, (a[0] + b[0]) / 2.0 + nx * 1000.0, (a[1] + b[1]) / 2.0 + ny * 1000.0)) nx = -nx, ny = -ny;
                // sullo schermo y cresce verso il basso
                const int ox = static_cast<int>(std::lround(nx)), oy = static_cast<int>(std::lround(-ny));
                t.linea(ax + ox, ay + oy, bx + ox, by + oy, tinta::MATITA_ROSSA + 1);
                const int passi = std::max(static_cast<int>(std::hypot(bx - ax, by - ay)) / 8, 1);
                for (int k = 0; k < passi; ++k) {
                    const double f = (k + 0.5) / passi;
                    const int px = ax + static_cast<int>((bx - ax) * f), py = ay + static_cast<int>((by - ay) * f);
                    t.linea(px, py, px + static_cast<int>(std::lround(nx * 4.0)), py + static_cast<int>(std::lround(-ny * 4.0)), tinta::MATITA_ROSSA);
                }
            }
            // il nome, accanto al primo vertice che si vede, verso l'interno
            for (const auto& q : z) {
                int px, py;
                carta(q[0], q[1], px, py);
                if (px < r.x + 4 || py < r.y + 4 || px > r.x + r.w - 120 || py > r.y + r.h - 22) continue;
                scrivi_chiaro(t, b7_, px + 6, py + 6, "ZONA DELLE OPERAZIONI", tinta::MATITA_ROSSA);
                scrivi_chiaro(t, b7_, px + 6, py + 15, "DENTRO GUERRA, FUORI CRISI", tinta::MATITA_ROSSA);
                break;
            }
        }
        // le orbite dell'E-3, a matita rossa: dove la NATO tiene il suo radar che vola (nodo 72)
        const auto orbite = volo_->orbite_awacs();
        const auto nomi = volo_->nomi_orbite_awacs();
        for (std::size_t k = 0; k < orbite.size(); ++k) {
            tratteggio(orbite[k], 5, 3, tinta::MATITA_ROSSA + 1);
            double cx = 0.0, cy = 0.0;
            for (const auto& q : orbite[k]) cx += q[0], cy += q[1];
            int px, py;
            carta(cx / static_cast<double>(orbite[k].size()), cy / static_cast<double>(orbite[k].size()), px, py);
            scrivi_chiaro(t, b7_, px + 4, py - 3, nomi[k], tinta::MATITA_ROSSA);
        }
    }
    // i posti presi, perché le scritte non si coprano: prima i segni e la rotta, poi i nomi dal più importante
    NomiSullaCarta nomi;
    for (const auto& p : volo_->rotta()) {
        int px, py;
        carta(p.x, p.y, px, py);
        nomi.libero(px - 6, py - 13, 22, 20);
    }
    std::vector<const Luogo*> visti;
    for (const Luogo& l : volo_->luoghi().tutti()) {
        if (!Luoghi::si_vede(l, scala) || !luogo_visibile(l)) continue;
        int px, py;
        carta(l.x, l.y, px, py);
        if (v.contiene(px, py)) visti.push_back(&l);
    }
    const auto importanza = [](const Luogo& l) { return l.rango * 2 + (l.tipo == Luogo::Tipo::citta ? 0 : 1); };
    std::stable_sort(visti.begin(), visti.end(), [&](const Luogo* a, const Luogo* b) { return importanza(*a) < importanza(*b); });
    // nostri in rosso, nemico in blu, ma la nostra contraerea e i nostri missili in nero (dossier 10 §3.8); i civili in nero
    const auto colore_luogo = [](const Luogo& l) -> std::uint8_t {
        const bool nostra_nera = l.fazione == "patto" && (l.tipo == Luogo::Tipo::sam || l.segno == "missili");
        return static_cast<std::uint8_t>(l.fazione == "nato" ? tinta::MATITA_BLU : l.fazione == "patto" && !nostra_nera ? tinta::MATITA_ROSSA : tinta::S_NERO);
    };
    const auto alone_carta = static_cast<std::uint8_t>(tinta::FOGLIO + 14);
    for (const Luogo* l : visti) {
        int px, py;
        carta(l->x, l->y, px, py);
        if (l->pista_m > 0.0 && scala < 120.0) {
            // da vicino la pista vera, in scala
            const double u = l->pista_m / 2.0 / scala;
            const int dx = static_cast<int>(std::lround(std::sin(l->pista_prua * G) * u)), dy = static_cast<int>(std::lround(std::cos(l->pista_prua * G) * u));
            t.linea(px - dx, py + dy, px + dx, py - dy, tinta::S_NERO);
        }
        // una città senza corrente: annerita e riquadrata a matita
        if (std::binary_search(volo_->citta_al_buio().begin(), volo_->citta_al_buio().end(), static_cast<int>(l - volo_->luoghi().tutti().data()))) {
            t.rettangolo_pieno(px - 3, py - 3, 7, 7, tinta::S_NERO);
            t.cornice(px - 5, py - 5, 11, 11, tinta::S_NERO);
        }
        disegna_simbolo(t, *l, px, py, colore_luogo(*l), alone_carta);
        nomi.libero(px - 6, py - 10, 13, 15);
    }
    // i nomi geografici stanno sotto ai segni e non occupano il posto dei nomi dei luoghi: vengono dopo, se c'è spazio
    if (filtri_[F_NOMI]) {
        std::vector<std::string> scritti;   // una città e il suo aeroporto hanno spesso lo stesso nome
        for (const Luogo* l : visti) {
            int px, py;
            carta(l->x, l->y, px, py);
            if (std::find(scritti.begin(), scritti.end(), l->nome) != scritti.end()) continue;
            scritti.push_back(l->nome);
            const bool grande = l->tipo == Luogo::Tipo::citta && l->rango <= 1;
            const Carattere& f = grande ? b10_ : b7_;
            const int w = f.misura(l->nome), h = grande ? 11 : 9;
            const std::array<std::array<int, 2>, 4> posti{{{px + 8, py - 4}, {px - 8 - w, py - 4}, {px - w / 2, py - 11 - h}, {px - w / 2, py + 7}}};
            for (const auto& q : posti)
                if (q[0] >= r.x + 1 && q[0] + w < r.x + r.w && nomi.libero(q[0] - 1, q[1] - 1, w + 2, h + 1)) {
                    scrivi_chiaro(t, f, q[0], q[1], l->nome, colore_luogo(*l));
                    break;
                }
        }
        for (const Toponimo& n : volo_->luoghi().toponimi()) {
            if (scala > 400.0 ? n.rango > 1 : scala > 120.0 ? n.rango > 2 : false) continue;
            int px, py;
            carta(n.x, n.y, px, py);
            if (!v.contiene(px, py)) continue;
            const Carattere& f = b10i_;
            const int w = f.misura(n.nome);
            if (nomi.libero(px - w / 2 - 1, py - 6, w + 2, 12)) scrivi_chiaro(t, f, px - w / 2, py - 5, n.nome, n.acqua ? tinta::T_ACQUA_LINEA : tinta::T_CURVE_FORTI);
        }
        // le quote dei rilievi: triangolino e numero
        for (const FoglioCarta::Cima& c : foglio_.cime()) {
            int cx, cy;
            carta(c.x, c.y, cx, cy);
            if (!v.contiene(cx, cy)) continue;
            const std::string q = std::to_string(c.quota);
            if (!nomi.libero(cx - 3, cy - 4, cifre5_.misura(q) + 8, 8)) continue;
            t.linea(cx - 2, cy + 1, cx, cy - 2, tinta::T_CURVE_FORTI);
            t.linea(cx, cy - 2, cx + 2, cy + 1, tinta::T_CURVE_FORTI);
            t.linea(cx - 2, cy + 1, cx + 2, cy + 1, tinta::T_CURVE_FORTI);
            scrivi_chiaro(t, cifre5_, cx + 4, cy - 3, q, tinta::T_CURVE_FORTI);
        }
    }
    // minacce a matita blu (convenzione sovietica: il nemico in blu): anelli della portata dei radar di tiro e simboli
    if (const DifesaAerea* d = volo_->difesa()) {
        int hawk = -1;   // l'ultima batteria segnata: un anello per ciascuna
        Luogo segno;
        segno.fazione = "nato";
        for (const auto& e : d->elementi()) {
            if (e.radar < 0 || !filtri_[F_NEMICO]) continue;
            const Radar& rd = *d->radar()[static_cast<std::size_t>(e.radar)];
            int px, py;
            // al briefing la carta la mette dove la sa l'intelligence; al debriefing dov'era davvero
            auto sc = debriefing ? std::array<double, 2>{0.0, 0.0} : volo_->scarto_noto(e.posto, e.batteria);
            // 1.5.1 (regola correzione_151): la batteria del fascicolo ha la data della sua foto; se il foglio della ricognizione dice che da allora
            // s'è spostata, il segno sta dove la foto l'ha vista (il posto nuovo è il punto B dell'ordine)
            const FascicoloBersaglio& fb = volo_->fascicolo_bersaglio();
            const bool del_fascicolo = !debriefing && e.batteria >= 0 && e.posto == dm_.posto && difese_dal_fascicolo();
            if (del_fascicolo && fb.classe.fisso.c_e) sc = {fb.x - fb.rx, fb.y - fb.ry};
            carta(rd.x() - sc[0], rd.y() - sc[1], px, py);
            if (e.ruolo == "hpi" && e.batteria != hawk) {
                hawk = e.batteria;
                if (filtri_[F_PORTATE]) cerchio(t, px, py, static_cast<int>(20000.0 / scala), tinta::MATITA_BLU + 1, 3);   // 20 km: la portata contro un aereo basso
                if (filtri_[F_SAM]) {
                    segno.tipo = Luogo::Tipo::sam, segno.segno = "sam";
                    disegna_simbolo(t, segno, px, py, tinta::MATITA_BLU, tinta::FOGLIO + 14);
                    if (filtri_[F_NOMI]) {
                        const int w = b10i_.misura("I-HAWK");
                        if (nomi.libero(px + 7, py - 4, w, 11)) scrivi_chiaro(t, b10i_, px + 7, py - 4, "I-HAWK", tinta::MATITA_BLU);
                        else if (nomi.libero(px - 7 - w, py - 4, w, 11)) scrivi_chiaro(t, b10i_, px - 7 - w, py - 4, "I-HAWK", tinta::MATITA_BLU);
                        // 0.97 (regola avversario_097): al briefing, la data dell'informazione sotto il nome; al debriefing niente, è dov'era davvero
                        if (const auto& avv = volo_->avversario(); avv.attivo && !debriefing) {
                            const std::string data = data_teatro(del_fascicolo ? foto_del_fascicolo()->t : avv.info_t);
                            if (nomi.libero(px + 7, py + 8, b7_.misura(data), 9)) scrivi_chiaro(t, b7_, px + 7, py + 8, data, tinta::MATITA_BLU);
                            else if (nomi.libero(px - 7 - b7_.misura(data), py + 8, b7_.misura(data), 9)) scrivi_chiaro(t, b7_, px - 7 - b7_.misura(data), py + 8, data, tinta::MATITA_BLU);
                        }
                    }
                }
            } else if (e.ruolo == "tps43e" && filtri_[F_RADAR]) {
                segno.tipo = Luogo::Tipo::radar, segno.segno = "radar";
                disegna_simbolo(t, segno, px, py, tinta::MATITA_BLU, tinta::FOGLIO + 14);
            }
        }
        // 0.97 (regola avversario_097): le esche. Al briefing quelle che il comando crede batterie, col simbolo della batteria; al debriefing tutte,
        // dette esche
        if (filtri_[F_NEMICO] && filtri_[F_SAM])
            for (const auto& e : volo_->avversario().esche) {
                if (!debriefing && !e.nota) continue;
                if (!debriefing && volo_->avversario().crisi) continue;   // in crisi l'esca sta al sito che la carta già segna
                int px, py;
                carta(e.x, e.y, px, py);
                segno.tipo = Luogo::Tipo::sam, segno.segno = "sam";
                disegna_simbolo(t, segno, px, py, tinta::MATITA_BLU, tinta::FOGLIO + 14);
                const std::string n = debriefing ? std::string("ESCA") : std::string("I-HAWK");
                if (filtri_[F_NOMI] && nomi.libero(px + 7, py - 4, b10i_.misura(n), 11)) scrivi_chiaro(t, b10i_, px + 7, py - 4, n, tinta::MATITA_BLU);
            }
        if (debriefing) {
            // dove i radar l'hanno scoperto: cerchietti blu
            for (const auto& rp : d->radar())
                for (const auto& p : rp->storia(1))
                    if (p.scoperto) {
                        int px, py;
                        carta(p.x, p.y, px, py);
                        cerchio(t, px, py, 3, tinta::MATITA_BLU + 1);
                    }
        }
    }
    // la croce di quel che è fuori uso
    for (const auto& q : volo_->punti_fuori_uso(debriefing)) {
        int px, py;
        carta(q[0], q[1], px, py);
        if (v.contiene(px, py)) disegna_fuori_uso(t, px, py, tinta::S_NERO, alone_carta);
    }
    // le colonne, dov'erano al briefing, coi filtri dei reparti e dei lati
    if (filtri_[F_REPARTI] && (filtri_[F_NEMICO] || filtri_[F_NOSTRI]) && volo_->colonne()) {
        volo_->disegna_colonne(t, [&](double x, double y, int& px, int& py) { carta(x, y, px, py); }, filtri_[F_NEMICO] ? tinta::MATITA_BLU : tinta::FOGLIO + 14, filtri_[F_NOSTRI] ? tinta::MATITA_ROSSA : tinta::FOGLIO + 14, tinta::FOGLIO + 14);
        if (filtri_[F_NOMI])
            for (const auto& c : volo_->colonne()->colonne()) {
                int px, py;
                carta(c.punti[0][0], c.punti[0][1], px, py);
                const bool lato = c.fazione == "patto" ? filtri_[F_NOSTRI] : filtri_[F_NEMICO];
                const int w = b7_.misura(c.nome);
                if (lato && v.contiene(px, py) && nomi.libero(px + 10, py - 7, w, 9)) scrivi_chiaro(t, b7_, px + 10, py - 7, c.nome, c.fazione == "patto" ? tinta::MATITA_ROSSA : tinta::MATITA_BLU);
            }
    }
    // le annotazioni del pilota, a matita magenta perché non si confondano coi lati
    volo_->disegna_annotazioni_carta(t, [&](double x, double y, int& px, int& py) { carta(x, y, px, py); }, tinta::T_ANNOTA, tinta::FOGLIO + 14);
    // la rotta a matita rossa, coi punti e le sigle; quella cambiata dal pilota, nel briefing e in volo
    const auto& rotta = volo_->rotta();
    // 0.88.1 (D68): le sigle dei punti non si coprono fra loro (posto_sigla, luoghi.hpp). Prima i segni dei punti, poi ogni sigla nel primo
    // posto libero attorno al suo punto: in alto a destra, come prima; poi sotto, a sinistra, più su, più giù
    NomiSullaCarta sigle;
    for (const auto& p : rotta) {
        int px, py;
        carta(p.x, p.y, px, py);
        sigle.libero(px - 5, py - 5, 10, 10);
    }
    for (std::size_t i = 0; i < rotta.size(); ++i) {
        int px, py;
        carta(rotta[i].x, rotta[i].y, px, py);
        int qx, qy;
        if (i == 0) {
            double sx, sy;
            volo_->terreno().metri(dm_.partenza[0], dm_.partenza[1], sx, sy);
            carta(sx, sy, qx, qy);
        } else {
            carta(rotta[i - 1].x, rotta[i - 1].y, qx, qy);
        }
        if (debriefing) {
            const double l = std::hypot(px - qx, py - qy);
            const int fx = qx - TAVOLA.x, fy = qy - TAVOLA.y;
            for (double s = 0; s < l; s += 8.0)
                matita_sul_foglio(t, fx + (px - qx) * s / l, fy + (py - qy) * s / l, fx + (px - qx) * std::min(s + 4.0, l) / l,
                                  fy + (py - qy) * std::min(s + 4.0, l) / l, tinta::MATITA_ROSSA + 1, 3);
        } else {
            matita(t, qx, qy, px, py, tinta::MATITA_ROSSA + 1, 1);
            matita(t, qx + 1, qy, px + 1, py, tinta::MATITA_ROSSA + 1, 2, 0.4);
        }
        if (rotta[i].nome == "B") {
            t.linea(px - 4, py - 4, px + 4, py + 4, tinta::MATITA_ROSSA);
            t.linea(px - 4, py + 4, px + 4, py - 4, tinta::MATITA_ROSSA);
        } else {
            cerchio(t, px, py, 4, tinta::MATITA_ROSSA);
        }
        if (!debriefing && static_cast<int>(i) == volo_->punto_scelto()) cerchio(t, px, py, 8, tinta::MATITA_ROSSA);
        const int w = b10i_.misura(rotta[i].nome) + 2;
        const auto q = posto_sigla(sigle, px, py, w, 11, std::array<std::array<int, 2>, 6>{{{6, -12}, {6, 3}, {-6 - w, -12}, {-6 - w, 3}, {-w / 2, -24}, {-w / 2, 8}}});
        scrivi_chiaro(t, b10i_, q[0], q[1], rotta[i].nome, tinta::MATITA_ROSSA);
    }
    if (debriefing) {
        // il volo vero, a penna; gli impatti delle bombe
        const auto& tr = missione_->traccia();
        for (std::size_t i = 1; i < tr.size(); ++i) {
            int ax, ay, bx, by;
            carta(tr[i - 1][0], tr[i - 1][1], ax, ay);
            carta(tr[i][0], tr[i][1], bx, by);
            t.linea(ax, ay, bx, by, tinta::PENNA);
        }
        for (const auto& p : volo_->impatti()) {
            int px, py;
            carta(p[0], p[1], px, py);
            t.rettangolo_pieno(px - 1, py - 1, 3, 3, tinta::S_NERO);
        }
    }
    // la cornice in gradi e primi, come sui fogli veri: dai due punti di riferimento, la proiezione è lineare
    double xa, ya, xb, yb;
    const Terreno& ter = volo_->terreno();
    ter.metri(50.0, 10.0, xa, ya);
    ter.metri(51.0, 11.0, xb, yb);
    const double m_lon = xb - xa, m_lat = yb - ya;
    const int primi = scala > 400.0 ? 60 : scala > 120.0 ? 30 : scala > 50.0 ? 10 : 5;
    const auto gradi = [](int p) {
        char b[16];
        std::snprintf(b, sizeof b, "%d°%02d'", p / 60, p % 60);
        return std::string(b);
    };
    for (int p = static_cast<int>(std::ceil((10.0 + (vx0 - xa) / m_lon) * 60.0 / primi)) * primi; static_cast<double>(p) / 60.0 < 10.0 + (vx1 - xa) / m_lon; p += primi) {
        int px, py;
        carta(xa + (p / 60.0 - 10.0) * m_lon, vy1, px, py);
        t.linea_verticale(px, r.y, r.y + 3, tinta::S_NERO);
        t.linea_verticale(px, r.y + r.h - 4, r.y + r.h - 1, tinta::S_NERO);
        if (filtri_[F_RETICOLO] && px > r.x + 18 && px + 18 < r.x + r.w) scrivi_chiaro(t, b7_, px - b7_.misura(gradi(p)) / 2, r.y + 5, gradi(p), tinta::S_NERO);
    }
    for (int p = static_cast<int>(std::ceil((50.0 + (vy0 - ya) / m_lat) * 60.0 / primi)) * primi; static_cast<double>(p) / 60.0 < 50.0 + (vy1 - ya) / m_lat; p += primi) {
        int px, py;
        carta(vx0, ya + (p / 60.0 - 50.0) * m_lat, px, py);
        t.linea_orizzontale(r.x, r.x + 3, py, tinta::S_NERO);
        t.linea_orizzontale(r.x + r.w - 4, r.x + r.w - 1, py, tinta::S_NERO);
        if (filtri_[F_RETICOLO] && py > r.y + 16 && py + 10 < r.y + r.h) scrivi_chiaro(t, b7_, r.x + 5, py - 4, gradi(p), tinta::S_NERO);
    }
    // la scala grafica, in basso a destra
    {
        const double km = scala > 400.0 ? 50.0 : scala > 120.0 ? 20.0 : scala > 50.0 ? 10.0 : 5.0;
        const int l = static_cast<int>(km * 1000.0 / scala), bx = r.x + r.w - l - 8, by = r.y + r.h - 9;
        t.rettangolo_pieno(bx - 4, by - 10, l + 8, 15, tinta::FOGLIO + 14);
        t.rettangolo_pieno(bx, by, l / 2, 2, tinta::S_NERO);
        t.cornice(bx, by, l, 2, tinta::S_NERO);
        const std::string testo = numero(km, 0) + " KM";
        b7_.disegna(t, bx + l - b7_.misura(testo), by - 9, testo, tinta::S_NERO);
    }
    t.togli_ritaglio();
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::S_NERO);
    t.cornice(r.x - 3, r.y - 3, r.w + 6, r.h + 6, tinta::S_NERO);
}

void ScenaMissione::scrivi_chiaro(Tela& t, const Carattere& f, int x, int y, const std::string& testo, std::uint8_t colore) const {
    scrivi_con_alone(t, f, x, y, testo, colore, tinta::FOGLIO + 14);
}

bool ScenaMissione::luogo_visibile(const Luogo& l) const {
    const bool lato = l.fazione == "nato" ? filtri_[F_NEMICO] : l.fazione == "patto" ? filtri_[F_NOSTRI] : filtri_[F_CIVILI];
    if (!lato) return false;
    switch (l.tipo) {
        case Luogo::Tipo::citta: return filtri_[F_CITTA];
        case Luogo::Tipo::aeroporto: return filtri_[F_AEROPORTI];
        case Luogo::Tipo::centrale: return filtri_[F_CENTRALI];
        case Luogo::Tipo::radar: return filtri_[F_RADAR];
        case Luogo::Tipo::sam: return filtri_[F_SAM];
        case Luogo::Tipo::base: break;
    }
    if (l.segno == "missili") return filtri_[F_MISSILI];
    if (l.segno == "deposito" || l.segno == "poligono" || l.segno == "posto" || l.segno == "ponte") return filtri_[F_DEPOSITI];
    return filtri_[F_REPARTI];
}

void ScenaMissione::disegna_legenda(Tela& t) {
    const Rettangolo f = FOGLIO_LEGENDA;
    ombra_e_foglio(t, f.x, f.y, f.w, f.h, tinta::FOGLIO + 14);
    b7_.disegna(t, f.x + 6, f.y + 4, "LEGENDA · CLIC: ACCENDE E SPEGNE", tinta::S_NERO);
    b7_.disegna(t, f.x + f.w - 6, f.y + 4, "CHIUDI: QUI", tinta::MATITA_ROSSA, Allinea::destra);
    struct Voce {
        const char* testo;
        Luogo::Tipo tipo;
        const char* segno;
        int colore;
    };
    using T = Luogo::Tipo;
    const std::array<Voce, N_FILTRI> voci{{{"CITTÀ, PER GRANDEZZA", T::citta, "citta", tinta::S_NERO},
                                           {"AEROPORTI", T::aeroporto, "aeroporto", tinta::S_NERO},
                                           {"CENTRALI", T::centrale, "centrale", tinta::S_NERO},
                                           {"COMANDI E REPARTI", T::base, "div", tinta::MATITA_BLU},
                                           {"MISSILI A TERRA", T::base, "missili", tinta::MATITA_BLU},
                                           {"DEPOSITI E POLIGONI", T::base, "deposito", tinta::MATITA_BLU},
                                           {"RADAR E ASCOLTO", T::radar, "radar", tinta::MATITA_BLU},
                                           {"SAM", T::sam, "sam", tinta::MATITA_BLU},
                                           {"PORTATE DEI SAM", T::citta, "", tinta::MATITA_BLU + 1},
                                           {"NEMICO: BLU", T::citta, "", tinta::MATITA_BLU},
                                           {"NOSTRI: ROSSO", T::citta, "", tinta::MATITA_ROSSA},
                                           {"CIVILI: NERO", T::citta, "", tinta::S_NERO},
                                           {"NOMI E QUOTE", T::citta, "", tinta::S_NERO},
                                           {"CURVE E SFUMO", T::citta, "", tinta::T_CURVE_FORTI},
                                           {"STRADE E FERROVIE", T::citta, "", tinta::T_CITTA_SCURA},
                                           {"RETICOLO E GRADI", T::citta, "", tinta::FOGLIO + 5}}};
    for (int i = 0; i < N_FILTRI; ++i) {
        const Rettangolo q = riga_legenda(i);
        const Voce& v = voci[static_cast<std::size_t>(i)];
        t.cornice(q.x, q.y + 2, 7, 7, tinta::S_NERO);
        if (filtri_[i]) {
            t.linea(q.x + 1, q.y + 3, q.x + 5, q.y + 7, tinta::S_NERO);
            t.linea(q.x + 1, q.y + 7, q.x + 5, q.y + 3, tinta::S_NERO);
        }
        if (v.segno[0] != '\0') {
            Luogo l;
            l.tipo = v.tipo, l.segno = v.segno, l.rango = 1;
            disegna_simbolo(t, l, q.x + 15, q.y + 8, static_cast<std::uint8_t>(v.colore));
        } else {
            t.rettangolo_pieno(q.x + 11, q.y + 3, 10, 5, static_cast<std::uint8_t>(v.colore));
        }
        b7_.disegna(t, q.x + 27, q.y + 2, v.testo, tinta::S_NERO);
    }
    // i gradi dei reparti sulla bandierina, e l'eccezione del nero
    int x = f.x + 8;
    for (const char* s : {"btg", "rgt", "brg", "div", "crp", "arm"}) {
        Luogo l;
        l.tipo = T::base, l.segno = s;
        disegna_simbolo(t, l, x + 2, f.y + 139, tinta::MATITA_ROSSA);
        std::string nome(s);
        for (auto& ch : nome) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        b7_.disegna(t, x + 13, f.y + 132, nome, tinta::S_NERO);
        x += 37;
    }
    b7_.disegna(t, f.x + 8, f.y + 143, "NOSTRI MISSILI E CONTRAEREA: NERO", tinta::S_NERO);
    disegna_fuori_uso(t, f.x + 204, f.y + 147, tinta::S_NERO);
    b7_.disegna(t, f.x + 212, f.y + 143, "FUORI USO", tinta::S_NERO);
}

std::vector<std::string> ScenaMissione::righe_traffico_previsto() {
    if (previsto_fatto_) return righe_previsto_;
    previsto_fatto_ = true;
    righe_previsto_.clear();
    const auto orario = volo_->orario_civile(giorno_volo_);
    if (!orario) return righe_previsto_;
    // dalla partenza all'ultimo punto del piano, più mezz'ora: le ore in cui si vola
    const double t0 = dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2];
    const double t1 = t0 + (dm_.rotta.empty() ? 3600.0 : dm_.rotta.back().tempo_s + 1800.0);
    std::vector<std::array<double, 2>> rotta;
    double bx = 0.0, by = 0.0;
    volo_->terreno().metri(BASE_LAT, BASE_LON, bx, by);
    if (da_base_) rotta.push_back({bx, by});
    for (const auto& p : dm_.rotta) rotta.push_back({p.x, p.y});
    if (da_base_) rotta.push_back({bx, by});
    const DatiSegniCivili& d = volo_->segni_civili();
    TrafficoPrevisto p = traffico_previsto(*orario, rotta, t0, t1, d.previsto_vicino_m, d.previsto_aerovie);
    for (auto& w : p.aerovie) w.nome = volo_->mostra(w.nome);
    righe_previsto_ = prizrak::righe_traffico_previsto(p, opzioni_gioco().regole.errore_095);   // 0.95 (D80): «ALLE 11: 58 VOLI»
    return righe_previsto_;
}

void ScenaMissione::disegna_briefing(Tela& t) {
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    // la carta di lavoro, piegata sul tavolo
    const Rettangolo rc = CARTA_BRIEFING;
    const Rettangolo& fc = briefing::FOGLIO_CARTA;
    ombra_e_foglio(t, fc, tinta::FOGLIO + 13);
    disegna_carta(t, vista_briefing_, false);
    b10_.disegna(t, rc.x, fc.y + 4, dm_.carta, tinta::S_NERO);
    b7_.disegna(t, rc.x + rc.w, fc.y + 5, "PER USO D'UFFICIO", tinta::S_NERO, Allinea::destra);
    b7_.disegna(t, rc.x + rc.w, rc.y + rc.h + 6, volo_->testo_cielo(), tinta::S_NERO, Allinea::destra);
    b7_.disegna(t, rc.x, rc.y + rc.h + 6, std::string("RETICOLO ") + (vista_briefing_.scala() > 400.0 ? "50" : "10") + " KM · CURVE " + std::to_string(static_cast<int>(curve_lavoro_m(vista_briefing_))) + " M · ×" + std::to_string(1 << vista_briefing_.livello()), tinta::S_NERO);

    // il cartellino del carico (0.75), sul tavolo sopra l'ordine
    {
        const Rettangolo& r = BOTTONE_CARICO;
        ombra_e_foglio(t, r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, "CARICO E INTERFACCIA: TASTO 0", tinta::MATITA_ROSSA, Allinea::centro);
    }
    // 1.3.0 (regola fascicolo_107): il cartellino del fascicolo del bersaglio, accanto a quello del carico
    if (opzioni_.regole.fascicolo_107 && volo_->fascicolo_bersaglio().c_e) {
        const Rettangolo& r = BOTTONE_FASCICOLO;
        ombra_e_foglio(t, r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, "FASCICOLO DEL BERSAGLIO", tinta::MATITA_ROSSA, Allinea::centro);
    }
    // l'ordine dattiloscritto col timbro
    const int ox = FOGLIO_ORDINE.x, oy = FOGLIO_ORDINE.y, ol = FOGLIO_ORDINE.w, oa = FOGLIO_ORDINE.h;
    ombra_e_foglio(t, ox, oy, ol, oa, tinta::FOGLIO + 12);
    for (int y = oy; y < oy + oa; ++y)
        for (int x = ox; x < ox + ol; ++x)
            if (BAYER4[y & 3][x & 3] < 8) t.pixel(x, y, tinta::FOGLIO + 13);
    // timbro a doppia cornice, stampa incompleta
    const int tl = stampino_.misura(dm_.timbro) + 16, tx = ox + ol - tl - 12, ty = oy + 14;
    t.cornice(tx, ty, tl, 30, tinta::PENNA + 1);
    t.cornice(tx + 2, ty + 2, tl - 4, 26, tinta::PENNA + 1);
    stampino_.disegna(t, tx + tl / 2, ty + 8, dm_.timbro, tinta::PENNA + 1, Allinea::centro);
    for (int y = ty; y < ty + 30; ++y)
        for (int x = tx; x < tx + tl; ++x)
            if (t.at(x, y) == tinta::PENNA + 1 && rumore(static_cast<std::uint64_t>(x - TAVOLA.x), static_cast<std::uint64_t>(y - TAVOLA.y), 5) < 0.18)
                t.pixel(x, y, tinta::FOGLIO + 12);
    b10_.disegna(t, ox + ol - 14, oy + 52, dm_.esemplare, tinta::PENNA + 1, Allinea::destra);
    int y = oy + 76;
    {
        // Col tempo del teatro la riga del meteo la scrive la previsione; con quello fissato dall'ordine resta com'è
        // 0.85: l'ordine com'è battuto a questo gradino (titolo, punto «Situazione», punto «Regole»); sul foglio 2 le regole di quella notte
        const bool r85 = conflitto_acceso();
        const Gradino gradino = gradino_del_volo();
        std::vector<std::string> righe = r85 ? dm_.righe_al_gradino(gradino) : dm_.righe;
        if (r85) b7_.disegna(t, ox + 12, oy + 8, foglio_regole_ ? "FOGLIO 2 DI 2 · CLIC: L'ORDINE" : "FOGLIO 1 DI 2 · CLIC: LE REGOLE", tinta::MATITA_ROSSA);
        if (r85 && foglio_regole_) {
            righe = {"Allegato all'ordine № " + std::to_string(dm_.ordine), "REGOLE PER QUESTA NOTTE", std::string("Situazione: ") + nome_gradino(gradino) + ".", ""};
            // 0.86: se il foglio dichiara la zona delle operazioni, la voce «Oltre il confine» la dice
            // 0.93 (regola zona_093): e dice che è segnata sulla carta, e che cosa vale dentro e fuori
            const std::string zona = !voto_acceso() ? std::string{} : zona_sulla_carta() ? dm_.conflitto.zona_testo + " " + TESTO_ZONA_CARTA : dm_.conflitto.zona_testo;
            for (const std::string& r : righe_regole(gradino, zona)) righe.push_back(r);
        } else if (dm_.regime.empty())
            for (std::size_t i = 0; i < righe.size(); ++i)
                if (righe[i].find(". Meteo") != std::string::npos) {
                    const std::string testa = righe[i].substr(0, righe[i].find(". Meteo") + 2);
                    std::size_t fine = i + 1;
                    while (fine < righe.size() && righe[fine].rfind("   ", 0) == 0) ++fine;
                    righe.erase(righe.begin() + static_cast<std::ptrdiff_t>(i), righe.begin() + static_cast<std::ptrdiff_t>(fine));
                    // a capo come il resto dell'ordine, entro 33 caratteri
                    std::vector<std::string> nuove;
                    std::string riga = testa + "Meteo previsto:";
                    std::istringstream parole(volo_->testo_meteo());
                    for (std::string p; parole >> p;) {
                        if (riga.size() + 1 + p.size() > 33) {
                            nuove.push_back(riga);
                            riga = "  ";
                        }
                        riga += " " + p;
                    }
                    nuove.push_back(riga);
                    righe.insert(righe.begin() + static_cast<std::ptrdiff_t>(i), nuove.begin(), nuove.end());
                    break;
                }
        // se le righe sono tante (il foglio delle regole, o un ordine lungo col punto in più) si stringe l'interlinea: la firma resta sopra il protocollo
        // 0.94 (regola civili_094; T5): sul foglio delle regole, sotto, il traffico civile previsto a matita. Le sue righe stanno nello spazio
        std::vector<std::string> matita;
        if (r85 && foglio_regole_ && civili_accesi())
            for (const std::string& riga : righe_traffico_previsto()) {
                std::string cur;
                std::istringstream parole(riga);
                for (std::string w; parole >> w;) {
                    const std::string prova = cur.empty() ? w : cur + " " + w;
                    if (!cur.empty() && b7_.misura(prova) > ol - 24) matita.push_back(cur), cur = "  " + w;
                    else cur = prova;
                }
                if (!cur.empty()) matita.push_back(cur);
            }
        const int spazio_matita = matita.empty() ? 0 : 6 + 9 * static_cast<int>(matita.size());
        const int passo_riga = std::clamp((oy + oa - 30 - spazio_matita - y) / std::max(static_cast<int>(righe.size()), 1), 13, 16);
        for (std::size_t i = 0; i < righe.size(); ++i, y += passo_riga) scrivi(t, ox + 12, y, righe[i], 100 + i);
        if (!matita.empty()) {
            int ym = std::min(y, oy + oa - 30 - spazio_matita) + 2;
            for (const std::string& m : matita) {
                b7_.disegna(t, ox + 12, ym, m, tinta::MATITA_ROSSA);
                ym += 9;
            }
        }
    }
    // firma a penna e protocollo
    for (int i = 0; i < 30 && !(conflitto_acceso() && foglio_regole_); ++i) {   // l'allegato delle regole non è firmato
        const int fx = ox + 104 + i * 3;
        t.linea(fx, y - 8 + static_cast<int>(5 * std::sin(i * 1.3) + 2 * std::sin(i * 3.1)), fx + 3,
                y - 8 + static_cast<int>(5 * std::sin((i + 1) * 1.3) + 2 * std::sin((i + 1) * 3.1)), tinta::PENNA);
    }
    scrivi(t, ox + 12, oy + oa - 22, dm_.protocollo, 900);
    // 0.88: il canale del comando, l'evento del giorno e la copertura, a matita nel margine in alto dell'ordine (sul foglio 1), a sinistra
    // del timbro: chi ha battuto l'ordine non li sapeva. Al più cinque righe corte
    if (eventi_accesi() && !foglio_regole_)
        for (std::size_t i = 0; i < righe_evento_.size() && i < 5; ++i)
            b7_.disegna(t, ox + 12, oy + 20 + static_cast<int>(i) * 9, righe_evento_[i], tinta::MATITA_ROSSA);
    // 0.92 (regola qualita_092; docs/10 §3.9): chi si ha davanti stanotte, a matita sotto le righe del comando (sul foglio 2 in testa), come le
    // altre cose che chi ha battuto l'ordine non sapeva. Non in addestramento
    if (qualita_accesa() && conflitto_acceso()) {
        std::string a = nome_qualita(dm_.avversario);
        for (auto& ch : a) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        const int n = eventi_accesi() && !foglio_regole_ ? static_cast<int>(std::min<std::size_t>(righe_evento_.size(), 5)) : 0;
        b7_.disegna(t, ox + 12, oy + 20 + n * 9, "AVVERSARIO: " + a + ".", tinta::MATITA_ROSSA);
    }
    // 0.97 (regola avversario_097; concept 05 §5.1–§5.3): di quando è ciò che il comando sa delle difese, sotto, a matita. In crisi si spostano;
    // dopo che ci hanno scoperti, il comando lo dice
    if (const auto& avv = volo_->avversario(); avv.attivo && !foglio_regole_) {
        int n = eventi_accesi() ? static_cast<int>(std::min<std::size_t>(righe_evento_.size(), 5)) : 0;
        n += qualita_accesa() && conflitto_acceso();
        for (const std::string& r : righe_difese()) b7_.disegna(t, ox + 12, oy + 20 + n++ * 9, r, tinta::MATITA_ROSSA);
    }

    // la foto di ricognizione con la graffetta: piccola accanto alla legenda; un clic la ingrandisce
    const int fx = FOTO_PICCOLA.x, fy = FOTO_PICCOLA.y, pw = FOTO_PICCOLA.w - 8, ph = foto_w_ > 0 ? foto_h_ * pw / foto_w_ : 0;
    ombra_e_foglio(t, fx, fy, FOTO_PICCOLA.w, FOTO_PICCOLA.h, tinta::FOGLIO + 15);
    for (int yy = 0; yy < ph; ++yy)
        for (int xx = 0; xx < pw; ++xx) t.riga(fy + 4 + yy)[fx + 4 + xx] = foto_[static_cast<std::size_t>(yy * foto_h_ / ph) * foto_w_ + static_cast<std::size_t>(xx * foto_w_ / pw)];
    b7_.disegna(t, fx + 5, fy + ph + 6, dm_.foto, tinta::S_NERO);
    t.rettangolo_pieno(fx + 20, fy - 4, 4, 22, tinta::GRAFITE + 2);
    t.cornice(fx + 18, fy - 6, 8, 26, tinta::GRAFITE);
    {
        int yh = fy + ph + 16;
        for (const char* r : {"TIRA UN PUNTO: SPOSTA", "CANC TOGLIE, R DA CAPO", "ROTELLA: ZOOM", "DESTRO: SPOSTA CARTA", "INVIO: DECOLLO", "ESC: ESCE"}) {
            if (yh + 8 > fy + FOTO_PICCOLA.h) break;
            b7_.disegna(t, fx + 5, yh, r, tinta::S_NERO);
            yh += 9;
        }
    }

    // la legenda su un cartoncino e il comando
    const int lx = briefing::CARTONCINO.x, ly = briefing::CARTONCINO.y;
    ombra_e_foglio(t, briefing::CARTONCINO, tinta::FOGLIO + 14);
    t.cornice(BOTTONE_LEGENDA.x, BOTTONE_LEGENDA.y, BOTTONE_LEGENDA.w, BOTTONE_LEGENDA.h, tinta::S_NERO);
    b7_.disegna(t, BOTTONE_LEGENDA.x + BOTTONE_LEGENDA.w / 2, BOTTONE_LEGENDA.y + 1, "FILTRI", tinta::S_NERO, Allinea::centro);
    {
        static constexpr std::array<const char*, 5> FORME{"MATITA: SPENTA", "MATITA: CROCE", "MATITA: CERCHIO", "MATITA: TRIANGOLO", "MATITA: TRATTO"};
        t.cornice(BOTTONE_MATITA.x, BOTTONE_MATITA.y, BOTTONE_MATITA.w, BOTTONE_MATITA.h, tinta::S_NERO);
        if (matita_ > 0) t.rettangolo_pieno(BOTTONE_MATITA.x + 1, BOTTONE_MATITA.y + 1, BOTTONE_MATITA.w - 2, BOTTONE_MATITA.h - 2, tinta::PENNA + 3);
        b7_.disegna(t, BOTTONE_MATITA.x + BOTTONE_MATITA.w / 2, BOTTONE_MATITA.y + 1, FORME[static_cast<std::size_t>(matita_)], tinta::S_NERO, Allinea::centro);
    }
    // la legenda è la stessa della carta F3
    disegna_legenda_carta(t, b7_, lx + 6, ly + 17, tinta::S_NERO, tinta::MATITA_ROSSA, 10, 13);
    // le novità dal comando: una striscia di telescrivente incollata sotto la foto
    if (const auto righe = volo_->dal_comando(); !righe.empty()) {
        const int sh = 3 + 9 * static_cast<int>(righe.size()), sy = fondo(TAVOLA) - 2 - sh;
        ombra_e_foglio(t, fx, sy, 164, sh, tinta::FOGLIO + 15);
        for (std::size_t i = 0; i < righe.size(); ++i) b7_.disegna(t, fx + 3, sy + 2 + 9 * static_cast<int>(i), righe[i], tinta::S_NERO);
    }

    if (foto_grande_) {
        ombra_e_foglio(t, fx, fy - 4, foto_w_ + 8, foto_h_ + 26, tinta::FOGLIO + 15);
        for (int yy = 0; yy < foto_h_; ++yy)
            std::copy_n(foto_.begin() + static_cast<std::ptrdiff_t>(yy) * foto_w_, foto_w_, t.riga(fy + yy) + fx + 4);
        scrivi(t, fx + 6, fy + foto_h_ + 4, dm_.foto, 950);
    }
    if (legenda_aperta_) disegna_legenda(t);
    if (fascicolo_b_ >= 0) disegna_fascicolo_briefing(t);
}

}  // namespace prizrak
