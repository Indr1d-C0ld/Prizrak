// La partita veloce e l'editor delle missioni (nodo 64; visione §10.8). Due fogli in più sul tavolo degli ordini.
// La partita veloce scrive un file come quelli di data/missioni; l'editor apre qualunque missione, sposta i punti sulla carta di lavoro, cambia ora e situazione,
// controlla carburante e confine, e salva in una cartella sua: i file del gioco non si toccano mai.
// Dalla 0.70: il bersaglio fra quelli veri del teatro, le forze (difese e tensione), il meteo, il testo dell'ordine scritto a mano, e lo scambio: un file trascinato
// sulla finestra, gli appunti del sistema, e il nastro che porta con sé la missione.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"
#include "toml.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

namespace {

constexpr double VELOCITA_PIANO = 850.0 / 3.6;   // come le missioni del gioco
// Quel che il Prizrak brucia a 850 km/h e bassa quota, a motori al regime di crociera: misurato col modello (prove_editor.cpp). Il pieno è 7000 kg
constexpr double CONSUMO_KG_S = 1.15, PIENO_KG = 7000.0, RISERVA_KG = 800.0;

bool dentro(const ClicSchermo& c, const Rettangolo& r) { return contiene(r, c.x, c.y); }

constexpr int RIGHE_RAPIDA = 8;   // dove stanno le cose: disposizioni.hpp

// il pannello dell'editor, a destra della carta
enum RigaEditor { R_BERSAGLIO, R_ORA, R_SITUAZIONE, R_AVVERSARIO, R_PATTO, R_PARTENZA, R_DIFESE, R_TENSIONE, R_METEO, R_VENTO, R_FINESTRA, R_AGGIUNGI, R_TOGLI, R_TESTO, R_SALVA, R_PROVA, R_SCAMBIO, R_TORNA, N_RIGHE_EDITOR };
// la tensione con cui si parte: le soglie di nome_tensione (prove.cpp), che sono quelle dei caccia
constexpr double TENSIONI[4] = {0.0, 0.5, 1.0, 2.0};
constexpr const char* NOMI_TENSIONE[4] = {"QUELLA DEL TEATRO", "QUALCHE DOMANDA", "ALLERTA", "CRISI"};
// il testo dell'ordine: quante righe e quanto lunghe, come sul foglio del briefing
constexpr int RIGHE_ORDINE = 24, LUNGA_ORDINE = 34;

// maiuscole anche per le lettere accentate (UTF-8, da U+00E0 a U+00FE)
std::string maiuscole(const std::string& s) {
    std::string r = s;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const auto c = static_cast<unsigned char>(r[i]);
        if (c >= 'a' && c <= 'z') r[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < r.size()) {
            const auto d = static_cast<unsigned char>(r[i + 1]);
            if (d >= 0xA0 && d <= 0xBE && d != 0xB7) r[i + 1] = static_cast<char>(d - 0x20);
            ++i;
        }
    }
    return r;
}

// i caratteri di una stringa UTF-8, uno per uno
std::vector<std::string> lettere(const std::string& s) {
    std::vector<std::string> r;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const std::size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        r.push_back(s.substr(i, n));
        i += n;
    }
    return r;
}
char32_t punto_codice(const std::string& l) {
    const auto c = [&](std::size_t i) { return static_cast<char32_t>(static_cast<unsigned char>(l[i])); };
    if (l.size() == 1) return c(0);
    if (l.size() == 2) return (c(0) & 0x1F) << 6 | (c(1) & 0x3F);
    if (l.size() == 3) return (c(0) & 0x0F) << 12 | (c(1) & 0x3F) << 6 | (c(2) & 0x3F);
    return (c(0) & 0x07) << 18 | (c(1) & 0x3F) << 12 | (c(2) & 0x3F) << 6 | (c(3) & 0x3F);
}

std::string due(int v) {
    char b[8];
    std::snprintf(b, sizeof b, "%02d", v);
    return b;
}

std::string per_file(std::string s) {
    std::string r;
    for (const char c : s) r += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_';
    if (r.size() > 48) r.resize(48);
    // «rapida_» è delle partite veloci, che il foglio degli ordini non mostra: una missione salvata dall'editor ci deve stare
    if (r.rfind("rapida_", 0) == 0) r = "mia_" + r;
    return r.empty() ? "missione" : r;
}

}  // namespace

std::string ScenaMissione::cartella_missioni() const { return (cartella_replay_.empty() ? std::string("replay") : cartella_replay_) + "/missioni"; }

void ScenaMissione::apri_file(const std::string& file) {
    da_addestramento_ = false;
    nome_missione_ = std::filesystem::path(file).stem().string();
    dm_ = DatiMissione::carica(file, volo_->terreno());
    file_missione_ = file;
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
        for (int i = 0; i < RIGHE_RAPIDA; ++i) {
            const Rettangolo r = rapida::riga(i);
            if (!dentro(c.clic, r)) continue;
            const int verso = c.clic.x < r.x + r.w / 2 ? -1 : 1;
            switch (i) {
                case 0: rapida_.tipo = (rapida_.tipo + verso + ParametriRapida::N_TIPI) % ParametriRapida::N_TIPI; break;
                case 1: rapida_.ora = (rapida_.ora + verso + ParametriRapida::N_ORE) % ParametriRapida::N_ORE; break;
                case 2: rapida_.gradino = static_cast<Gradino>((static_cast<int>(rapida_.gradino) + verso + N_GRADINI) % N_GRADINI); break;
                case 3: rapida_.avversario = static_cast<Qualita>((static_cast<int>(rapida_.avversario) + verso + N_QUALITA) % N_QUALITA); break;   // 0.92
                case 4: rapida_.patto = static_cast<Qualita>((static_cast<int>(rapida_.patto) + verso + N_QUALITA) % N_QUALITA); break;   // 0.101.1 (D86)
                case 5: rapida_.in_volo = !rapida_.in_volo; break;
                case 6: rapida_.teatro_acceso = !rapida_.teatro_acceso; break;
                default: rapida_.seme = static_cast<std::uint32_t>(static_cast<std::int64_t>(rapida_.seme) + verso) % 2176782336u; break;
            }
        }
        if (dentro(c.clic, rapida::NUOVO_SEME)) rapida_.seme = static_cast<std::uint32_t>((static_cast<std::uint64_t>(rapida_.seme) * 2862933555777941757ull + 3037000493ull) >> 33) % 2176782336u;
        if (dentro(c.clic, rapida::TORNA)) fase_ = Fase::scelta;
        try {
            if (!rapida_.offerta() && (dentro(c.clic, rapida::APRI_EDITOR) || dentro(c.clic, rapida::GENERA))) return;   // 0.85: in pace e in crisi non si colpisce
            if (dentro(c.clic, rapida::APRI_EDITOR)) apri_editor(genera());
            else if (dentro(c.clic, rapida::GENERA)) apri_file(genera());
        } catch (const std::exception& e) {
            ed_messaggio_ = e.what();
        }
    }
    if (c.conferma && fase_ == Fase::rapida && rapida_.offerta()) {
        try {
            apri_file(genera());
        } catch (const std::exception& e) {
            ed_messaggio_ = e.what();
        }
    }
}

