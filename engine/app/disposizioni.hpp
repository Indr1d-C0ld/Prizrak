#pragma once
// Dove sta ogni cosa sullo schermo (nodo 111): i rettangoli di ogni schermata, una volta sola, ricavati dalla tela o dal foglio che li contiene.
// Li usano tutti e due, chi disegna e chi legge il clic. Nel cockpit la disposizione è in data/cockpit/prizrak.toml, e i clic in geometria_clic.hpp.
//
// Le schermate a terra (ordini, briefing, carico, opzioni, partita veloce, editor, addestramento, debriefing, tavolo luminoso, fascicolo) sono
// composte su una TAVOLA di 640 × 480, che sta in mezzo alla tela: (+160, +28). Dalla 1.8.0 la tela è più grande, e loro restano com'erano, intere e coi
// loro clic, finché il loro nodo non le ricompone: allora il foglio si ricava dalla TELA, e questa misura sparisce da sé. In volo nessuna vista ci sta più
// dalla 1.11.0 (nodo 113).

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

// Il foglio di scheda: ordini, opzioni, partita veloce, addestramento. Fino alla 0.88.0 era alto 436 e finiva a 458: la riga «OPZIONI: CLIC QUI O
// TASTO O» degli ordini, a 454, ne usciva per metà (D66). Ora finisce a 466
inline constexpr int FOGLIO_H = 444;
inline constexpr Rettangolo FOGLIO_SCHEDA = in(TAVOLA, 50, 22, 540, FOGLIO_H);
// una riga larga del foglio di scheda, col margine di sempre
constexpr Rettangolo riga_foglio(int y, int h) { return in(FOGLIO_SCHEDA, 14, y, 512, h); }

// gli ordini
namespace ordini {
inline constexpr Rettangolo VELOCE = in(FOGLIO_SCHEDA, 14, 46, 150, 12), ADDESTRAMENTO = in(FOGLIO_SCHEDA, 195, 46, 150, 12), EDITOR = in(FOGLIO_SCHEDA, 376, 46, 150, 12);
inline constexpr Rettangolo SITUAZIONE = riga_foglio(61, 14), AVVERSARIO = riga_foglio(77, 14), PAGINA = riga_foglio(381, 10);
inline constexpr Rettangolo OPZIONI = in(FOGLIO_SCHEDA, 190, 430, 160, 12);
// Su una pagina sola le righe si dividono 304 punti, al più in sei; con più pagine sono di 36. 0.85: sopra c'è la riga SITUAZIONE, e le righe
// cominciano 16 punti più in basso. 0.92: sotto c'è anche la riga AVVERSARIO: altri 16 punti, presi dalle righe (38 → 36; 320 → 304)
constexpr Rettangolo riga(int nella_pagina, int tutti, int per_pagina) {
    const int h = tutti > per_pagina ? 36 : 304 / (tutti > 6 ? tutti : 6);
    return riga_foglio(94 + nella_pagina * h, h - 3);
}
}  // namespace ordini

// le opzioni: le linguette, la colonna delle voci a sinistra, le prove a destra, i bottoni in fondo
namespace pagina_opzioni {
constexpr Rettangolo linguetta(int i) { return in(FOGLIO_SCHEDA, 16 + i * 63, 30, 62, 15); }
inline constexpr int X_VALORE = FOGLIO_SCHEDA.x + 218, X_FINE = FOGLIO_SCHEDA.x + 330;   // il valore di una voce, fra le due frecce
constexpr Rettangolo voce(int y) { return in(FOGLIO_SCHEDA, 16, y, X_FINE - FOGLIO_SCHEDA.x - 16, 16); }
inline constexpr int CIMA_VOCI = 50, CIMA_VOCI_JOYSTICK = 62;   // la prima voce, dalla cima del foglio: col joystick sopra c'è il suo nome
inline constexpr Rettangolo PROVA = in(FOGLIO_SCHEDA, 346, 70, 176, 132), CURVA = in(FOGLIO_SCHEDA, 346, 240, 176, 90);
// la lista dei tasti
inline constexpr int ALTEZZA_RIGA = 15, RIGHE_VISTE = 20;
inline constexpr Rettangolo LISTA = in(FOGLIO_SCHEDA, 16, 64, 508, RIGHE_VISTE * ALTEZZA_RIGA);
inline constexpr int X_TASTO = FOGLIO_SCHEDA.x + 268, X_PULSANTE = FOGLIO_SCHEDA.x + 402;
inline constexpr Rettangolo SERIE = in(FOGLIO_SCHEDA, 16, 408, 100, 16), PROFILO = in(FOGLIO_SCHEDA, 120, 408, 130, 16), COPIA = in(FOGLIO_SCHEDA, 254, 408, 80, 16),
    MASCHERINA = in(FOGLIO_SCHEDA, 338, 408, 82, 16), TORNA = in(FOGLIO_SCHEDA, 424, 408, 100, 16);
}  // namespace pagina_opzioni

