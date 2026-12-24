#pragma once
// La catena d'aggancio comune (nodo 76, regola aggancio_076; docs/08_progetto_puntamento_e_cannone.md §3, §5, §7). Un solo gesto per tutti i
// sensori: marca sul bersaglio, AGGANCIO, distanza dalla sorgente migliore, ПР quando si può. Una traccia ha una sorgente, un errore e un'età;
// la lista dei bersagli non è una traccia, serve solo ad asservire un sensore. C'è un solo bersaglio designato per volta, e i passaggi si fanno
// solo fra sensori dello stesso genere («coerente»). Nel nodo 76 i sensori veri sono la torretta e la lista: IRST, casco, radar, localizzatore
// e cercatori arrivano coi nodi 77–81, e qui hanno già il loro posto nella tabella dei passaggi.
// La torretta entra nella catena senza cambiare comportamento: la sua traccia si legge dal suo stato (LetturaTorretta), non lo comanda.
// Il vento che il calcolatore di bordo conosce (VentoMisurato): quello che misurano Doppler e inerziale, col loro errore, non quello vero.
// Qui niente disegno e niente stato del volo: VoloProva tiene gli oggetti e li fa avanzare a passo fisso, il nastro li rifà uguali.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "nucleo/brandeggio.hpp"

namespace prizrak {

enum class Sorgente : std::uint8_t { torretta, irst, casco, radar, localizzatore, lista, cercatore, hud };
enum class Genere : std::uint8_t { terra, aria, emettitore };
enum class StatoTraccia : std::uint8_t { cerca, insegue, agganciato, memoria, perso };
enum class Distanza : std::uint8_t { misurata, stimata, assente };
const char* nome_sorgente(Sorgente s);
const char* nome_stato(StatoTraccia s);   // CERCA, INSEGUE, AGGANCIATO, MEMORIA, PERSO

// Una traccia: lo stesso tipo per tutti i sensori (08 §3.2). È stato derivato: si rifà dal sensore a ogni passo
struct Traccia {
    Sorgente sorgente = Sorgente::torretta;
    Genere genere = Genere::terra;
    StatoTraccia stato = StatoTraccia::perso;
    double x = 0.0, y = 0.0, z = 0.0, vx = 0.0, vy = 0.0;   // stimati
    double errore_m = 0.0;
    Distanza distanza = Distanza::assente;
    double qualita = 0.0;   // 0–1
    double eta_s = 0.0;     // dall'ultima misura
    bool oggetto = false;   // il sensore vede davvero un oggetto (mai mostrato al pilota)
};

// Quel che la torretta sa di sé (VoloProva::lettura_torretta): la catena lo legge e basta
struct LetturaTorretta {
    bool fuori = false, guasta = false;
    bool punto = false;          // stabilizzata su un punto: AREA o PUNTO, o in memoria
    bool su_oggetto = false;     // inseguimento PUNTO su un oggetto vero
    bool asservita = false;      // guarda dove dice la lista, senza aggancio
    bool laser = false;          // c'è la macchia: la distanza è misurata
    double memoria_s = 0.0;      // vista persa da tanto (si perde a MEMORIA_TORRETTA_S)
    double x = 0.0, y = 0.0, z = 0.0, vx = 0.0, vy = 0.0;
    double errore_m = 0.0;       // della lista, se asservita
};
inline constexpr double MEMORIA_TORRETTA_S = 8.0;   // VoloProva::aggiorna_inseguimento: 8 s di memoria, poi torna ASSERV.
Traccia traccia_torretta(const LetturaTorretta& l);

// Il passaggio fra due sensori (08 §3.5): possibile solo fra sensori dello stesso genere e presenti, col suo tempo (STIMA)
struct PassaggioSensori {
    bool possibile = false;
    double tempo_s = 0.0;
    std::string motivo;   // se non si può: perché, come lo dice l'Ekran
};
bool sensore_presente(Sorgente s, bool sensori_078 = false, bool radar_080 = false);   // nel nodo 76: torretta, lista e HUD; col nodo 78 (regola sensori_078) anche IRST e casco
bool genere_di(Sorgente s, Genere g);   // il sensore lavora su quel genere?
// col nodo 80 (regola radar_080) anche il radar: IRST → radar 0,5 s, radar → IRST e casco → radar 0,75 s. Verso terra il radar non passa mai
PassaggioSensori passaggio(Sorgente da, Sorgente a, Genere g, bool sensori_078 = false, bool radar_080 = false);

// Il bersaglio designato (la «метка цели»): uno solo; ogni arma prende da qui
struct Designato {
    bool valido = false;
    Sorgente da = Sorgente::lista;
    Genere genere = Genere::terra;
    double x = 0.0, y = 0.0, z = 0.0;
    double errore_m = 0.0;
    int voce = -1;   // della lista, se viene da lì
};

// Il cursore di designazione dell'HUD (08 §5.1): un quadrato aperto, mosso dal comando di brandeggio quando la vista è il cockpit frontale in
// ATT-ZEM. Angoli in gradi dall'asse dell'aereo: azimut a destra, elevazione in su. Il campo e la velocità sono PROPOSTA DI GIOCO
struct CursoreHud {
    static constexpr double AZ_MAX = 12.0, EL_MIN = -18.0, EL_MAX = 6.0;   // dentro il campo dell'HUD, ±12° e −18…+6° (PROPOSTA)
    // il vetro dell'HUD finisce 12,4° sotto l'asse (misura sulla cabina): dalla 0.77.1 il cursore si ferma a −11,5°, col suo quadrato tutto dentro,
    // dove il nodo 77 mette i rombi del ПРГ (PROPOSTA DI GIOCO). Fino a −18° scendeva sotto il vetro e non si vedeva più (regola correzioni_0771)
    static constexpr double EL_MIN_VETRO = -11.5;
    static constexpr double GRADI_PER_CAMPO = 10.0;                           // un campo del brandeggio sono 10° dell'HUD (PROPOSTA)
    static constexpr double AZ_RIPOSO = 0.0, EL_RIPOSO = -5.0;
    double az = AZ_RIPOSO, el = EL_RIPOSO;
    void muovi(const ComandoBrandeggio& c, double dt, double el_min = EL_MIN_VETRO);
    void centra() { az = AZ_RIPOSO, el = EL_RIPOSO; }
};

// Il comando di brandeggio dai tasti, dal cappello o dalla levetta, non dal mouse: in ATT-ZEM va al cursore. Il mouse resta sull'immagine della torretta
bool da_tasti_brandeggio(const IngressoBrandeggio& b);

// Una voce vista dal cursore: dove la mette l'HUD (gradi dall'asse) e quanto è lontana
struct VoceHud {
    int voce = -1;
    double az = 0.0, el = 0.0, distanza_m = 0.0;
    Genere genere = Genere::terra;
};
inline constexpr double SOTTO_CURSORE_DEG = 2.0;   // il rombo è «sotto il cursore» entro 2° (PROPOSTA DI GIOCO)
// La più vicina al cursore entro la soglia; a pari distanza angolare la più vicina all'aereo; −1 nessuna
int voce_sotto_cursore(const std::vector<VoceHud>& voci, const CursoreHud& c, double soglia_deg = SOTTO_CURSORE_DEG);

// Il vento del calcolatore di bordo (decisione dell'utente dell'8/11/2026): Doppler e inerziale misurano la velocità al suolo, l'anemometro
// quella nell'aria, e la differenza è il vento all'altezza dell'aereo. Con l'errore di questi apparati, fissato per sortita dal seme, e senza
// sapere come cambia sotto: il calcolatore lo tiene uguale fino al suolo. Senza Doppler non lo sa (zero). Valori STIMA, al livello del 07 §2
struct ErroriVento {
    double doppler = 0.003;      // errore della velocità al suolo del Doppler, frazione (STIMA [B]: 0,2–0,5% dei Doppler dell'epoca)
    double deriva_deg = 0.15;    // dell'angolo di deriva del Doppler (STIMA [B])
    double anemometro = 0.005;   // della velocità vera dall'anemometro tarato (STIMA)
    double prua_deg = 0.1;       // della prua dall'inerziale allineata (STIMA); a stima, dalla bussola, PRUA_A_STIMA_DEG
    double tau_s = 10.0;         // il calcolatore liscia la misura (STIMA)
};
inline constexpr double PRUA_A_STIMA_DEG = 1.0;   // senza inerziale, la prua della bussola (STIMA)
class VentoMisurato {
public:
    // i coefficienti d'errore di questa sortita, fra −1 e 1, dal seme
    void semina(std::uint64_t seme);
    void azzera() { e_ = n_ = 0.0, pronto_ = false; }
    // Una misura (una volta al secondo): il vento vero all'aereo, la velocità nell'aria in pianta (est, nord), che cosa funziona
    void misura(const std::array<double, 2>& vento_vero, const std::array<double, 2>& aria, bool doppler, bool inerziale, double dt);
    std::array<double, 2> vento() const { return {e_, n_}; }
    bool noto() const { return pronto_; }
    const ErroriVento& errori() const { return err_; }
    std::array<double, 4> coefficienti() const { return k_; }

private:
    ErroriVento err_;
    std::array<double, 4> k_{};   // doppler, deriva, anemometro, prua
    double e_ = 0.0, n_ = 0.0;
    bool pronto_ = false;
};

// ПР (пуск разрешён) e ОТВ (отворот) delle bombe non guidate (08 §5.1): la quota di sicurezza dalle schegge della propria bomba, da quanto
// esplosivo ha. STIMA tarata sui 570 m [M] della FAB-500 M-62 (dossier 29 §6.3): 110 m per la radice cubica dei kg di TNT
double quota_sicurezza_m(double tnt_kg);
// ПР della bomba libera: la caduta prevista passa sul designato lungo la rotta entro 15 m, e di lato non è oltre 30 m (PROPOSTA DI GIOCO: il
// pilota tiene la marca sulla linea, il calcolatore dà il momento)
inline constexpr double CONSENSO_LIBERA_M = 15.0, CONSENSO_LATERALE_M = 30.0;

// La voce di bordo (08 §5.6, dossier 02 §5.5): coda di priorità, al più 16 messaggi, ognuno ripetuto non prima del suo intervallo
enum class Frase : std::uint8_t { lancio_consentito, aggancio_perso, cannone_pausa, cannone_caldo, sportello_bloccato, acqua_finita, munizioni_quarto, radar_emette, lancio_visto, N };
const char* testo_frase(Frase f);
class VoceBordo {
public:
    static constexpr int MASSIMO = 16;
    static constexpr double DURATA_S = 1.6, PAUSA_S = 0.4, RIPETI_S = 6.0;   // PROPOSTA DI GIOCO
    void azzera() { coda_.clear(), ultima_.fill(-1e9), adesso_ = -1, fino_ = 0.0, dette_ = 0; }
    void chiedi(Frase f, double t);       // in coda, se non è già detta da poco
    void passo(double t);                 // la prossima, quando la frase di adesso è finita
    int adesso() const { return adesso_; }   // −1 nessuna
    double fino() const { return fino_; }
    std::uint64_t detta() const { return dette_; }   // quante, per le prove e per l'audio
    int in_coda() const { return static_cast<int>(coda_.size()); }

private:
    std::vector<Frase> coda_;
    std::array<double, static_cast<std::size_t>(Frase::N)> ultima_ = [] {
        std::array<double, static_cast<std::size_t>(Frase::N)> a{};
        a.fill(-1e9);
        return a;
    }();
    int adesso_ = -1;
    double fino_ = 0.0;
    std::uint64_t dette_ = 0;
};

}  // namespace prizrak
