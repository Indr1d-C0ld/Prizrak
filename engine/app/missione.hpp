#pragma once
// Una missione (nodo 6): i dati di data/missioni/<nome>.toml (partenza, punti di rotta coi tempi previsti, obiettivi
// per ruolo su un sito della difesa, finestra, testo dell'ordine) e il suo svolgimento: punti passati, esposizione a
// ogni radar, cronologia degli eventi, fine (rientro, abbattimento, schianto o interruzione), esito e voto per il
// debriefing. Deterministica: avanza col passo della scena di volo e legge solo il suo stato.

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "esercizio.hpp"
#include "giudizio.hpp"
#include "nato.hpp"
#include "prove.hpp"
#include "ricognizione.hpp"

namespace prizrak {

class Terreno;
class VoloProva;

struct PuntoRotta {
    std::string nome;
    double lat = 0, lon = 0, x = 0, y = 0;   // geografiche e piano locale
    double tempo_s = 0;                      // tempo previsto dalla partenza
};

// I compiti senza bombe di una missione (nodo 87, regola compiti_087; docs/10 §5.1 e §5.3; PROPOSTA DI GIOCO): la sezione [compiti] del foglio.
// Un compito è una serie di tratti, e un tratto è una fase d'esercizio del nodo 71 (ciò che la chiude, le misure da tenere, le soglie) con un
// genere: «misura» (quota, distanza e aspetto rispetto a un radar), «presenza» (stare su un punto, o tenervi la torretta, per un tempo),
// «transito» (porta al tratto dopo e non conta). Un tratto vale se si chiude da sé con ogni misura dentro la tolleranza. L'esito della missione
// sono i tratti validi su quelli chiesti, al posto dei bersagli distrutti: tutti e nella finestra, riuscita; qualcuno, parziale; nessuno, fallita
struct DatiCompiti {
    std::vector<FaseEsercizio> tratti;
    std::string stazione;              // chi dice al pilota per radio, dopo ogni tratto di misura, se il radar del tratto l'ha visto. Vuoto: nessuno parla, lo dice solo il debriefing
    // ciò che fa fallire la missione comunque siano andati i tratti: [compiti] fallisce = ["sconfinamento", "caccia", "foto"]
    bool senza_sconfinare = false;     // passare a ovest del confine interno
    bool senza_caccia = false;         // i caccia dell'altra parte in aria per una traccia del Prizrak
    bool senza_foto = false;           // una foto dell'aereo in mano agli altri
    double corridoio_m = 0.0;          // [compiti] corridoio_km: quanto è largo per parte il piano della sortita attorno alla rotta (il poligono); 0: i 15 km di sempre
    // --- 0.89 (regola firma_089; docs/10 §5.1 P12 e P18, §5.3) ---
    // La sortita fuori dal piano per ordine (P12): fra il punto d'`ingresso` e quello d'`uscita` della rotta (passando a 10 km dall'`obiettivo`)
    // corridoio, finestra, zona della base e vie sicure non proteggono, ed è voluto. Il piano della sortita resta per l'andata e il ritorno
    bool fuori_piano = false;
    std::string ingresso, obiettivo, uscita;
    double fuori_piano_raggio_m = 5000.0;
    // Il giudizio a tre esiti della prova della difesa (P12, regola «Prova della difesa»): mai tracciato, tracciato ma mai identificato, arreso;
    // fallisce chi si fa sparare addosso o vedere da vicino da chi non doveva sapere
    bool prova_difesa = false;
    // Il compito «non essere visto» ([[compiti.non_visto]]): da chi (per nome, o per genere: «civile», «elicotteri», «caccia», «reparto», «base»)
    // e quando (da `dal_s` ad `al_s` secondi dalla partenza, −1: fino alla fine; o per tutto l'evento dell'aereo smarrito). Visto, la missione fallisce
    struct NonVisto {
        std::string nome;
        std::vector<std::string> da;
        double dal_s = 0.0, al_s = -1.0;
        bool evento = false;
    };
    std::vector<NonVisto> non_visto;
    // L'evento che il foglio impone (P18): «aereo_smarrito», che passa il confine tanti secondi dopo la partenza, dal passaggio numero `evento_ingresso`
    std::string evento;
    double evento_dopo_s = 300.0;
    int evento_ingresso = 0;
    // 0.96 (regola fascicolo_096; docs/10 §4.6 T11 e T13): i voli che il foglio dichiara, inventati e detti tali. «incidente»: cade da solo
    // `evento_dopo_s` secondi dopo la partenza, se il foglio impone l'evento «incidente» (T11); «scorta»: il volo da seguire senza mai entrare
    // nella sua cella (T13). `dopo_s`: quando è al primo punto, dalla partenza; `via`: lat, lon; `atterra`: la base (militari.toml) dove scende
    struct VoloDelFoglio {
        std::string nominativo, tipo = "AN26", ruolo, atterra;
        bool patto = true;
        double dopo_s = 0.0, quota_m = 3000.0;
        std::vector<std::array<double, 2>> via;
    };
    std::vector<VoloDelFoglio> voli;
    const VoloDelFoglio* volo(const std::string& ruolo) const {
        for (const VoloDelFoglio& v : voli)
            if (v.ruolo == ruolo) return &v;
        return nullptr;
    }
    bool attivo() const { return !tratti.empty() || !non_visto.empty(); }
    int chiesti() const {
        int n = 0;
        for (const auto& f : tratti) n += f.conta();
        return n;
    }
};

// Una riga della tabella delle distanze di scoperta (nodo 87): un tratto e un radar. Viene dalle battute che i radar del volo tengono già
// (Radar::storia) e, per i radar di tiro, dalla traccia che tengono o no: la missione le legge soltanto, il volo non ne sa niente.
// Le distanze sono quelle del modello, oblique, in metri: nessun ritocco
struct RigaDistanze {
    int tratto = 0;                    // l'indice del tratto nei compiti
    std::string radar, tipo;           // il nome nel volo («FRA-513 Seebergen SNR-75») e il tipo («SNR-75»)
    bool est = false, inseguimento = false;
    int passaggi = 0, battute = 0;     // passaggi del fascio nel tratto, e quanti con l'eco uscita (per un radar di tiro: passi, e passi con la traccia)
    double tenuto_s = 0.0;             // un radar di tiro: per quanto ha tenuto
    double prima_m = -1.0, ultima_m = -1.0, massima_m = -1.0;   // la prima e l'ultima volta che ha visto, e la più lontana; −1: mai
    double traccia_m = -1.0;           // dove ha aperto (o aveva già) la traccia; −1: mai
    double t_prima = -1.0;
    bool dall_inizio = false, fino_alla_fine = false;   // ha visto dal primo passaggio del tratto; fino all'ultimo
    // com'era l'aereo alla prima battuta
    bool baia_aperta = false, torretta_fuori = false, iff = false;
    double aspetto = 0.0, ventre = 0.0;   // gradi fra la prua e il radar (0 davanti, 180 in coda); gradi d'inclinazione che gli mostrano il ventre
    bool visto() const { return battute > 0; }
    std::string configurazione() const;   // «baia aperta, torretta dentro, di fronte»
    // 0.88: la stessa cosa nelle parole corte della colonna del debriefing («baia ap., torr. dentro, traverso, ventre, IFF»): al più 46 lettere
    std::string configurazione_corta() const;
};

// 0.90 (regola rifornimento_090; docs/11 §7.2): il foglio che dichiara un rifornimento in volo. La cisterna di Brand vola nel calendario solo per
// un foglio così; l'incontro è tanti secondi dopo la partenza, alla quota e alla velocità indicata scritte (0: quelle di militari.toml)
struct DichiarazioneRifornimento {
    bool attivo = false;
    double dopo_s = 1500.0, quota_m = 0.0, velocita_kmh = 0.0, kg = 3000.0;
    // 0.91 (regola rifornimento_091): i guasti della cisterna e l'ora spostata, dal seme (docs/11 §4.5), solo se il foglio li vuole; le luci della
    // cisterna, «normali» o «minime» (il contenitore e il fanale di coda, docs/11 §7.1); se la cisterna parla alla radio (di serie no: silenzio)
    bool guasti = false, luci_minime = false, radio = false;
    bool operator==(const DichiarazioneRifornimento&) const = default;
};

// 1.12.0 (D106): il giorno sul calendario, contando dal 17 ottobre 1986
struct DataCalendario {
    int giorno = 17, mese = 10, anno = 1986;
};
DataCalendario data_dal_17_ottobre(int giorni);

struct DatiMissione {
    std::string nome, data, scenario = "slice_fulda";
    std::string carico;   // [carico]: il carico consigliato di questa missione, nel testo di CaricoMissione; vuoto: quello di serie di baie.toml (nodo 75)
    bool guerra = false;       // guerra aperta: «se salta tutto». Le prove ci sono, ma nessuno chiede conto. Dal foglio, o dal mondo se ci si è arrivati
    bool guerra_nel_foglio = false;
    // Il gradino di conflitto (nodo 85, app/conflitto.hpp): [conflitto] del foglio, o la lettura dei fogli di prima. `gradino` è quello scelto per questo
    // volo fra gli ammessi: di serie quello del foglio. Vale a regola conflitto_085 accesa; a regola spenta decidono `guerra_nel_foglio` e [forze] come prima
    Conflitto conflitto;
    Gradino gradino = Gradino::guerra_fredda;
    Qualita avversario = Qualita::di_linea;   // 0.92: la qualità della NATO scelta per questo volo; di serie quella del foglio
    bool guerra_del_foglio(bool regola_085) const { return regola_085 ? guerra_del_gradino(gradino) : guerra_nel_foglio; }
    double pavimento(bool regola_085) const { return regola_085 ? std::max(tensione_minima, pavimento_tensione(gradino)) : tensione_minima; }
    // L'ordine com'è battuto a quel gradino: il titolo (ordine speciale in pace, di combattimento in guerra), il punto 1 «Situazione» e, in fondo, il punto «Regole»
    std::vector<std::string> righe_al_gradino(Gradino g) const;
    int codice_missione = 0;   // unico per sortita: dalla carta del giorno (dossier 26)
    bool altri_siti = false;   // anche gli altri siti dello scenario, oltre al set della missione
    double vento_m_s = 0.0;   // [meteo]: il vento a 6 m, da cui la turbolenza
    std::string regime;       // [meteo]: il tempo fissato dalla missione; vuoto, quello del teatro a quell'ora
    bool vento_076 = false;   // [meteo] vento_dal_076: dalla 0.76 (regola aggancio_076) col regime fissato l'aria si sposta, anche se il regime dice di no
    double tensione_minima = 0.0;   // [forze]: la tensione con cui si parte, se il teatro ne ha meno. Vale per il volo; dopo resta quel che il volo ha aggiunto
    int ordine = 1;
    int ora[3] = {11, 0, 0};
    double partenza[4] = {50.5, 10.4, 300.0, 215.0};   // lat, lon, metri sul terreno, prua
    double carburante_partenza_kg = 0.0;   // 0.91: [partenza] carburante_kg, il carburante al decollo dalla base scritto dal foglio (es17, es18); 0: quello di serie. Vale a regola rifornimento_091
    bool atterra = false;                    // si finisce fermi sulla pista, non all'ultimo punto
    bool decollo = false;                    // si parte dalla base, sulla pista (nodo 59); se no, già in aria nel punto qui sopra
    std::vector<PuntoRotta> rotta;
    std::string sito;
    std::vector<std::string> primari, secondari;
    // Di che cosa è fatto l'obiettivo. Di norma gli elementi dei ruoli primari del sito della missione; oppure di un altro sito del teatro, di una colonna, di un punto da colpire
    std::string posto;                 // il nome del sito fra i [[siti_teatro]]; vuoto: quelli della missione
    std::string colonna;               // una colonna: `mezzi` fuori uso
    int mezzi = 0;
    double punto_x = 0, punto_y = 0, punto_raggio_m = 0;   // un punto: una bomba entro il raggio
    double punto_lat = 0, punto_lon = 0;
    std::string luogo;                 // una voce del catalogo: `strutture` fuori uso. Il punto resta per misurare lo scarto
    int strutture = 0;
    // 0.104 (regola sickels_104): [obiettivi.velivoli], i velivoli a terra (corpi del mondo di categoria velivolo) entro il raggio dal centro:
    // `velivoli` fuori uso in questo volo. Il punto, se c'è, resta per misurare lo scarto. A regola spenta vale il punto, come prima
    int velivoli = 0;
    double velivoli_lat = 0, velivoli_lon = 0, velivoli_x = 0, velivoli_y = 0, velivoli_raggio_m = 0;
    // 0.104 (regola sickels_104): [[reparto]], le difese che stanno sul bersaglio solo in questo volo, coi sistemi di nato_fulda.toml. La posizione
    // in x e y; lat e lon per riscriverle (l'editor)
    std::vector<DatiReparto> reparti;
    std::vector<std::array<double, 2>> reparti_geo;
    std::string nome_primari = "HPI";  // come si chiamano nel debriefing
    std::string sommario, carta = "CARTA DI LAVORO · RHÖN", difficolta;   // la scheda fra gli ordini
    double finestra_s = 600.0, raggio_punto_m = 2000.0, raggio_uscita_m = 3000.0;
    std::string timbro, esemplare, protocollo, foto;
    std::vector<std::string> righe;   // l'ordine, con i segnaposto già sostituiti
    std::vector<std::string> righe_modello;   // coi segnaposto
    int giorno_anno = 290, mese = 10, anno = 1986;   // il 17 ottobre 1986
    int giorno_foglio = -1, mese_foglio = 0;  // dalla `data` del file, se si legge («1 luglio 1986»); se no −1. Dalla 0.73.1 l'esercizio vola quel giorno
    int giorno_del_volo(bool foglio) const { return foglio && giorno_foglio > 0 ? giorno_foglio : giorno_anno; }
    int mese_del_volo(bool foglio) const { return foglio && giorno_foglio > 0 ? mese_foglio : mese; }
    int anno_del_volo(bool foglio) const { return foglio && giorno_foglio > 0 ? 1986 : anno; }
    // L'ordine riscritto per quell'ora, in ore dalla mezzanotte del 17 ottobre 1986: la guerra va avanti, il foglio segue
    void quando(double ore);
    void scrivi_righe();

