#pragma once
// Il gradino di conflitto (nodo 85, regola conflitto_085; docs/10_progetto_missioni_traffico_conflitto.md §3): in che mondo si vola stanotte.
// Quattro gradini, PROPOSTA DI GIOCO: guerra fredda, crisi, guerra limitata, guerra convenzionale. Il gradino non è una difficoltà: è un insieme
// di regole. Sta nel foglio della missione (sezione [conflitto]: i gradini ammessi e quello di serie), si sceglie sulla scheda degli ordini e va
// nell'intestazione del nastro. Da lui si ricavano, e solo a regola accesa: `guerra` (§3.10), il pavimento di tensione del volo e il livello dato
// allo schema NATO del nodo 82 e alla catena del Patto del nodo 84. Qui non c'è nessun comportamento nuovo delle difese: cambia solo chi dice
// loro il livello. La guerra limitata è finzione dichiarata (nessun caso storico davanti a Fulda nel 1986); la sua zona delle operazioni è del
// nodo 93, e fino ad allora vale dappertutto il livello che il progetto prevede fuori dalla zona. Le regole d'ingaggio del §3.4 qui sono solo
// testo del briefing: si giudicano dal nodo 86.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "qualita.hpp"

namespace prizrak {

enum class LivelloNato : std::uint8_t;   // app/nato.hpp
struct StatoTeatro;

enum class Gradino : std::uint8_t { guerra_fredda, crisi, guerra_limitata, guerra_convenzionale };
inline constexpr int N_GRADINI = 4;

const char* nome_gradino(Gradino g);     // «guerra fredda»: per lo schermo e i fogli
const char* chiave_gradino(Gradino g);   // «guerra_fredda»: nei file delle missioni e sul nastro
bool gradino_da_chiave(const std::string& chiave, Gradino& g);

// Ciò che il gradino risponde, una domanda per volta (§3.10). Valgono a regola accesa; a regola spenta decide il foglio com'era
bool guerra_del_gradino(Gradino g);            // `guerra` della missione: vero in guerra limitata e convenzionale
bool guerra_aperta_del_gradino(Gradino g);     // la guerra aperta di oggi (cielo chiuso dopo la sortita, sirene, armi libere senza attesa): solo la convenzionale
double pavimento_tensione(Gradino g);          // la tensione con cui si parte, se il teatro ne ha meno: 0, 1, 2, 0. Il 2 della guerra limitata è PROPOSTA DI GIOCO
LivelloNato livello_del_gradino(Gradino g);    // pace, allerta, allerta (fuori dalla zona: la zona è del nodo 93), guerra
// Il gradino che il mondo impone: la guerra aperta è guerra convenzionale, la tensione da 1 è crisi (§3.10). Sotto questo non si sceglie
Gradino gradino_del_mondo(bool guerra_aperta, double tensione);

// La sezione [conflitto] di un foglio di missione
struct Conflitto {
    std::array<bool, N_GRADINI> ammessi{};
    Gradino di_serie = Gradino::guerra_fredda;
    bool nel_foglio = false;                                         // c'era la sezione; se no viene dalla lettura dei fogli di prima (§3.2)
    std::array<std::vector<std::string>, N_GRADINI> situazione;      // [conflitto.<gradino>] situazione: il punto 1 dell'ordine a quel gradino, già a righe
    std::array<std::string, N_GRADINI> non_offerta;                  // [conflitto.<gradino>] non_offerta: perché a quel gradino la missione non c'è
    // 0.86 (regola voto_086; docs/10 §3.3, §3.6): la zona delle operazioni della guerra limitata, [conflitto.guerra_limitata] zona e zona_testo.
    // PROPOSTA DI GIOCO. Qui è solo un poligono per il giudizio: un colpo fuori è il fatto che allarga la guerra. Lo stato delle armi per luogo
    // e il disegno sulla carta sono del nodo 93. Vuota: il foglio non la dichiara, e il «fuori zona» non si giudica
    std::vector<std::array<double, 2>> zona_geo;                     // lat, lon: com'è scritta nel foglio
    std::vector<std::array<double, 2>> zona;                         // nel piano locale, metri: la riempie chi carica il foglio col terreno
    std::string zona_testo;                                          // com'è detta sul foglio 2 dell'ordine
    // 0.92 (regola qualita_092; docs/10 §3.7): `avversario`, la qualità della NATO proposta dal foglio (la partita veloce e l'editor la
    // scrivono; sulla scheda degli ordini decide la riga AVVERSARIO); `qualita_patto`, la qualità del Patto, che dà lo scenario. Senza le
    // righe, di linea tutte e due: così sono oggi tutti i fogli del gioco
    Qualita avversario = Qualita::di_linea;
    Qualita qualita_patto = Qualita::di_linea;

    bool ammette(Gradino g) const { return ammessi[static_cast<std::size_t>(g)]; }
    // Un foglio di prima, che ha solo `guerra`: guerra convenzionale se è vero; se no guerra fredda, o crisi se chiede una tensione da 1 in su
    static Conflitto di_prima(bool guerra, double tensione_minima);
    // Il gradino ammesso più vicino a `g` che non sta sotto `minimo`; false se non ce n'è
    bool piu_vicino(Gradino g, Gradino minimo, Gradino& trovato) const;
    // Perché a quel gradino non è offerta, in maiuscolo per la scheda; vuoto se è offerta
    std::string perche_no(Gradino g) const;
};

// Il punto «Situazione» dell'ordine scritto dal gradino, se il foglio non ha il suo: righe di al più 32 lettere
std::vector<std::string> righe_situazione(Gradino g);
// Le nostre regole d'ingaggio di quella notte (§3.4, PROPOSTA DI GIOCO): voce e testo, per il foglio 2 dell'ordine. In questo nodo sono solo testo
struct VoceRegole {
    const char* voce;
    const char* testo;
};
const std::array<VoceRegole, 8>& regole_del_gradino(Gradino g);
// Le stesse, battute a macchina: a capo fra le parole entro `larghezza` lettere, le righe di seguito rientrate
std::vector<std::string> righe_regole(Gradino g, std::size_t larghezza = 33);
// 0.86: le stesse, con la zona delle operazioni del foglio al posto di «la rotta dell'ordine» nella voce «Oltre il confine» della guerra limitata
std::vector<std::string> righe_regole(Gradino g, const std::string& zona_testo, std::size_t larghezza = 33);
// 0.93 (regola zona_093): ciò che il foglio 2 aggiunge alla zona, quando la carta la disegna
inline constexpr const char* TESTO_ZONA_CARTA = "In rosso sulla carta: dentro le regole di guerra, fuori quelle della crisi.";
// Un punto del piano locale è dentro il poligono? (pari e dispari; un poligono con meno di tre punti non contiene niente)
bool dentro_zona(const std::vector<std::array<double, 2>>& poligono, double x, double y);

}  // namespace prizrak
