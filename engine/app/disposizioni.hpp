#pragma once
// Dove sta ogni cosa sullo schermo (nodo 111): i rettangoli di ogni schermata, una volta sola, ricavati dalla tela o dal foglio che li contiene.
// Li usano tutti e due, chi disegna e chi legge il clic. Nel cockpit la disposizione è in data/cockpit/prizrak.toml, e i clic in geometria_clic.hpp.
//
// Dalla 1.13.0 (nodo 115) tutto è composto sulla TELA: la tavola di 640 × 480 in mezzo allo schermo, che la 1.8.0 aveva lasciato alle schermate non
// ancora ricomposte, non c'è più. Resta solo ORIGINE_FOGLI, il suo angolo: è da lì che si arrotondano i segni sulle carte.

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

// Da dove si contano le venature del legno, la grana della matita e l'arrotondamento dei punti sulle carte: l'angolo della tavola di 640 × 480 della 1.8.0.
// Una cima o un segno a matita stanno su un mezzo punto esatto, e si arrotondano contando da qui: cambiarlo sposterebbe di un punto i segni di F3 e del briefing
inline constexpr int ORIGINE_FOGLI_X = 160, ORIGINE_FOGLI_Y = 28;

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
inline constexpr Rettangolo LIBRETTO = in(ELENCO, 48, 500, 212, 12), OPZIONI = in(ELENCO, 272, 500, 212, 12);   // 1.14.0: il quaderno del pilota, e le opzioni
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
inline constexpr Rettangolo FOGLIO = in(TELA, 8, 8, 944, 524);
// La carta ha due riquadri, come F3 e il briefing: al livello 0 il teatro intero (360 × 367 km), e accanto il foglio del piano; dal livello 1 riempie CARTA
inline constexpr Rettangolo CARTA = in(FOGLIO, 12, 24, 620, 464), CARTA_INTERA{CARTA.x, CARTA.y, 456, 464};
inline constexpr Rettangolo PIANO{destra(CARTA_INTERA) + 12, CARTA.y, CARTA.w - CARTA_INTERA.w - 12, CARTA.h};
inline constexpr Rettangolo COLONNA = in(FOGLIO, 648, 24, 284, 488);
constexpr Rettangolo riga(int i) { return in(COLONNA, 0, i * 20, 284, 18); }
inline constexpr Rettangolo VERIFICA = in(COLONNA, 0, 364, 284, 124);
// il testo: il foglio battuto a macchina a sinistra, i bottoni e il promemoria a destra
inline constexpr Rettangolo FOGLIO_TESTO = in(TELA, 16, 12, 460, 516), AIUTO_TESTO = in(TELA, 492, 12, 452, 516);
constexpr Rettangolo riga_testo(int i) { return in(FOGLIO_TESTO, 20, 44 + (i + 1) * 16, 420, 16); }   // i = −1: il nome. L'ordine più lungo del gioco ha 26 righe
inline constexpr Rettangolo AGGIUNGI = in(AIUTO_TESTO, 16, 48, 204, 20), TOGLI = in(AIUTO_TESTO, 232, 48, 204, 20), FATTO = in(AIUTO_TESTO, 16, 484, 420, 20);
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