// 1.12.0: la missione che quel codice darebbe, fatta davvero con lo stesso generatore, così l'anteprima e il briefing dicono la stessa cosa
const DatiMissione* ScenaMissione::anteprima_rapida() {
    const std::string codice = rapida_.codice();
    if (codice != codice_anteprima_) {
        codice_anteprima_ = codice;
        foglio_rapida_.reset(), rapida_no_.clear();
        if (rapida_.offerta()) try {
                foglio_rapida_ = std::make_shared<const DatiMissione>(DatiMissione::carica(cartella_missioni() + "/rapida_" + codice + ".toml", volo_->terreno(), genera_rapida(rapida_, dati_, volo_->terreno(), volo_->luoghi()).toml));
            } catch (const std::exception& e) {
                rapida_no_ = e.what();
            }
    }
    return foglio_rapida_.get();
}

void ScenaMissione::disegna_rapida(Tela& t) {
    const Rettangolo& fo = rapida::MODULO;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    // il modulo della richiesta, da un blocco di cartoncini: i buchi in alto e i campi con le loro caselle
    fogli::foglio(t, {fo.x + 3, fo.y + 3, fo.w, fo.h}, 11.0, fogli::Carta::cartoncino, 60);
    fogli::foglio(t, fo, 13.0, fogli::Carta::cartoncino, 61);
    fogli::foro(t, mezzo_x(fo) - 60, fo.y + 12), fogli::foro(t, mezzo_x(fo) + 60, fo.y + 12);
    a14_.disegna(t, fo.x + 16, fo.y + 28, "PARTITA VELOCE", tinta::S_NERO);
    b7_.disegna(t, fo.x + 16, fo.y + 48, "UNA MISSIONE DA UN SEME: STESSO CODICE, STESSA MISSIONE", tinta::GRAFITE);
    b7_.disegna(t, destra(fo) - 16, fo.y + 34, "MODULO 9", tinta::GRAFITE, Allinea::destra);
    t.linea_orizzontale(fo.x + 16, destra(fo) - 17, fo.y + 62, tinta::S_NERO);
    const std::string valori[RIGHE_RAPIDA] = {ParametriRapida::nome_tipo(rapida_.tipo), ParametriRapida::nome_ora(rapida_.ora), maiuscole(nome_gradino(rapida_.gradino)),
                                              maiuscole(nome_qualita(rapida_.avversario)), maiuscole(nome_qualita(rapida_.patto)), rapida_.in_volo ? "GIÀ IN VOLO" : "DECOLLO DALLA SOSNA",
                                              rapida_.teatro_acceso ? "TUTTO IL TEATRO ACCESO" : "SOLO LA DIFESA DEL BERSAGLIO", std::to_string(rapida_.seme)};
    static constexpr const char* NOMI[RIGHE_RAPIDA] = {"BERSAGLIO", "ORA", "SITUAZIONE", "AVVERSARIO", "PATTO", "PARTENZA", "DIFESE", "SEME"};
    for (int i = 0; i < RIGHE_RAPIDA; ++i) {
        const Rettangolo r = rapida::riga(i);
        b7_.disegna(t, r.x + 4, r.y + 14, std::to_string(i + 1), tinta::GRAFITE);
        b7_.disegna(t, r.x + 18, r.y + 14, NOMI[i], tinta::MATITA_ROSSA);
        // la casella, coi due tasti ai lati
        const Rettangolo q{r.x + 108, r.y + 4, r.w - 108, r.h - 10};
        t.rettangolo_pieno(q.x, q.y, q.w, q.h, fogli::tinta8(tinta::FOGLIO + 15));
        t.cornice(q.x, q.y, q.w, q.h, tinta::GRAFITE);
        t.linea_verticale(q.x + 20, q.y, fondo(q) - 1, tinta::GRAFITE + 1), t.linea_verticale(destra(q) - 21, q.y, fondo(q) - 1, tinta::GRAFITE + 1);
        t.linea_orizzontale(q.x + 1, destra(q) - 2, q.y + 1, fogli::tinta8(tinta::FOGLIO + 11)), t.linea_verticale(q.x + 1, q.y + 1, fondo(q) - 2, fogli::tinta8(tinta::FOGLIO + 11));
        b10_.disegna(t, q.x + 7, q.y + 8, "<", tinta::MATITA_ROSSA);
        b10_.disegna(t, destra(q) - 7, q.y + 8, ">", tinta::MATITA_ROSSA, Allinea::destra);
        scrivi(t, mezzo_x(q) - macchina_.misura(valori[i]) / 2, q.y + 6, valori[i], 600 + static_cast<std::uint64_t>(i));
    }
    fogli::bottone(t, b7_, rapida::GENERA, "AL BRIEFING: INVIO", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, rapida::APRI_EDITOR, "GENERA E APRI NELL'EDITOR");
    fogli::bottone(t, b7_, rapida::NUOVO_SEME, "UN ALTRO SEME");
    fogli::bottone(t, b7_, rapida::TORNA, "TORNA AGLI ORDINI: ESC");
    const int yp = fondo(rapida::TORNA) + 14;
    b7_.disegna(t, mezzo_x(fo), yp, "CLIC NELLA METÀ SINISTRA O DESTRA D'UNA CASELLA: CAMBIA", tinta::S_NERO, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), yp + 12, fogli::entro(b7_, "IL FILE VA IN " + cartella_missioni(), fo.w - 32), tinta::GRAFITE, Allinea::centro);
    // l'anteprima: il telegramma, con la striscia incollata del codice
    const Rettangolo& an = rapida::ANTEPRIMA;
    fogli::foglio(t, an, 12.6, fogli::Carta::macchina, 62);
    b7_.disegna(t, an.x + 16, an.y + 12, "CODICE", tinta::MATITA_ROSSA);
    const std::string cod = rapida_.codice();
    const Rettangolo str{an.x + 66, an.y + 6, macchina_.misura(cod) + 20, 22};
    for (int y = str.y; y < fondo(str); ++y)
        for (int x = str.x; x < destra(str); ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, 14.9 - 0.8 * (y - str.y) / str.h, 12, 15));
    t.linea_orizzontale(str.x + 1, destra(str), fondo(str), fogli::tinta8(tinta::FOGLIO + 7)), t.linea_verticale(destra(str), str.y + 1, fondo(str), fogli::tinta8(tinta::FOGLIO + 7));
    for (int y = str.y; y < fondo(str); ++y)   // strappata alle due estremità
        for (const bool a_destra : {false, true})
            for (int k = 0; k < static_cast<int>(rumore(static_cast<std::uint64_t>(y), a_destra, 9) * 3.0); ++k) t.pixel(a_destra ? destra(str) - 1 - k : str.x + k, y, fogli::tinta8(tinta::FOGLIO + 11));
    scrivi(t, str.x + 10, str.y + 5, cod, 640);
    const DatiMissione* d = anteprima_rapida();
    if (!d) {
        const std::string perche = !rapida_.offerta() ? std::string(rapida_.gradino == Gradino::crisi ? "IN CRISI" : "IN GUERRA FREDDA") + " NON SI COLPISCE. A QUESTA SITUAZIONE LA PARTITA VELOCE NON HA MISSIONI: SCEGLI LA GUERRA LIMITATA O QUELLA CONVENZIONALE." : rapida_no_;
        int y = rapida::CARTINA.y + 40;
        for (const std::string& r : fogli::a_capo_punti(b10_, perche, 380)) b10_.disegna(t, mezzo_x(an), y, r, tinta::MATITA_ROSSA, Allinea::centro), y += 16;
        fogli::timbro(t, stampino_, mezzo_x(an) + stampino_.misura("NESSUN ORDINE") / 2 + 8, y + 30, "NESSUN ORDINE", tinta::MATITA_ROSSA + 1, 13);
    } else {
        std::vector<VoloProva::Punto> rotta;
        int id = 0;
        for (const auto& p : d->rotta) rotta.push_back({p.nome, p.x, p.y, p.tempo_s, ++id});
        const bool base = d->decollo && !opzioni_.regole.partenza_in_volo;
        std::array<double, 2> da{};
        if (base) volo_->terreno().metri(BASE_LAT, BASE_LON, da[0], da[1]);
        else volo_->terreno().metri(d->partenza[0], d->partenza[1], da[0], da[1]);
        disegna_cartina(t, cartina_rapida_, rapida::CARTINA, rotta, da, base);
        const int x0 = rapida::CARTINA.x, x1 = destra(rapida::CARTINA);
        int y = fondo(rapida::CARTINA) + 10;
        std::uint64_t n = 660;
        for (const std::string& r : punto_dell_ordine(d->righe_al_gradino(rapida_.gradino), "Compito"))
            if (y < an.y + 372) scrivi(t, x0, y, r, n++), y += 13;
        const double ora = d->ora[0] + d->ora[1] / 60.0;
        char oo[8];
        std::snprintf(oo, sizeof oo, "%02d:%02d", d->ora[0], d->ora[1]);
        const int yl = an.y + 384, giorno = d->giorno_del_volo(false);
        b10_.disegna(t, x0, yl, "ORE " + std::string(oo), tinta::S_NERO);
        b7_.disegna(t, x1, yl + 2, luce_in_parole(giorno, ora), tinta::S_NERO, Allinea::destra);
        disegna_fascia_luce(t, {x0, yl + 18, x1 - x0, 32}, giorno, ora);
        int yr = yl + 68;
        const auto riga = [&](const char* nome, const std::string& valore) {
            b7_.disegna(t, x0, yr, nome, tinta::MATITA_ROSSA);
            for (const std::string& q : fogli::a_capo_punti(b7_, valore, x1 - x0 - 72)) b7_.disegna(t, x0 + 72, yr, q, tinta::S_NERO), yr += 11;
            yr += 1;
        };
        riga("CARICO", carico_in_parole(carico_consigliato_per(*d, rapida_.gradino)));
        riga("TEMPO", d->regime.empty() ? "QUELLO DEL GIORNO: NEL BRIEFING" : nome_regime(d->regime));
    }
    if (!ed_messaggio_.empty()) b7_.disegna(t, mezzo_x(an), fondo(an) - 16, fogli::entro(b7_, ed_messaggio_, an.w - 24), tinta::MATITA_ROSSA, Allinea::centro);
}

