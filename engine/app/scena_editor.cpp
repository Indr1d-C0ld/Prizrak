// La partita veloce e l'editor delle missioni (nodo 64; visione §10.8). Due fogli in più sul tavolo degli ordini.
// La partita veloce scrive un file come quelli di data/missioni; l'editor apre qualunque missione, sposta i punti sulla carta di lavoro, cambia ora e situazione,
// controlla carburante e confine, e salva in una cartella sua: i file del gioco non si toccano mai.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

namespace {

constexpr double VELOCITA_PIANO = 850.0 / 3.6;   // come le missioni del gioco
constexpr double BASE_LAT = 50.810, BASE_LON = 10.840;   // la Sosna, come in scena_missione.cpp
// Quel che il Prizrak brucia a 850 km/h e bassa quota, a motori al regime di crociera: misurato col modello (prove_editor.cpp). Il pieno è 7000 kg
constexpr double CONSUMO_KG_S = 1.15, PIENO_KG = 7000.0, RISERVA_KG = 800.0;

bool dentro(const ClicSchermo& c, const Rettangolo& r) { return c.x >= r.x && c.y >= r.y && c.x < r.x + r.w && c.y < r.y + r.h; }

Rettangolo riga_rapida(int i) { return {80, 100 + i * 34, 480, 30}; }
constexpr Rettangolo GENERA{80, 330, 236, 22}, APRI_EDITOR{324, 330, 236, 22}, NUOVO_SEME{80, 358, 236, 18}, TORNA_RAPIDA{324, 358, 236, 18};

// il pannello dell'editor, a destra della carta
Rettangolo riga_editor(int i) { return {430, 64 + i * 22, 196, 19}; }
enum RigaEditor { R_ORA, R_SITUAZIONE, R_PARTENZA, R_TEATRO, R_FINESTRA, R_AGGIUNGI, R_TOGLI, R_SALVA, R_PROVA, R_TORNA, N_RIGHE_EDITOR };

std::string due(int v) {
    char b[8];
    std::snprintf(b, sizeof b, "%02d", v);
    return b;
}

std::string per_file(std::string s) {
    std::string r;
    for (const char c : s) r += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_';
    return r.empty() ? "missione" : r;
}

}  // namespace

std::string ScenaMissione::cartella_missioni() const { return (cartella_replay_.empty() ? std::string("replay") : cartella_replay_) + "/missioni"; }

void ScenaMissione::apri_file(const std::string& file) {
    nome_missione_ = std::filesystem::path(file).stem().string();
    dm_ = DatiMissione::carica(file, volo_->terreno());
    applica_quando();
    volo_->imposta_altri_siti(dm_.altri_siti);
    volo_->imposta_stato(stato_);
    foto_.clear();
    prepara_missione();
    fase_ = Fase::briefing;
}

// ---------- la partita veloce

void ScenaMissione::passo_rapida(const ComandiBanco& c) {
    if (c.indietro) {
        fase_ = Fase::scelta;
        return;
    }
    const auto genera = [this]() -> std::string {
        const MissioneRapida m = genera_rapida(rapida_, dati_, volo_->terreno(), volo_->luoghi());
        std::filesystem::create_directories(cartella_missioni());
        const std::string f = cartella_missioni() + "/rapida_" + rapida_.codice() + ".toml";
        std::ofstream(f) << m.toml;
        return f;
    };
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        for (int i = 0; i < 6; ++i) {
            const Rettangolo r = riga_rapida(i);
            if (!dentro(c.clic, r)) continue;
            const int verso = c.clic.x < r.x + r.w / 2 ? -1 : 1;
            switch (i) {
                case 0: rapida_.tipo = (rapida_.tipo + verso + ParametriRapida::N_TIPI) % ParametriRapida::N_TIPI; break;
                case 1: rapida_.ora = (rapida_.ora + verso + ParametriRapida::N_ORE) % ParametriRapida::N_ORE; break;
                case 2: rapida_.guerra = !rapida_.guerra; break;
                case 3: rapida_.in_volo = !rapida_.in_volo; break;
                case 4: rapida_.teatro_acceso = !rapida_.teatro_acceso; break;
                default: rapida_.seme = static_cast<std::uint32_t>(static_cast<std::int64_t>(rapida_.seme) + verso) % 2176782336u; break;
            }
        }
        if (dentro(c.clic, NUOVO_SEME)) rapida_.seme = static_cast<std::uint32_t>((static_cast<std::uint64_t>(rapida_.seme) * 2862933555777941757ull + 3037000493ull) >> 33) % 2176782336u;
        if (dentro(c.clic, TORNA_RAPIDA)) fase_ = Fase::scelta;
        try {
            if (dentro(c.clic, APRI_EDITOR)) apri_editor(genera());
            else if (dentro(c.clic, GENERA)) apri_file(genera());
        } catch (const std::exception& e) {
            ed_messaggio_ = e.what();
        }
    }
    if (c.conferma && fase_ == Fase::rapida) {
        try {
            apri_file(genera());
        } catch (const std::exception& e) {
            ed_messaggio_ = e.what();
        }
    }
}