// il debriefing: le linguette in cima, i fogli della pagina, la cronologia del volo su tutta la larghezza, il piede. Fogli diversi per ogni pagina
namespace foglio_debriefing {
inline constexpr int N_PAGINE = 9;
inline constexpr Rettangolo LINGUETTE = in(TELA, 12, 4, 936, 24);
inline constexpr int PASSO_LINGUETTA = LINGUETTE.w / N_PAGINE;
constexpr Rettangolo linguetta(int i) { return in(LINGUETTE, i * PASSO_LINGUETTA + 2, 0, PASSO_LINGUETTA - 4, LINGUETTE.h); }
inline constexpr Rettangolo PAGINA = in(TELA, 8, 28, 944, 432);
inline constexpr Rettangolo TEMPO = in(TELA, 8, 468, 944, 48);
inline constexpr int X_TEMPO = TEMPO.x + 44, W_TEMPO = TEMPO.w - 88;   // la scala, fra le due ore
inline constexpr int Y_PIEDE = 524;
// il sommario: la carta del volo a sinistra, sotto il registratore e le quote; a destra i numeri e il giudizio.
// Fra le quote e i numeri, da (456, 340) a (592, 460), dalla 1.14.0 c'è il quaderno del pilota: i cartoncini degli obiettivi presi, o il quaderno chiuso
inline constexpr Rettangolo FOGLIO_CARTA = in(PAGINA, 0, 0, 584, 304), CARTA = in(FOGLIO_CARTA, 12, 20, 560, 256);
inline constexpr Rettangolo FOGLIO_REGISTRATORE = in(PAGINA, 0, 312, 216, 120), REGISTRATORE = in(FOGLIO_REGISTRATORE, 8, 8, 200, 104);
inline constexpr Rettangolo FOGLIO_QUOTE = in(PAGINA, 224, 312, 216, 120);
inline constexpr Rettangolo POSTO_QUADERNO = in(PAGINA, 448, 312, 136, 120);
inline constexpr Rettangolo DESTRA = in(PAGINA, 592, 0, 352, 432);
inline constexpr Rettangolo RIGA_SOMMARIO = in(DESTRA, 0, 420, 352, 10);   // «PAG SU E GIÙ: LE ALTRE RIGHE»
inline constexpr int CIMA_SOMMARIO = DESTRA.y + 42, FONDO_FASI = RIGA_SOMMARIO.y - 2, ALTO_VOTO = 42;
// gli eventi: la figurina, i numeri e il minuto attorno a sinistra; l'elenco a destra
inline constexpr Rettangolo FOGLIO_EVENTO = in(PAGINA, 0, 0, 488, 432), FOGLIO_ELENCO = in(PAGINA, 496, 0, 448, 432);
inline constexpr int RIGHE_ELENCO = 36, PASSO_ELENCO = 11;
inline constexpr Rettangolo ELENCO = in(FOGLIO_ELENCO, 0, 28, 448, RIGHE_ELENCO * PASSO_ELENCO);
// i grafici del profilo e della telemetria: lo stesso asse del tempo, e a destra i valori sotto il cursore
inline constexpr Rettangolo GRAFICI = in(PAGINA, 140, 24, 696, 400);
// le foto: le linguette dei rulli in alto a destra, la pellicola, il rullo ID, il bottone del rullo VAL
inline constexpr int LINGUETTA_RULLO = 56;
constexpr Rettangolo linguetta_rullo(int k, int quante, int larga) { return in(PAGINA, PAGINA.w - 8 - larga * quante + larga * k, 1, larga, 13); }
inline constexpr Rettangolo PELLICOLA = in(PAGINA, 4, 16, 936, 88);
inline constexpr int PASSO_PELLICOLA = 132, MINIATURE_VISTE = 7;
inline constexpr Rettangolo MINIATURE = in(PELLICOLA, 8, 4, MINIATURE_VISTE * PASSO_PELLICOLA, 80);
inline constexpr int X_DICHIARAZIONI = PAGINA.x + 408, PASSO_DICHIARAZIONE = 24;
inline constexpr Rettangolo DICHIARAZIONI{X_DICHIARAZIONI, PAGINA.y + 48, destra(PAGINA) - 8 - X_DICHIARAZIONI, 6 * PASSO_DICHIARAZIONE};
inline constexpr Rettangolo AL_TAVOLO = in(PAGINA, 804, 20, 132, 16);
}  // namespace foglio_debriefing

