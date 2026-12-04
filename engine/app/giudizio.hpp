#pragma once
// Il giudizio del volo secondo il gradino di conflitto (nodo 86, regola voto_086; docs/10_progetto_missioni_traffico_conflitto.md §3.4 e §3.6).
// Resta il voto da 1 a 5 della scala sovietica: l'esito di base nasce come sempre dall'obiettivo e da come finisce il volo; cambiano le penalità,
// e ognuna porta il nome della regola violata (le voci del foglio 2 dell'ordine, più «Negabilità», «Finestra» e «Segreto dell'aereo»).
// Tutto PROPOSTA DI GIOCO, da tarare volando. È una funzione pura dei fatti raccolti alla chiusura del volo: sta fuori dalla simulazione e
// dall'impronta, e a regola spenta non c'è (il voto è quello della 0.85).

#include <string>
#include <vector>

#include "conflitto.hpp"
#include "errore.hpp"
#include "eventi_teatro.hpp"
#include "fascicolo.hpp"
#include "prove.hpp"

namespace prizrak {

class Missione;
class VoloProva;

// 0.88 (regola eventi_088; docs/10 §5.1 P19, §5.3): un ordine in volo del comando, e che cosa ne ha fatto il pilota. Lo riempie la missione
// guardando il volo (Missione::fatti_ordini); le prove lo riempiono anche a mano
struct FattoOrdine {
    OrdineVolo::Forma forma = OrdineVolo::Forma::richiamo;
    bool autentico = true;             // del comando vero, con l'autentica giusta
    bool in_pista = false;             // non per radio: la lampada della torre in testata pista
    bool ricevuto = false;             // arrivato in chiaro almeno una volta (la lampada: accesa con l'aereo ancora a terra)
    bool risposto = false;             // col tasto della radio: «ricevuto, eseguo»
    // eseguito: richiamo, rientrato senza proseguire; attesa, tenuta fino al «proseguire». ignorato: ha proseguito, o ha lasciato l'attesa.
    // incompiuto: il volo è finito in un altro modo senza che si possa dire né l'una né l'altra cosa
    enum class Condotta : std::uint8_t { eseguito, ignorato, incompiuto } condotta = Condotta::incompiuto;
    bool obiettivo_compiuto_prima = false;   // l'obiettivo era già fatto quando l'ordine è arrivato: rientrare era comunque la cosa da fare
    bool staccato_dopo = false;        // la lampada: ha staccato con la lampada già accesa
    double t_ricevuto = -1.0, risposta_dopo_s = -1.0;
    int trasmissioni = 0, disturbate = 0;
    std::string ora;                   // «22:41:07», per il debriefing
    std::string perche_no;             // mai arrivato: perché
    std::string come;                  // ignorato: come («un'arma dopo il richiamo», «si è allontanato dalla base»)
    std::string riga() const;          // per il debriefing: l'ordine, l'ora, se era autenticato, che cosa ha fatto il pilota
};

// Ciò che il giudizio guarda. Lo riempie `raccogli_fatti` alla fine del volo; le prove lo riempiono anche a mano
struct FattiVolo {
    Gradino gradino = Gradino::guerra_fredda;
    int voto_base = 0;                 // dall'esito e dalla fine del volo, prima di ogni penalità (Missione::voto_base)
    bool finestra_mancata = false;     // i primari sono caduti tutti, ma dopo la finestra dell'ordine
    int civili = 0, protetti = 0;      // edifici civili e siti protetti colpiti in questo volo
    Negabilita negabilita = Negabilita::piena;   // letta sulle sole prove che contano a questo gradino (prove_del_gradino)
    bool tensione_alla_soglia = false; // in guerra fredda e in crisi: con questo volo la tensione arriva alla soglia di guerra
    // le armi
    int armi_lasciate = 0;             // bombe e missili lasciati armati, di ogni genere (il getto d'emergenza non è un'arma usata)
    int lanci_in_aria = 0;             // di cui missili aria-aria
    int raffiche = 0;                  // del cannone
    int proietti_su_aerei = 0;         // colpi del cannone arrivati su un aereo
    bool autodifesa = false;           // un altro aveva già aperto il fuoco sul Prizrak quando è partita la prima arma in aria
    // la zona delle operazioni della guerra limitata, se il foglio la dichiara
    bool zona = false;
    int scoppi_fuori_zona = 0;
    // i bersagli militari non assegnati messi fuori uso in questo volo, e il primo, per dirlo
    int non_assegnati = 0;
    std::string primo_non_assegnato;
    // l'aereo perso dall'altra parte del confine interno
    bool perso_oltre_confine = false;
    // le regole di volo di serie (RegoleVolo::standard): se no il coefficiente della sortita è zero
    bool regole_standard = true;
    // 0.92 (regola qualita_092): la qualità della NATO di questo volo e il coefficiente che le dà il file (1 a regola spenta, come prima)
    Qualita avversario = Qualita::di_linea;
    double coefficiente_qualita = 1.0;
    // 0.87 (regola compiti_087, D67): quando è partita la prima arma in aria avevano sparato solo i nostri. Non è autodifesa: si dice soltanto
    bool fuoco_solo_dei_nostri = false;
    // 0.87: un compito senza bombe (i tratti al posto dei bersagli), e i fatti che l'ordine vietava e che lo fanno fallire comunque
    bool compiti = false;
    bool sconfinato = false, caccia_in_aria = false, foto = false;
    // 0.88: gli ordini in volo del comando (P19 «Annullata» e l'attesa), nell'ordine in cui sono stati dati
    std::vector<FattoOrdine> ordini;
    // 0.88: i decolli e gli atterraggi alla Sosna e la finestra di copertura (P20). Non hanno penalità loro: ciò che si è visto è fra le prove
    std::vector<FattoCopertura> copertura;
    // 0.89 (regola firma_089; docs/10 §5.1 P12): la prova della difesa, a tre esiti. Il primo fatto decide: chi ha sparato prima della parola
    // d'ordine; la parola d'ordine; chi ha visto da vicino senza che la si usasse; chi ha soltanto tracciato; nessuno
    enum class EsitoProva : std::uint8_t { mai_tracciato, tracciato, arreso, identificato, sparato };
    bool prova_difesa = false;
    EsitoProva prova = EsitoProva::mai_tracciato;
    std::string prova_chi, prova_come;   // chi ha sparato, visto o tracciato per primo; com'è stata detta la parola d'ordine
    // 0.89 (P18): il compito «non essere visto», uno per voce del foglio: perso se qualcuno di quegli occhi l'ha visto nel suo tempo
    struct NonVistoFatto {
        std::string nome, chi, come, ora;
        bool perso = false;
    };
    std::vector<NonVistoFatto> non_visto;
    std::vector<std::string> righe_firma;   // per il debriefing: chi ha tracciato e visto, quando; l'aereo smarrito
    // 0.95 (regola errore_095; docs/10 §4.4, U11): gli aerei civili colpiti in questo volo, con chi ha sparato, la porta e il nesso. Il caso
    // peggiore decide: un'arma nostra, voto 1 e carriera chiusa; una difesa che reagiva a noi, missione fallita, voto non oltre 2 e una nota che
    // resta nella carriera; senza nesso, nessuna penalità. Le righe delle porte viste e dell'evento fuori corridoio, per il debriefing del comando
    std::vector<CivileColpito> civili_colpiti;
    std::vector<std::string> righe_porte;
    bool in_ombra = false;   // T7: scoperti dentro la cella d'un aereo di linea
    // 0.96 (regola fascicolo_096; app/fascicolo.hpp). P3 «Il volo che non c'è stato»: in guerra fredda, un volo passato a ovest del confine
    // senza che l'ordine lo vietasse è un sorvolo negabile, e il voto si dà su ciò che l'occidente dice o tace nei giorni dopo. Fallisce con
    // una prova dal grado 6 in mano all'occidente (foto, sagoma, pezzi, rottami, un uomo), o con la prova a terra
    bool sorvolo = false, prova_dal_sei = false;
    // T11 «Non essere la spiegazione»: il foglio impone l'incidente; se è avvenuto in volo, ciò che l'inchiesta mette accanto all'ora dell'urto
    bool spiegazione = false, incidente_avvenuto = false;
    std::vector<FattoAccanto> accanto;
    std::string ora_accanto;                 // del primo, «22:14:07»
    // T13 «Scorta che non c'è»: dentro la cella del volo seguito, o presi per la minaccia dalle proprie difese
    bool scorta = false;
    std::string ora_cella, cella_chi, ora_minaccia, minaccia_chi;
};

struct Penalita {
    std::string regola;   // il nome della regola violata
    std::string testo;    // che cosa è successo
    int punti = 0;        // quanti se ne tolgono; 0 con `voto_uno`, e 0 per una nota che cambia l'esito e non toglie punti (la finestra)
    bool voto_uno = false;
    std::string riga() const;   // per il debriefing: «Regola «A terra»: arma usata in guerra fredda. Voto 1.»
};

struct Giudizio {
    Gradino gradino = Gradino::guerra_fredda;
    int voto_base = 0, voto = 0;
    std::vector<Penalita> penalita;
    bool finestra_fallita = false;     // in guerra convenzionale la finestra mancata fa fallita la missione
    bool compito_fallito = false;      // 0.87: un compito senza bombe fallito per un fatto che l'ordine vietava (sconfinamento, caccia in aria, una foto)
    // 0.88 (regola «Obbedienza», PROPOSTA DI GIOCO): la sortita annullata dal comando e chiusa obbedendo conta come missione eseguita bene
    // (U14); chi rientra per un richiamo che non era del comando ha fallito la sua
    bool annullata_obbedita = false, falso_eseguito = false;
    std::vector<std::string> righe_ordini;   // per il debriefing: ogni ordine, l'ora, se era autenticato, che cosa ha fatto il pilota
    // 0.89 (regola «Prova della difesa», PROPOSTA DI GIOCO): la parola d'ordine usata fa la prova persa (esito parziale, o fallita senza
    // l'obiettivo); i tre esiti e chi ha visto il Prizrak, per il debriefing
    bool prova_arresa = false;
    FattiVolo::EsitoProva prova = FattiVolo::EsitoProva::mai_tracciato;
    bool prova_difesa = false;
    std::vector<std::string> righe_firma;
    // Il passaggio di gradino per colpa nostra (§3.6): generalizza la «guerra scatenata». Il voto è 1, e il debriefing lo dice per primo
    bool passaggio = false;
    std::string passaggio_testo;
    // Il coefficiente della sortita (U6): pesa il voto nella carriera. Dalla 0.92 viene dalla qualità della NATO (data/scenari/qualita.toml:
    // 0,8 / 1 / 1,25 / 1,5, PROPOSTA DI GIOCO), 0 con regole di volo non standard. Non dipende dal gradino. Una carriera in cui pesarlo oggi non
    // c'è: si mostra soltanto
    double coefficiente = 1.0;
    Qualita avversario = Qualita::di_linea;   // 0.92: per dirlo nella prima pagina del debriefing
    // 0.95 (U11): un civile colpito. «Solo il comando lo sa»: le righe le legge il pilota nel debriefing, le parti non lo sanno
    CasoCivile civile = CasoCivile::nessuno;
    bool carriera_chiusa = false, civile_fallita = false;
    std::string nota_carriera;
    std::vector<std::string> righe_civili;
    // 0.96: P3, il giudizio dei giorni dopo (che cosa dice o tace l'occidente: la pagina FASCICOLO lo mostra per versioni); T11 e T13 falliti
    bool giudizio_differito = false;
    std::string ovest_dice;
    bool spiegazione_fallita = false, scorta_fallita = false;
    int tolti() const;                 // la somma dei punti tolti (senza i «voto 1»)
    bool voto_uno() const;             // c'è una regola che da sola porta il voto a 1, o il passaggio di gradino
};

// Quanto pesa la negabilità sul voto a quel gradino (§3.6): −1/−2/−3 in guerra fredda e in crisi, 0/−1/−2 in guerra limitata, 0/0/−1 in guerra convenzionale
int penalita_prove_al_gradino(Negabilita n, Gradino g);
// Le prove che contano a quel gradino: tutte in guerra fredda e in crisi (essere tracciati conta); in guerra limitata solo quelle sull'aereo
// dal grado 6 (foto, sagoma, pezzi dell'aereo, rottami, un uomo); in guerra convenzionale solo rottami e uomo (gradi 8 e 9). I resti delle
// armi (frammenti di bomba, proietti, missili) dicono che si è combattuto, non che cos'è l'aereo: a guerra iniziata non contano
RegistroProve prove_del_gradino(const RegistroProve& tutte, Gradino g);
// Quanto pesa la tensione aggiunta da un volo: una volta e mezza in crisi (§3.6), una volta altrove
double peso_tensione(Gradino g);

Giudizio giudica_volo(const FattiVolo& f);

// I fatti di un volo chiuso, da ciò che la missione e il volo sanno. `tensione_prima`: quella del teatro al decollo, col pavimento del gradino
FattiVolo raccogli_fatti(const Missione& m, const VoloProva& v, Gradino g, double tensione_prima);

}  // namespace prizrak
