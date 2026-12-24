#pragma once
// Gli obiettivi (nodo 118; docs/17_progetto_obiettivi_e_statistiche.md §4): il catalogo sta in data/obiettivi/*.toml, un file per categoria, e aggiungere un
// obiettivo vuol dire aggiungere dati. Qui ci sono il linguaggio piccolo con cui il catalogo scrive le condizioni, e chi le valuta.
//
// Chi valuta è una funzione pura delle righe del libretto e del catalogo: niente file, niente orologio, niente della simulazione. Un preso si scrive nel
// libretto con una riga `O` per grado e non si toglie più, neppure se una versione futura cambia la soglia o toglie l'obiettivo.
//
// Le definizioni di docs/17 §4.1:
//   - valida: una sortita dei generi chiesti (di serie `missione` e `veloce`), con `regole_std` = sì e `ripreso` = no;
//   - riuscita: valida, con `esito` = riuscita, e staccata: chi resta fermo alla lampada rossa della torre ha obbedito, ma non ha volato;
//   - l'aereo perso e l'escalation cancellano il volo. L'escalation è `guerra` = sì, oppure la guerra limitata che si è allargata (uno scoppio fuori dalla
//     zona, un sito protetto: giudizio.cpp), che nel libretto non ha un campo suo;
//   - un campo assente non soddisfa mai una condizione, nemmeno `= 0`.

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "libretto.hpp"