// il rientro: il rapporto rapido, lo sviluppo, il tavolo luminoso, la velina e lo schema (scena_tavolo.cpp)
namespace tavolo {
// il modulo dell'equipaggio a sinistra; a destra la cartina dei quadrati ripresi e il conto della pellicola
inline constexpr Rettangolo RAPIDO = in(TELA, 16, 12, 604, 516), CONSEGNA = in(RAPIDO, 20, 480, 272, 20), SALTA = in(RAPIDO, 312, 480, 272, 20);
inline constexpr int X_CAMPI[4] = {RAPIDO.x + 44, RAPIDO.x + 256, RAPIDO.x + 424, RAPIDO.x + 508}, W_CAMPI[4] = {208, 164, 80, 76};
constexpr Rettangolo campo(int riga, int k) { return {X_CAMPI[k], RAPIDO.y + 156 + riga * 36, W_CAMPI[k], 20}; }
inline constexpr Rettangolo QUADRATI = in(TELA, 636, 12, 308, 516), CARTA_QUADRATI = in(QUADRATI, 16, 32, 276, 276);
// l'orario dello sviluppo a sinistra, la camera oscura a destra
inline constexpr Rettangolo SVILUPPO = in(TELA, 16, 12, 460, 516), CAMERA_OSCURA = in(TELA, 492, 12, 452, 516);
// il tavolo luminoso: le linguette, la pellicola, il fotogramma a tre volte, e a destra tutto il resto sempre in vista
inline constexpr Rettangolo LINGUETTE = in(TELA, 8, 0, 944, 16);
inline constexpr int PASSO_LINGUETTA = 72;
constexpr Rettangolo linguetta(int k) { return in(LINGUETTE, k * PASSO_LINGUETTA, 2, 68, 14); }
inline constexpr Rettangolo VETRO = in(TELA, 4, 16, 608, 520);
inline constexpr Rettangolo STRISCIA = in(TELA, 8, 20, 944, 56), FOTO = in(TELA, 8, 84, 600, 450);   // 200 × 150 a 3×, esatto
inline constexpr int PASSO_STRISCIA = 104, STRISCIA_VISTE = 9;
inline constexpr Rettangolo STRUMENTI = in(TELA, 616, 84, 336, 104), LENTE = in(TELA, 616, 192, 164, 164), MISURE = in(TELA, 784, 192, 168, 164),
    MARCA = in(TELA, 616, 360, 336, 88), SEGNATE = in(TELA, 616, 452, 336, 80);
inline constexpr int RAGGIO_LENTE = 76;   // il disco della lente, sul foglio
// gli strumenti: le quattro lenti a sinistra, le quattro assistenze a destra; il 9 è il rapporto completo
constexpr Rettangolo strumento(int k) {
    return k == 9 ? in(STRUMENTI, 140, 86, 192, 15) : k < 4 ? in(STRUMENTI, 4, 18 + k * 17, 132, 15) : in(STRUMENTI, 140, 18 + (k - 4) * 17, 192, 15);
}
// la marca: le quattro voci (a sinistra del mezzo indietro, a destra avanti), poi SEGNA, TOGLI, LASCIA STARE
constexpr Rettangolo voce_marca(int k) { return k < 4 ? in(MARCA, 4, 18 + k * 17, 216, 16) : in(MARCA, 228, 18 + (k - 4) * 22, 104, 20); }
inline constexpr Rettangolo VELINA = in(TELA, 8, 8, 944, 524), FOTO_VELINA = in(VELINA, 16, 52, 600, 450);
inline constexpr Rettangolo SCHEMA = in(TELA, 8, 8, 944, 524), CARTA_SCHEMA = in(SCHEMA, 12, 12, 496, 496);
}  // namespace tavolo

// il quaderno del pilota (1.14.0; quaderno.hpp): un libro aperto sul tavolo. Le linguette in cima, col cartellino del titolare e il bottone per chiudere;
// due pagine, e sotto, sul legno, il piede coi tasti. Ogni pagina ha la sua testata, e il corpo da Y_CORPO in giù
namespace quaderno {
inline constexpr Rettangolo COPERTINA = in(TELA, 12, 32, 936, 484), SINISTRA = in(TELA, 20, 36, 456, 476), DESTRA = in(TELA, 484, 36, 456, 476);
constexpr Rettangolo linguetta(int i) { return in(TELA, 28 + i * 124, 8, 120, 28); }   // quattro dalla 1.15.0
inline constexpr Rettangolo TITOLARE = in(TELA, 532, 8, 264, 20), CHIUDI = in(TELA, 804, 8, 136, 20);
inline constexpr int X_S = 36, X_D = 500, W_TESTO = 424;   // il testo: 16 punti dai bordi
inline constexpr int Y_TITOLO = 44, Y_FILO = 64, Y_BOTTONI = 72, Y_CORPO = 92, Y_FINE = 504;
inline constexpr int Y_PIEDE = 524;
// il registro del libretto: le righe, la legenda dei segni, il riquadro della riga scelta
inline constexpr int RIGHE_REGISTRO = 19, PASSO_REGISTRO = 18;
inline constexpr Rettangolo REGISTRO = in(TELA, X_D, 84, W_TESTO, RIGHE_REGISTRO * PASSO_REGISTRO), RIASSUNTO = in(TELA, X_D, 464, W_TESTO, 40);
// gli obiettivi: le categorie, la griglia a cavallo della cucitura (quattro colonne e tre), la scheda
inline constexpr Rettangolo CATEGORIE = in(TELA, 36, 72, 108, 312), SCHEDA = in(TELA, 740, 44, 184, 460);
inline constexpr int COLONNE = 7, FILE = 4, PASSO_X = 76, PASSO_Y = 108;
constexpr Rettangolo spilla(int i) { return in(TELA, (i % COLONNE < 4 ? 164 + (i % COLONNE) * PASSO_X : 496 + (i % COLONNE - 4) * PASSO_X), 72 + (i / COLONNE) * PASSO_Y, 72, 104); }
}  // namespace quaderno