void ScenaMissione::disegna_rapida(Tela& t) {
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    ombra_e_foglio(t, 50, 22, 540, 436, tinta::FOGLIO + 13);
    stampino_.disegna(t, 320, 34, "SEGЯETISSIMO", tinta::PENNA + 1, Allinea::centro);
    a14_.disegna(t, 320, 60, "PARTITA VELOCE", tinta::S_NERO, Allinea::centro);
    b7_.disegna(t, 320, 80, "UNA MISSIONE DA UN SEME: STESSO CODICE, STESSA MISSIONE", tinta::GRAFITE, Allinea::centro);
    const std::string valori[6] = {ParametriRapida::nome_tipo(rapida_.tipo), ParametriRapida::nome_ora(rapida_.ora), rapida_.guerra ? "GUERRA APERTA" : "IN PACE: DA NEGARE",
                                   rapida_.in_volo ? "GIÀ IN VOLO" : "DECOLLO DALLA SOSNA", rapida_.teatro_acceso ? "TUTTO IL TEATRO ACCESO" : "SOLO LA DIFESA DEL BERSAGLIO", std::to_string(rapida_.seme)};
    static constexpr const char* NOMI[6] = {"BERSAGLIO", "ORA", "SITUAZIONE", "PARTENZA", "DIFESE", "SEME"};
    for (int i = 0; i < 6; ++i) {
        const Rettangolo r = riga_rapida(i);
        t.cornice(r.x, r.y, r.w, r.h - 4, tinta::GRAFITE + 2);
        b7_.disegna(t, r.x + 8, r.y + 4, NOMI[i], tinta::MATITA_ROSSA);
        b10_.disegna(t, r.x + r.w / 2, r.y + 12, valori[i], tinta::S_NERO, Allinea::centro);
        b10_.disegna(t, r.x + 10, r.y + 12, "<", tinta::GRAFITE);
        b10_.disegna(t, r.x + r.w - 10, r.y + 12, ">", tinta::GRAFITE, Allinea::destra);
    }
    const auto bottone = [&](const Rettangolo& r, const std::string& s, int colore) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        t.cornice(r.x, r.y, r.w, r.h, colore);
        b7_.disegna(t, r.x + r.w / 2, r.y + r.h / 2 - 3, s, colore, Allinea::centro);
    };
    bottone(GENERA, "GENERA E VAI AL BRIEFING: INVIO", tinta::MATITA_ROSSA);
    bottone(APRI_EDITOR, "GENERA E APRI NELL'EDITOR", tinta::S_NERO);
    bottone(NUOVO_SEME, "UN ALTRO SEME", tinta::S_NERO);
    bottone(TORNA_RAPIDA, "TORNA AGLI ORDINI: ESC", tinta::S_NERO);
    a14_.disegna(t, 320, 392, "CODICE " + rapida_.codice(), tinta::PENNA + 1, Allinea::centro);
    if (!ed_messaggio_.empty()) b7_.disegna(t, 320, 420, ed_messaggio_, tinta::MATITA_ROSSA, Allinea::centro);
    b7_.disegna(t, 320, 440, "CLIC A SINISTRA O A DESTRA DI UNA RIGA: CAMBIA. IL FILE VA IN " + cartella_missioni(), tinta::S_NERO, Allinea::centro);
}

// ---------- l'editor

void ScenaMissione::apri_editor(const std::string& file) {
    ed_ = DatiMissione::carica(file, volo_->terreno());
    dm_ = ed_;
    ed_file_ = file;
    nome_missione_ = std::filesystem::path(file).stem().string();
    ed_scelto_ = -1;
    ed_messaggio_.clear();
    volo_->imposta_altri_siti(ed_.altri_siti);
    prepara_missione();
    vista_editor_ = vista_iniziale(CARTA_EDITOR);
    fase_ = Fase::editor;
}

// La carta mostra la missione com'è nel foglio dell'editor: si rifà da capo, e si resta nell'editor
void ScenaMissione::aggiorna_editor() {
    dm_ = ed_;
    prepara_missione();
    fase_ = Fase::editor;
}

