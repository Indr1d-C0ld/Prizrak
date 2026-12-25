#pragma once
// Dove sta ogni cosa sullo schermo (nodo 111): i rettangoli di ogni schermata, una volta sola, ricavati dalla tela o dal foglio che li contiene.
// Li usano tutti e due, chi disegna e chi legge il clic. Nel cockpit la disposizione è in data/cockpit/prizrak.toml, e i clic in geometria_clic.hpp.
//
// L'editor, il debriefing, il tavolo luminoso e il banco di prova sono composti su una TAVOLA di 640 × 480, che sta in mezzo alla tela: (+160, +28).
// Dalla 1.8.0 la tela è più grande, e loro restano com'erano, interi e coi loro clic, finché il loro nodo (115) non li ricompone: allora il foglio si
// ricava dalla TELA, e questa misura sparisce da sé. In volo nessuna vista ci sta più dalla 1.11.0 (nodo 113), e prima del volo nessun foglio dalla
// 1.12.0 (nodo 114).

#include "grafica/tela.hpp"

namespace prizrak {

// un riquadro messo dentro un altro: x e y dal suo angolo
constexpr Rettangolo in(const Rettangolo& foglio, int x, int y, int w, int h) { return {foglio.x + x, foglio.y + y, w, h}; }
constexpr int mezzo_x(const Rettangolo& r) { return r.x + r.w / 2; }
constexpr int mezzo_y(const Rettangolo& r) { return r.y + r.h / 2; }
constexpr int destra(const Rettangolo& r) { return r.x + r.w; }   // il primo punto fuori
constexpr int fondo(const Rettangolo& r) { return r.y + r.h; }
constexpr bool contiene(const Rettangolo& r, int x, int y) { return x >= r.x && x < destra(r) && y >= r.y && y < fondo(r); }

inline constexpr Rettangolo TELA{0, 0, LARGHEZZA_TELA, ALTEZZA_TELA};

// In mezzo alla tela, a multipli di quattro punti: i retini sono di 4 × 4 e fermi sulla griglia dello schermo, e così cadono negli stessi posti
inline constexpr int TAVOLA_W = 640, TAVOLA_H = 480;
inline constexpr Rettangolo TAVOLA = in(TELA, (TELA.w - TAVOLA_W) / 2 / 4 * 4, (TELA.h - TAVOLA_H) / 2 / 4 * 4, TAVOLA_W, TAVOLA_H);

// --- in volo ---

// un MFD a pieno schermo (1.11.0): i tasti in due fasce sopra e sotto, la pagina in mezzo a cinque volte. Accanto, dal vivo, l'altro MFD intero a due
// volte, e sotto di lui i dati di volo: le due colonne del frontale, volo e motori, e una striscia
inline constexpr int PIENO_FASCIA = 40, PIENO_W = 640;
inline constexpr Rettangolo PIENO_SU = in(TELA, 0, 0, PIENO_W, PIENO_FASCIA), PIENO_GIU = in(TELA, 0, TELA.h - PIENO_FASCIA, PIENO_W, PIENO_FASCIA),
    PIENO_PAGINA = in(TELA, 0, PIENO_FASCIA, PIENO_W, TELA.h - 2 * PIENO_FASCIA);
// l'immagine della torretta o del cercatore: 640 × 400, il campo di sempre in orizzontale e in verticale; sopra la scala d'azimut, sotto i dati
inline constexpr Rettangolo PIENO_IMMAGINE = in(PIENO_PAGINA, 0, 28, PIENO_W, 400);
inline constexpr Rettangolo PIENO_ALTRO = in(TELA, PIENO_W, 0, 320, 336), PIENO_VOLO = in(TELA, PIENO_W, 336, 160, 168), PIENO_MOTORI = in(TELA, PIENO_W + 160, 336, 160, 168),
    PIENO_STRISCIA = in(TELA, PIENO_W, 504, 320, 36);
// il blocco appunti in cabina: in alto a destra
inline constexpr Rettangolo BLOCCO_APPUNTI = in(TELA, TELA.w - 268, 8, 262, 206);
// lo schianto: la scritta sul mondo (in una vista senza mondo, un po' sopra la metà)
inline constexpr int SCHIANTO_W = 400, SCHIANTO_H = 32, SCHIANTO_Y = mezzo_y(TELA) - 20;
// la striscia del compito (esercizi e tratti da volare): cresce verso l'alto e finisce tanto sopra il bordo di sotto del mondo, della carta o dell'immagine
// (scena_addestramento.cpp, posto_compito)
inline constexpr int STRISCIA_COMPITO_SOPRA = 4;
// il punto della carta F3 su cui stringono i comandi di prova (--carta, la regia): il mezzo del teatro intero, che al livello 0 è largo CARTA_TEATRO_W
inline constexpr int CARTA_TEATRO_W = 492, CARTA_PROVA_X = CARTA_TEATRO_W / 2, CARTA_PROVA_Y = 250;

// --- il replay: la vista divina ---

namespace divina {
inline constexpr int TESTATA = 16, PANNELLO_W = 192, TEMPO_H = 96;
inline constexpr Rettangolo TEMPO{0, TELA.h - TEMPO_H, TELA.w, TEMPO_H};
inline constexpr Rettangolo CARTA{0, TESTATA, TELA.w - PANNELLO_W, TELA.h - TESTATA - TEMPO_H}, PANNELLO{destra(CARTA), TESTATA, PANNELLO_W, CARTA.h};
// le strisce dei radar sulla linea del tempo
inline constexpr Rettangolo STRISCE = in(TEMPO, 56, 32, TEMPO.w - 64, 44);
inline constexpr Rettangolo ATTESA = in(TELA, TELA.w / 2 - 160, TELA.h / 2 - 40, 320, 54);
}  // namespace divina

// --- a terra: i fogli sul tavolo ---

// Prima del volo (1.12.0, nodo 114): ordini, opzioni, partita veloce, addestramento, carico, briefing, fascicolo, proposta e pausa stanno sulla TELA
// intera. Gli angoli dei fogli e dei disegni sono a multipli di quattro punti, perché i retini di 4 × 4 cadano sulla griglia dello schermo

// gli ordini: l'elenco a sinistra, l'anteprima di quello scelto a destra
namespace ordini {
inline constexpr Rettangolo ELENCO = in(TELA, 16, 12, 532, 516), ANTEPRIMA = in(TELA, 564, 12, 380, 516);
inline constexpr Rettangolo VELOCE = in(ELENCO, 12, 60, 164, 16), ADDESTRAMENTO = in(ELENCO, 184, 60, 164, 16), EDITOR = in(ELENCO, 356, 60, 164, 16);
inline constexpr Rettangolo SITUAZIONE = in(ELENCO, 12, 84, 508, 16), AVVERSARIO = in(ELENCO, 12, 100, 508, 16), PAGINA = in(ELENCO, 12, 448, 508, 12);
inline constexpr Rettangolo OPZIONI = in(ELENCO, 160, 500, 212, 12);
// otto righe per pagina, una per tasto da 1 a 8, sempre alte uguali
inline constexpr int PASSO_RIGA = 40;
constexpr Rettangolo riga(int nella_pagina) { return in(ELENCO, 12, 124 + nella_pagina * PASSO_RIGA, 508, PASSO_RIGA - 2); }
inline constexpr Rettangolo CARTINA = in(ANTEPRIMA, 16, 48, 348, 176);
}  // namespace ordini

// le opzioni: le linguette sopra il foglio, le voci a sinistra; a destra la spiegazione e sotto l'anteprima, la prova o i misuratori
namespace pagina_opzioni {
inline constexpr Rettangolo FOGLIO = in(TELA, 16, 28, 928, 500);
constexpr Rettangolo linguetta(int i) { return in(TELA, 24 + i * 112, 8, 108, 20); }
inline constexpr int X_VALORE = FOGLIO.x + 232, X_FINE = FOGLIO.x + 448;   // il valore di una voce, fra le due frecce
inline constexpr int PASSO_VOCE = 20, ALTO_SEZIONE = 16;
constexpr Rettangolo voce(int y) { return in(FOGLIO, 16, y, X_FINE - FOGLIO.x - 16, PASSO_VOCE); }
inline constexpr int CIMA_VOCI = 20, CIMA_VOCI_JOYSTICK = 36;   // la prima voce, dalla cima del foglio: col joystick sopra c'è il suo nome
inline constexpr Rettangolo SPIEGA = in(FOGLIO, 480, 16, 432, 120);
inline constexpr Rettangolo ANTEPRIMA = in(FOGLIO, 536, 168, 320, 180);      // la finestra sul mondo: i punti del gioco, uno per uno
inline constexpr Rettangolo PROVA = in(FOGLIO, 480, 172, 240, 180), CURVA = in(FOGLIO, 736, 172, 176, 180);
// la lista dei tasti, e a destra la tastiera
inline constexpr int ALTEZZA_RIGA = 16, RIGHE_VISTE = 25;
inline constexpr Rettangolo LISTA = in(FOGLIO, 16, 40, 572, RIGHE_VISTE * ALTEZZA_RIGA);
inline constexpr int X_TASTO = FOGLIO.x + 292, X_PULSANTE = FOGLIO.x + 468;
inline constexpr Rettangolo TASTIERA = in(FOGLIO, 604, 156, 308, 112);
inline constexpr Rettangolo SERIE = in(FOGLIO, 16, 472, 148, 20), PROFILO = in(FOGLIO, 172, 472, 180, 20), COPIA = in(FOGLIO, 360, 472, 132, 20),
    MASCHERINA = in(FOGLIO, 500, 472, 132, 20), TORNA = in(FOGLIO, 764, 472, 148, 20);
}  // namespace pagina_opzioni

// la partita veloce: il modulo a sinistra, la missione che ne esce a destra
namespace rapida {
inline constexpr Rettangolo MODULO = in(TELA, 16, 12, 444, 516), ANTEPRIMA = in(TELA, 476, 12, 468, 516);
constexpr Rettangolo riga(int i) { return in(MODULO, 16, 72 + i * 40, 412, 36); }
inline constexpr Rettangolo GENERA = in(MODULO, 16, 400, 204, 24), APRI_EDITOR = in(MODULO, 224, 400, 204, 24), NUOVO_SEME = in(MODULO, 16, 432, 204, 20),
    TORNA = in(MODULO, 224, 432, 204, 20);
inline constexpr Rettangolo CARTINA = in(ANTEPRIMA, 16, 48, 436, 236);
}  // namespace rapida

// l'addestramento: gli esercizi a sinistra, la scheda di quello scelto a destra
namespace addestramento {
inline constexpr Rettangolo ELENCO = in(TELA, 16, 12, 404, 516), SCHEDA = in(TELA, 436, 12, 508, 516);
// fino a dodici righe larghe; di più, strette fino in fondo al foglio
constexpr Rettangolo esercizio(int i, int quanti) {
    const int n = quanti > 12 ? quanti : 12, h = 456 / n;
    return in(ELENCO, 12, 56 + i * h, 380, h - 2);
}
constexpr Rettangolo libero(int i) { return in(SCHEDA, 16, 268 + i * 44, 476, 40); }
inline constexpr Rettangolo CARTINA = in(SCHEDA, 300, 48, 192, 152);
inline constexpr Rettangolo VAI = in(SCHEDA, 16, 484, 232, 20), TORNA = in(SCHEDA, 260, 484, 232, 20);
}  // namespace addestramento

// il carico e l'interfaccia al decollo: le voci a sinistra, la pianta del velivolo a destra
namespace foglio_carico {
inline constexpr Rettangolo FOGLIO = in(TELA, 16, 12, 928, 516);
constexpr Rettangolo riga(int i) { return in(FOGLIO, 16, 36 + i * 20, 448, 19); }   // un clic a sinistra della metà toglie, a destra aggiunge
inline constexpr Rettangolo PIANTA = in(FOGLIO, 480, 48, 432, 332), CARTIGLIO = in(FOGLIO, 480, 388, 432, 80);
inline constexpr Rettangolo CONSIGLIATO = in(FOGLIO, 16, 480, 216, 20), BRIEFING = in(FOGLIO, 248, 480, 216, 20), DECOLLA = in(FOGLIO, 696, 480, 216, 20);
}  // namespace foglio_carico

// l'editor: la carta a sinistra, le voci a destra; e la pagina del testo dell'ordine, sullo stesso foglio
namespace editor {
inline constexpr Rettangolo FOGLIO = in(TAVOLA, 50, 22, 584, 436);
inline constexpr Rettangolo CARTA = in(FOGLIO, 10, 18, 360, 386);
// 0.101.1 (D86): con la riga PATTO in più, un punto meno alta, perché la verifica resti dov'era
constexpr Rettangolo riga(int i) { return in(FOGLIO, 380, 22 + i * 18, 196, 16); }
constexpr Rettangolo riga_testo(int i) { return in(FOGLIO, 20, 60 + (i + 1) * 14, 420, 13); }   // i = −1: il nome
inline constexpr Rettangolo AGGIUNGI = in(FOGLIO, 450, 74, 120, 18), TOGLI = in(FOGLIO, 450, 96, 120, 18), FATTO = in(FOGLIO, 450, 118, 120, 18);
}  // namespace editor

// il briefing: l'ordine a sinistra, con gli appunti a matita sotto; la carta di lavoro grande; sotto di lei la foto, il profilo della rotta, la striscia
// del comando e il cartoncino della legenda
namespace briefing {
inline constexpr Rettangolo CARICO = in(TELA, 8, 4, 176, 12), FASCICOLO = in(TELA, 188, 4, 132, 12);   // i bottoni sul legno, sopra l'ordine
inline constexpr Rettangolo ORDINE = in(TELA, 8, 20, 312, 428), APPUNTI = in(TELA, 8, 456, 312, 76);
inline constexpr Rettangolo FOGLIO_CARTA = in(TELA, 336, 4, 608, 372);
// La carta ha due riquadri, come F3: al livello 0 il teatro intero (360 × 367 km) sta in 296 × 304, e accanto c'è il foglio del piano; dal livello 1 riempie
// 576 × 328. La scala d'ogni livello è quella di sempre (1216 m per punto al livello 0): lo stesso punto sulla carta dà gli stessi metri
inline constexpr Rettangolo CARTA = in(FOGLIO_CARTA, 16, 20, 576, 328), CARTA_INTERA{CARTA.x, CARTA.y, 296, 304};
inline constexpr Rettangolo PIANO{destra(CARTA_INTERA) + 16, CARTA.y, CARTA.w - CARTA_INTERA.w - 16, CARTA.h};
inline constexpr Rettangolo BOTTONE_LEGENDA = in(FOGLIO_CARTA, 304, 356, 64, 12), BOTTONE_MATITA = in(FOGLIO_CARTA, 372, 356, 112, 12);
inline constexpr Rettangolo FOTO = in(TELA, 336, 384, 160, 148);
inline constexpr Rettangolo PROFILO = in(TELA, 504, 384, 256, 112), COMANDO = in(TELA, 504, 500, 256, 32);
inline constexpr Rettangolo CARTONCINO = in(TELA, 768, 384, 176, 148);
inline constexpr Rettangolo LEGENDA = in(TELA, 504, 384, 440, 148);   // i filtri aperti: coprono interi profilo, striscia del comando e cartoncino
constexpr Rettangolo riga_legenda(int i) { return in(LEGENDA, 6 + (i / 6) * 146, 18 + (i % 6) * 13, 142, 12); }
}  // namespace briefing

// il fascicolo del bersaglio, aperto sopra il briefing
namespace fascicolo {
inline constexpr Rettangolo FOGLIO = in(TELA, 8, 8, 944, 524);
inline constexpr Rettangolo CHIUDI = in(FOGLIO, FOGLIO.w - 76, 0, 76, 20);   // l'angolo in alto a destra
inline constexpr Rettangolo CARTA = in(FOGLIO, 16, 56, 624, 436);            // la carta del bersaglio
inline constexpr Rettangolo FOTO = in(FOGLIO, 16, 56, 432, 432);             // la foto del satellite, a uno a uno
}  // namespace fascicolo

// il debriefing: le linguette in cima, il foglio della pagina, la linea del tempo sotto. Le pagine sono su un foglio largo, o su due accostati
namespace foglio_debriefing {
inline constexpr int N_PAGINE = 9;
inline constexpr Rettangolo LINGUETTE = in(TAVOLA, 0, 0, TAVOLA.w, 18);
inline constexpr int PASSO_LINGUETTA = LINGUETTE.w / N_PAGINE;
constexpr Rettangolo linguetta(int i) { return in(LINGUETTE, i * PASSO_LINGUETTA + 2, 2, PASSO_LINGUETTA - 4, 16); }
inline constexpr Rettangolo PAGINA = in(TAVOLA, 6, 22, 628, 412);
inline constexpr Rettangolo DESTRA = in(TAVOLA, 336, 22, 298, 412);   // il foglio di destra: i numeri del sommario, la cronologia degli eventi
inline constexpr Rettangolo TEMPO = in(TAVOLA, 6, 438, 628, 28);
inline constexpr int X_TEMPO = TEMPO.x + 56, W_TEMPO = 516;            // la scala, fra le due ore
inline constexpr int Y_PIEDE = TAVOLA.y + 469;
// il sommario: la carta del volo e il registratore a sinistra
inline constexpr Rettangolo FOGLIO_CARTA = in(TAVOLA, 6, 22, 324, 272), CARTA = in(FOGLIO_CARTA, 14, 8, 296, 232);
inline constexpr Rettangolo FOGLIO_REGISTRATORE = in(TAVOLA, 10, 298, 316, 136), REGISTRATORE = in(FOGLIO_REGISTRATORE, 10, 8, 296, 122);
inline constexpr Rettangolo RIGA_SOMMARIO = in(DESTRA, 0, 400, 298, 10);   // «PAG SU E GIÙ: LE ALTRE RIGHE»
inline constexpr int CIMA_SOMMARIO = DESTRA.y + 42, FONDO_FASI = RIGA_SOMMARIO.y - 2, ALTO_VOTO = 42;
// gli eventi: la figurina e i numeri a sinistra, l'elenco a destra
inline constexpr Rettangolo FOGLIO_EVENTO = in(TAVOLA, 6, 22, 322, 412);
inline constexpr int RIGHE_ELENCO = 35, PASSO_ELENCO = 11;
inline constexpr Rettangolo ELENCO{DESTRA.x, DESTRA.y + 22, destra(TAVOLA) - DESTRA.x, 386};   // un clic vale fino al bordo della tavola
// le foto: le linguette dei rulli in alto a destra, la pellicola, il rullo ID, il bottone del rullo VAL
constexpr Rettangolo linguetta_rullo(int k, int quante, int larga) { return in(PAGINA, PAGINA.w - 8 - larga * quante + larga * k, 1, larga, 12); }
inline constexpr Rettangolo PELLICOLA = in(PAGINA, 6, 14, 616, 94);
inline constexpr int PASSO_PELLICOLA = 120;
inline constexpr Rettangolo MINIATURE = in(PELLICOLA, 8, 4, 5 * PASSO_PELLICOLA, 80);   // cinque
inline constexpr int X_DICHIARAZIONI = PAGINA.x + 210, PASSO_DICHIARAZIONE = 22;
inline constexpr Rettangolo DICHIARAZIONI{X_DICHIARAZIONI, PAGINA.y + 46, destra(TAVOLA) - X_DICHIARAZIONI, 6 * PASSO_DICHIARAZIONE};
inline constexpr Rettangolo AL_TAVOLO = in(PAGINA, 494, 16, 126, 12);
}  // namespace foglio_debriefing

// il rientro: il rapporto rapido, lo sviluppo, il tavolo luminoso, la velina e lo schema (scena_tavolo.cpp)
namespace tavolo {
inline constexpr Rettangolo RAPIDO = in(TAVOLA, 40, 24, 560, 430), SALTA = in(RAPIDO, 360, 396, 180, 16), CONSEGNA = in(RAPIDO, 20, 396, 200, 16);
inline constexpr int X_CAMPI[4] = {RAPIDO.x + 44, RAPIDO.x + 232, RAPIDO.x + 390, RAPIDO.x + 460}, W_CAMPI[4] = {184, 154, 66, 70};
constexpr Rettangolo campo(int riga, int k) { return {X_CAMPI[k], RAPIDO.y + 126 + riga * 30, W_CAMPI[k], 18}; }
inline constexpr Rettangolo SVILUPPO = in(TAVOLA, 60, 40, 520, 400);
inline constexpr Rettangolo LINGUETTE = in(TAVOLA, 0, 0, TAVOLA.w, 18);
inline constexpr int PASSO_LINGUETTA = 70;
constexpr Rettangolo linguetta(int k) { return in(LINGUETTE, 6 + k * PASSO_LINGUETTA, 2, 66, 14); }
inline constexpr Rettangolo VETRO = in(TAVOLA, 4, 18, 632, 422);
inline constexpr Rettangolo STRISCIA = in(VETRO, 8, 4, 616, 72), FOTO = in(VETRO, 8, 82, 400, 300);
inline constexpr int PASSO_STRISCIA = 123;
// il pannello degli strumenti, o il menù della marca, a destra della foto
inline constexpr int PANNELLO_X = VETRO.x + 420, PANNELLO_Y = VETRO.y + 82, PANNELLO_W = destra(TAVOLA) - PANNELLO_X, RIGA_H = 14, RIGHE_Y = PANNELLO_Y + 18;
inline constexpr Rettangolo VELINA = in(TAVOLA, 20, 20, 600, 440), FOTO_VELINA = in(VELINA, 20, 60, 400, 330);
inline constexpr Rettangolo SCHEMA = in(TAVOLA, 8, 20, 624, 444), CARTA_SCHEMA = in(SCHEMA, 8, 20, 400, 400);
}  // namespace tavolo

// il banco di prova della torretta (--banco): l'immagine a sinistra, il brandeggio e i valori a destra, sotto la palette e gli ingressi
namespace foglio_banco {
inline constexpr int TESTATA = 28;
inline constexpr Rettangolo SFERA = in(TAVOLA, 16, 36, 416, 312);   // 4:3
inline constexpr Rettangolo COLONNA = in(TAVOLA, 448, 40, 182, 300);
inline constexpr int X_BRANDEGGIO = TAVOLA.x + 416, Y_BRANDEGGIO = TAVOLA.y + 58;   // lo zero dei gradi: cresce verso destra, dove l'azimut è negativo
inline constexpr int Y_PALETTE = fondo(SFERA) + 14;
}  // namespace foglio_banco

// La proposta di riempire lo schermo (1.8.0): un biglietto sopra il foglio degli ordini
namespace proposta_schermo {
inline constexpr Rettangolo FOGLIO = in(TELA, 160, 108, 640, 324);
inline constexpr Rettangolo RIEMPI = in(FOGLIO, 24, 76, 288, 208), LASCIA = in(FOGLIO, 328, 76, 288, 208);
inline constexpr int SCHERMO_W = 256, SCHERMO_H = 144;   // il posto del disegnino, dentro il suo riquadro
}  // namespace proposta_schermo

// il menu di pausa, sopra il volo: le quattro voci a sinistra, a destra dove si è rimasti
namespace pausa {
inline constexpr Rettangolo FOGLIO = in(TELA, 268, 160, 424, 220);
inline constexpr int RIGHE = 4;
constexpr Rettangolo riga(int i) { return in(FOGLIO, 12, 44 + i * 36, 180, 32); }
inline constexpr Rettangolo DATI = in(FOGLIO, 204, 44, 208, 140);
}  // namespace pausa

}  // namespace prizrak