// La telemetria nel quaderno (nodo 121): una strisciata di carta millimetrata stesa sopra le due pagine, e i numeri nella colonna di destra. Il grafico, l'asse
// del tempo e il cursore stanno alle stesse x in ogni foglio
namespace telemetria {
inline constexpr Rettangolo STRISCIATA = in(TELA, 28, 92, 680, 404);
inline constexpr int X_GRAFICO = 72, W_GRAFICO = 628;                                   // a sinistra i numeri delle scale
inline constexpr Rettangolo EVENTI = in(TELA, X_GRAFICO, 96, W_GRAFICO, 20);            // due righe di nomi
inline constexpr Rettangolo FASCE = in(TELA, X_GRAFICO, 116, W_GRAFICO, 308);           // i grafici del foglio, o le strisce, o la carta
inline constexpr Rettangolo TEMPI = in(TELA, X_GRAFICO, 424, W_GRAFICO, 16);
inline constexpr Rettangolo TUTTO = in(TELA, X_GRAFICO, 444, W_GRAFICO, 28);            // tutta la sortita, con la finestra che si guarda
inline constexpr Rettangolo LEGENDA = in(TELA, 36, 476, 664, 16);
inline constexpr int TESTA_FASCIA = 12, STACCO = 4;                                     // il nome sopra ogni grafico, e lo spazio sotto
inline constexpr Rettangolo COLONNA = in(TELA, 720, 92, 204, 412);
inline constexpr int Y_VALORI = 132, PASSO_VALORI = 12, Y_TRATTO = 344, Y_RIGHE_TRATTO = 368, PASSO_TRATTO = 11;
constexpr Rettangolo linguetta_foglio(int i) { return in(TELA, 36 + i * 84, 72, 80, 16); }
inline constexpr Rettangolo ALTRI_RADAR = in(TELA, 580, 476, 120, 16);   // solo se non ci stanno tutti
inline constexpr Rettangolo ALLINEA = in(TELA, 720, 488, 132, 16), SCAMBIA = in(TELA, 856, 488, 68, 16);
}  // namespace telemetria

// il banco di prova della torretta (--banco): l'immagine a sinistra, a destra il brandeggio, i valori e la palette, sotto gli ingressi
namespace foglio_banco {
inline constexpr Rettangolo TESTATA = in(TELA, 0, 0, TELA.w, 28);
inline constexpr Rettangolo SFERA = in(TELA, 16, 44, 512, 384);   // 4:3
inline constexpr Rettangolo COLONNA = in(TELA, 552, 40, 392, 392);
inline constexpr Rettangolo VALORI = in(COLONNA, 208, 16, 184, 184), PALETTE = in(COLONNA, 0, 244, 256, 128);
inline constexpr int X_BRANDEGGIO = COLONNA.x, Y_BRANDEGGIO = COLONNA.y + 16;   // lo zero dei gradi: cresce verso destra, dove l'azimut è negativo
inline constexpr Rettangolo INGRESSI = in(TELA, 16, 444, 928, 92);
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
inline constexpr Rettangolo OBIETTIVI = in(TELA, 268, 392, 424, 88);   // 1.14.0: sotto, quelli ancora possibili in questo volo
}  // namespace pausa

}  // namespace prizrak
