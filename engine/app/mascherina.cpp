#include "mascherina.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace prizrak {

namespace {

constexpr double A4_L = 297.0, A4_H = 210.0, PT_MM = 72.0 / 25.4;
constexpr double PASSO_VERO = 19.05;   // mm fra un tasto e l'altro su una tastiera normale

struct Tasto {
    int sc;            // codice USB, lo stesso di SDL
    double u = 1.0;    // larghezza in tasti
    double dopo = 0.0; // spazio a destra
};

// Le righe per posizione fisica, in codici USB HID (gli stessi di SDL_Scancode)
const std::vector<std::vector<Tasto>> PRINCIPALE = {
    {{53}, {30}, {31}, {32}, {33}, {34}, {35}, {36}, {37}, {38}, {39}, {45}, {46}, {42, 2.0}},
    {{43, 1.5}, {20}, {26}, {8}, {21}, {23}, {28}, {24}, {12}, {18}, {19}, {47}, {48}, {40, 1.5}},
    {{57, 1.75}, {4}, {22}, {7}, {9}, {10}, {11}, {13}, {14}, {15}, {51}, {52}, {49, 2.25}},
    {{225, 1.25}, {100}, {29}, {27}, {6}, {25}, {5}, {17}, {16}, {54}, {55}, {56}, {229, 2.75}},
    {{224, 1.25}, {227, 1.25}, {226, 1.25}, {44, 6.25}, {230, 1.25}, {231, 1.25}, {101, 1.25}, {228, 1.25}},
};
const std::vector<Tasto> FUNZIONI = {{41, 1.0, 1.0}, {58}, {59}, {60}, {61, 1.0, 0.5}, {62}, {63}, {64}, {65, 1.0, 0.5}, {66}, {67}, {68}, {69}};
const std::vector<std::vector<Tasto>> NAVIGAZIONE = {{{70}, {71}, {72}}, {{73}, {74}, {75}}, {{76}, {77}, {78}}};
// il tastierino: x, y, larghezza, altezza in tasti
struct TastoBlocco {
    int sc;
    double x, y, w = 1.0, h = 1.0;
};
const std::vector<TastoBlocco> TASTIERINO = {{83, 0, 0}, {84, 1, 0}, {85, 2, 0}, {86, 3, 0}, {95, 0, 1}, {96, 1, 1}, {97, 2, 1}, {87, 3, 1, 1, 2}, {92, 0, 2}, {93, 1, 2}, {94, 2, 2},
                                             {89, 0, 3}, {90, 1, 3}, {91, 2, 3}, {88, 3, 3, 1, 2}, {98, 0, 4, 2, 1}, {99, 2, 4}};
const std::vector<TastoBlocco> FRECCE = {{82, 1, 0}, {80, 0, 1}, {81, 1, 1}, {79, 2, 1}};

std::string scritta_tasto(int sc, bool italiana) {
    static const std::map<int, const char*> COMUNI = {
        {41, "ESC"}, {42, "CANC. <"}, {43, "TAB"}, {57, "BLOC MAIUSC"}, {225, "MAIUSC"}, {229, "MAIUSC"}, {224, "CTRL"}, {228, "CTRL"}, {226, "ALT"}, {230, "ALT GR"}, {227, "WIN"}, {231, "WIN"}, {101, "MENU"},
        {44, "SPAZIO"}, {40, "INVIO"}, {70, "STAMP"}, {71, "BLOC SCORR"}, {72, "PAUSA"}, {73, "INS"}, {74, "HOME"}, {75, "PAG SU"}, {76, "CANC"}, {77, "FINE"}, {78, "PAG GIÙ"},
        {82, "SU"}, {81, "GIÙ"}, {80, "SINISTRA"}, {79, "DESTRA"}, {83, "BLOC NUM"}, {84, "/"}, {85, "*"}, {86, "-"}, {87, "+"}, {88, "INVIO"}, {98, "0"}, {99, "."},
    };
    if (const auto it = COMUNI.find(sc); it != COMUNI.end()) return it->second;
    if (sc >= 4 && sc <= 29) return std::string(1, static_cast<char>('A' + sc - 4));
    if (sc >= 30 && sc <= 38) return std::to_string(sc - 29);
    if (sc == 39) return "0";
    if (sc >= 58 && sc <= 69) return "F" + std::to_string(sc - 57);
    if (sc >= 89 && sc <= 97) return std::to_string(sc - 88);
    static const std::map<int, const char*> IT = {{53, "\\"}, {45, "'"}, {46, "Ì"}, {47, "È"}, {48, "+"}, {51, "Ò"}, {52, "À"}, {49, "Ù"}, {50, "Ù"}, {54, ","}, {55, "."}, {56, "-"}, {100, "<"}};
    static const std::map<int, const char*> US = {{53, "`"}, {45, "-"}, {46, "="}, {47, "["}, {48, "]"}, {51, ";"}, {52, "'"}, {49, "\\"}, {50, "#"}, {54, ","}, {55, "."}, {56, "/"}, {100, "\\"}};
    const auto& m = italiana ? IT : US;
    const auto it = m.find(sc);
    return it == m.end() ? "?" : it->second;
}

int colore_gruppo(const std::string& g) {
    static const std::vector<std::string> GRUPPI = {"VOLO", "ARMI", "TORRETTA", "VISTE", "MFD", "PROGRAMMA"};
    const auto it = std::find(GRUPPI.begin(), GRUPPI.end(), g);
    return it == GRUPPI.end() ? 5 : static_cast<int>(it - GRUPPI.begin());
}

// il nome breve a capo per parole dentro quella larghezza, in mm
std::vector<std::string> a_capo(const std::string& s, double larghezza_mm, double pt) {
    const double per_lettera = pt * 0.60 / PT_MM;
    std::vector<std::string> r;
    std::string riga;
    std::istringstream in(s);
    for (std::string p; in >> p;) {
        const std::string prova = riga.empty() ? p : riga + " " + p;
        if (!riga.empty() && prova.size() * per_lettera > larghezza_mm) {
            r.push_back(riga);
            riga = p;
        } else {
            riga = prova;
        }
    }
    if (!riga.empty()) r.push_back(riga);
    return r;
}

void disegna_tasto(Mascherina::Foglio& f, const Comandi& c, bool italiana, int sc, double x, double y, double w, double h, double pt_nome, double pt_azione) {
    const auto it = c.tastiera.tasti.find(sc);
    const VoceAzione* v = it == c.tastiera.tasti.end() ? nullptr : voce_azione(it->second);
    f.rett.push_back({x + 0.25, y + 0.25, w - 0.5, h - 0.5, v ? colore_gruppo(v->gruppo) : -1});
    f.testi.push_back({x + 1.0, y + pt_nome / PT_MM + 0.7, pt_nome, scritta_tasto(sc, italiana), -1, true});
    if (!v) return;
    const auto righe = a_capo(v->breve, w - 1.2, pt_azione);
    double ty = y + pt_nome / PT_MM + 1.4 + pt_azione / PT_MM;
    for (const auto& r : righe) {
        f.testi.push_back({x + w / 2.0, ty, pt_azione, r, 0, false});
        ty += pt_azione / PT_MM * 1.1;
    }
}

void legenda_gruppi(Mascherina::Foglio& f, double x, double y) {
    static constexpr const char* NOMI[6] = {"VOLO", "ARMI", "TORRETTA", "VISTE", "MFD", "PROGRAMMA"};
    for (int i = 0; i < 6; ++i) {
        f.rett.push_back({x + i * 24.0, y - 2.6, 3.0, 3.0, i});
        f.testi.push_back({x + i * 24.0 + 4.0, y, 7.0, NOMI[i], -1, false});
    }
}

}  // namespace

