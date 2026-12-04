#pragma once
// Le prove (nodo 54; dossier 23 §4.7, §4.8, §8.1, §8.2; progetto docs/06_progetto_mondo_vivo.md §3.4). In volo non c'è un contatore d'allarme: chi vede qualcosa ha in mano qualcosa, e resta suo.
// Ogni fatto ha quattro valori separati: rilevato, correlato, attribuito, intenzione. Dopo la missione decide chi ha la prova, in giorni: può parlare, può tacere se mostrarla costa di più.
// Fuori dalla simulazione del volo: niente passa di qui all'impronta. Deterministico: le scelte vengono dal seme.

#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

enum class ParteProva : std::uint8_t { nato, patto, civili };

// La scala del dossier 23 §4.8: 1 rumore, 2 traccia, 3 traccia registrata, 4 radio o emissione, 5 testimoni terzi, 6 foto, 7 sagoma e frammenti, 8 rottami, 9 un uomo
struct Indizio {
    int grado = 1;
    ParteProva chi = ParteProva::nato;
    double t = 0.0;
    std::string chiave, testo;   // una chiave vale una volta sola. Il prefisso dice di che fonte è: due fonti diverse correlano
};

struct QuattroValori {
    double rilevato = 0.0, correlato = 0.0, attribuito = 0.0, intenzione = 0.0;   // da 0 a 1
};

enum class Negabilita : std::uint8_t { piena, dubbi, sospetto, attribuita, crisi };
const char* nome_negabilita(Negabilita n);

struct Conseguenza {
    double giorno = 1.0;   // quanti giorni dopo
    std::string chi, testo;
    // 0.96 (il fascicolo, T12): da che cosa nasce questa riga. La chiave della prova (la prima che la fa nascere: il fascicolo ne legge grado,
    // parte e ora), o un fatto del volo detto a parole. Vuoti: dal contesto (gli edifici colpiti, le ore dei caccia). Non cambia niente del giudizio
    std::string fonte_chiave, fonte;
};

struct ContestoProve {
    std::uint64_t seme = 1986;
    double tensione = 0.0;     // quella che c'era già
    int serie = 0;             // i punti sulla carta che ci sono già
    int civili = 0, protetti = 0;   // gli edifici colpiti, e i siti protetti
    double ore_caccia = 0.0;   // le ore volate per colpa tua: un incidente può capitare
};

struct EsitoProve {
    Negabilita negabilita = Negabilita::piena;
    QuattroValori nato, patto;
    std::vector<Conseguenza> dopo;   // in ordine di giorni
    double tensione = 0.0;           // quanta se ne aggiunge
    int serie = 0;                   // quanti punti sulla carta in più
    bool capro_espiatorio = false;
};

class RegistroProve {
public:
    bool aggiungi(int grado, ParteProva chi, double t, const std::string& chiave, const std::string& testo);   // falso se c'era già
    bool alza(const std::string& chiave, int grado, const std::string& testo);   // 0.80.1: la stessa prova, diventata più pesante; falso se non c'è o lo era già
    const std::vector<Indizio>& indizi() const { return indizi_; }
    bool ha(int grado, ParteProva chi) const;
    bool ha_chiave(const std::string& prefisso) const;
    // 0.95 (regola errore_095, T8): le tracce e i quadri di quella parte, fra t0 e t1, attribuiti a un volo civile fuori corridoio: per lei non
    // sono più indizi contro di noi (restano scritti, col grado del rumore)
    void attribuisci_al_civile(ParteProva chi, double t0, double t1);
    QuattroValori valori(ParteProva chi) const;      // nato: anche quel che hanno i civili, che prima o poi glielo dicono
    EsitoProve giudica(const ContestoProve& c) const;
    void svuota() { indizi_.clear(); }

private:
    std::vector<Indizio> indizi_;
};

// Da qui la crisi è precipitata: guerra aperta, ed è il fallimento di tutta la campagna. PROPOSTA DI GIOCO: tre raid con le prove in mano, uno dietro l'altro
inline constexpr double TENSIONE_GUERRA = 4.0;
const char* nome_tensione(double tensione);

// Il voto di una missione di pace: l'obiettivo non basta. La guerra aperta ha altre regole. PROPOSTA DI GIOCO
int penalita_prove(Negabilita n);

}  // namespace prizrak
