#pragma once
// L'interprete dei clic (nodo 110; docs/14 §2.3): da un punto dello schermo, dalla geometria e dallo stato dell'interfaccia a un'azione. Funzioni senza
// effetti: non toccano niente, non leggono niente oltre a quel che ricevono.
//
// Lo usano due strade, e il codice è lo stesso:
//   - dal vivo, con la geometria dello schermo di adesso (geometria_schermo.hpp);
//   - rigiocando un nastro fino alla 1.5.1, che ha i punti, con la geometria congelata (geometria_nastro_640.hpp).
// La traduzione si fa dentro il passo del volo (VoloProva::comandi_interfaccia), nel punto in cui fino alla 1.5.1 si usava il clic: così lo stato
// letto è quello di allora, dopo la vista e il tasto dello stesso passo.

#include <array>
#include <string_view>

#include "azione.hpp"
#include "grafica/geometria_clic.hpp"
#include "scena.hpp"
#include "vista_carta.hpp"

namespace prizrak {

// Quel che dell'interfaccia decide che cosa vuol dire un clic
struct StatoInterfaccia {
    std::string_view vista;
    enum class PaginaCarta : std::uint8_t { altra, cart, piano };
    PaginaCarta pagina = PaginaCarta::altra;   // la pagina dell'MFD sinistro, se è una carta (PIAN come elenco: altra)
    // l'ingrandimento: 1, 2 la finestra a 2×, 3 un MFD a pieno schermo; di quale zona e attorno a quale suo punto
    int livello = 1;
    std::string_view zona;
    float u = 0.0f, v = 0.0f;
    // la carta F3, col riquadro della geometria che si usa
    const VistaCarta* carta = nullptr;
    bool carta_segue = false;
    // la carta della pagina PIAN: centro e metri per punto della griglia; la pagina CART: lato in km e scostamento dall'aereo
    double piano_cx = 0.0, piano_cy = 0.0, piano_scala = 1.0, carta_km = 0.0;
    std::array<double, 2> carta_off{};
    bool blocco_aperto = false;
    int blocco_foglio = 0;
    bool manetta_presa = false, punto_preso = false;   // un gesto cominciato: trascinare e lasciare gli appartengono
    GeometriaClic::PosizioneManette manette;
    // le regole dei nastri di prima: i comandi sull'unità dell'HUD (0.80.1) e i pannelli riordinati (0.83.1)
    bool correzioni_0801 = true, pannelli_0831 = true;
};

// Il blocco appunti sta sopra a tutto: dice se il clic sinistro è suo, e l'azione (che può non esserci: il foglio della carta non ha voci)
bool clic_sul_blocco(const GeometriaClic& g, const StatoInterfaccia& s, int x, int y, AzioneInterfaccia& a);
// Il tasto destro che trascina una carta, in pixel
AzioneInterfaccia azione_della_carta(const GeometriaClic& g, const StatoInterfaccia& s, int dx, int dy);
// Ogni altro clic, trascinamento o scatto della rotella. Nessuna azione: lì non c'è niente
AzioneInterfaccia azione_del_clic(const GeometriaClic& g, const StatoInterfaccia& s, const ClicSchermo& clic);
// Un livello d'ingrandimento in più per quella zona, attorno a quel punto dello schermo; nessuna, se il telaio non lo ammette
AzioneInterfaccia azione_ingrandisci(const GeometriaClic& g, const StatoInterfaccia& s, std::string_view zona, int x, int y);

// Dentro la finestra a 2× vale il punto che la finestra sta mostrando
void punto_in_sorgente(const GeometriaClic& g, const StatoInterfaccia& s, int& x, int& y);
// Il tasto d'MFD sotto il punto, anche dentro la finestra a 2× e a pieno schermo
bool tasto_sotto(const GeometriaClic& g, const StatoInterfaccia& s, int x, int y, int& mfd, int& tasto);

}  // namespace prizrak