// ---------- l'editor

void ScenaMissione::apri_editor(const std::string& file) {
    da_addestramento_ = false;
    ed_ = DatiMissione::carica(file, volo_->terreno());
    dm_ = ed_;
    ed_file_ = file_missione_ = file;
    nome_missione_ = std::filesystem::path(file).stem().string();
    ed_scelto_ = ed_bersaglio_ = ed_vertice_ = -1;
    ed_messaggio_.clear();
    scrivi(false);
    volo_->imposta_altri_siti(ed_.altri_siti);
    prepara_missione();
    // due riquadri come F3 (1.13.0): il teatro intero e accanto il piano; dal primo ingrandimento la carta prende tutto
    const Terreno& tc = volo_->terreno();
    vista_editor_ = VistaCarta(tc.ovest(), tc.sud(), tc.est(), tc.nord(), editor::CARTA_INTERA, editor::CARTA);
    fase_ = Fase::editor;
}

// La carta mostra la missione com'è nel foglio dell'editor: si rifà da capo, e si resta nell'editor
void ScenaMissione::aggiorna_editor() {
    dm_ = ed_;
    prepara_missione();
    fase_ = Fase::editor;
}

// 0.93 (regola zona_093): la zona delle operazioni che l'editor propone a un foglio di guerra limitata che non ne ha una. È quella dei fogli del
// gioco (il settore di Fulda, nodo 86), scritta in data/scenari/zona_operazioni.toml; poi i vertici si spostano sulla carta
void ScenaMissione::zona_di_serie(DatiMissione& d) const {
    if (!d.conflitto.zona.empty()) return;
    const std::string f = dati_ + "/scenari/zona_operazioni.toml";
    if (!std::filesystem::exists(f)) return;
    toml::table t;
    try {
        t = toml::parse_file(f);
    } catch (const toml::parse_error&) {
        return;
    }
    if (const auto* a = t["zona"].as_array())
        for (const auto& v : *a)
            if (const auto* q = v.as_array(); q && q->size() == 2) {
                const std::array<double, 2> geo{(*q)[0].value_or(0.0), (*q)[1].value_or(0.0)};
                std::array<double, 2> m{};
                volo_->terreno().metri(geo[0], geo[1], m[0], m[1]);
                d.conflitto.zona_geo.push_back(geo), d.conflitto.zona.push_back(m);
            }
    if (d.conflitto.zona.size() < 3) d.conflitto.zona.clear(), d.conflitto.zona_geo.clear();
    else d.conflitto.zona_testo = t["zona_testo"].value_or(std::string{});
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
    // 0.85: gli obiettivi dell'editor sono tutti di distruzione, e in guerra fredda e in crisi non si colpisce (docs/10 §3.4)
    if (!guerra_del_gradino(ed_.conflitto.di_serie)) r.push_back(ed_.conflitto.di_serie == Gradino::crisi ? "IN CRISI NON SI COLPISCE" : "IN PACE NON SI COLPISCE");
    // 0.93 (regola zona_093): in guerra limitata la zona delle operazioni, e il bersaglio dentro
    if (opzioni_.regole.zona_093 && ed_.conflitto.di_serie == Gradino::guerra_limitata) {
        if (ed_.conflitto.zona.size() < 3) {
            r.push_back("NESSUNA ZONA: FUORI È CRISI DAPPERTUTTO");
        } else {
            bool fuori = false;
            for (const auto& p : ed_.rotta) fuori = fuori || (p.nome == "B" && !dentro_zona(ed_.conflitto.zona, p.x, p.y));
            r.push_back(fuori ? "IL BERSAGLIO NON È NELLA ZONA" : "ZONA: " + std::to_string(ed_.conflitto.zona.size()) + " VERTICI, IL BERSAGLIO DENTRO");
        }
    }
    if (r.size() == 2 || (r.size() == 3 && r[2].rfind("ZONA: ", 0) == 0)) r.push_back("TUTTO IN ORDINE");
    return r;
}

