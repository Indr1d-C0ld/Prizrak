#pragma once
// L'addestramento (nodo 71; visione §10.6, dossier 05 §3.2 e §4, dossier 25 §E): un esercizio numerato, a fasi, come nel corso d'addestramento sovietico.
// Ogni fase ha un compito, una condizione che la chiude e le misure da tenere: per ciascuna lo scarto peggiore, e il voto dalle soglie del 5, del 4 e
// del 3. Oltre la terza soglia è 2. Il voto del volo viene dagli elementi (PROPOSTA DI GIOCO): un elemento da 2 fa 2 tutto il volo; se no la media:
// da 4,5 in su è 5, se nessun elemento è sotto il 4; da 3,5 è 4; se no 3. Un esercizio non finito, fuori dalla sua zona o con l'aereo perso è da 2.
// Il volo libero non ha fasi né voto.
// Deterministico: avanza col passo della missione e legge solo lo stato del volo. Non tocca la simulazione.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "guida_atterraggio.hpp"

namespace prizrak {

class VoloProva;
struct PuntoRotta;

struct MisuraEsercizio {
    // quota: sul mare; altezza: sul suolo; sulla_pista: sopra la pista della Sosna; velocita: indicata, km/h; inclinazione: assoluta, gradi; prua; vz: m/s;
    // asse: di lato dall'asse della pista, m; sentiero e course: gradi, fra il marker interno e i 12,5 km; contatto: m/s al contatto; soglia: metri dopo la soglia
    // al contatto, dal valore; tempo: secondi dal tempo previsto del punto (valore < 0) o dal valore.
    // Dal nodo 72. Secondi accumulati nella fase: traccia_awacs (in traccia di un E-3), in_traccia (di un radar della difesa o di un E-3), emissioni
    // (radioaltimetro, Doppler, Relyef, radar meteo), fuori_sau (il SAU non nel modo `valore`: 1 orizzonte, 2 quota, 3 circuito, 4 rotta, 5 suolo),
    // fuori_corridoio, configurazione (baie aperte o torretta fuori). Gradi: aspetto_awacs, l'angolo fra la prua e la linea verso l'E-3 più vicino,
    // da 0 (di fronte o di coda) a 90 (al traverso). Alla fine della fase: errore_nav (dell'inerziale, m), scarto_bomba (dall'ultimo impatto al punto
    // della fase, m). dbz: la pioggia del radar meteo dove si vola
    // Dal nodo 87 (i compiti delle missioni, regola compiti_087), rispetto al radar nominato dal tratto. distanza_radar: metri in pianta dal radar;
    // aspetto_radar: gradi fra la prua e la linea verso il radar, da 0 (il radar davanti) a 180 (in coda); ventre_radar: gradi d'inclinazione dalla
    // parte opposta al radar, cioè quanto ventre gli si mostra (negativi: gli si mostra il dorso). Secondi accumulati nel tratto: baie_chiuse (le
    // baie non del tutto aperte, per i tratti che le vogliono aperte), torretta_dentro (la torretta non fuori), iff_acceso (il Parol' che risponde:
    // la stazione vedrebbe la risposta e non l'eco)
    // Dalla 0.88 (correzione D68): i due contrari, perché ogni cosa detta nella `configurazione` d'un tratto si possa misurare. baie_aperte: i
    // secondi con le baie aperte o in moto, per i tratti che le vogliono chiuse con la torretta fuori; torretta_fuori: i secondi con la torretta
    // fuori, per i tratti che la vogliono dentro con le baie aperte. (`configurazione` conta già i secondi con le une o con l'altra fuori posto)
    // Dalla 0.90.1 (regola rifornimento_0901; docs/11 §7.2), rispetto a un altro aereo, la cisterna del rifornimento: cisterna_dietro, cisterna_lato
    // (a destra positivo), cisterna_sotto, metri del baricentro del Prizrak dall'origine della cisterna nei suoi assi. Alla fine della fase:
    // chiusura (m/s dell'ultimo tentativo della fase, lungo l'asse del cestello), tentativi (quanti nella fase), arretramento (m/s all'ultimo
    // distacco della fase), kg_ricevuti (dalla sonda nella fase). Secondi accumulati: fuori_verde (agganciati ma fuori dalle luci verdi), luci
    // (le luci di navigazione accese: per la notte). Senza la cisterna le misure non si prendono
    // Dalla 0.91 (regola rifornimento_091; docs/11 §7.3), alla fine della fase: carburante (kg a bordo; lo scarto è quanto manca al `valore`, la
    // riserva: sopra non conta), radio (le volte che il tasto ha emesso nella fase), contatti_sbagliati (cestello strappato, punta spezzata, urti
    // del cestello sul muso nella fase), kg_sortita (i kg dati dal cestello in tutta la sortita)
    enum class Cosa : std::uint8_t { quota, altezza, sulla_pista, velocita, inclinazione, prua, vz, asse, sentiero, course, contatto, soglia, tempo,
                                     traccia_awacs, in_traccia, emissioni, fuori_sau, fuori_corridoio, configurazione, aspetto_awacs, errore_nav, scarto_bomba, dbz,
                                     distanza_radar, aspetto_radar, ventre_radar, baie_chiuse, torretta_dentro, iff_acceso, baie_aperte, torretta_fuori,
                                     cisterna_dietro, cisterna_lato, cisterna_sotto, chiusura, tentativi, fuori_verde, arretramento, kg_ricevuti, luci,
                                     carburante, radio, contatti_sbagliati, kg_sortita };
    Cosa cosa = Cosa::quota;
    double valore = 0.0;
    std::array<double, 3> soglie{};   // gli scarti massimi per il 5, il 4 e il 3
    double dopo_s = 0.0;              // si comincia a misurare tanti secondi dopo l'inizio della fase
    static bool alla_fine(Cosa c) {
        return c == Cosa::contatto || c == Cosa::soglia || c == Cosa::tempo || c == Cosa::errore_nav || c == Cosa::scarto_bomba || c == Cosa::chiusura || c == Cosa::tentativi ||
               c == Cosa::arretramento || c == Cosa::kg_ricevuti || c == Cosa::carburante || c == Cosa::radio || c == Cosa::contatti_sbagliati || c == Cosa::kg_sortita;
    }
    static bool accumula(Cosa c) {   // secondi in cui la cosa è vera
        return (c >= Cosa::traccia_awacs && c <= Cosa::configurazione) || (c >= Cosa::baie_chiuse && c <= Cosa::torretta_fuori) || c == Cosa::fuori_verde || c == Cosa::luci;
    }
    static bool dei_compiti(Cosa c) { return c >= Cosa::distanza_radar && c <= Cosa::torretta_fuori; }   // dal nodo 87: valgono solo nei tratti dei [compiti]
    static bool della_cisterna(Cosa c) { return c >= Cosa::cisterna_dietro && c <= Cosa::kg_ricevuti; }   // 0.90.1: serve la cisterna d'un foglio col rifornimento
    static bool del_radar(Cosa c) { return c >= Cosa::distanza_radar && c <= Cosa::ventre_radar; }   // serve il radar del tratto
    static const char* nome(Cosa c);        // per la scheda
    static const char* nome_file(Cosa c);   // com'è nel file
    static const char* unita(Cosa c);
    static std::string con_unita(Cosa c, const std::string& numero);   // «42 m», «4,5°»
    static bool da_nome(const std::string& s, Cosa& c);
};

struct FaseEsercizio {
    // in_aria: sopra il valore in metri sul suolo; quota, sulla_pista: arrivato al valore (±30 m); virata: girato di tanti gradi (negativi a sinistra);
    // durata: secondi; punto: passato il punto della rotta; korobochka: al punto della virata 1–4 (dossier 25 §E2); finale_km: sull'asse, a tanti km
    // dalla soglia; contatto: le ruote toccano; fermo: fermo sulla pista. Dal nodo 72: fix (un FIX riuscito), ark (l'ARK sui `valore` kHz, con un faro
    // che risponde), sau (il SAU nel modo `valore`, come per fuori_sau), torretta (fuori), aggancio (un oggetto inseguito), identificato, impatto (una bomba)
    // Dal nodo 87: presenza (il compito «presenza»: tanti secondi, anche non di seguito, entro `raggio_m` dal punto della fase; con `torretta`,
    // tanti secondi con la torretta fuori che guarda entro `raggio_m` dal punto, da dovunque si sia); entro_radar e oltre_radar (arrivati a
    // meno, o a più, di `valore` metri in pianta dal radar del tratto: così un passaggio verso un radar si chiude a una distanza, da dovunque arrivi)
    // Dalla 0.90.1 (regola rifornimento_0901; docs/11 §7.2): attesa (tanti secondi di seguito scalati a destra della cisterna, 100 m dietro e 100 di
    // lato con 40 di tolleranza, 50 m sotto con 20), in_fila (tanti secondi di seguito dietro di lei, 100 m con 30 di tolleranza, sull'asse entro
    // 20 m, 50 m sotto con 15), contatto_cestello (un aggancio nella fase), distacco (staccati dopo un aggancio, con la testa della sonda ad
    // almeno `valore` metri dal cestello), travaso_kg (ricevuti nella fase almeno `valore` kg)
    enum class Fine : std::uint8_t { in_aria, quota, sulla_pista, virata, durata, punto, korobochka, finale_km, contatto, fermo,
                                     fix, ark, sau, torretta, aggancio, identificato, impatto, presenza, entro_radar, oltre_radar,
                                     attesa, in_fila, contatto_cestello, distacco, travaso_kg, segui };   // 0.96: segui (tanti secondi, anche non di seguito, col volo da seguire tenuto dall'IRST fra le distanze dichiarate)
    // I compiti delle missioni (nodo 87): un tratto è una fase con un genere. Il transito porta al tratto dopo e non conta
    enum class Genere : std::uint8_t { fase, transito, misura, presenza, segui };   // 0.96: segui, il compito «segui e riferisci» (T13)
    std::string nome, compito;   // breve, per la scheda; il compito per intero, nella striscia in volo
    Fine fine = Fine::durata;
    double valore = 0.0;
    std::string punto;
    std::string guasto;   // quel che l'istruttore fa all'inizio della fase: «motore_sinistro», «motore_destro», «doppler»
    std::vector<MisuraEsercizio> misure;
    // --- nodo 87: solo per i tratti dei compiti di una missione; in un esercizio restano di serie e non cambiano niente ---
    Genere genere = Genere::fase;
    std::string radar;            // il radar contro cui si vola il tratto: un pezzo del suo nome nel volo («Seebergen SNR-75»). Per le misure *_radar, la tabella e la stazione
    std::string configurazione;   // come si deve volare il tratto, in due parole, per la scheda e per la tabella («baia aperta»)
    double raggio_m = 0.0;        // presenza: entro tanto dal punto; 0: il raggio dei punti della missione
    bool torretta = false;        // presenza: conta la torretta tenuta sul punto, non l'aereo sopra il punto
    double entro_s = 0.0;         // il tratto scade tanti secondi dopo il suo inizio: si chiude non valido e si passa al seguente; 0: non scade
    bool conta() const { return genere == Genere::misura || genere == Genere::presenza || genere == Genere::segui; }
    static bool da_nome(const std::string& s, Fine& f);
    static const char* nome_fine(Fine f);
};

struct DatiEsercizio {
    std::string numero, classe;   // «1»; «3ª CLASSE»
    bool libero = false;          // il volo libero: niente fasi, niente voto
    double zona_x = 0.0, zona_y = 0.0, zona_raggio_m = 0.0;   // fuori da qui l'esercizio è da 2; 0: nessuna zona
    double zona_lat = 0.0, zona_lon = 0.0;
    std::vector<FaseEsercizio> fasi;
    bool attivo() const { return libero || !fasi.empty(); }
};

class Esercizio {
public:
    struct Elemento {
        MisuraEsercizio m;
        double peggio = -1.0;   // lo scarto peggiore; −1 se non misurato
        double letto = -1e9;    // 0.90.1: il valore letto a fine fase (chiusura, tentativi, arretramento, kg), per la scheda
        int voto = 0;           // 0 se non misurato
    };
    struct Risultato {
        double inizio = -1.0, fine = -1.0;
        std::vector<Elemento> elementi;
        bool scaduta = false;   // nodo 87: chiusa perché è passato il suo tempo (`entro_s`), non perché si è compiuta
        bool fatta() const { return fine >= 0.0; }
        // nodo 87: un tratto vale se si è chiuso da sé e ogni sua misura è stata presa e sta dentro la tolleranza (la terza soglia)
        bool valida() const;
        int voto() const;       // il più basso dei suoi elementi; 5 se non ne ha
    };

