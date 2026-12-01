#pragma once
// I luoghi del teatro (data/luoghi/luoghi.toml, da tools/luoghi): città, aeroporti e centrali del 1986, con fonte e confidenza. Si vedono sulle carte; le centrali e gli
// aeroporti hanno anche i loro modelli nel mondo, e ciò che sporge dal terreno è un ostacolo vero: ci si può sbattere contro, e il Relyef lo vede.

#include <array>
#include <cstdint>
#include <map>
#include <utility>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/modello.hpp"
#include "grafica/tela.hpp"

namespace prizrak {

class Terreno;

struct Luogo {
    enum class Tipo { citta, aeroporto, centrale, base, radar, sam };
    std::string nome, fazione, uso, combustibile, conf, fonte, segno;   // segno: docs/ricerca/20_simbologia_della_carta.md
    Tipo tipo = Tipo::citta;
    int rango = 3;                   // 1 a tutto il teatro, 2 a scala media, 3 da vicino
    double lat = 0, lon = 0, x = 0, y = 0;
    bool pianta_presente = false;   // ha qualcosa nel mondo
    double pista_prua = 0, pista_m = 0;
    int mw = 0, in_rete = 0, chiusa = 0;
};

// Il segno sulla carta, in px, py, secondo Luogo::segno (docs/ricerca/20_simbologia_della_carta.md). Con alone ≥ 0 il segno si stacca dal fondo con un bordo di quel colore
// La legenda delle carte, una sola: sul margine di F3 e sul tavolo del briefing. passo e passo_simboli: l'altezza delle righe, secondo il posto che c'è
void disegna_legenda_carta(Tela& t, const Carattere& f, int x, int y, std::uint8_t inchiostro, std::uint8_t timbro, int passo, int passo_simboli);
void disegna_simbolo(Tela& t, const Luogo& l, int px, int py, std::uint8_t colore, int alone = -1);
void disegna_fuori_uso(Tela& t, int px, int py, std::uint8_t colore, int alone = -1);   // la croce di quel che è fuori uso

// I nomi su una carta: uno che finirebbe sopra un altro già scritto si salta. Chi viene prima ha la precedenza, e il catalogo ha le città prima di tutto
class NomiSullaCarta {
public:
    bool libero(int x, int y, int w, int h) {
        for (const auto& r : presi_)
            if (x < r.x + r.w && r.x < x + w && y < r.y + r.h && r.y < y + h) return false;
        presi_.push_back({x, y, w, h});
        return true;
    }

private:
    std::vector<Rettangolo> presi_;
};

// 0.88.1 (D68): dove scrivere la sigla d'un punto di rotta (larga w, alta h) accanto al suo segno in (px, py): il primo dei posti dati che non
// copre una sigla o un segno già preso; se nessuno è libero, il primo. Fino alla 0.88.0 le sigle stavano tutte nel primo posto, e i punti
// vicini di «Misura» davano «P321». Si usa su tutte le carte con la rotta: briefing e debriefing, F3, CART e PIAN dell'MFD
template <std::size_t N>
std::array<int, 2> posto_sigla(NomiSullaCarta& n, int px, int py, int w, int h, const std::array<std::array<int, 2>, N>& posti) {
    for (const auto& q : posti)
        if (n.libero(px + q[0], py + q[1], w, h)) return {px + q[0], py + q[1]};
    return {px + posti[0][0], py + posti[0][1]};
}

// Un nome geografico: solo una scritta sulla carta, monti in maiuscolo spaziato e fiumi in corsivo
struct Toponimo {
    std::string nome;
    double x = 0, y = 0;
    bool acqua = false;
    int rango = 3;
};

// Una linea della rete sulla carta (data/carta/rete.toml, tools/carta): autostrade, ferrovie e grandi fiumi
struct LineaCarta {
    enum class Genere { autostrada, statale, ferrovia, fiume, elettrodotto };
    Genere genere = Genere::ferrovia;
    std::vector<std::array<double, 2>> punti;   // x, y in metri
    double x0 = 0, y0 = 0, x1 = 0, y1 = 0;      // il riquadro, per saltarla subito
};

struct Ostacolo {
    double x = 0, y = 0, raggio = 0, cima = 0;   // la cima è una quota sul mare
    int indice = -1;                             // 0.88.2: la voce di data/mondo/ostacoli.bin, per il nome (Luoghi::nome_ostacolo)
    int istanza = -1;                            // 0.88.2: o l'istanza d'un luogo del catalogo con la sua pianta
};

class Luoghi {
public:
    // Lancia std::runtime_error se il file c'è ed è sbagliato; senza file il teatro è vuoto
    static std::shared_ptr<const Luoghi> carica(const std::string& dati, const Terreno& terreno);

    const std::vector<Luogo>& tutti() const { return luoghi_; }
    const std::vector<Toponimo>& toponimi() const { return toponimi_; }
    const std::vector<LineaCarta>& rete() const { return rete_; }
    const std::vector<Istanza>& istanze() const { return istanze_; }
    struct Proprieta {
        std::string modello;   // il file del modello: dice di che genere è, per i danni
        int luogo = -1;        // la voce del catalogo
    };
    const std::vector<Proprieta>& proprieta() const { return proprieta_; }   // una per istanza
    // La rete elettrica: le sottostazioni, voci del catalogo, e chi è collegato a chi (data/carta/rete_elettrica.toml)
    struct NodoRete {
        int luogo = -1;
        std::vector<int> vicini;
    };
    const std::vector<NodoRete>& nodi_rete() const { return nodi_rete_; }
    const std::vector<Ostacolo>& ostacoli() const { return ostacoli_; }
    bool suolo_pista(double x, double y, double& z) const;                 // sul cemento di una pista: le ruote lo sentono, alla sua quota
    bool su_strada(double x, double y) const;                              // su un'autostrada o una statale: una pista improvvisata
    bool sulla_pista(double x, double y) const { double z = 0.0; return suolo_pista(x, y, z); }
    const Ostacolo* urta(double x, double y, double z) const;              // l'ostacolo che contiene quel punto, o nessuno
    double cima(double x, double y, double margine) const;                 // la cima più alta entro il margine da lì, −∞ se non ce n'è
    // 0.88.2: il nome di un ostacolo, quello del suo modello («Hattorf, Philippsthal»; per un luogo del catalogo anche il luogo, «… · nome»);
    // vuoto se non si trova. Per il resto del mondo legge mondo.bin e il modello ogni volta: serve una volta sola, quando il volo finisce
    // contro l'ostacolo, ed è solo testo
    std::string nome_ostacolo(const Ostacolo& o) const;
    static bool si_vede(const Luogo& l, double metri_per_pixel) {
        return metri_per_pixel > 400.0 ? l.rango <= 1 : metri_per_pixel > 120.0 ? l.rango <= 2 : true;
    }

private:
    struct Pista {
        double x = 0.0, y = 0.0, ux = 0.0, uy = 1.0, lunghezza = 0.0, tratto = 300.0;
        std::vector<double> cima;
    };
    std::vector<Pista> piste_;
    std::vector<Luogo> luoghi_;
    std::vector<Toponimo> toponimi_;
    std::vector<LineaCarta> rete_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<Istanza> istanze_;
    std::vector<Proprieta> proprieta_;
    std::vector<NodoRete> nodi_rete_;
    std::vector<Ostacolo> ostacoli_;
    std::string dati_;   // 0.88.2: la cartella dei dati, per nome_ostacolo
    std::map<std::pair<int, int>, std::vector<int>> griglia_ostacoli_;   // gli ostacoli per riquadro da 1 km: sono decine di migliaia
};

}  // namespace prizrak