std::string ScenaMissione::salva_editor() {
    std::filesystem::create_directories(cartella_missioni());
    // i file del gioco non si toccano: una missione di data/missioni si salva come copia
    // il file prende il nome della missione: cambiato il nome, è una missione nuova e quella di prima resta
    const std::string f = cartella_missioni() + "/" + per_file(ed_.nome) + ".toml";
    if (ed_.difficolta.empty() || ed_.difficolta == "RAPIDA") ed_.difficolta = "DALL'EDITOR";
    std::ofstream(f) << ed_.in_toml();
    ed_file_ = f;
    return f;
}

void ScenaMissione::scegli_bersaglio(int verso) {
    if (ed_bersagli_.empty()) {
        try {
            for (int t = ParametriRapida::batteria; t < ParametriRapida::N_TIPI; ++t)
                for (Bersaglio& b : bersagli_teatro(t, dati_, volo_->terreno(), volo_->luoghi())) ed_bersagli_.push_back(std::move(b));
        } catch (const std::exception& e) {
            ed_messaggio_ = e.what();
            return;
        }
    }
    if (ed_bersagli_.empty()) return;
    const int n = static_cast<int>(ed_bersagli_.size());
    ed_bersaglio_ = ed_bersaglio_ < 0 ? (verso > 0 ? 0 : n - 1) : (ed_bersaglio_ + verso + n) % n;
    const Bersaglio& b = ed_bersagli_[static_cast<std::size_t>(ed_bersaglio_)];
    // gli obiettivi come li scrive la partita veloce; il punto da misurare non c'è più
    ed_.posto = b.posto, ed_.colonna = b.colonna, ed_.luogo = b.luogo, ed_.mezzi = b.mezzi, ed_.strutture = b.strutture;
    ed_.primari = b.primari, ed_.secondari = b.secondari, ed_.nome_primari = b.nome_primari.empty() ? "HPI" : b.nome_primari;
    ed_.punto_raggio_m = 0.0, ed_.sito.clear(), ed_.sommario = b.sommario;
    for (auto& q : ed_.rotta)
        if (q.nome == "B") q.x = b.x, q.y = b.y;
    // PI, se c'è subito prima di B: sulla corsa d'attacco, 13 km prima del bersaglio venendo dal punto di prima, come nella partita veloce
    for (std::size_t k = 2; k < ed_.rotta.size(); ++k)
        if (ed_.rotta[k].nome == "B" && ed_.rotta[k - 1].nome == "PI") {
            const auto& a = ed_.rotta[k - 2];
            const double dx = b.x - a.x, dy = b.y - a.y, d = std::max(std::hypot(dx, dy), 1.0);
            const double prima = std::min(13000.0, d * 0.5);
            ed_.rotta[k - 1].x = b.x - dx / d * prima, ed_.rotta[k - 1].y = b.y - dy / d * prima;
        }
    // il punto 2 dell'ordine, se è scritto come quelli del gioco: da «2. Compito» fino al punto 3. Il resto lo scrive chi fa la missione
    auto& r = ed_.righe_modello;
    const auto inizio = std::find_if(r.begin(), r.end(), [](const std::string& q) { return q.rfind("2. Compito", 0) == 0; });
    if (inizio != r.end()) {
        const auto fine = std::find_if(inizio + 1, r.end(), [](const std::string& q) { return q.rfind("   ", 0) != 0; });
        const auto nuove = righe_compito(b);
        const auto at = r.erase(inizio, fine);
        r.insert(at, nuove.begin(), nuove.end());
    }
    ricalcola_tempi();
}

std::string ScenaMissione::importa_missione(const std::string& testo) {
    if (testo.size() > (1u << 18)) throw std::runtime_error("È TROPPO LUNGA PER ESSERE UNA MISSIONE");
    std::filesystem::create_directories(cartella_missioni());
    // si controlla in un file provvisorio: se il gioco non la legge, non entra
    const std::string prova = cartella_missioni() + "/.ricevuta.tmp";
    std::ofstream(prova, std::ios::binary) << testo;
    DatiMissione q;
    try {
        q = DatiMissione::carica(prova, volo_->terreno());
    } catch (const std::exception&) {
        std::filesystem::remove(prova);
        throw std::runtime_error("NON È UNA MISSIONE CHE IL GIOCO SA LEGGERE");
    }
    // col suo nome; se ce n'è già una diversa con quel nome, la nuova prende un numero
    std::string f = cartella_missioni() + "/" + per_file(q.nome) + ".toml";
    for (int k = 2; std::filesystem::exists(f); ++k) {
        std::ifstream g(f, std::ios::binary);
        std::ostringstream o;
        o << g.rdbuf();
        if (o.str() == testo) break;
        f = cartella_missioni() + "/" + per_file(q.nome) + "_" + std::to_string(k) + ".toml";
    }
    std::filesystem::rename(prova, f);
    return f;
}

void ScenaMissione::file_ricevuto(const std::string& file) {
    // solo fra gli ordini: in volo, nel replay e mentre si scrive non si apre niente
    if (fase_ != Fase::scelta && fase_ != Fase::rapida && fase_ != Fase::editor && fase_ != Fase::briefing) return;
    if (ed_scrive_) return;
    const std::string est = std::filesystem::path(file).extension().string();
    try {
        if (est == ".toml") {
            if (std::filesystem::file_size(file) > (1u << 18)) throw std::runtime_error("È TROPPO LUNGA PER ESSERE UNA MISSIONE");
            std::ifstream g(file, std::ios::binary);
            std::ostringstream o;
            o << g.rdbuf();
            const std::string f = importa_missione(o.str());
            apri_editor(f);
            ed_messaggio_ = "RICEVUTA: " + std::filesystem::path(f).filename().string();
        } else if (est == ".prz") {
            RegistroComandi::carica(file);   // lancia se non è un nastro
            const std::string cartella = cartella_replay_.empty() ? std::string("replay") : cartella_replay_;
            std::filesystem::create_directories(cartella);
            const std::string f = cartella + "/" + std::filesystem::path(file).filename().string();
            if (!std::filesystem::exists(f)) std::filesystem::copy_file(file, f);
            // 0.104.1 (D93): un menu dei replay non c'è; un nastro si apre col programma, --replay e il file (manuale, capitolo 15 e E6). Solo testo
            ed_messaggio_ = "NASTRO RICEVUTO: " + f + ". SI RIVEDE AVVIANDO IL GIOCO CON --replay " + f;
        } else {
            ed_messaggio_ = "SI RICEVONO SOLO MISSIONI (.TOML) E NASTRI (.PRZ)";
        }
    } catch (const std::exception& e) {
        ed_messaggio_ = maiuscole(e.what());
    }
}

void ScenaMissione::scrivi(bool si) {
    if (si == ed_scrive_) return;
    ed_scrive_ = si;
    if (servizi_) servizi_->scrittura(si);
    if (!si) ed_.scrivi_righe();
}