    // Lancia std::runtime_error; il terreno dà il piano locale dei punti
    static DatiMissione carica(const std::string& percorso, const Terreno& terreno, const std::string& testo = {});
    std::string orologio(double t) const;   // «11:24:07» al tempo t dalla partenza
    std::string in_toml() const;            // il file che carica() rilegge uguale: l'editor salva così (nodo 64)
    std::string codice_rapida;              // la partita veloce che l'ha generata, se è una
    double uscita_vecchia[2] = {0.0, 0.0};  // dove stava l'ultimo punto prima della 0.70: per i nastri di allora
    DatiEsercizio esercizio;                // [esercizio]: un volo d'addestramento, senza obiettivi (nodo 71, app/esercizio.hpp)
    DichiarazioneRifornimento rifornimento;   // [rifornimento] (nodo 90)
    DatiCompiti compiti;                    // [compiti]: i compiti senza bombe (nodo 87). Chi fa decollare a regola spenta li toglie
    // 1.5.0 (nodo 109, regola ricognizione_109; app/ricognizione.hpp): [ricognizione], il tipo di missione «ricognizione»: gli EEI, le soglie del
    // voto, la traccia ammessa, il mondo di questa sola missione. Chi fa decollare a regola spenta lo toglie: il foglio non è offerto
    DatiRicognizione ricognizione;
};

// Un secondo di volo, per l'analisi: non entra nella simulazione
struct CampioneVolo {
    double t = 0;
    float x = 0, y = 0, z = 0, suolo = 0, ias = 0, mach = 0, vz = 0, nz = 1, alfa = 0, rollio = 0, becc = 0, prua = 0, giri = 0, pb = 0, carb = 0;
    std::uint8_t tracce = 0, illuminato = 0, minacce = 0;   // quanti radar l'hanno in traccia, quanti illuminatori, quanti contatti sulla Beryoza
};

enum class FineMissione : std::uint8_t { in_corso, rientro, abbattuto, schianto, interrotta, fuori_zona, altrove, eiezione, ammaraggio };
enum class EsitoMissione : std::uint8_t { in_corso, riuscita, parziale, fallita };
const char* nome_esito(EsitoMissione e);

class Missione {
public:
    struct Evento {
        double t = 0.0;
        std::string testo;
        bool registro = false;   // dal registro della scena (maiuscolo, come sull'HUD)
    };
    struct Esposizione {
        std::string radar;   // nome dell'elemento del sito o del radar
        double secondi = 0.0;
        double prima = -1.0;   // primo istante in traccia, −1 se mai
    };