    Esercizio() = default;
    Esercizio(const DatiEsercizio& d, const std::vector<PuntoRotta>& rotta, double raggio_punto_m);

    bool attivo() const { return d_.attivo(); }
    bool libero() const { return d_.libero; }
    const DatiEsercizio& dati() const { return d_; }
    // un passo dopo quello del volo; t è il tempo della missione
    void passo(const VoloProva& v, double t);
    int fase() const { return fase_; }   // quella in corso; = numero delle fasi a esercizio finito
    bool compiuto() const { return d_.attivo() && !d_.libero && fase_ >= static_cast<int>(d_.fasi.size()); }
    bool fuori_zona() const { return fuori_zona_; }
    const std::vector<Risultato>& risultati() const { return ris_; }
    int voto(bool aereo_perso) const;    // 2–5; 0 nel volo libero
    std::string prendi_guasto() { std::string g; g.swap(guasto_); return g; }   // una volta: la scena lo fa al volo
    // per la striscia in volo: il compito della fase, e le misure com'erano all'ultimo passo
    std::string compito() const;
    std::vector<std::string> letture() const { return letture_; }
    // per la scheda del debriefing: una riga per fase, «3. Sottovento», e una con le misure, «quota 42 m · vel. 18 km/h»
    std::string riga_misure(int fase) const;
    // nodo 87: se il volo ha trovato il radar di quel tratto; e i secondi di presenza accumulati nel tratto in corso
    bool radar_trovato(int fase) const { return fase >= 0 && fase < static_cast<int>(rif_.size()) && rif_[static_cast<std::size_t>(fase)][2] > 0.5; }
    double presenza_s() const { return presenza_s_; }

private:
    double misura(const MisuraEsercizio& m, const VoloProva& v, double t, const FaseEsercizio& f, bool& valida) const;
    bool chiusa(const FaseEsercizio& f, const VoloProva& v, double t) const;