void ScenaMissione::ricalcola_tempi() {
    // da capo, a 850 km/h dalla partenza; la finestra resta quella di prima dopo il bersaglio
    double px = 0.0, py = 0.0;
    volo_->terreno().metri(ed_.partenza[0], ed_.partenza[1], px, py);
    double t_b_prima = 0.0;
    for (const auto& p : ed_.rotta)
        if (p.nome == "B") t_b_prima = p.tempo_s;
    const double margine = ed_.finestra_s - t_b_prima;
    double t = 0.0;
    for (auto& p : ed_.rotta) {
        t += std::hypot(p.x - px, p.y - py) / VELOCITA_PIANO;
        p.tempo_s = std::round(t);
        px = p.x, py = p.y;
        volo_->terreno().gradi(p.x, p.y, p.lat, p.lon);
    }
    for (const auto& p : ed_.rotta)
        if (p.nome == "B") ed_.finestra_s = std::round(p.tempo_s + std::max(margine, 120.0));
    // la prua della partenza: verso il primo punto
    if (!ed_.rotta.empty()) {
        double ax = 0.0, ay = 0.0;
        volo_->terreno().metri(ed_.partenza[0], ed_.partenza[1], ax, ay);
        ed_.partenza[3] = std::fmod(std::atan2(ed_.rotta[0].x - ax, ed_.rotta[0].y - ay) * 180.0 / 3.14159265358979 + 360.0, 360.0);
    }
}

std::vector<std::string> ScenaMissione::verifica_editor() const {
    std::vector<std::string> r;
    double px = 0.0, py = 0.0, lung = 0.0;
    volo_->terreno().metri(ed_.partenza[0], ed_.partenza[1], px, py);
    if (ed_.decollo) {
        double bx = 0.0, by = 0.0;
        volo_->terreno().metri(BASE_LAT, BASE_LON, bx, by);
        lung += std::hypot(px - bx, py - by);
        // e dall'ultimo punto si torna alla base
        if (!ed_.rotta.empty()) lung += std::hypot(ed_.rotta.back().x - bx, ed_.rotta.back().y - by);
    }
    int passaggi = 0;
    const CalendarioAereo* cal = volo_->calendario_aereo();
    bool est_prima = cal ? cal->a_est(px, py) : true;
    bool c_e_b = false;
    for (const auto& p : ed_.rotta) {
        lung += std::hypot(p.x - px, p.y - py);
        px = p.x, py = p.y;
        c_e_b = c_e_b || p.nome == "B";
        if (cal) {
            const bool est = cal->a_est(p.x, p.y);
            if (est != est_prima) ++passaggi;
            est_prima = est;
        }
    }
    const double kg = lung / VELOCITA_PIANO * CONSUMO_KG_S;
    char b[96];
    std::snprintf(b, sizeof b, "ROTTA %.0f KM, %.0f MINUTI A 850 KM/H", lung / 1000.0, lung / VELOCITA_PIANO / 60.0);
    r.push_back(b);
    std::snprintf(b, sizeof b, "CARBURANTE: %.0f KG DI %.0f, STIMA", kg, PIENO_KG);
    r.push_back(b);
    if (kg > PIENO_KG - RISERVA_KG) r.push_back("NON BASTA: ACCORCIA LA ROTTA");
    if (!c_e_b) r.push_back("MANCA IL PUNTO B: IL BERSAGLIO");
    if (cal && passaggi == 0) r.push_back("LA ROTTA NON PASSA IL CONFINE");
    if (cal && !est_prima) r.push_back("L'ULTIMO PUNTO È OLTRE IL CONFINE");
    if (r.size() == 2) r.push_back("TUTTO IN ORDINE");
    return r;
}

std::string ScenaMissione::salva_editor() {
    std::filesystem::create_directories(cartella_missioni());
    // i file del gioco non si toccano: una missione di data/missioni si salva come copia
    std::string f = ed_file_;
    if (std::filesystem::path(f).parent_path() != std::filesystem::path(cartella_missioni())) f = cartella_missioni() + "/" + per_file(ed_.nome) + ".toml";
    if (ed_.difficolta.empty() || ed_.difficolta == "RAPIDA") ed_.difficolta = "DALL'EDITOR";
    std::ofstream(f) << ed_.in_toml();
    ed_file_ = f;
    return f;
}