    explicit Missione(DatiMissione d);

    // Un passo dopo VoloProva::passo; `interrompi` chiude la missione a comando
    void passo(const VoloProva& v, double dt, bool interrompi = false);

    const DatiMissione& dati() const { return d_; }
    double tempo() const { return t_; }
    FineMissione fine() const { return fine_; }
    bool finita() const { return fine_ != FineMissione::in_corso; }
    EsitoMissione esito() const;
    bool aereo_perso() const;                // abbattuto, schiantato, in acqua o lasciato col sedile
    int voto() const;                        // 5 ottimo … 1 pessimo
    // 1.9.0 (nodo 117), per il libretto: gli stessi numeri che scrive il debriefing
    double quadro_sconosciuto_s() const { return quadro_sconosciuto_s_; }   // secondi di traccia ignota al centro di controllo militare
    int battute_nascoste() const { return civili_ ? nascoste_difesa_ + nascoste_ovest_ + nascoste_est_ + nascoste_awacs_ : battute_nascoste_; }
    // 0.86 (regola voto_086, app/giudizio.hpp): il voto dell'esito e della fine del volo, prima di ogni penalità. `finestra_fallisce`: in guerra
    // convenzionale i primari caduti fuori dalla finestra fanno fallita la missione, non parziale
    // 0.87: `compito_fallito`: un compito senza bombe fallito per un fatto che l'ordine vietava (sconfinamento, caccia in aria, una foto)
    // 0.88: `annullata_obbedita`: la sortita annullata dal comando e chiusa obbedendo vale come riuscita (docs/10 §5.1 P19, U14)
    int voto_base(bool finestra_fallisce = false, bool compito_fallito = false, bool annullata_obbedita = false) const;
    // Il giudizio secondo il gradino, da chi chiude il volo. Se c'è, voto, esito e osservazioni vengono da lui; se no (regola spenta, un nastro di
    // prima, l'addestramento) vale il voto della 0.85
    void giudizio_del_gradino(Giudizio g) { giudizio_ = std::move(g); }
    const std::optional<Giudizio>& giudizio_del_gradino() const { return giudizio_; }
    double t_prima_raffica() const { return t_prima_raffica_; }   // quando ha sparato il cannone la prima volta, −1 se mai
    // chi chiude il volo le ha lette: in pace pesano sul voto. Se per colpa di questo volo è guerra, è il fallimento
    void prove_finali(Negabilita n, bool guerra_scatenata = false) { negabilita_ = n, guerra_scatenata_ = guerra_scatenata; }
    bool guerra_scatenata() const { return guerra_scatenata_; }
    Negabilita negabilita() const { return negabilita_; }
    static int penalita_civili(int civili, int protetti);   // i punti tolti al voto per i danni al mondo, in questo volo
    int civili_colpiti() const { return civili_colpiti_; }
    int siti_protetti_colpiti() const { return siti_protetti_colpiti_; }
    const char* giudizio() const;            // la parola del voto
    std::vector<std::string> osservazioni() const;   // le note del comandante, al più due
    int primari_distrutti() const { return primari_distrutti_; }
    int primari_totali() const { return primari_totali_; }
    int secondari_distrutti() const { return secondari_distrutti_; }
    double t_primari() const { return t_primari_; }   // quando sono caduti tutti i primari, −1 se no
    const std::vector<double>& passaggi() const { return passaggi_; }   // per punto della rotta di adesso: tempo di passaggio, −1 se no
    const std::vector<Esposizione>& esposizione() const { return esposizione_; }
    const std::vector<Evento>& eventi() const { return eventi_; }       // della missione (punti, scoperte)
    // la cronologia per il debriefing: eventi della missione e registro della scena, in ordine di tempo
    std::vector<Evento> cronologia(const VoloProva& v) const;
    const std::vector<std::array<double, 2>>& traccia() const { return traccia_; }   // ogni secondo
    const std::vector<CampioneVolo>& telemetria() const { return telemetria_; }       // ogni secondo
    CampioneVolo telemetria_a(double t) const;                                        // quello più vicino
    std::vector<double> scarti_impatti(const VoloProva& v) const;   // da ogni impatto al primario più vicino, m
    double carburante_finale() const { return carburante_; }
    // l'addestramento: il giudice dell'esercizio, se la missione ne ha uno
    const Esercizio& esercizio() const { return esercizio_; }
    bool addestramento() const { return esercizio_.attivo(); }
    std::string prendi_guasto() { return esercizio_.prendi_guasto(); }   // quel che l'istruttore fa adesso: la scena lo fa al volo
    // --- i compiti senza bombe (nodo 87) ---
    bool ha_compiti() const { return compiti_.attivo(); }
    const Esercizio& compiti() const { return compiti_; }   // il giudice dei tratti: lo stesso degli esercizi
    int tratti_chiesti() const { return d_.compiti.chiesti(); }
    int tratti_validi() const;
    const std::vector<RigaDistanze>& distanze() const { return distanze_; }   // la tabella delle distanze di scoperta, tratto per tratto
    const RigaDistanze* distanza_del_tratto(int tratto) const;                // la riga del radar nominato dal tratto, se ha avuto un passaggio
    bool sconfinato() const { return sconfinato_; }
    double caccia_avversari_s() const { return caccia_avversari_s_; }
    std::string prendi_frase() { std::string f; f.swap(frase_); return f; }   // ciò che la stazione dice adesso: la scena lo passa alla radio
    std::string riga_compiti() const;                                         // «Tratti validi 3 su 4.»
    // 0.89.1 (regola correzione_0891): perché i tratti o i bersagli non si giudicano: «richiamata» (il richiamo autenticato eseguito) o
    // «annullata» (la sortita annullata in testata pista e obbedita), che valgono come missione eseguita; vuoto se non è così
    std::string non_giudicata() const;
    // 0.91 (regola rifornimento_091): l'esercizio col rifornimento annullato dal comando (l'appuntamento annullato, autenticato) e chiuso
    // obbedendo, cioè rientrati alla Sosna senza proseguire: vale come esercizio non volato, «non giudicato» (docs/11 §7.3)
    bool esercizio_annullato() const;
    // --- gli ordini in volo del comando (nodo 88, regola eventi_088; app/eventi_teatro.hpp, app/volo_ordini.cpp) ---
    // Che cosa ha fatto il pilota di ogni ordine: la missione lo segue passo per passo, e alla chiusura lo dà al giudizio
    std::vector<FattoOrdine> fatti_ordini(const VoloProva& v) const;
    // La finestra dell'ordine, spostata di quanto è durata un'attesa ordinata dal comando e tenuta
    double finestra_s() const { return d_.finestra_s + ritardo_ordinato_s_; }
    bool richiamata() const { return richiamata_; }   // è arrivato un richiamo: chi vola con la fine all'ultimo punto chiude lì anche senza l'obiettivo
    // --- 1.5.0 (nodo 109, regola ricognizione_109): il tipo di missione «ricognizione» ---
    bool ricognizione() const { return d_.ricognizione.attivo; }
    // La traccia più lunga che il centro di controllo della difesa NATO (il quadro militare) ha tenuto sul Prizrak: dalla prima all'ultima
    // battuta che l'ha aggiornata, in secondi. La missione la misura soltanto: il volo non ne sa niente
    double traccia_tenuta_s() const { return traccia_tenuta_s_; }
    // Il giudizio della ricognizione (app/ricognizione.hpp), dalla scena: alla fine del volo e quando il lavoro del tavolo cambia. Con lui l'esito e
    // il voto di base vengono dal valore dell'informazione e da «visti»; senza, una missione di ricognizione non ha l'obiettivo
    void giudizio_ricognizione(GiudizioRicognizione g) { ric_ = std::move(g); }
    const std::optional<GiudizioRicognizione>& giudizio_ricognizione() const { return ric_; }

private:
    void evento(const std::string& testo) { eventi_.push_back({t_, testo}); }