void ScenaMissione::passo_testo(const ComandiBanco& c) {
    auto& r = ed_.righe_modello;
    ed_riga_ = std::clamp(ed_riga_, -1, std::max(static_cast<int>(r.size()) - 1, -1));
    const auto riga = [&]() -> std::string& { return ed_riga_ < 0 ? ed_.nome : r[static_cast<std::size_t>(ed_riga_)]; };
    const auto nuova_riga = [&]() {
        if (static_cast<int>(r.size()) >= RIGHE_ORDINE) return;
        r.insert(r.begin() + ed_riga_ + 1, std::string{});
        ++ed_riga_;
    };
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        for (int i = -1; i < static_cast<int>(r.size()); ++i)
            if (dentro(c.clic, editor::riga_testo(i))) ed_riga_ = i;
        if (dentro(c.clic, editor::AGGIUNGI)) nuova_riga();
        if (dentro(c.clic, editor::TOGLI) && ed_riga_ >= 0 && !r.empty()) r.erase(r.begin() + ed_riga_), ed_riga_ = std::min(ed_riga_, static_cast<int>(r.size()) - 1);
        if (dentro(c.clic, editor::FATTO)) scrivi(false);
    }
    if (c.indietro) scrivi(false);   // senza finestra Esc arriva come comando
    const std::string testo = servizi_ ? servizi_->scritto() : std::string{};
    const Carattere& f = ed_riga_ < 0 ? b10_ : macchina_;
    for (const std::string& l : lettere(testo)) {
        if (l == "\x1b") {
            scrivi(false);
            return;
        }
        if (l == "\x01") ed_riga_ = std::max(ed_riga_ - 1, -1);
        else if (l == "\x02") ed_riga_ = std::min(ed_riga_ + 1, static_cast<int>(r.size()) - 1);
        else if (l == "\n") nuova_riga();
        else if (l == "\b") {
            auto v = lettere(riga());
            if (!v.empty()) riga().resize(riga().size() - v.back().size());
            else if (ed_riga_ >= 0 && !r.empty()) r.erase(r.begin() + ed_riga_), ed_riga_ = std::max(ed_riga_ - 1, -1);
        } else if (static_cast<int>(lettere(riga()).size()) < (ed_riga_ < 0 ? 40 : LUNGA_ORDINE)) {
            // i segnaposto: i caratteri del gioco non hanno le graffe, e sulla pagina si vedono fra < e >
            const std::string q = ed_riga_ >= 0 && (l == "<" || l == "{") ? "{" : ed_riga_ >= 0 && (l == ">" || l == "}") ? "}" : l;
            if (q == " " || q == "{" || q == "}" || f.ha(punto_codice(q))) riga() += q;
        }
    }
}

void ScenaMissione::disegna_testo(Tela& t) {
    const Rettangolo &fo = editor::FOGLIO_TESTO, &an = editor::AIUTO_TESTO;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    fogli::foglio(t, fo, 13.6, fogli::Carta::macchina, 61);
    fogli::graffetta(t, fo.x + 28, fo.y - 6);
    a14_.disegna(t, mezzo_x(fo), fo.y + 14, "TESTO DELL'ORDINE", tinta::S_NERO, Allinea::centro);
    const auto& r = ed_.righe_modello;
    for (int i = -1; i < static_cast<int>(r.size()); ++i) {
        const Rettangolo q = editor::riga_testo(i);
        const bool scelta = i == ed_riga_;
        if (scelta) fogli::riga_scelta(t, {q.x - 4, q.y - 1, q.w + 8, q.h + 1});
        std::string s = i < 0 ? ed_.nome : r[static_cast<std::size_t>(i)];
        std::replace(s.begin(), s.end(), '{', '<');
        std::replace(s.begin(), s.end(), '}', '>');
        int x = q.x;
        if (i < 0) x = b7_.disegna(t, q.x, q.y + 3, "NOME: ", tinta::MATITA_ROSSA) + 4;
        const int fine = (i < 0 ? b10_ : macchina_).disegna(t, x, q.y + (i < 0 ? 1 : 2), s, tinta::S_NERO);
        if (scelta) t.rettangolo_pieno(fine + 1, q.y + 1, 2, q.h - 2, tinta::MATITA_ROSSA);   // il cursore, in fondo alla riga
    }
    // il promemoria: i bottoni, i segnaposto con quel che ci scriverà il gioco, e l'ordine com'è sulla carta
    fogli::foglio(t, an, 12.4, fogli::Carta::quadretti, 62);
    b10_.disegna(t, an.x + 16, an.y + 16, "PER SCRIVERE", tinta::S_NERO);
    for (const auto& [q, s] : {std::pair{editor::AGGIUNGI, "RIGA NUOVA"}, std::pair{editor::TOGLI, "TOGLI LA RIGA"}, std::pair{editor::FATTO, "FATTO: ESC"}}) fogli::bottone(t, b7_, q, s);
    int y = fondo(editor::AGGIUNGI) + 14;
    const auto nota = [&](const std::string& s, std::uint8_t c) {
        for (const std::string& q : fogli::a_capo_punti(b7_, s, an.w - 32)) b7_.disegna(t, an.x + 16, y, q, c), y += 12;
    };
    nota("CLIC SU UNA RIGA, POI SCRIVI · INVIO: RIGA NUOVA · FRECCE: SU E GIÙ · ESC: FATTO", tinta::S_NERO);
    y += 4;
    nota(std::to_string(r.size()) + " RIGHE DI " + std::to_string(RIGHE_ORDINE) + " · " + std::to_string(LUNGA_ORDINE) + " LETTERE PER RIGA", tinta::GRAFITE);
    y += 10;
    fogli::sezione(t, b7_, an.x + 16, y, destra(an) - 16, "I SEGNAPOSTO: LI RIEMPIE IL GIOCO");
    y += 16;
    const std::pair<const char*, std::string> SEGNI[] = {{"<ordine>", std::to_string(ed_.ordine)}, {"<data>", ed_.data}, {"<ora>", due(ed_.ora[0]) + ":" + due(ed_.ora[1])},
                                                         {"<finestra>", std::to_string(static_cast<int>(ed_.finestra_s / 60)) + " min"}, {"<codice>", "quello del giorno"}};
    for (const auto& [nome, valore] : SEGNI) {
        macchina_.disegna(t, an.x + 24, y, nome, tinta::PENNA);
        for (int x = an.x + 120; x < an.x + 168; x += 4) t.pixel(x, y + 8, tinta::GRAFITE + 1);
        macchina_.disegna(t, an.x + 176, y, valore, tinta::S_NERO);
        y += 16;
    }
    y += 8;
    fogli::sezione(t, b7_, an.x + 16, y, destra(an) - 16, "LA MISSIONE");
    y += 14;
    // la rotta in piccolo: per scrivere guardando dove si va
    const Rettangolo rc{an.x + 16, y, an.w - 32, editor::FATTO.y - 12 - y};
    if (rc.h > 60 && !ed_.rotta.empty()) {
        double xa = 1e18, xb = -1e18, ya = 1e18, yb = -1e18;
        for (const PuntoRotta& p : ed_.rotta) xa = std::min(xa, p.x), xb = std::max(xb, p.x), ya = std::min(ya, p.y), yb = std::max(yb, p.y);
        const Terreno& tc = volo_->terreno();
        VistaCarta v(tc.ovest(), tc.sud(), tc.est(), tc.nord(), {rc.x, rc.y, rc.h, rc.h}, rc);
        v.adatta(xa - 6000.0, ya - 6000.0, xb + 6000.0, yb + 6000.0);
        disegna_carta(t, v, false);
        t.cornice(rc.x - 1, rc.y - 1, v.area().w + 2, v.area().h + 2, tinta::S_NERO);
    }
    if (!servizi_) b7_.disegna(t, fo.x + 20, fondo(fo) - 14, "SENZA FINESTRA NON SI SCRIVE", tinta::MATITA_ROSSA);
}