std::string Mascherina::scritta(int sc, bool italiana) { return scritta_tasto(sc, italiana); }

std::vector<Mascherina::Posto> Mascherina::pianta_tastiera() {
    // la stessa del foglio 1
    std::vector<Posto> o;
    double x = 0.0, y = 1.3;
    for (const Tasto& t : FUNZIONI) o.push_back({t.sc, x, 0.0, t.u, 1.0}), x += t.u + t.dopo;
    for (const auto& riga : PRINCIPALE) {
        x = 0.0;
        for (const Tasto& t : riga) o.push_back({t.sc, x, y, t.u, 1.0}), x += t.u;
        y += 1.0;
    }
    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t k = 0; k < 3; ++k) o.push_back({NAVIGAZIONE[r][k].sc, 15.25 + static_cast<double>(k), r == 0 ? 0.0 : 0.3 + static_cast<double>(r), 1.0, 1.0});
    for (const TastoBlocco& t : FRECCE) o.push_back({t.sc, 15.25 + t.x, 4.3 + t.y, t.w, t.h});
    for (const TastoBlocco& t : TASTIERINO) o.push_back({t.sc, 18.5 + t.x, 1.3 + t.y, t.w, t.h});
    return o;
}

Mascherina Mascherina::crea(const Comandi& c, bool italiana, const std::string& titolo) {
    Mascherina m;
    // --- foglio 1: tutta la tastiera in scala ---
    {
        Foglio f;
        constexpr double MARGINE = 8.0;
        const double u = (A4_L - 2.0 * MARGINE) / 22.5;   // 15 principali, un quarto, 3 di navigazione, un quarto, 4 di tastierino
        f.testi.push_back({MARGINE, 12.0, 13.0, "PRIZRAK: MASCHERINA DELLA TASTIERA", -1, true});
        f.testi.push_back({A4_L - MARGINE, 12.0, 8.0, titolo, 1, false});
        legenda_gruppi(f, MARGINE, 19.0);
        const double y0 = 24.0, pn = 6.5, pa = 5.2;
        double x = MARGINE;
        for (const Tasto& t : FUNZIONI) {
            disegna_tasto(f, c, italiana, t.sc, x, y0, u * t.u, u, pn, pa);
            x += u * (t.u + t.dopo);
        }
        double y = y0 + u * 1.3;
        for (const auto& riga : PRINCIPALE) {
            x = MARGINE;
            for (const Tasto& t : riga) {
                disegna_tasto(f, c, italiana, t.sc, x, y, u * t.u, u, pn, pa);
                x += u * t.u;
            }
            y += u;
        }
        const double xn = MARGINE + u * 15.25;
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 3; ++k) {
                const int yy = r == 0 ? 0 : r;
                disegna_tasto(f, c, italiana, NAVIGAZIONE[static_cast<std::size_t>(r)][static_cast<std::size_t>(k)].sc, xn + k * u, r == 0 ? y0 : y0 + u * (0.3 + yy), u, u, pn, pa);
            }
        for (const auto& t : FRECCE) disegna_tasto(f, c, italiana, t.sc, xn + t.x * u, y0 + u * (4.3 + t.y), u, u, pn, pa);
        const double xp = MARGINE + u * 18.5;
        for (const auto& t : TASTIERINO) disegna_tasto(f, c, italiana, t.sc, xp + t.x * u, y0 + u * (1.3 + t.y), t.w * u, t.h * u, pn, pa);
        f.testi.push_back({MARGINE, y + 8.0, 8.0, "I TASTI SONO PER POSIZIONE FISICA: LA SCRITTA È QUELLA DI UNA TASTIERA " + std::string(italiana ? "ITALIANA" : "AMERICANA") + ". SI RIFÀ DA SOLA QUANDO CAMBI UN TASTO NELLE OPZIONI.", -1, false});
        f.testi.push_back({MARGINE, y + 12.0, 8.0, "ESC È FISSO: TORNA INDIETRO, E IN VOLO APRE LA PAUSA. ALT+M: MUSICA ACCESA O SPENTA. ALT+B: GETTO D'EMERGENZA DEI CARICHI, DUE VOLTE IN 2 SECONDI.", -1, false});
        // 0.90: la leva della sonda del rifornimento in volo
        f.testi.push_back({MARGINE, y + 16.0, 8.0, "ALT+S: SONDA DEL RIFORNIMENTO, FUORI O DENTRO. ALT SINISTRO È IL GRILLETTO DEL CANNONE: ALT+M, ALT+B E ALT+S PREMUTI IN FRETTA NON SPARANO, A GRILLETTO TENUTO NON VALGONO.", -1, false});
        // 1.15.0: la sezione TELEMETRIA del quaderno
        f.testi.push_back({MARGINE, y + 20.0, 8.0, "NEL QUADERNO, TELEMETRIA: FRECCE CURSORE ED EVENTI, PAG SU E GIÙ FOGLIO, MANETTA INGRANDISCE, PEDALI SCORRE, G TUTTO, C CONFRONTO, R REPLAY, E SCRIVE IL .CSV.", -1, false});
        m.fogli.push_back(std::move(f));
    }
    // --- foglio 2: a grandezza vera, da ritagliare ---
    {
        Foglio f;
        constexpr double MARGINE = 5.0;
        f.testi.push_back({MARGINE, 10.0, 12.0, "DA RITAGLIARE: A GRANDEZZA VERA", -1, true});
        f.testi.push_back({MARGINE, 15.0, 8.0, "STAMPARE AL 100%, SENZA ADATTARE ALLA PAGINA. CONTROLLO: IL QUADRATO QUI A DESTRA DEVE MISURARE 50 MM.", -1, false});
        f.rett.push_back({A4_L - 55.0, 7.0, 50.0, 50.0, -1, true});
        f.testi.push_back({A4_L - 30.0, 33.0, 7.0, "50 MM", 0, false});
        f.testi.push_back({MARGINE, 25.0, 8.0, "TASTI FUNZIONE: LA STRISCIA VA SOPRA LA FILA F1-F12. ALCUNE TASTIERE HANNO SPAZI DIVERSI: IL PASSO QUI È 19,05 MM.", -1, false});
        double x = MARGINE;
        const double scala = std::min(PASSO_VERO, (A4_L - 2.0 * MARGINE) / 14.0);
        constexpr double Y_STRISCIA = 60.0;
        for (const Tasto& t : FUNZIONI) {
            disegna_tasto(f, c, italiana, t.sc, x, Y_STRISCIA, scala * t.u, scala, 7.0, 5.6);
            x += scala * (t.u + t.dopo * 0.6);
        }
        f.rett.push_back({MARGINE - 1.5, Y_STRISCIA - 1.5, x - MARGINE + 3.0, scala + 3.0, -1, true});
        f.testi.push_back({MARGINE, Y_STRISCIA + scala + 7.0, 8.0, "TASTIERINO: LA CARTA DELLA TORRETTA, ANCHE PER UN TASTIERINO USB A PARTE.", -1, false});
        constexpr double Y_TAST = Y_STRISCIA + PASSO_VERO + 11.0;
        for (const auto& t : TASTIERINO) disegna_tasto(f, c, italiana, t.sc, MARGINE + t.x * PASSO_VERO, Y_TAST + t.y * PASSO_VERO, t.w * PASSO_VERO, t.h * PASSO_VERO, 7.0, 5.6);
        f.rett.push_back({MARGINE - 1.5, Y_TAST - 1.5, 4.0 * PASSO_VERO + 3.0, 5.0 * PASSO_VERO + 3.0, -1, true});
        m.fogli.push_back(std::move(f));
    }
    // --- foglio 3: i joystick ---
    {
        Foglio f;
        constexpr double MARGINE = 10.0;
        f.testi.push_back({MARGINE, 14.0, 13.0, "PRIZRAK: JOYSTICK", -1, true});
        double xc = MARGINE;
        for (const auto& j : c.joystick) {
            if (j.nome == "*" && c.joystick.size() > 1) continue;
            double y = 24.0;
            f.testi.push_back({xc, y, 10.0, j.nome == "*" ? "QUALUNQUE JOYSTICK" : j.nome == "T.A320" ? "TCA SIDESTICK AIRBUS" : j.nome, -1, true});
            y += 6.0;
            const auto asse = [&](const char* nome, int a, bool inv) {
                f.testi.push_back({xc, y, 8.0, std::string(nome) + ": " + (a < 0 ? "NESSUNO" : "ASSE " + std::to_string(a) + (inv ? ", INVERTITO" : "")), -1, false});
                y += 4.2;
            };
            asse("ROLLIO", j.asse_rollio, j.inverti_rollio);
            asse("BECCHEGGIO", j.asse_beccheggio, j.inverti_beccheggio);
            asse("PEDALIERA", j.asse_pedaliera, j.inverti_pedaliera);
            asse("MANETTA", j.asse_manetta, j.inverti_manetta);
            f.testi.push_back({xc, y, 8.0, std::string("CAPPELLO: ") + (j.cappello >= 0 ? "MIRA DELLA TORRETTA" : "NESSUNO"), -1, false});
            y += 7.0;
            for (const auto& [n, a] : j.pulsanti) {
                const VoceAzione* v = voce_azione(a);
                f.testi.push_back({xc, y, 8.0, "PULSANTE " + std::to_string(n + 1), -1, true});
                double xa = xc + 24.0;
                if (j.nome == "T.A320") {
                    static const std::map<int, const char*> DOVE = {{0, "GRILLETTO"}, {1, "SOPRA GRILLETTO"}, {2, "TESTA, NERO SX"}, {3, "TESTA, ROSSO DX"}, {10, "BASE SX, ALTO 1"}, {11, "BASE SX, ALTO 2"}, {12, "BASE SX, ALTO 3"},
                                                                    {15, "BASE SX, BASSO 1"}, {14, "BASE SX, BASSO 2"}, {13, "BASE SX, BASSO 3"}, {6, "BASE DX, ALTO 1"}, {5, "BASE DX, ALTO 2"}, {4, "BASE DX, ALTO 3"},
                                                                    {7, "BASE DX, BASSO 1"}, {8, "BASE DX, BASSO 2"}, {9, "BASE DX, BASSO 3"}};
                    if (const auto d = DOVE.find(n); d != DOVE.end()) f.testi.push_back({xa, y, 8.0, d->second, -1, false});
                    xa += 34.0;
                }
                f.testi.push_back({xa, y, 8.0, v ? v->nome : nome_azione(a), -1, false});
                y += 4.2;
            }
            xc += 92.0;
            if (xc > A4_L - 80.0) break;
        }
        m.fogli.push_back(std::move(f));
    }
    return m;
}

