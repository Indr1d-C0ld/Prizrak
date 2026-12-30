#pragma once
// I conti del quaderno (nodo 120; docs/17_progetto_obiettivi_e_statistiche.md §3): funzioni pure delle righe dei libretti, accanto a `totali()` di libretto.hpp.
// Niente file, niente orologio, niente della simulazione, niente disegno.
//
// Ogni numero che il quaderno mostra è un `Numero`: porta con sé le sortite da cui viene, col contributo di ciascuna, e quante sortite non dicono il campo.
// Così il numero sulla pagina e l'elenco che apre non possono divergere: sono la stessa cosa. Un campo assente non è zero: sta in `mancano`.

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "fatti_sortita.hpp"
#include "libretto.hpp"

namespace prizrak {

struct StatoTeatro;

// --- le sortite di uno o più libretti ---

struct SortitaArchivio {
    int pilota = 0;         // indice in Archivio::piloti
    int posto = 0;          // il suo numero nel libretto, da 1, nell'ordine del file
    RigaLibretto riga;      // com'è adesso, con le rettifiche sopra
    FattiSortita f;
    bool rettificata = false;   // c'è una riga V: il tavolo ha cambiato il giudizio
    bool aperta = false;        // il giudizio può ancora cambiare: la sua riga si vede, ma non entra in nessun conto
    std::vector<std::pair<std::string, int>> obiettivi;   // quelli che ha dato: identificativo e grado
    bool ripresa() const { return f.ripreso.value_or(false); }
    bool regole_cambiate() const { return !f.regole_std.value_or(true); }
};
struct PilotaArchivio {
    std::string numero, nome;   // il numero del libretto; il nome vuoto: senza nome
    Libretto::Stato stato = Libretto::Stato::nuovo;
    int saltate = 0;            // righe che non si sono potute leggere
    std::vector<int> sortite;   // tutte, anche le riprese e quella aperta; indici in Archivio::sortite
};
struct Archivio {
    std::vector<PilotaArchivio> piloti;
    std::vector<SortitaArchivio> sortite;   // libretto per libretto, nell'ordine dei file. Una chiave vale una volta fra tutti
};
Archivio archivio(const std::vector<VoceCartella>& libretti, const std::string& aperta = {});

// Quali voli entrano nei conti. I voli ripresi da un replay non ci entrano mai, come in `totali()`: hanno i loro due numeri a parte
enum class FiltroSortite { tutte, guerra_fredda, crisi, guerra_limitata, guerra_convenzionale, addestramento, regole_cambiate };
inline constexpr int N_FILTRI_SORTITE = 7;
const char* nome_filtro(FiltroSortite f);   // «TUTTE LE SORTITE»
bool passa(const SortitaArchivio& s, FiltroSortite f);
std::vector<int> scelte(const Archivio& a, FiltroSortite f, int pilota = -1);   // −1: di tutti i libretti

// --- un numero ---

enum class Unita { conto, ore, tempo, metri, km, kmh, ms, mach, g, kg, voto, esito, negabilita };
std::string in_unita(double v, Unita u);   // «1:34», «12,4 KM», «RIUSCITA»

struct Contributo {
    int sortita = 0;   // indice in Archivio::sortite
    double valore = 0.0;
    bool operator==(const Contributo&) const = default;
};
struct Numero {
    // conta: quante sortite; somma, massimo, minimo, media, mediana dei contributi. `minimo` è il migliore dove basso è meglio (scarti, esito)
    enum class Modo { conta, somma, massimo, minimo, media, mediana };
    std::string nome;                 // sul foglio, in maiuscolo
    std::string campi;                // da quali campi della riga viene
    Modo modo = Modo::somma;
    Unita unita = Unita::conto;
    std::vector<Contributo> voci;     // nell'ordine delle sortite. Per `conta` solo quelle che contano; per gli altri anche gli zeri
    int guardate = 0;                 // quante sortite dicono il campo
    int mancano = 0;                  // quante non lo dicono: non sono zeri
    int fuori = 0;                    // quante lo dicono, ma qui non c'entrano: `perche_fuori`, da leggere dopo «N FUORI DAL CONTO: »
    std::string perche_fuori;
    std::optional<double> valore() const;   // niente se nessuna sortita lo dice
    std::string testo() const;              // «—» se non c'è
    std::vector<Contributo> elenco() const; // quello che si apre: senza gli zeri di una somma; per un massimo o un minimo dal migliore in giù
    int sortite() const;                    // quante sortite diverse in elenco()
};

// --- i fogli ---

struct GruppoNumeri {
    std::string titolo;
    std::vector<Numero> numeri;
};
// LIBRETTO: le ore per condizione, con una colonna per genere di volo (missioni, esercizi, volo libero, tutto), e i conti
struct RigaOre {
    std::string nome;
    std::array<Numero, 4> colonne;   // MISSIONI (con la partita veloce e l'editor), ESERCIZI, VOLO LIBERO, TOTALE
};
std::vector<RigaOre> ore_del_libretto(const Archivio& a, const std::vector<int>& s);
std::vector<Numero> conti_del_libretto(const Archivio& a, const std::vector<int>& s);
std::vector<Numero> voli_ripresi(const Archivio& a, int pilota);   // quanti e quante ore, a parte

// STATISTICHE, foglio 1
std::vector<GruppoNumeri> volo_e_mezzo(const Archivio& a, const std::vector<int>& s);
// Le macchine vengono dallo stato del teatro, che è uno solo per tutti i piloti di questo computer; le ore di ognuna dalle sortite di questi libretti
struct RigaMacchina {
    int numero = 0;
    bool persa = false, pronta = false;
    double pronta_fra_h = 0.0, fatica = 0.0, sigma = 1.0;
    Numero sortite, ore;
};
std::vector<RigaMacchina> macchine_del_reparto(const Archivio& a, const std::vector<int>& s, const StatoTeatro& t);
// foglio 2
struct RigaMissione {
    std::string missione, genere;   // il nome del file, e il genere
    Numero voli, esito, voto, negabilita, ore;
    std::vector<int> sortite;       // in ordine di volo
};
std::vector<RigaMissione> missioni_volate(const Archivio& a, const std::vector<int>& s);
// foglio 3
struct RigaArma {
    std::string arma;
    Numero sganciate, a_segno, mediano, migliore;
};
std::vector<RigaArma> armi_usate(const Archivio& a, const std::vector<int>& s);
std::vector<GruppoNumeri> cannone_e_contromisure(const Archivio& a, const std::vector<int>& s);
std::vector<Numero> in_fondo_alla_pagina(const Archivio& a, const std::vector<int>& s);   // civili, siti protetti; vittorie aeree e mezzi col cannone
struct RigaRadar {
    std::string tipo;
    Numero traccia, vicino;
};
std::vector<RigaRadar> radar_incontrati(const Archivio& a, const std::vector<int>& s);   // da quello che ci ha tenuti di più
struct RigaFuoco {
    std::string arma;
    Numero volte, a_segno;
};
std::vector<RigaFuoco> chi_ha_sparato(const Archivio& a, const std::vector<int>& s);
std::vector<Numero> negabilita_dei_voli(const Archivio& a, const std::vector<int>& s);   // cinque, da piena a crisi
std::vector<Numero> quanto_ci_hanno_visti(const Archivio& a, const std::vector<int>& s); // cinque, da «no» a «fotografati»
// foglio 4, con più di un libretto
struct RigaPilota {
    int pilota = 0;
    std::vector<Numero> numeri;   // gli stessi per tutti
};
std::vector<RigaPilota> confronto_dei_piloti(const Archivio& a, FiltroSortite f);

// --- la scheda di una sortita ---

// Come si legge ogni campo della riga: uno per ogni campo di `per_ogni_campo`, nessuno escluso
struct CampoScheda {
    const char* campo;
    const char* gruppo;
    const char* etichetta;
    enum class Come { testo, si_no, parola, data, numero, missione, armi, radar, fuoco, parte } come = Come::numero;
    Unita unita = Unita::conto;
};
const std::vector<CampoScheda>& campi_della_scheda();
const CampoScheda* campo_della_scheda(const std::string& campo);
// Il valore in chiaro; vuoto se la riga non lo dice. Un campo composto può dare più righe, una per voce
std::vector<std::string> valore_in_chiaro(const CampoScheda& c, const RigaLibretto& r);
std::string parola_in_chiaro(const std::string& campo, const std::string& parola);   // «guerra_fredda» → «GUERRA FREDDA»
std::string esito_in_chiaro(int esito);   // «RIUSCITA»
struct VoceScheda {
    std::string etichetta, valore;   // `valore` vuoto: la riga non lo dice
    std::string campo;
};
struct GruppoScheda {
    std::string titolo;
    std::vector<VoceScheda> voci;
    bool vuoto() const;
};
std::vector<GruppoScheda> scheda_della_sortita(const SortitaArchivio& s, int* sconosciuti = nullptr);   // sconosciuti: i campi di una versione futura

}  // namespace prizrak