void ScenaMissione::passo_editor(const ComandiBanco& c) {
    if (c.indietro) {
        apri_scelta();
        return;
    }
    if (c.carta_dx != 0 || c.carta_dy != 0) vista_editor_.trascina(c.carta_dx, c.carta_dy);
    if (c.clic.tipo == ClicSchermo::Tipo::nessuno) return;
    if (vista_editor_.contiene(c.clic.x, c.clic.y)) {
        if (c.clic.tipo == ClicSchermo::Tipo::ingrandisci || c.clic.tipo == ClicSchermo::Tipo::riduci) {
            vista_editor_.zoom(c.clic.tipo == ClicSchermo::Tipo::ingrandisci ? 1 : -1, c.clic.x, c.clic.y);
            return;
        }
        if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
        // il punto più vicino entro 8 pixel si sceglie; altrimenti quello scelto va lì. Il bersaglio non si sposta: è dov'è
        int vicino = -1;
        double meglio = 9.0;
        for (int i = 0; i < static_cast<int>(ed_.rotta.size()); ++i) {
            int sx = 0, sy = 0;
            vista_editor_.schermo(ed_.rotta[static_cast<std::size_t>(i)].x, ed_.rotta[static_cast<std::size_t>(i)].y, sx, sy);
            const double d = std::hypot(sx - c.clic.x, sy - c.clic.y);
            if (d < meglio) meglio = d, vicino = i;
        }
        if (vicino >= 0) {
            ed_scelto_ = vicino;
        } else if (ed_scelto_ >= 0 && ed_scelto_ < static_cast<int>(ed_.rotta.size())) {
            auto& p = ed_.rotta[static_cast<std::size_t>(ed_scelto_)];
            if (p.nome == "B") {
                ed_messaggio_ = "IL BERSAGLIO NON SI SPOSTA";
            } else {
                vista_editor_.mondo(c.clic.x + 0.5, c.clic.y + 0.5, p.x, p.y);
                ricalcola_tempi();
                aggiorna_editor();
                ed_messaggio_.clear();
            }
        }
        return;
    }
    if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
    for (int i = 0; i < N_RIGHE_EDITOR; ++i) {
        const Rettangolo r = riga_editor(i);
        if (!dentro(c.clic, r)) continue;
        const int verso = c.clic.x < r.x + r.w / 2 ? -1 : 1;
        bool cambiato = true;
        switch (i) {
            case R_ORA: {
                int m = (ed_.ora[0] * 60 + ed_.ora[1] + verso * 10 + 1440) % 1440;
                ed_.ora[0] = m / 60, ed_.ora[1] = m % 60;
                break;
            }
            case R_SITUAZIONE: ed_.guerra = ed_.guerra_nel_foglio = !ed_.guerra_nel_foglio; break;
            case R_PARTENZA: ed_.decollo = !ed_.decollo; break;
            case R_TEATRO: ed_.altri_siti = !ed_.altri_siti, volo_->imposta_altri_siti(ed_.altri_siti); break;
            case R_FINESTRA: ed_.finestra_s = std::max(ed_.finestra_s + verso * 60.0, 60.0); break;
            case R_AGGIUNGI: {
                // a metà fra lo scelto e il seguente; senza scelta, prima del bersaglio
                int dopo = ed_scelto_;
                if (dopo < 0)
                    for (int k = 0; k < static_cast<int>(ed_.rotta.size()); ++k)
                        if (ed_.rotta[static_cast<std::size_t>(k)].nome == "B") dopo = k - 1;
                dopo = std::clamp(dopo, 0, static_cast<int>(ed_.rotta.size()) - 2);
                PuntoRotta n;
                const auto& a = ed_.rotta[static_cast<std::size_t>(dopo)];
                const auto& b = ed_.rotta[static_cast<std::size_t>(dopo + 1)];
                n.x = (a.x + b.x) / 2.0, n.y = (a.y + b.y) / 2.0;
                int k = 2;
                for (bool usato = true; usato; ++k) {
                    usato = false;
                    for (const auto& p : ed_.rotta) usato = usato || p.nome == std::to_string(k);
                    if (!usato) n.nome = std::to_string(k);
                }
                ed_.rotta.insert(ed_.rotta.begin() + dopo + 1, n);
                ed_scelto_ = dopo + 1;
                ricalcola_tempi();
                break;
            }
            case R_TOGLI:
                if (ed_scelto_ < 0 || ed_scelto_ >= static_cast<int>(ed_.rotta.size())) ed_messaggio_ = "SCEGLI PRIMA UN PUNTO SULLA CARTA", cambiato = false;
                else if (ed_.rotta[static_cast<std::size_t>(ed_scelto_)].nome == "B" || ed_.rotta.size() <= 2) ed_messaggio_ = "QUESTO PUNTO RESTA", cambiato = false;
                else ed_.rotta.erase(ed_.rotta.begin() + ed_scelto_), ed_scelto_ = -1, ricalcola_tempi();
                break;
            case R_SALVA: ed_messaggio_ = "SALVATA: " + salva_editor(), cambiato = false; break;
            case R_PROVA: {
                const std::string f = salva_editor();
                apri_file(f);
                return;
            }
            case R_TORNA: apri_scelta(); return;
            default: cambiato = false; break;
        }
        if (cambiato) aggiorna_editor();
    }
}