void ScenaMissione::passo_editor(const ComandiBanco& c) {
    if (ed_scrive_) {
        passo_testo(c);
        if (!ed_scrive_) aggiorna_editor();
        return;
    }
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
        // 0.93 (regola zona_093): in guerra limitata anche i vertici della zona delle operazioni si scelgono e si spostano, dopo i punti della rotta
        int vertice = -1;
        if (vicino < 0 && zona_sulla_carta())
            for (int k = 0; k < static_cast<int>(ed_.conflitto.zona.size()); ++k) {
                int sx = 0, sy = 0;
                vista_editor_.schermo(ed_.conflitto.zona[static_cast<std::size_t>(k)][0], ed_.conflitto.zona[static_cast<std::size_t>(k)][1], sx, sy);
                const double d = std::hypot(sx - c.clic.x, sy - c.clic.y);
                if (d < meglio) meglio = d, vertice = k;
            }
        if (vertice >= 0) {
            ed_vertice_ = vertice, ed_scelto_ = -1;
        } else if (vicino < 0 && ed_vertice_ >= 0 && ed_vertice_ < static_cast<int>(ed_.conflitto.zona.size())) {
            auto& q = ed_.conflitto.zona[static_cast<std::size_t>(ed_vertice_)];
            vista_editor_.mondo(c.clic.x + 0.5, c.clic.y + 0.5, q[0], q[1]);
            auto& g = ed_.conflitto.zona_geo[static_cast<std::size_t>(ed_vertice_)];
            volo_->terreno().gradi(q[0], q[1], g[0], g[1]);
            g[0] = std::round(g[0] * 100.0) / 100.0, g[1] = std::round(g[1] * 100.0) / 100.0;   // come nei fogli: al centesimo di grado
            volo_->terreno().metri(g[0], g[1], q[0], q[1]);
            aggiorna_editor();
            ed_messaggio_.clear();
        } else if (vicino >= 0) {
            ed_scelto_ = vicino, ed_vertice_ = -1;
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
        const Rettangolo r = editor::riga(i);
        if (!dentro(c.clic, r)) continue;
        const int verso = c.clic.x < r.x + r.w / 2 ? -1 : 1;
        bool cambiato = true;
        switch (i) {
            case R_BERSAGLIO: scegli_bersaglio(verso); break;
            case R_ORA: {
                int m = (ed_.ora[0] * 60 + ed_.ora[1] + verso * 10 + 1440) % 1440;
                ed_.ora[0] = m / 60, ed_.ora[1] = m % 60;
                break;
            }
            case R_SITUAZIONE: {
                // 0.85: i quattro gradini. Se il foglio ne ammette più d'uno e questo è fra quelli, cambia solo quello di serie; se no il foglio diventa di questo solo
                const Gradino g = static_cast<Gradino>((static_cast<int>(ed_.conflitto.di_serie) + verso + N_GRADINI) % N_GRADINI);
                if (!ed_.conflitto.nel_foglio || !ed_.conflitto.ammette(g)) {
                    ed_.conflitto.ammessi = {};
                    ed_.conflitto.ammessi[static_cast<std::size_t>(g)] = true;
                }
                ed_.conflitto.nel_foglio = true, ed_.conflitto.di_serie = ed_.gradino = g;
                ed_.guerra = ed_.guerra_nel_foglio = guerra_del_gradino(g);
                // 0.93 (regola zona_093): la guerra limitata ha la sua zona; se il foglio non l'ha, quella di serie, da spostare sulla carta
                if (opzioni_.regole.zona_093 && g == Gradino::guerra_limitata) zona_di_serie(ed_);
                ed_vertice_ = -1;
                break;
            }
            case R_AVVERSARIO:
                // 0.92: la qualità della NATO di serie per questo foglio (la prova in volo la usa; sulla scheda decide la riga AVVERSARIO)
                ed_.conflitto.nel_foglio = true;
                ed_.conflitto.avversario = ed_.avversario = static_cast<Qualita>((static_cast<int>(ed_.conflitto.avversario) + verso + N_QUALITA) % N_QUALITA);
                break;
            case R_PATTO:
                // 0.101.1 (D86): la qualità del Patto di questo foglio ([conflitto] qualita_patto); i fogli di serie restano di linea
                ed_.conflitto.nel_foglio = true;
                ed_.conflitto.qualita_patto = static_cast<Qualita>((static_cast<int>(ed_.conflitto.qualita_patto) + verso + N_QUALITA) % N_QUALITA);
                break;
            case R_PARTENZA: ed_.decollo = !ed_.decollo; break;
            case R_DIFESE: ed_.altri_siti = !ed_.altri_siti, volo_->imposta_altri_siti(ed_.altri_siti); break;
            case R_TENSIONE: {
                int k = 0;
                while (k < 3 && TENSIONI[k] < ed_.tensione_minima - 1e-9) ++k;
                ed_.tensione_minima = TENSIONI[(k + verso + 4) % 4];
                break;
            }
            case R_METEO: {
                std::vector<std::string> n{""};
                for (const auto& q : volo_->meteo_dati().nomi_regimi()) n.push_back(q);
                const int m = static_cast<int>(n.size());
                int k = static_cast<int>(std::find(n.begin(), n.end(), ed_.regime) - n.begin()) % m;
                ed_.regime = n[static_cast<std::size_t>((k + verso + m) % m)];
                // la turbolenza parte da quella del regime, a metà della sua vita
                if (!ed_.regime.empty()) ed_.vento_m_s = std::round(volo_->meteo_dati().fisso(ed_.regime).vento_m_s * 2.0) / 2.0;
                break;
            }
            case R_VENTO:
                if (ed_.regime.empty()) ed_messaggio_ = "COL TEMPO DEL TEATRO DECIDE IL TEATRO", cambiato = false;
                else ed_.vento_m_s = std::clamp(ed_.vento_m_s + verso * 0.5, 0.0, 15.0);
                break;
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
            case R_TESTO:
                ed_riga_ = -1;
                scrivi(true);
                cambiato = false;
                break;
            case R_SALVA: ed_messaggio_ = "SALVATA: " + salva_editor(), cambiato = false; break;
            case R_SCAMBIO:
                cambiato = false;
                if (!servizi_) {
                    ed_messaggio_ = "SENZA FINESTRA NIENTE APPUNTI";
                } else if (verso < 0) {
                    ed_messaggio_ = servizi_->negli_appunti(ed_.in_toml()) ? "COPIATA: INCOLLALA DOVE VUOI" : "GLI APPUNTI NON RISPONDONO";
                } else {
                    try {
                        const std::string f = importa_missione(servizi_->dagli_appunti());
                        apri_editor(f);
                        ed_messaggio_ = "INCOLLATA: " + std::filesystem::path(f).filename().string();
                    } catch (const std::exception& e) {
                        ed_messaggio_ = maiuscole(e.what());
                    }
                    return;
                }
                break;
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
    const Rettangolo& fo = editor::FOGLIO;
    if (ed_scrive_) {
        disegna_testo(t);
        return;
    }
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    fogli::foglio(t, fo, 13.0, fogli::Carta::cartoncino, 60);
    b10_.disegna(t, CARTA_EDITOR.x, fo.y + 7, "EDITOR · " + ed_.nome, tinta::S_NERO);
    // i nomi già scritti sulla carta: le etichette dei punti si mettono dove non li coprono
    SpiaScritte sulla_carta, *const di_fuori = std::exchange(spia_scritte, &sulla_carta);
    disegna_carta(t, vista_editor_, false);
    spia_scritte = di_fuori;
    if (di_fuori) di_fuori->scritte.insert(di_fuori->scritte.end(), sulla_carta.scritte.begin(), sulla_carta.scritte.end());
    const Rettangolo& va = vista_editor_.area();
    std::vector<Rettangolo> occupati;
    for (const auto& q : sulla_carta.scritte) occupati.push_back({q.x, q.y, q.w, q.h});
    if (vista_editor_.livello() == 0) occupati.push_back(editor::PIANO);
    t.cornice(va.x - 1, va.y - 1, va.w + 2, va.h + 2, tinta::S_NERO);
    if (vista_editor_.livello() == 0) disegna_piano_editor(t);
    t.imposta_ritaglio(va);
    // i punti, coi loro nomi e tempi; lo scelto in rosso
    for (int i = 0; i < static_cast<int>(ed_.rotta.size()); ++i) {
        const auto& p = ed_.rotta[static_cast<std::size_t>(i)];
        int sx = 0, sy = 0;
        vista_editor_.schermo(p.x, p.y, sx, sy);
        if (!vista_editor_.contiene(sx, sy)) continue;
        const auto colore = static_cast<std::uint8_t>(i == ed_scelto_ ? tinta::MATITA_ROSSA : tinta::PENNA + 1);
        t.cornice(sx - 4, sy - 4, 9, 9, colore);
        if (i == ed_scelto_) t.cornice(sx - 6, sy - 6, 13, 13, colore);
    }
    // prima lo scelto, poi gli altri in ordine: accanto al punto, o più su e più giù con un filo che ce li riporta (1.13.0; fino alla 1.12.0 si coprivano)
    for (int giro_punti = -1; giro_punti < static_cast<int>(ed_.rotta.size()); ++giro_punti) {
        const int i = giro_punti < 0 ? ed_scelto_ : giro_punti;
        if (i < 0 || i >= static_cast<int>(ed_.rotta.size()) || (giro_punti >= 0 && i == ed_scelto_)) continue;
        const auto& p = ed_.rotta[static_cast<std::size_t>(i)];
        int sx = 0, sy = 0;
        vista_editor_.schermo(p.x, p.y, sx, sy);
        if (!vista_editor_.contiene(sx, sy)) continue;
        const auto colore = static_cast<std::uint8_t>(i == ed_scelto_ ? tinta::MATITA_ROSSA : tinta::PENNA + 1);
        const std::string testo = p.nome + " " + std::to_string(static_cast<int>(p.tempo_s / 60)) + "'" + due(static_cast<int>(p.tempo_s) % 60);
        const int w = b7_.misura(testo) + 2;
        for (int k = 0; k < 42; ++k) {
            const int giro = (k / 2 + 1) / 2 * ((k / 2) % 2 ? 1 : -1);
            const Rettangolo q{k % 2 == 0 ? sx + 7 : sx - 7 - w, sy - 4 + giro * 9, w, 9};
            const bool fuori = q.x < va.x + 1 || destra(q) > destra(va) - 1 || q.y < va.y + 1 || fondo(q) > fondo(va) - 1;
            if (k < 41 && (fuori || std::any_of(occupati.begin(), occupati.end(), [&](const Rettangolo& o) { return q.x < destra(o) && o.x < destra(q) && q.y < fondo(o) && o.y < fondo(q); }))) continue;
            if (giro != 0) t.linea(sx, sy, k % 2 == 0 ? q.x - 1 : destra(q), q.y + 4, colore);
            b7_.disegna(t, q.x + 1, q.y + 1, testo, colore);
            occupati.push_back(q);
            break;
        }
    }
    // 0.93: i vertici della zona delle operazioni, in guerra limitata; lo scelto riquadrato
    if (zona_sulla_carta())
        for (int k = 0; k < static_cast<int>(ed_.conflitto.zona.size()); ++k) {
            int sx = 0, sy = 0;
            vista_editor_.schermo(ed_.conflitto.zona[static_cast<std::size_t>(k)][0], ed_.conflitto.zona[static_cast<std::size_t>(k)][1], sx, sy);
            if (!vista_editor_.contiene(sx, sy)) continue;
            t.rettangolo_pieno(sx - 2, sy - 2, 5, 5, tinta::MATITA_ROSSA);
            if (k == ed_vertice_) t.cornice(sx - 5, sy - 5, 11, 11, tinta::MATITA_ROSSA);
        }
    t.togli_ritaglio();
    std::string bersaglio = ed_bersaglio_ >= 0 ? ed_bersagli_[static_cast<std::size_t>(ed_bersaglio_)].nome
                            : !ed_.posto.empty() ? ed_.posto : !ed_.colonna.empty() ? ed_.colonna : !ed_.luogo.empty() ? ed_.luogo : ed_.nome_primari;
    bersaglio = maiuscole(bersaglio);
    bersaglio = "BERSAGLIO: " + bersaglio;
    int tens = 0;
    while (tens < 3 && TENSIONI[tens] < ed_.tensione_minima - 1e-9) ++tens;
    char vento[48];
    std::snprintf(vento, sizeof vento, "TURBOLENZA: VENTO %.1f M/S", ed_.vento_m_s);
    const std::string valori[N_RIGHE_EDITOR] = {
        bersaglio, "ORE " + due(ed_.ora[0]) + ":" + due(ed_.ora[1]), std::string("SITUAZIONE: ") + maiuscole(nome_gradino(ed_.conflitto.di_serie)),
        std::string("AVVERSARIO: ") + maiuscole(nome_qualita(ed_.conflitto.avversario)), std::string("PATTO: ") + maiuscole(nome_qualita(ed_.conflitto.qualita_patto)), ed_.decollo ? "DALLA SOSNA" : "GIÀ IN VOLO",
        ed_.altri_siti ? "DIFESE: TUTTO IL TEATRO" : "DIFESE: SOLO LE SUE", std::string("TENSIONE: ") + NOMI_TENSIONE[tens],
        std::string("METEO: ") + nome_regime(ed_.regime), ed_.regime.empty() ? std::string("TURBOLENZA: DEL TEATRO") : std::string(vento),
        "FINESTRA " + std::to_string(static_cast<int>(ed_.finestra_s / 60)) + " MIN",
        "AGGIUNGI UN PUNTO", "TOGLI IL PUNTO SCELTO", "TESTO DELL'ORDINE E NOME", "SALVA", "SALVA E PROVA IN VOLO", "COPIA  ·  APPUNTI  ·  INCOLLA", "TORNA AGLI ORDINI: ESC"};
    for (int i = 0; i < N_RIGHE_EDITOR; ++i) {
        const Rettangolo r = editor::riga(i);
        const std::uint8_t c = i == R_PROVA ? tinta::MATITA_ROSSA : tinta::S_NERO;
        if (i > R_FINESTRA) {
            fogli::bottone(t, b7_, r, valori[i], c);
            continue;
        }
        // una voce che gira: la casella, e ai due capi i tasti delle frecce
        if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        t.cornice(r.x, r.y, r.w, r.h, tinta::GRAFITE + 1);
        t.linea_orizzontale(r.x + 1, destra(r) - 2, r.y + 1, tinta::FOGLIO + 11);
        fogli::bottone(t, b7_, {r.x, r.y, 18, r.h - 1}, "<", tinta::GRAFITE);
        fogli::bottone(t, b7_, {destra(r) - 18, r.y, 18, r.h - 1}, ">", tinta::GRAFITE);
        b7_.disegna(t, mezzo_x(r), r.y + 6, fogli::entro(b7_, valori[i], r.w - 44), c, Allinea::centro);
    }
    const Rettangolo& ve = editor::VERIFICA;
    fogli::sezione(t, b7_, ve.x, ve.y, destra(ve), "VERIFICA");
    int y = ve.y + 2;
    for (const auto& r : verifica_editor())
        for (const std::string& q : fogli::a_capo_punti(b7_, r, ve.w)) b7_.disegna(t, ve.x, y += 11, q, r.find("NON") != std::string::npos || r.find("MANCA") != std::string::npos ? tinta::MATITA_ROSSA : tinta::S_NERO);
    if (!ed_messaggio_.empty()) {
        // il messaggio, spezzato a 44 caratteri: un percorso di file è lungo
        const auto l = lettere(ed_messaggio_);
        for (std::size_t k = 0, riga = 0; k < l.size() && riga < 2; k += 44, ++riga) {
            std::string pezzo;
            for (std::size_t j = k; j < std::min(k + 44, l.size()); ++j) pezzo += l[j];
            b7_.disegna(t, ve.x, y + 14 + static_cast<int>(riga) * 10, pezzo, tinta::MATITA_ROSSA);
        }
    }
    b7_.disegna(t, CARTA_EDITOR.x, CARTA_EDITOR.y + CARTA_EDITOR.h + 6, "CLIC: SCEGLI UN PUNTO, POI PORTALO · ROTELLA: ZOOM · DESTRO: SPOSTA · FILE SULLA FINESTRA: SI APRE", tinta::S_NERO);
    // 0.93: in guerra limitata anche i vertici della zona, allo stesso modo
    if (zona_sulla_carta()) b7_.disegna(t, CARTA_EDITOR.x, CARTA_EDITOR.y + CARTA_EDITOR.h + 17, "IN GUERRA LIMITATA ANCHE I VERTICI ROSSI DELLA ZONA: CLIC, POI PORTALO", tinta::MATITA_ROSSA);
}

// Accanto al teatro intero, il piano com'è adesso nel foglio: tratta per tratta, coi tempi che l'editor calcola
void ScenaMissione::disegna_piano_editor(Tela& t) {
    const Rettangolo& r = editor::PIANO;
    fogli::foglio(t, r, 14.4, fogli::Carta::macchina, 63, true);
    fogli::graffetta(t, r.x + r.w - 24, r.y - 6);
    fogli::sezione(t, b7_, r.x + 8, r.y + 12, destra(r) - 8, "IL PIANO");
    double px = 0.0, py = 0.0, totale = 0.0, t_prima = 0.0;
    volo_->terreno().metri(ed_.partenza[0], ed_.partenza[1], px, py);
    int y = r.y + 28;
    b10_.disegna(t, r.x + 8, y, ed_.decollo ? "SOSNA" : "PARTENZA", tinta::S_NERO);
    b7_.disegna(t, destra(r) - 8, y + 2, due(ed_.ora[0]) + ":" + due(ed_.ora[1]), tinta::S_NERO, Allinea::destra);
    y += 18;
    std::size_t scritti = 0;
    for (std::size_t i = 0; i < ed_.rotta.size(); ++i) {
        if (y + 34 > fondo(r) - 40) break;
        ++scritti;
        const PuntoRotta& p = ed_.rotta[i];
        const double d = std::hypot(p.x - px, p.y - py);
        totale += d;
        const int prua = static_cast<int>(std::lround(std::fmod(std::atan2(p.x - px, p.y - py) * 180.0 / 3.14159265358979 + 360.0, 360.0))) % 360;
        const bool scelto = static_cast<int>(i) == ed_scelto_;
        t.linea_verticale(r.x + 12, y, y + 13, tinta::GRAFITE + 1);
        char q[48];
        std::snprintf(q, sizeof q, "%03d°  %.0f KM", prua, d / 1000.0);
        b7_.disegna(t, r.x + 20, y + 3, q, tinta::GRAFITE);
        b7_.disegna(t, destra(r) - 8, y + 3, "+" + std::to_string(static_cast<int>(p.tempo_s - t_prima) / 60) + "'" + due(static_cast<int>(p.tempo_s - t_prima) % 60), tinta::GRAFITE, Allinea::destra);
        y += 15;
        t.cornice(r.x + 8, y + 1, 9, 9, scelto ? tinta::MATITA_ROSSA : tinta::PENNA + 1);
        b10_.disegna(t, r.x + 22, y, p.nome, scelto ? tinta::MATITA_ROSSA : tinta::S_NERO);
        b7_.disegna(t, destra(r) - 8, y + 2, std::to_string(static_cast<int>(p.tempo_s / 60)) + "'" + due(static_cast<int>(p.tempo_s) % 60), scelto ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::destra);
        y += 15;
        px = p.x, py = p.y, t_prima = p.tempo_s;
    }
    if (scritti < ed_.rotta.size()) b7_.disegna(t, r.x + 8, y + 2, "E ALTRI " + std::to_string(ed_.rotta.size() - scritti), tinta::GRAFITE);
    t.linea_orizzontale(r.x + 8, destra(r) - 9, fondo(r) - 32, tinta::GRAFITE);
    b7_.disegna(t, r.x + 8, fondo(r) - 26, "IN TUTTO", tinta::GRAFITE);
    for (std::size_t i = scritti; i < ed_.rotta.size(); ++i) totale += std::hypot(ed_.rotta[i].x - px, ed_.rotta[i].y - py), px = ed_.rotta[i].x, py = ed_.rotta[i].y;
    b7_.disegna(t, destra(r) - 8, fondo(r) - 26, numero(totale / 1000.0, 0) + " KM", tinta::S_NERO, Allinea::destra);
    b7_.disegna(t, r.x + 8, fondo(r) - 14, "A 850 KM/H", tinta::GRAFITE);
}

}  // namespace prizrak