namespace prizrak {

struct FattiSortita;

// --- i campi, visti dal catalogo ---

// L'elenco è quello di `per_ogni_campo` (fatti_sortita.hpp): uno solo
struct CampoObiettivi {
    enum class Tipo { numero, si_no, parola, elenco, voci };   // elenco: nomi separati da virgole; voci: un campo composto, che le condizioni non leggono
    // Che cosa può ancora succedere al valore mentre si vola: serve a dire se una condizione è già sicura o già persa
    enum class Verso { fine, fisso, cresce, cala };   // fine: si sa solo a volo finito
    std::string nome;
    Tipo tipo = Tipo::numero;
    Verso verso = Verso::fine;
    bool parte_della_durata = false;   // secondi contati dentro `durata_s`: la differenza può solo crescere
};
const std::vector<CampoObiettivi>& campi_obiettivi();
int indice_campo(const std::string& nome);   // −1: non c'è

// --- il linguaggio ---

enum class Segno { uguale, diverso, minore, al_piu, maggiore, almeno };

// `campo segno valore`, per esempio «oltre_s >= 300», «fermo = sosna|pista_amica», «lasciate < imbarcate», «durata_s - ultima_traccia_t >= 600». Su un elenco
// di nomi (`armi_a_segno`) «=» vuol dire tutti fra quelli scritti, «!=» nessuno
struct Confronto {
    int campo = -1, meno = -1;           // indici in campi_obiettivi(); `meno`: il campo che si sottrae, −1 nessuno
    Segno segno = Segno::uguale;
    int altro = -1;                      // a destra un altro campo; −1: un valore
    std::vector<double> numeri;          // a destra uno o più numeri (0 e 1 per no e sì)
    std::vector<std::string> parole;     // o una o più parole
};
// Una condizione: uno o più confronti separati da « oppure »
struct Condizione {
    std::string testo;   // com'è nel file
    std::vector<Confronto> uno_di;
};

// --- il catalogo ---

struct Obiettivo {
    enum class Voli { valide, riuscite, anche_perse };   // anche_perse: valide, e l'aereo perso non le cancella («A piedi»)
    enum class Conta {
        voli,      // quanti voli soddisfano le condizioni
        somma,     // la somma di `campo` su quei voli
        diversi,   // i valori diversi di `campo`
        record,    // il valore migliore di `campo` in un volo solo
        fila,      // voli di fila: uno valido che non le soddisfa ricomincia da zero, uno non valido non conta
        uguali,    // il valore di `campo` ripetuto più volte
        dopo       // voli che le soddisfano dopo un altro, con lo stesso valore di `campo`, che soddisfaceva quelle di `prima`
    };
    std::string id, nome, testo;   // l'identificativo non cambia più; il testo è la condizione per chi gioca
    int categoria = 0;             // indice in Catalogo::categorie
    bool serie = false, nascosto = false;
    std::vector<std::string> generi;
    Voli voli = Voli::valide;
    Conta conta = Conta::voli;
    int campo = -1;
    bool al_piu = false;           // record: meglio se è più basso
    double scala = 1.0;            // quanto vale nel libretto un'unità dei gradi: 60 per i minuti, 1000 per i chilometri
    std::string unita;             // «min», «km»; vuota: un conto
    std::vector<Condizione> condizioni, prima;
    std::vector<Condizione> base;  // dalle definizioni qui sopra, scritte nello stesso linguaggio: le prime `natura` dicono di che volo si parla, le altre com'è andato
    std::size_t natura = 0;
    std::vector<double> gradi;     // le soglie: tre per una serie (bronzo, argento, oro), una per un singolo
    std::string file;              // dov'è scritto, e a che riga
    int riga = 0;
};

struct Catalogo {
    struct Categoria {
        std::string id, nome;
        int ordine = 0;
    };
    std::vector<Categoria> categorie;     // in ordine
    std::vector<Obiettivo> obiettivi;     // per categoria, e nell'ordine del file
    // Lancia std::runtime_error, con file e riga, per ogni cosa che non torna: una chiave, un campo, un segno, una parola o dei gradi sbagliati, un
    // identificativo ripetuto. Un catalogo a metà non esiste
    static Catalogo carica(const std::string& cartella);
    static Catalogo da_testi(const std::vector<std::pair<std::string, std::string>>& file_e_testo);
    const Obiettivo* trova(const std::string& id) const;
    int gradi() const;   // quanti se ne possono prendere in tutto: tre per serie, uno per singolo
};

// --- chi valuta ---

struct PresaObiettivo {
    std::string chiave, quando, missione;   // il volo che l'ha dato
    bool scritta = false;                   // la riga O c'è già
};
struct StatoObiettivo {
    std::array<std::optional<PresaObiettivo>, 3> gradi;   // [0] il bronzo, o l'unico grado di un singolo
    // L'avanzamento, nell'unità dei gradi: quanto si è fatto, e su quanto per il prossimo grado (o l'ultimo, se sono presi tutti)
    std::optional<double> valore;   // assente: nessun volo l'ha ancora misurato (i record)
    double soglia = 1.0;
    int presi() const;       // quanti gradi
    double parte(bool al_piu = false) const;   // da 0 a 1, per la spilla a matita
};
struct Valutazione {
    std::vector<StatoObiettivo> stati;    // uno per obiettivo, nell'ordine del catalogo
    std::vector<RigaLibretto> nuove;      // le righe O che al libretto mancano, nell'ordine dei voli
    std::vector<RigaLibretto> fuori_catalogo;   // righe O di obiettivi che questo catalogo non ha: restano prese
};
// Tutto il libretto. `aperta`: la chiave di un volo dal giudizio ancora aperto, che per adesso non conta (docs/17 §5.5; il tavolo luminoso)
Valutazione valuta(const Catalogo& c, const Libretto& l, const std::string& aperta = {});

// --- un volo solo ---

// Per la riga della pausa e il segno in volo (nodo D): a che punto sono le condizioni di un obiettivo in questo volo. Un volo che cresce può solo
// guadagnare secondi, colpi e tracce: «oltre_s >= 300» raggiunta è soddisfatta, «emesso_oltre_s = 0» persa resta persa
enum class StatoCondizione { soddisfatta, possibile, perduta };
struct CondizioneNelVolo {
    std::string testo;
    StatoCondizione stato = StatoCondizione::possibile;
    bool regge = false;   // se il volo finisse adesso, sarebbe vera
};
struct ObiettivoNelVolo {
    StatoCondizione stato = StatoCondizione::possibile;   // perduta se una lo è, soddisfatta se lo sono tutte
    bool regge = false;                                   // «se finisce così»
    std::vector<CondizioneNelVolo> condizioni;            // prima quelle che ogni volo deve avere (valida, riuscita), poi quelle del catalogo
};
// `grado`: per un record, la soglia da battere (0 il bronzo). `finito`: a volo finito non c'è più niente di possibile
ObiettivoNelVolo nel_volo(const Obiettivo& o, const FattiSortita& fatti, bool finito, int grado = 0);

// --- quello che stampa `prizrak --obiettivi` ---

std::string avanzamento_a_parole(const Obiettivo& o, const StatoObiettivo& s);   // «3 su 5 voli», «12,4 su 45 min»
std::string stampa_obiettivi(const Catalogo& c, const Libretto& l, const std::string& titolo);

}  // namespace prizrak