void ScenaMissione::disegna_editor(Tela& t) {
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    ombra_e_foglio(t, 50, 22, 584, 436, tinta::FOGLIO + 13);
    b10_.disegna(t, CARTA_EDITOR.x, 26, "EDITOR · " + ed_.nome, tinta::S_NERO);
    disegna_carta(t, vista_editor_, false);
    t.cornice(CARTA_EDITOR.x - 1, CARTA_EDITOR.y - 1, CARTA_EDITOR.w + 2, CARTA_EDITOR.h + 2, tinta::S_NERO);
    // i punti, coi loro nomi e tempi; lo scelto in rosso
    for (int i = 0; i < static_cast<int>(ed_.rotta.size()); ++i) {
        const auto& p = ed_.rotta[static_cast<std::size_t>(i)];
        int sx = 0, sy = 0;
        vista_editor_.schermo(p.x, p.y, sx, sy);
        if (!vista_editor_.contiene(sx, sy)) continue;
        const auto colore = static_cast<std::uint8_t>(i == ed_scelto_ ? tinta::MATITA_ROSSA : tinta::PENNA + 1);
        t.cornice(sx - 4, sy - 4, 9, 9, colore);
        if (i == ed_scelto_) t.cornice(sx - 6, sy - 6, 13, 13, colore);
        b7_.disegna(t, sx + 8, sy - 3, p.nome + " " + std::to_string(static_cast<int>(p.tempo_s / 60)) + "'" + due(static_cast<int>(p.tempo_s) % 60), colore);
    }
    const std::string valori[N_RIGHE_EDITOR] = {
        "ORE " + due(ed_.ora[0]) + ":" + due(ed_.ora[1]), ed_.guerra_nel_foglio ? "GUERRA APERTA" : "IN PACE", ed_.decollo ? "DALLA SOSNA" : "GIÀ IN VOLO",
        ed_.altri_siti ? "TEATRO ACCESO" : "SOLO LA SUA DIFESA", "FINESTRA " + std::to_string(static_cast<int>(ed_.finestra_s / 60)) + " MIN",
        "AGGIUNGI UN PUNTO", "TOGLI IL PUNTO SCELTO", "SALVA", "SALVA E PROVA IN VOLO", "TORNA AGLI ORDINI: ESC"};
    for (int i = 0; i < N_RIGHE_EDITOR; ++i) {
        const Rettangolo r = riga_editor(i);
        const bool doppio = i <= R_FINESTRA;
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        t.cornice(r.x, r.y, r.w, r.h, i == R_PROVA ? tinta::MATITA_ROSSA : tinta::GRAFITE + 1);
        b7_.disegna(t, r.x + r.w / 2, r.y + 6, valori[i], i == R_PROVA ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
        if (doppio) {
            b7_.disegna(t, r.x + 5, r.y + 6, "<", tinta::GRAFITE);
            b7_.disegna(t, r.x + r.w - 5, r.y + 6, ">", tinta::GRAFITE, Allinea::destra);
        }
    }
    int y = riga_editor(N_RIGHE_EDITOR).y + 6;
    b7_.disegna(t, 430, y, "VERIFICA", tinta::MATITA_ROSSA);
    for (const auto& r : verifica_editor()) b7_.disegna(t, 430, y += 11, r, r.find("NON") != std::string::npos || r.find("MANCA") != std::string::npos ? tinta::MATITA_ROSSA : tinta::S_NERO);
    if (!ed_messaggio_.empty()) b7_.disegna(t, 430, y + 16, ed_messaggio_.substr(0, 38), tinta::MATITA_ROSSA);
    b7_.disegna(t, CARTA_EDITOR.x, CARTA_EDITOR.y + CARTA_EDITOR.h + 6, "CLIC SU UN PUNTO: LO SCEGLIE · CLIC ALTROVE: CE LO PORTA · ROTELLA: ZOOM · DESTRO: SPOSTA", tinta::S_NERO);
}

}  // namespace prizrak