namespace {
constexpr double TAVOLOZZA[6][3] = {{0.85, 0.92, 1.00}, {1.00, 0.84, 0.82}, {0.87, 0.95, 0.84}, {0.97, 0.94, 0.80}, {0.91, 0.87, 0.97}, {0.91, 0.91, 0.91}};

std::string xml(const std::string& s) {
    std::string r;
    for (const char c : s) {
        if (c == '&') r += "&amp;";
        else if (c == '<') r += "&lt;";
        else if (c == '>') r += "&gt;";
        else r += c;
    }
    return r;
}

// da UTF-8 a WinAnsi, per i caratteri di base del PDF: le lettere accentate italiane ci stanno tutte
std::string win_ansi(const std::string& s) {
    std::string r;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            r += s[i];
        } else if (c == 0xC3 && i + 1 < s.size()) {
            r += static_cast<char>(static_cast<unsigned char>(s[++i]) + 0x40);
        } else {
            while (i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) ++i;
            r += '?';
        }
    }
    return r;
}

std::string pdf_stringa(const std::string& s) {
    std::string r = "(";
    for (const char c : win_ansi(s)) {
        if (c == '(' || c == ')' || c == '\\') r += '\\';
        r += c;
    }
    return r + ")";
}
}  // namespace

std::string Mascherina::svg(std::size_t k) const {
    const Foglio& f = fogli.at(k);
    std::ostringstream o;
    o << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"297mm\" height=\"210mm\" viewBox=\"0 0 297 210\">\n<rect width=\"297\" height=\"210\" fill=\"white\"/>\n";
    for (const Rett& r : f.rett) {
        o << "<rect x=\"" << r.x << "\" y=\"" << r.y << "\" width=\"" << r.w << "\" height=\"" << r.h << "\" stroke=\"black\" stroke-width=\"0.2\"";
        if (r.tratteggio) o << " stroke-dasharray=\"1.5 1\"";
        if (r.fondo >= 0) {
            char q[32];
            std::snprintf(q, sizeof q, "#%02x%02x%02x", static_cast<int>(TAVOLOZZA[r.fondo][0] * 255), static_cast<int>(TAVOLOZZA[r.fondo][1] * 255), static_cast<int>(TAVOLOZZA[r.fondo][2] * 255));
            o << " fill=\"" << q << "\"/>\n";
        } else {
            o << " fill=\"none\"/>\n";
        }
    }
    for (const Testo& t : f.testi) {
        o << "<text x=\"" << t.x << "\" y=\"" << t.y << "\" font-family=\"Helvetica,Arial,sans-serif\" font-size=\"" << t.pt / PT_MM << "\" text-anchor=\"" << (t.allinea < 0 ? "start" : t.allinea > 0 ? "end" : "middle") << "\"" << (t.grassetto ? " font-weight=\"bold\"" : "") << ">" << xml(t.s) << "</text>\n";
    }
    o << "</svg>\n";
    return o.str();
}