// la partita veloce
namespace rapida {
// 0.92: sette righe (c'è l'AVVERSARIO dopo la SITUAZIONE), più strette di due punti, perché i bottoni non si muovano
// 0.101.1 (D86): otto, col PATTO dopo l'AVVERSARIO, ancora più strette (28 punti invece di 32); i bottoni restano dove sono
constexpr Rettangolo riga(int i) { return in(FOGLIO_SCHEDA, 30, 74 + i * 28, 480, 26); }
inline constexpr Rettangolo GENERA = in(FOGLIO_SCHEDA, 30, 308, 236, 22), APRI_EDITOR = in(FOGLIO_SCHEDA, 274, 308, 236, 22), NUOVO_SEME = in(FOGLIO_SCHEDA, 30, 336, 236, 18),
    TORNA = in(FOGLIO_SCHEDA, 274, 336, 236, 18);
}  // namespace rapida

// l'addestramento: gli esercizi a sinistra, la scheda di quello scelto a destra
namespace addestramento {
// fino a sette righe larghe; di più, strette fino in fondo al foglio
constexpr Rettangolo esercizio(int i, int quanti) {
    const int n = quanti > 7 ? quanti : 7, h = 336 / n < 30 ? 336 / n : 30;
    return in(FOGLIO_SCHEDA, 14, 62 + i * h, 300, h - 2);
}
inline constexpr int X_SCHEDA = FOGLIO_SCHEDA.x + 330;
constexpr Rettangolo libero(int i) { return in(FOGLIO_SCHEDA, 330, 118 + i * 34, 196, 30); }
inline constexpr Rettangolo VAI = in(FOGLIO_SCHEDA, 330, 350, 196, 22), TORNA = in(FOGLIO_SCHEDA, 330, 378, 196, 18);
}  // namespace addestramento

// il carico e l'interfaccia al decollo: un foglio più lungo, una riga per voce
namespace foglio_carico {
inline constexpr Rettangolo FOGLIO = in(TAVOLA, 50, 12, 540, 460);
constexpr Rettangolo riga(int i) { return in(FOGLIO, 14, 50 + i * 15, 512, 14); }   // un clic a sinistra della metà toglie, a destra aggiunge
inline constexpr Rettangolo CONSIGLIATO = in(FOGLIO, 14, 436, 150, 16), BRIEFING = in(FOGLIO, 195, 436, 150, 16), DECOLLA = in(FOGLIO, 376, 436, 150, 16);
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

// il briefing: l'ordine a sinistra, la carta di lavoro a destra; sotto la carta la foto del bersaglio e il cartoncino della legenda
namespace briefing {
inline constexpr Rettangolo CARICO = in(TAVOLA, 12, 3, 210, 13), FASCICOLO = in(TAVOLA, 226, 3, 104, 13);   // i bottoni sul legno, sopra l'ordine
inline constexpr Rettangolo ORDINE = in(TAVOLA, 6, 18, 312, 456);
inline constexpr Rettangolo CARTA = in(TAVOLA, 334, 30, 296, 262);
inline constexpr Rettangolo FOGLIO_CARTA{CARTA.x - 12, TAVOLA.y + 8, CARTA.w + 22, CARTA.h + 40};   // la carta col suo margine
inline constexpr Rettangolo FOTO = in(TAVOLA, 322, 322, 116, 154);
inline constexpr Rettangolo CARTONCINO = in(TAVOLA, 440, 322, 194, 154);
inline constexpr Rettangolo BOTTONE_LEGENDA = in(CARTONCINO, 6, 3, 58, 11), BOTTONE_MATITA = in(CARTONCINO, 66, 3, 124, 11);
inline constexpr Rettangolo LEGENDA = in(TAVOLA, 336, 322, 298, 154);   // il cartoncino aperto
constexpr Rettangolo riga_legenda(int i) { return in(LEGENDA, 6 + (i / 8) * 146, 15 + (i % 8) * 13, 142, 12); }
}  // namespace briefing

// il fascicolo del bersaglio, aperto sopra il briefing
namespace fascicolo {
inline constexpr Rettangolo FOGLIO = in(TAVOLA, 8, 6, 624, 468);
inline constexpr Rettangolo CHIUDI = in(FOGLIO, FOGLIO.w - 60, 0, 60, 16);   // l'angolo in alto a destra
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
inline constexpr Rettangolo FOGLIO = in(TAVOLA, 80, 104, 480, 264);
inline constexpr Rettangolo RIEMPI = in(FOGLIO, 24, 68, 208, 164), LASCIA = in(FOGLIO, 248, 68, 208, 164);
inline constexpr int SCHERMO_W = 176, SCHERMO_H = 104;   // il posto del disegnino, dentro il suo riquadro
}  // namespace proposta_schermo

// il menu di pausa: in mezzo alla tela, sopra il volo
namespace pausa {
inline constexpr int X = TELA.w / 2 - 100, Y = TELA.h / 2 - 70, L = 200, H_RIGA = 22;
}  // namespace pausa

}  // namespace prizrak