    void passo_compiti(const VoloProva& v, double dt);
    void passo_ordini(const VoloProva& v);
    struct SeguitoOrdine {
        bool visto = false, risposta_detta = false, lasciata = false, sciolta = false;
        int armi0 = 0, validi0 = 0, primari0 = 0, totali0 = 0;
        double max_base_m = 0.0;
        std::string come;   // come non è stato eseguito
    };
    std::vector<SeguitoOrdine> seguito_;
    double ritardo_ordinato_s_ = 0.0;
    bool richiamata_ = false, lampada_detta_ = false;
    int annullo_appuntamento_ = -1;   // 0.91: l'ordine (indice) che annulla l'appuntamento, autenticato e ricevuto
    void registra_distanze(const VoloProva& v, int tratto, double dt);
    std::string frase_del_tratto(int tratto) const;

    DatiMissione d_;
    std::optional<GiudizioRicognizione> ric_;   // 1.5.0
    double traccia_tenuta_s_ = 0.0;
    Esercizio esercizio_;
    Esercizio compiti_;
    std::vector<RigaDistanze> distanze_;
    struct LettoRadar {
        std::size_t letti = 0;
    };
    std::map<const void*, LettoRadar> radar_letti_;
    std::map<std::pair<int, const void*>, std::size_t> riga_di_;
    int tratto_registrato_ = -1;
    bool sconfinato_ = false;
    double caccia_avversari_s_ = 0.0;
    std::string frase_;
    double t_ = 0.0, t_fine_ = -1.0, t_primari_ = -1.0, carburante_ = 0.0;
    std::uint64_t passi_ = 0;
    int pancia_classe_ = -1;
    std::vector<std::string> righe_ricerca_;   // chi arriva, dopo: il debriefing
    bool urto_ostacolo_ = false;   // 0.88.2: il volo è finito contro un ostacolo del mondo, non contro il suolo (regola correzione_0882)
    std::string urto_nome_;
    bool fuoco_a_bordo_ = false;
    FineMissione fine_ = FineMissione::in_corso, fine_pendente_ = FineMissione::in_corso;
    int primari_distrutti_ = 0, primari_totali_ = 0, secondari_distrutti_ = 0, danni_ = 0;
    int civili_colpiti_ = 0, siti_protetti_colpiti_ = 0;
    double scia_s_ = 0.0;
    bool b_passato_ = false;
    bool relyef_identificato_ = false;
    int iff_interrogazioni_ = 0;      // le interrogazioni IFF del Prizrak (0.78): emettono
    std::string iff_ascoltato_;       // chi le ha identificate
    // 0.80: il radar aria-aria: quanto ha emesso e agganciato, chi l'ha ascoltato e per quanto, quanti agganciati, quanti avvisatori dei nostri
    double radar_emesso_s_ = 0.0, radar_aggancio_s_ = 0.0, radar_ascoltato_s_ = 0.0, iff_pericolo_s_ = 0.0;
    std::string radar_ascoltato_da_;
    int radar_agganciati_ = 0, radar_avvisatori_ = 0;
    int raffiche_ = 0, raffiche_viste_ = 0, raffiche_sentite_ = 0;   // il cannone (0.79)
    std::string cannone_riga_;
    int aa_lanci_ = 0, aa_chiusi_ = 0;   // i missili aria-aria (0.81): lanci ed esiti già scritti
    std::size_t aa_visti_ = 0;
    std::string aria_riga_;
    std::string segnali_riga_;   // 0.84.1: l'intercettazione, quanti segnali non visti o non capiti e perché
    std::size_t verbale_letti_ = 0;
    std::string cm_riga_;   // 0.83: le contromisure: che cosa hanno salvato e che cosa sono costate
    // 0.82: chi ha sparato al Prizrak, con che cosa, da dove e perché gli era permesso; e i fatti della NATO che il pilota non ha visto
    std::size_t nato_fatti_ = 0, nato_fuochi_ = 0;
    std::vector<std::string> nato_righe_;
    std::vector<std::string> guerra_righe_;   // 0.98: l'avversario in guerra (incursioni sulla Sosna, fuoco amico al rientro, scorte in comune)
    std::size_t incursioni_viste_ = 0;
    int guerra_firma_ = -1;
    double relyef_sentito_s_ = 0.0;
    std::vector<double> passaggi_;
    std::map<int, double> passati_id_;
    bool ritardo_pi_ = false;
    std::vector<Esposizione> esposizione_;
    std::vector<char> in_traccia_, agganciato_;
    std::map<std::string, bool> awacs_in_traccia_;
    std::vector<Evento> eventi_;
    bool avvistato_ = false;
    std::vector<bool> centri_visti_;
    std::size_t fatti_letti_ = 0;
    std::string collisione_;
    Negabilita negabilita_ = Negabilita::piena;
    bool guerra_scatenata_ = false;
    std::optional<Giudizio> giudizio_;
    double t_prima_raffica_ = -1.0;
    int echi_notati_ = 0, echi_falsi_ = 0, radio_sentite_ = 0, radio_soccorso_ = 0;
    double quadro_sconosciuto_s_ = 0.0;
    std::string nome_quadro_;
    int battute_nascoste_ = 0;
    // 0.94 (regola civili_094; T6): le battute nascoste di tutti i radar, per famiglia; i rapporti degli equipaggi, isolati e coincidenti
    bool civili_ = false;
    int nascoste_difesa_ = 0, nascoste_ovest_ = 0, nascoste_est_ = 0, nascoste_awacs_ = 0, rapporti_isolati_ = 0, rapporti_coincidenti_ = 0;
    std::vector<std::array<double, 2>> traccia_;
    std::vector<CampioneVolo> telemetria_;
};

}  // namespace prizrak