std::string Mascherina::pdf() const {
    std::ostringstream o;
    std::vector<std::size_t> posti;
    const auto oggetto = [&](const std::string& corpo) {
        posti.push_back(static_cast<std::size_t>(o.tellp()));
        o << posti.size() << " 0 obj\n" << corpo << "\nendobj\n";
    };
    o << "%PDF-1.4\n";
    const std::size_t n = fogli.size();
    std::string kids;
    for (std::size_t i = 0; i < n; ++i) kids += std::to_string(5 + 2 * i) + " 0 R ";
    oggetto("<< /Type /Catalog /Pages 2 0 R >>");
    oggetto("<< /Type /Pages /Kids [" + kids + "] /Count " + std::to_string(n) + " >>");
    oggetto("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>");
    oggetto("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>");
    const double L = A4_L * PT_MM, H = A4_H * PT_MM;
    for (std::size_t i = 0; i < n; ++i) {
        std::ostringstream c;
        c.setf(std::ios::fixed);
        c.precision(2);
        c << "0.3 w\n";
        for (const Rett& r : fogli[i].rett) {
            if (r.tratteggio) c << "[3 2] 0 d\n";
            else c << "[] 0 d\n";
            if (r.fondo >= 0) c << TAVOLOZZA[r.fondo][0] << " " << TAVOLOZZA[r.fondo][1] << " " << TAVOLOZZA[r.fondo][2] << " rg\n";
            c << r.x * PT_MM << " " << H - (r.y + r.h) * PT_MM << " " << r.w * PT_MM << " " << r.h * PT_MM << " re " << (r.fondo >= 0 ? "B" : "S") << "\n";
        }
        c << "0 g\n";
        for (const Testo& t : fogli[i].testi) {
            // larghezza stimata delle maiuscole di Helvetica, per centrare
            const double largo = static_cast<double>(win_ansi(t.s).size()) * t.pt * (t.grassetto ? 0.66 : 0.62);
            const double x = t.x * PT_MM - (t.allinea == 0 ? largo / 2.0 : t.allinea > 0 ? largo : 0.0);
            c << "BT /F" << (t.grassetto ? 2 : 1) << " " << t.pt << " Tf " << x << " " << H - t.y * PT_MM << " Td " << pdf_stringa(t.s) << " Tj ET\n";
        }
        const std::string flusso = c.str();
        char pag[256];
        std::snprintf(pag, sizeof pag, "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.2f %.2f] /Resources << /Font << /F1 3 0 R /F2 4 0 R >> >> /Contents %zu 0 R >>", L, H, 6 + 2 * i);
        oggetto(pag);
        oggetto("<< /Length " + std::to_string(flusso.size()) + " >>\nstream\n" + flusso + "endstream");
    }
    const std::size_t inizio = static_cast<std::size_t>(o.tellp());
    o << "xref\n0 " << posti.size() + 1 << "\n0000000000 65535 f \n";
    for (const std::size_t p : posti) {
        char q[32];
        std::snprintf(q, sizeof q, "%010zu 00000 n \n", p);
        o << q;
    }
    o << "trailer\n<< /Size " << posti.size() + 1 << " /Root 1 0 R >>\nstartxref\n" << inizio << "\n%%EOF\n";
    return o.str();
}

void Mascherina::scrivi(const std::string& cartella) const {
    std::filesystem::create_directories(cartella);
    std::ofstream p(cartella + "/mascherina_tastiera.pdf", std::ios::binary);
    std::ofstream s(cartella + "/mascherina_tastiera.svg");
    if (!p || !s) throw std::runtime_error(cartella + ": non si può scrivere la mascherina");
    p << pdf();
    s << svg(0);
}

}  // namespace prizrak
