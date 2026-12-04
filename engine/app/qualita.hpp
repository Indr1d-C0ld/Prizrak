#pragma once
// La qualità dell'avversario (nodo 92, regola qualita_092; docs/10_progetto_missioni_traffico_conflitto.md §3.7, decisioni U5 e U6).
// Il gradino dice che cosa fanno gli altri; la qualità dice quanto bene. Quattro livelli coi nomi nostri: in addestramento, di linea, esperto,
// scelto. Per la NATO la sceglie il giocatore (la riga AVVERSARIO della scheda degli ordini); per il Patto la dà lo scenario (il foglio della
// missione, [conflitto] qualita_patto: oggi di linea per tutti, e la notte d'esercitazione resta quella che il motore già fa).
//
// La regola dei limiti reali: la qualità sceglie in che parte di una forbice GIÀ DICHIARATA cade un valore, e non la allarga. Non tocca
// portate, firme, linea di vista, cinematica e guida delle armi, numero e posto dei reparti, regole d'ingaggio, e non inventa una forbice
// dove oggi c'è un valore solo. Come si fa: ogni forbice del motore è un minimo e un massimo con una posizione u fra 0 e 1, che viene da un
// hash del seme (una funzione pura di seme, chiave e contatore: nessuna sequenza da far avanzare). La qualità trasforma quella u e basta:
// nessuna estrazione in più, nessuna in meno, nessun ordine diverso. «Di linea» restituisce u così com'è, e quindi è il motore di prima bit
// per bit, qualunque cosa dica il file dei dati (che per «di linea» deve comunque dire [0, 1]).
//
// I fattori (data/scenari/qualita.toml) sono PROPOSTA DI GIOCO; le forbici su cui agiscono sono le STIME già dichiarate nei loro file.

#include <array>
#include <cstdint>
#include <string>

namespace prizrak {

enum class Qualita : std::uint8_t { in_addestramento, di_linea, esperto, scelto };
inline constexpr int N_QUALITA = 4;

const char* nome_qualita(Qualita q);     // «in addestramento»: per lo schermo e i fogli
const char* chiave_qualita(Qualita q);   // «in_addestramento»: nei file delle missioni, nel codice della partita veloce e sul nastro
bool qualita_da_chiave(const std::string& chiave, Qualita& q);
char lettera_qualita(Qualita q);         // A, L, E, S: la lettera del codice della partita veloce
bool qualita_da_lettera(char c, Qualita& q);

// Dove cade, dentro una forbice dichiarata, un valore la cui posizione è u (0 il minimo, cioè il più rapido o il più attento; 1 il massimo).
// `di_linea` vero: u così com'è
struct ForbiceQualita {
    double da = 0.0, a = 1.0;
    bool di_linea = true;
    double sposta(double u) const { return di_linea ? u : da + (a - da) * u; }
};

// Le forbici di una parte (la NATO o il Patto) in un volo
struct QualitaParte {
    Qualita livello = Qualita::di_linea;
    ForbiceQualita ritardi;      // i ritardi delle catene: traccia, identificazione, ordine, allarme alle squadre, reazione dei pezzi
    ForbiceQualita attenzione;   // l'attenzione di chi guarda uno schermo: dove sta fra il settore scarico e quello carico
};

// Il campo «conflitto» dell'intestazione del nastro (PRZRPLY9, nodo 85: una chiave di al più 64 byte). Dalla 0.92 dopo la chiave del gradino
// può venire «;avversario=<chiave>», solo se la qualità della NATO non è di linea: un nastro senza vale di linea, e il formato non cambia.
// Il Patto non ci va: la sua qualità la dà il foglio, che il nastro già porta (per nome, o per testo se è dell'editor)
std::string campo_conflitto(const std::string& chiave_gradino, Qualita avversario);
// Separa il campo: la chiave del gradino (vuota se non c'è) e la qualità (di linea se non c'è). Falso se c'è una qualità che non si capisce
bool leggi_campo_conflitto(const std::string& campo, std::string& chiave_gradino, Qualita& avversario);

// Il coefficiente scritto all'italiana, senza zeri inutili: «1», «0,8», «1,25»
std::string testo_coefficiente(double c);

// data/scenari/qualita.toml
struct DatiQualita {
    std::array<std::array<double, 2>, N_QUALITA> ritardi{{{2.0 / 3.0, 1.0}, {0.0, 1.0}, {0.0, 0.5}, {0.0, 1.0 / 3.0}}};
    std::array<std::array<double, 2>, N_QUALITA> attenzione{{{2.0 / 3.0, 1.0}, {0.0, 1.0}, {0.0, 0.5}, {0.0, 1.0 / 3.0}}};
    std::array<double, N_QUALITA> coefficiente{0.8, 1.0, 1.25, 1.5};   // il coefficiente della sortita (U6), con le regole di volo di serie
    static DatiQualita carica(const std::string& percorso);           // lancia std::runtime_error; i valori di serie se il file non c'è
    QualitaParte parte(Qualita q) const;
    double coefficiente_di(Qualita q) const { return coefficiente[static_cast<std::size_t>(q)]; }
};

}  // namespace prizrak
