#pragma once
// Gli eventi di un volo per chi lo rilegge (0.54; idea dalla linea del tempo del progetto 688): quanto è grave, di che genere è, e che figurina ha. Una regola sola, per il debriefing e per il replay.
// La gravità decide l'altezza della tacca: da 70 tutta (abbattuto, colpito, lancio), da 50 più corta (scoperta, sgancio), da 30 bassa, sotto un punto sulla linea. Il genere decide il colore.
// La scelta dei numeri è di aspetto: nessuna fonte.

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include "grafica/tela.hpp"

namespace prizrak {

enum class GenereEvento : std::uint8_t { rotta, scoperta, arma, minaccia, danno, caccia, radio };
// Che figurina ha: la scena se si vede qualcosa, l'icona per quello che non si vede
enum class IconaEvento : std::uint8_t { scena_aereo, scena_terra, radar, quadro, radio, caccia, missile, occhio };

struct ClasseEvento {
    GenereEvento genere = GenereEvento::rotta;
    int gravita = 15;
    IconaEvento icona = IconaEvento::scena_aereo;
};

inline ClasseEvento classifica_evento(const std::string& testo) {
    std::string s = testo;
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const auto ha = [&s](const char* p) { return s.find(p) != std::string::npos; };
    using G = GenereEvento;
    using I = IconaEvento;
    // dal più grave: vale la prima regola che corrisponde
    if (ha(": ceduta") || ha(": persa")) return {G::danno, 95, I::scena_aereo};
    if (ha("via di carico persa") || ha("flutter")) return {G::danno, 85, I::scena_aereo};
    if (ha("una cricca") || ha("deformata")) return {G::danno, 70, I::scena_aereo};
    if (ha("sovraccarico") || ha("scricchiola")) return {G::danno, 50, I::quadro};
    if (ha("pezzo") && ha("struttura")) return {G::danno, 70, I::scena_aereo};
    if (ha("autenticazione respinta")) return {G::radio, 72, I::radio};
    if (ha("autentic") || ha("lampo senza")) return {G::radio, 45, I::radio};
    if (ha("abbattuto") || ha("collisione") || ha("schianto")) return {G::minaccia, 100, I::scena_aereo};
    if (ha("a segno") || ha("il missile è arrivato") || ha("colpito") || ha("colpiti")) return {G::minaccia, 90, I::missile};
    if (ha("il missile è passato")) return {G::minaccia, 70, I::missile};
    if (ha("fuoco mirato") || ha("raffica") || ha("razzi") || ha("traccianti")) return {G::minaccia, 75, I::caccia};
    if (ha("fuori uso")) return {G::arma, 75, I::scena_terra};
    if (ha("danneggiato")) return {G::danno, 60, I::scena_terra};
    if (s.rfind("lancio", 0) == 0 || ha(" lancia") || ha("scoppio")) return {G::minaccia, 80, I::missile};
    if (ha("impatto")) return {G::arma, 75, I::scena_terra};
    if (ha("illuminato") || ha("radar di tiro")) return {G::minaccia, 72, I::radar};
    if (ha("sgancio")) return {G::arma, 70, I::scena_aereo};
    if (ha("fotografa") || ha("non sa dire") || ha("ci ha visto") || ha("lo vede a")) return {G::caccia, 75, I::caccia};
    if (ha("vicino") || ha("molto vicino")) return {G::minaccia, 65, I::occhio};
    if (ha("alpha") || ha("numero di combattimento") || ha("decollano")) return {G::caccia, 62, I::caccia};
    if (ha("visto a occhio") || ha("dice di aver visto")) return {G::scoperta, 60, I::occhio};
    if (ha("contatto sul radar") || ha("decolla da")) return {G::caccia, 50, I::caccia};
    if (ha("relyef") || ha("tasto")) return {G::radio, 55, I::radar};
    if (ha("121,5")) return {G::radio, 55, I::radio};
    if (ha("visto dal radar")) return {G::scoperta, 50, I::radar};
    if (ha("chiama i militari") || ha("traccia ignota") || ha("avvicinamento")) return {G::scoperta, 45, I::quadro};
    if (ha("eco senza risposta") || ha("ci fa caso")) return {G::scoperta, 40, I::quadro};
    if (ha("traffico") || ha("vira")) return {G::scoperta, 35, I::quadro};
    if (ha("oltre il confine") || ha("rientra") || ha("rientro") || ha("carburante") || ha("uscito")) return {G::rotta, 35, I::scena_aereo};
    if (ha("scia")) return {G::danno, 30, I::scena_aereo};
    if (ha("perso dal radar") || ha("niente in vista") || ha("perso di vista")) return {G::scoperta, 25, I::radar};
    if (ha("laser") || ha("bomba") || ha("kab")) return {G::arma, 30, I::scena_aereo};
    if (ha("punto ")) return {G::rotta, 20, I::scena_aereo};
    return {G::rotta, 15, I::scena_aereo};
}

// Le tacche: una fascia, la linea in mezzo, una tacca per evento, alta secondo la gravità. Le più gravi si disegnano per ultime, il cursore sopra tutte
struct TaccaTempo {
    double u = 0.0;   // da 0 a 1, sulla durata
    std::uint8_t colore = 0;
    int gravita = 0;
};

inline int mezza_tacca(int gravita, int mezza) {
    return gravita >= 70 ? mezza : gravita >= 50 ? std::max(1, mezza * 2 / 3) : gravita >= 30 ? std::max(1, mezza / 3) : 0;
}

inline void disegna_tacche(Tela& t, int x, int y, int w, int h, const std::vector<TaccaTempo>& tacche, double ora, std::uint8_t linea, std::uint8_t passato, std::uint8_t cursore) {
    const auto x_di = [&](double u) { return x + static_cast<int>(std::clamp(u, 0.0, 1.0) * (w - 1) + 0.5); };
    const int mezzo = y + h / 2, mezza = (h - 1) / 2;
    t.linea_orizzontale(x, x + w - 1, mezzo, linea);
    if (ora >= 0.0) t.linea_orizzontale(x, x_di(ora), mezzo, passato);
    std::vector<TaccaTempo> ordine = tacche;
    std::stable_sort(ordine.begin(), ordine.end(), [](const TaccaTempo& a, const TaccaTempo& b) { return a.gravita < b.gravita; });
    for (const TaccaTempo& k : ordine) {
        const int alta = mezza_tacca(k.gravita, mezza);
        t.linea_verticale(x_di(k.u), mezzo - alta, mezzo + alta, k.colore);
    }
    if (ora >= 0.0) t.rettangolo_pieno(x_di(ora) - 1, y, 3, h, cursore);
}

// L'icona, per quel che non si vede: tratti semplici su un riquadro. Di aspetto
inline void disegna_icona(Tela& t, int x, int y, int w, int h, IconaEvento i, std::uint8_t sfondo, std::uint8_t c) {
    t.rettangolo_pieno(x, y, w, h, sfondo);
    const int cx = x + w / 2, cy = y + h / 2, r = std::min(w, h) / 3;
    const auto tondo = [&](int rr, double da, double a) {
        const int n = std::max(rr * 8, 16);
        for (int k = 0; k <= n; ++k) {
            const double q = da + (a - da) * k / n;
            t.pixel(cx + static_cast<int>(std::lround(rr * std::cos(q))), cy + static_cast<int>(std::lround(rr * std::sin(q))), c);
        }
    };
    const auto riga = [&](int xa, int ya, int xb, int yb) { t.linea(xa, ya, xb, yb, c); };
    switch (i) {
        case IconaEvento::radar:
            // l'antenna e il suo fascio
            riga(cx - r / 2, cy + r, cx + r / 2, cy + r);
            riga(cx, cy + r, cx, cy);
            tondo(r / 2, std::numbers::pi * 0.75, std::numbers::pi * 1.75);
            for (int k = 1; k <= 3; ++k) tondo(r / 2 + k * r / 3, -std::numbers::pi * 0.4, -std::numbers::pi * 0.05);
            break;
        case IconaEvento::quadro:
            // lo schermo, col raggio e un'eco
            tondo(r, 0.0, 2.0 * std::numbers::pi);
            tondo(r * 2 / 3, 0.0, 2.0 * std::numbers::pi);
            riga(cx, cy, cx + r * 7 / 10, cy - r * 7 / 10);
            t.rettangolo_pieno(cx - r / 2, cy + r / 4, 3, 3, c);
            break;
        case IconaEvento::radio:
            // la cuffia
            tondo(r, std::numbers::pi, 2.0 * std::numbers::pi);
            t.rettangolo_pieno(cx - r - 3, cy, 6, r * 2 / 3, c);
            t.rettangolo_pieno(cx + r - 3, cy, 6, r * 2 / 3, c);
            break;
        case IconaEvento::caccia:
            // la sagoma in pianta
            riga(cx, cy - r, cx, cy + r);
            riga(cx, cy - r / 3, cx - r, cy + r / 3);
            riga(cx, cy - r / 3, cx + r, cy + r / 3);
            riga(cx, cy + r * 2 / 3, cx - r / 3, cy + r);
            riga(cx, cy + r * 2 / 3, cx + r / 3, cy + r);
            break;
        case IconaEvento::missile:
            // il missile, con la sua scia
            riga(cx - r, cy + r, cx + r, cy - r);
            riga(cx + r, cy - r, cx + r / 3, cy - r);
            riga(cx + r, cy - r, cx + r, cy - r / 3);
            riga(cx - r, cy + r, cx - r - 3, cy + r - 6);
            riga(cx - r, cy + r, cx - r + 6, cy + r + 3);
            break;
        default:
            // l'occhio
            tondo(r, std::numbers::pi * 1.2, std::numbers::pi * 1.8);
            tondo(r, std::numbers::pi * 0.2, std::numbers::pi * 0.8);
            tondo(r / 3, 0.0, 2.0 * std::numbers::pi);
            break;
    }
}

}  // namespace prizrak
