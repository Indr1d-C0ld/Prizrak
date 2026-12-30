#pragma once
// Il libretto del pilota (nodo 117; docs/17_progetto_obiettivi_e_statistiche.md §2.3): un file di testo per pilota in replay/libretti/, 001.txt, 002.txt e
// così via, una riga per ogni volo finito nel gioco in finestra. Solo aggiunte: una riga scritta non si tocca più, e non si butta a un cambio di versione del gioco. I totali non si salvano:
// sono funzioni pure delle righe.
//
//   PRIZRAK LIBRETTO 1                                   la versione è del formato, non del gioco
//   N|nome=Иван                                          il nome, che può arrivare o cambiare dopo: vale l'ultima; senza nessuna, il libretto è senza nome
//   S|chiave=…|versione=1.9.0|missione=…|…|nastro=….prz  un volo finito
//   V|chiave=…|esito=1|voto=5|tavolo_chiuso=1            il tavolo luminoso ha cambiato il giudizio: vale l'ultima per quella chiave
//   O|obiettivo=antenne_mute|grado=3|chiave=…|quando=…   dalla 1.10.0: un obiettivo preso, un grado per riga, col volo che l'ha dato (obiettivi.hpp). Non si toglie più
//
// Un genere di riga o un campo che questa versione non conosce si conserva e si ignora. Un campo assente non è zero. Nei valori «|», «\» e gli a capo
// si scrivono «\p», «\\», «\n» e «\r»: una riga si taglia sempre alle «|». Il file sta sul computer di chi gioca, e nessuno lo manda altrove.

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace prizrak {

inline constexpr int FORMATO_LIBRETTO = 1;

// --- il nome (docs/17 §2.3, «Un libretto per nome») ---
inline constexpr int NOME_MASSIMO = 24;   // caratteri, non byte
// Il nome come si scrive nel file: senza spazi in testa e in coda. Niente, col perché, se è vuoto, più lungo di NOME_MASSIMO, con «|», a capo o altri
// caratteri di controllo, o se non è UTF-8
std::optional<std::string> nome_valido(const std::string& nome, std::string* perche = nullptr);
// Lo stesso nome anche con altre maiuscole, accenti, greco e cirillico compresi. Una lettera accentata scritta in due pezzi (la lettera e poi il suo segno) resta
// diversa da quella in un pezzo solo: le tastiere scrivono la seconda
bool stesso_nome(const std::string& a, const std::string& b);

struct RigaLibretto {
    std::string genere;                                          // «S», «V», «N», «O»; altro: di una versione futura
    std::vector<std::pair<std::string, std::string>> campi;      // nell'ordine del file, coi valori già in chiaro
    const std::string* testo(const std::string& campo) const;    // nullptr: assente
    std::optional<double> numero(const std::string& campo) const;   // assente, o non è un numero: niente
    std::optional<int> intero(const std::string& campo) const;
    std::optional<bool> si_no(const std::string& campo) const;
    void metti(const std::string& campo, std::string valore);    // in fondo, o al posto di quello che c'è
    std::string in_testo() const;                                // la riga del file, senza l'a capo
    bool operator==(const RigaLibretto&) const = default;
};
// Un campo composto, per quello che si conta per nome (armi, radar): `nome:parte:parte;nome:parte`, e una parte è un numero o un elenco separato da virgole.
// Nel nome «%», «:», «;» e «,» si scrivono «%25», «%3A», «%3B» e «%2C». Una parte vuota non si sa: non è zero; quelle vuote in fondo non si scrivono, e una
// parte che questa versione non conosce si conserva. Per esempio `FAB-500 M-62:2:1:12,340;KAB-500L:1:0`
struct VoceLibretto {
    std::string nome;
    std::vector<std::vector<double>> parti;
    std::optional<double> numero(std::size_t parte) const;   // il primo della parte; vuota, o non c'è: niente
    bool operator==(const VoceLibretto&) const = default;
};
std::string in_voci(const std::vector<VoceLibretto>& voci);
std::vector<VoceLibretto> da_voci(const std::string& campo);   // una voce senza nome, o con una parte che non è un numero, si salta: le altre restano
// I numeri nel file: al più tre decimali, col punto, senza zeri in coda, uguali su ogni computer
std::string numero_libretto(double x);
std::optional<double> da_numero_libretto(const std::string& s);   // al contrario; niente se non è un numero

struct Libretto {
    enum class Stato {
        buono,
        nuovo,         // il file non c'è, è vuoto o ha solo un pezzo della prima riga: il primo volo lo comincia
        futuro,        // di un formato che questa versione non conosce: si legge quello che si capisce, non ci si scrive
        estraneo,      // non è un libretto: non si tocca
        illeggibile    // c'è, ma non si apre
    };
    Stato stato = Stato::nuovo;
    int formato = FORMATO_LIBRETTO;
    std::string nome;                   // dall'ultima riga N; vuoto: senza nome
    std::vector<RigaLibretto> righe;    // tutte quelle intere, nell'ordine del file, anche dei generi sconosciuti
    std::vector<std::string> avvisi;    // le righe saltate, e perché
    int saltate = 0;

    static Libretto da_testo(const std::string& testo);
    static Libretto leggi(const std::string& file);   // non lancia mai
    const RigaLibretto* sortita(const std::string& chiave) const;
    // Le sortite come valgono adesso: ogni riga S con sopra i campi delle sue V, nell'ordine del file. Una chiave ripetuta vale una volta
    std::vector<RigaLibretto> sortite() const;
};

enum class EsitoScrittura { scritta, gia_c_e, negata, fallita };   // negata: il file non è nostro (futuro, estraneo), o il volo da rettificare non c'è
// Aggiunge una riga S in fondo al file; se è nuovo scrive prima la testa. La stessa chiave non entra due volte. Una riga tronca lasciata da un guasto si chiude
// e si segna, senza toglierla. Non lancia: se non si può scrivere lo dice, col perché
EsitoScrittura aggiungi_sortita(const std::string& file, const RigaLibretto& riga, std::string* perche = nullptr);
// Aggiunge una riga V coi soli campi che cambiano rispetto a come quella sortita vale adesso; se non cambia niente non scrive
EsitoScrittura aggiungi_rettifica(const std::string& file, const RigaLibretto& riga, std::string* perche = nullptr);
// Aggiunge le righe O che non ci sono ancora, tutte in una scrittura: lo stesso grado dello stesso obiettivo non entra due volte
EsitoScrittura aggiungi_obiettivi(const std::string& file, const std::vector<RigaLibretto>& righe, std::string* perche = nullptr);

// --- i libretti di una cartella ---
// Il numero di un libretto è il nome del suo file: tre cifre, da 001 (oltre 999, quattro). Ogni altra cosa, anche «0001» o «../x», non lo è: dalla cartella non si esce
bool numero_valido(const std::string& numero);
std::string file_del_libretto(const std::string& cartella, const std::string& numero);
struct VoceCartella {
    std::string numero;
    Libretto libretto;
};
// I libretti della cartella in ordine di numero, anche di un formato futuro o illeggibili; un file che non è un libretto non c'è
std::vector<VoceCartella> libretti(const std::string& cartella);
// Quello in uso: `voluto` se c'è, se no il numero più basso; vuoto se non ce n'è nessuno
std::string libretto_in_uso(const std::string& cartella, const std::string& voluto);
std::string numero_libero(const std::string& cartella);   // dopo il più alto, anche di un file che non è un libretto
// Come sopra, in una cartella. La chiave è unica fra tutti i libretti: un volo appartiene a un pilota solo. `numero` vuoto: se ne comincia uno; alla fine dice
// dov'è la riga (con gia_c_e può essere in un altro). La rettifica va dove sta il suo volo
EsitoScrittura sortita_in_cartella(const std::string& cartella, std::string& numero, const RigaLibretto& riga, std::string* perche = nullptr);
EsitoScrittura rettifica_in_cartella(const std::string& cartella, const RigaLibretto& riga, std::string* perche = nullptr);
// Il nome di un libretto, la prima volta o al posto di quello che ha: una riga N in più, e i voli già scritti restano suoi. Negata se il nome non va o è già
// quello di un altro libretto. Il file può non esserci ancora
EsitoScrittura nomina_libretto(const std::string& cartella, const std::string& numero, const std::string& nome, std::string* perche = nullptr);
// `prizrak --pilota "NOME"`: il libretto con quel nome, se c'è; se no il nome a quello in uso, se non ne ha uno; se no un libretto nuovo
struct SceltaPilota {
    enum class Fatto { aperto, nominato, creato, non_valido, fallito };
    Fatto fatto = Fatto::fallito;
    std::string numero, nome, perche;   // il nome com'è scritto nel libretto
};
SceltaPilota scegli_pilota(const std::string& cartella, const std::string& in_uso, const std::string& nome);

// --- i totali (docs/17 §3.1, §3.2) ---

struct SommaVoli {
    int sortite = 0;
    double ore = 0.0, giorno = 0.0, notte = 0.0, oltre_confine = 0.0;   // ore
    int senza_luce = 0, senza_confine = 0;   // le sortite che non dicono la notte, o il confine: fuori da quelle ore, non zero
    std::array<int, 4> esiti{};              // [1] riuscite, [2] parziali, [3] fallite; [0] la riga non lo dice
    std::array<int, 6> voti{};               // [1]–[5]; [0] senza voto
    double voto_medio() const;               // 0 senza voti
    void aggiungi(const RigaLibretto& r);
};
struct TotaliMissione {
    std::string missione, genere;
    SommaVoli voli;
    int voto_migliore = 0, ultimo_voto = 0;
};
struct TotaliLibretto {
    SommaVoli tutti;       // senza i voli ripresi da un replay
    SommaVoli ripresi;     // a parte (docs/17 §2.4): il nastro ripreso comprende anche il pezzo rivisto
    std::map<std::string, SommaVoli> per_genere;   // missione, veloce, editor, esercizio, libero; senza i ripresi
    std::vector<TotaliMissione> per_missione;      // in ordine di prima volta; senza i ripresi
    int regole_cambiate = 0, interrotte = 0, aerei_persi = 0, rettificate = 0;
};
TotaliLibretto totali(const Libretto& l);
// Quello che stampa `prizrak --libretto`: testa, righe, totali
std::string stampa_libretto(const Libretto& l, const std::string& file);
// Lo stesso per quello in uso di una cartella, e poi gli altri: numero, nome, sortite e ore
std::string stampa_libretti(const std::string& cartella, const std::string& voluto);
std::string in_colonna(std::string s, std::size_t n);       // a sinistra in un campo largo n lettere (non byte: l'UTF-8 conta una volta), e uno spazio
std::string ore_e_minuti(double ore);                        // «1:34»
std::string quando_a_parole(const std::string* quando);     // «20261224_213000» diventa «24/12/2026 21:30»; assente o illeggibile, «—»

}  // namespace prizrak