    DatiEsercizio d_;
    std::vector<std::array<double, 3>> punti_;   // per fase col suo punto della rotta: x, y, tempo previsto (−1 senza punto)
    double raggio_punto_m_ = 2000.0;
    GuidaAtterraggio korobochka_;
    bool pista_pronta_ = false;
    std::vector<Risultato> ris_;
    int fase_ = 0;
    double girato_ = 0.0, prua_prima_ = 0.0, quota_prima_ = 0.0, t_prima_ = -1.0;
    int fix_inizio_ = 0, impatti_inizio_ = 0;
    std::string guasto_;
    bool decollato_ = false, fuori_zona_ = false;
    std::vector<std::string> letture_;
    std::vector<std::array<double, 3>> rif_;     // nodo 87: per fase, il radar del tratto: x, y, e 1 se trovato
    double presenza_s_ = 0.0;
    // 0.90.1: i conti del cestello all'inizio della fase, e i secondi di seguito nella posizione chiesta
    int tentativi_inizio_ = 0, agganci_inizio_ = 0, distacchi_inizio_ = 0;
    int tasti_inizio_ = 0, sbagliati_inizio_ = 0;   // 0.91
    double kg_inizio_ = 0.0, posizione_s_ = 0.0;
};

}  // namespace prizrak
