#pragma once
// Chi si alza per una traccia che nessuno sa dire chi sia (nodo 53; dossier 23 §3.8–§3.10, §3.13, §3.15, §4.5, §4.6). Dalle due parti la stessa catena, con regole diverse: una traccia sconosciuta sul
// quadro, un ordine, un decollo, la guida da terra sulla traccia e non sul vero, il radar di bordo, gli occhi. La NATO identifica e scorta, e in pace non spara mai (weapons hold). Il Patto, a casa sua,
// avvisa con i razzi, poi una raffica, poi spara, e non insegue oltre confine: lo decide un sovietico, con i suoi tempi. Nessuna balistica qui dentro: chi spara vede un esito.
// Deterministico: le estrazioni vengono dal seme e dal numero della pratica.

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/radar.hpp"
#include "qualita.hpp"
#include "quadro_radar.hpp"
#include "radio.hpp"
#include "segnali.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

struct DatiErrore;

class Terreno;

struct SitoAllarme {
    std::string id, nominativo, radar;
    std::string radar_prima;   // quello che aveva fino alla 0.72.5: per i nastri di prima
    int base = -1, tipo = -1;
    bool patto = false, lento = false;
    double pronto_s = 300.0, pronto_notte_s = 300.0, separazione_s = 15.0, autonomia_s = 5400.0;
    // 0.93 (regola zona_093; dossier 30 §1.2 n. 1, 23 §3.8): in pace decolla solo per una traccia in spazio aereo internazionale. Le Alarmrotten
    // della Luftwaffe: sopra la RFT la polizia dell'aria in pace era delle tre potenze. Chiave `in_pace_solo_spazio_internazionale`
    bool solo_internazionale_in_pace = false;
};

// Quel che il centro sa: una traccia sul suo quadro, non il vero. id_vero serve solo a sapere che cosa c'è da vedere quando ci si arriva
struct Sospetto {
    int numero = 0, id_vero = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, t_prima = 0;
    bool ha_quota = false;
    double t_nata = -1.0;   // 0.102.2 (regola allarme_01022): quando il centro l'ha messa sul quadro (TracciaQuadro::t_nata); < 0 non si sa
};

// Un SAM d'armata: un radar di tiro, delle rampe, una regola. Dossier 13 §4.2, §8.5
struct SitoSam {
    std::string id, nome, radar;
    std::vector<std::string> modelli;
    double x = 0, y = 0, z = 0, portata_m = 25000.0, minima_m = 4000.0, quota_min_m = 20.0, quota_max_m = 8000.0, missile_ms = 600.0, p_colpo = 0.4;
    int missili = 6;
};

struct FattoCaccia {
    enum class Tipo : std::uint8_t { ordine, decollo, radar, in_vista, identificato, razzi, raffica, fuoco, colpito, confine, niente, rientro, avvicinamento, sam_radar, sam_lancio, sam_colpito, sam_mancato, scorta, rwr, missile_visto, danneggiato, abbattuto, scorte, segnale, richiamo, tipo_notte, foto_sotto, risposta_luci, a_terra, risposta_radio, traccia_creduta, messaggio_perso, messaggio_arrivato } tipo = Tipo::ordine;   // dalla 0.84.1: segnale e seguenti; dalla 0.84.2: risposta_radio; dalla 0.95 le porte 2 e 3
    double t = 0;
    std::string chi, testo;
    int id_vero = 0;
    bool visibile = true;   // 0.84.1: dalla cabina del Prizrak si vede (una raffica di notte senza traccianti no)
    std::string cabina;     // 0.84.1: che cosa annota il pilota, se lo vede
};

// 0.82: un missile del Prizrak in volo contro un aereo, come lo può vedere chi gli sta davanti: la fiamma finché il motore brucia, il fumo della scia
struct MissileVisto {
    int bersaglio = 0;
    double x = 0, y = 0, z = 0;
    bool fiamma = false, semiattivo = false;
};

// 0.84.1: un campo dove un intercettore può portare l'intercettato. Di partenza sono le basi del calendario militare; chi ha i luoghi veri del
// teatro (VoloProva) ci mette sopra le piste vere, con la loro posizione e il loro orientamento
struct Campo {
    std::string nome;
    double x = 0, y = 0, z = 0, pista_deg = 0;
    bool patto = false, vera = false;   // vera: una pista disegnata nel mondo, su cui si può atterrare davvero
};

struct FraseCaccia {
    std::string canale;
    bool da_terra = false;
    double x = 0, y = 0, z = 0;
    std::string testo;
    EventoRadio evento = EventoRadio::gci;
};

class ReazioneAerea {
public:
    enum class Fase : std::uint8_t { in_attesa, decollo, vettore, scorta, rientro };
    struct Caccia {
        std::string nominativo;
        int sito = -1, tipo = -1, id = 0, pratica = -1;
        bool capo = true, patto = false;
        Fase fase = Fase::in_attesa;
        double x = 0, y = 0, z = 0, prua = 0, rollio = 0, beccheggio = 0, v = 0, vz = 0;
        double t_via = 0, t_fine = 0;
        double t_vista = -1.0, t_vicino = -1.0, t_perso = -1.0;
        bool contatto_radar = false, identificato = false;
        std::unique_ptr<Radar> radar;
        // 0.82 (regola nato_082): l'avvisatore radar, la manovra evasiva, il danno
        double t_rwr = -1.0, t_evade_fino = -1.0, evade_prua = 0.0;
        bool rwr_detto = false, missile_detto = false, danneggiato = false;
        // 0.84.1 (regola segnali_0841; dossier 37): il posto e il gesto di adesso. arrivo da dietro; fase I a sinistra, sopra e davanti a non meno
        // di 300 m; fase II stretta alla stessa quota; (NATO di giorno: sotto, poi l'altro lato); davanti a sinistra per la serie 1; il dondolio;
        // l'attesa della risposta; la guida verso il campo; il circuito e la serie 3; gli avvisi (solo il Patto); il fianco e basta
        enum class Atto : std::uint8_t { arrivo, fase1, fase2, sotto, altro_lato, davanti, dondola, attesa, guida, circuito, avvisi, fianco };
        Atto atto = Atto::arrivo;
        double t_atto = -1.0, rollio_gesto = 0.0, prb_prima = 1e9, t_stacco = -1.0, stacco_prua = 0.0, t_radar_vicino = -1.0, prua_segnale = 0.0;
        int serie1 = 0;
        bool luci = false, faro = false, carrello = false, sul_posto = false, radar_vicino_detto = false, sorvolo = false;
        // 0.84.2 (regola segnali_0842): accanto a un aereo più lento della sua velocità minima fa i circuiti a ippodromo (giro: 0 il passaggio
        // accanto, 1 il ritorno); di notte, in coda col solo radar, ha un tempo per trovarlo nel fascio del faro, e se non lo trova riprova dopo
        bool lento = false;
        int giro = 0, passaggi = 0, radar_tentativi = 0;
        double t_radar_riprova = -1.0, t_radar_perso = -1.0, t_faro_dentro = -1.0;
    };
    // 0.84.1: tutti i numeri dei segnali sono STIMA (il dossier 37 non ne dà: testimoni fra 30 e 500 m, capo a non meno di 300 m)
    struct NumeriSegnali {
        double fase1_lato_m = 300.0, fase1_avanti_m = 50.0, fase1_su_m = 30.0, fase1_s = 10.0;   // 37 §2.4: «a sinistra, leggermente sopra e davanti, a non meno di 300 m». Avanti, su e secondi: STIMA
        double fase2_lato_m = 120.0, fase2_avanti_m = 20.0, fase2_notte_nato_m = 300.0;            // stretta alla stessa quota; di notte la NATO non stringe (AIM 1986: «solo il tipo»). STIMA
        double gregario_dietro_m = 600.0, gregario_su_m = 150.0, gregario_lato_m = 150.0;          // «ben discosto, sopra e dietro». STIMA
        double arrivo_dietro_m = 500.0, arrivo_sotto_nato_m = 100.0;                               // da dietro; la NATO da dietro e dal basso (37 §3.1). STIMA
        double sotto_m = 60.0, sotto_s = 10.0, altro_lato_s = 12.0;                                // la NATO di giorno: sotto la pancia a fotografare, poi l'altro lato. STIMA
        double davanti_m = 150.0, davanti_lato_m = 40.0, davanti_su_m = 15.0;                      // serie 1: davanti e a sinistra, 15° a sinistra del muso: dentro il parabrezza di chi segue (nella vista avanti della cabina), fuori dal montante, e dove chi guida lo vede voltandosi. STIMA
        double dondolio_s = 8.0, dondolio_periodo_s = 2.0, dondolio_gradi = 35.0;                  // il dondolio del caccia. STIMA
        double attesa_s = 20.0;                                                                    // quanto aspetta la risposta. STIMA
        int serie1_patto = 2, serie1_nato = 1;                                                     // quante volte la serie 1 (la NATO una: proposta di gioco). STIMA
        double guida_gradi = 20.0;                                                                 // «virata lenta in piano». STIMA
        double segue_m = 1500.0, segue_gradi = 50.0, segue_s = 20.0, non_segue_s = 40.0;           // seguire: entro tanto e con quella rotta; dopo quanto si riferisce. STIMA
        double fuga_gradi = 100.0, fuga_s = 12.0, fuga_segnale_gradi = 60.0;                       // la manovra letta come fuga: mentre lo si guida, o una virata durante il segnale. STIMA
        double non_posso_s = 90.0;                                                                 // quanto allunga i tempi un «non posso». STIMA
        double circuito_m = 8000.0, circuito_quota_m = 450.0, circuito_raggio_m = 1800.0, circuito_s = 420.0, via_dal_campo_m = 12000.0;   // la serie 3. STIMA
        double pista_m = 2500.0, serie4_min_m = 200.0, serie4_max_m = 800.0;                       // serie 4: la tavola dice fra 300 e 600 m sopra il campo; qui con un margine. STIMA
        double p_senza_traccianti = 1.0 / 3.0;                                                     // di notte, il reparto senza traccianti: una volta su tre (37 §8, S5: STIMA sul solo caso del 1983)
        double vista_faro_m = 900.0, faro_gradi = 30.0, radar_vicino_m = 3000.0, radar_coda_m = 500.0;   // D63: col solo contatto radar si avvicina in coda e accende un faro. STIMA
        double stacco_s = 8.0, stacco_gradi = 100.0, stacco_su_m = 600.0;                          // serie 2: «stacco brusco, virata in salita di 90° o più». STIMA
        // --- 0.84.2 (regola segnali_0842): tutte STIMA ---
        double senza_risposta = 2.0;   // chi segue senza aver risposto: la terra ci mette tanto di più a decidere
        // la velocità sotto cui un caccia non sta in formazione (325 km/h per tutti i tipi, la stessa che già limitava la guida: i tipi del
        // calendario non la danno); il circuito a ippodromo: quanto avanti e indietro va, quanto di lato passa, fin dove davanti il passaggio
        // vale «accanto», l'inclinazione delle virate, quanto più svelto dell'altro passa
        double v_minima_ms = 90.0, ippodromo_m = 1000.0, ippodromo_lato_m = 150.0, ippodromo_vicino_m = 600.0, ippodromo_gradi = 45.0, ippodromo_piu_ms = 30.0;
        // di notte col solo radar: il faro non arriva oltre questa parte della visibilità; quanto dura un tentativo in coda, dopo quanto riprova,
        // per quanto può restare senza il contatto, quanto deve tenerlo nel fascio per trovarlo, quanto vicino osa mettersi a un aereo che non vede
        double faro_visibilita = 0.15, radar_coda_s = 120.0, radar_riprova_s = 90.0, radar_perso_s = 8.0, faro_trova_s = 3.0, coda_minima_m = 150.0;
    };

    static ReazioneAerea carica(const std::string& file, const std::string& cartella_radar, const Terreno& terreno, const CalendarioAereo& calendario, std::uint64_t seme, bool radar_veri = true);   // radar_veri falso: i radar di prima della 0.72.6, per i nastri di allora

    // Una volta al secondo: che cosa c'è sui quadri delle due parti
    void sospetti(double t, const std::vector<Sospetto>& ovest, const std::vector<Sospetto>& est, bool notte);
    // A ogni passo: si muovono, guardano. tutti: quel che c'è nel cielo; il Prizrak è il primo, con id 1
    void passo(double t, double dt, const std::vector<BersaglioRadar>& tutti, const FirmaRadar& firma, double visibilita_m, bool notte, bool bersaglio_acceso);
    void guerra(bool si) { guerra_ = si; }         // in guerra i SAM non aspettano: §8.5, 4c
    const std::vector<SitoSam>& sam() const { return sam_; }
    int avvicinamenti() const { return avvicinamenti_; }   // tracce di pochi km oltre il confine: si contano e basta. Dossier 23 §3.7
    void corridoio(bool si) { corridoio_ = si; }   // una missione col corridoio concordato: la difesa dell'est lascia passare, e resta scritto

    const std::vector<std::unique_ptr<Caccia>>& caccia() const { return caccia_; }
    const std::vector<SitoAllarme>& siti() const { return siti_; }
    std::vector<FattoCaccia>& fatti() { return fatti_; }     // da consumare
    std::vector<FraseCaccia>& frasi() { return frasi_; }     // da consumare
    double caccia_patto_vicino(double x, double y, double z) const;   // la distanza dal più vicino del Patto che lo sta guardando; altrimenti molto
    void richiama_prizrak(double t);                                   // è dei nostri: chi è in aria torna a casa, e la pratica si chiude
    bool per_il_prizrak(int pratica) const { return pratiche_[static_cast<std::size_t>(pratica)].id_vero == 1; }
    int id_vero_pratica(int pratica) const { return pratica >= 0 && pratica < static_cast<int>(pratiche_.size()) ? pratiche_[static_cast<std::size_t>(pratica)].id_vero : 0; }   // 0.101
    bool del_patto(const std::string& chi) const;   // quel nominativo è dalla parte del Patto
    void tensione(double t) { tensione_ = t; }      // dopo i fatti: più coppie pronte, decisioni più in fretta. Dossier 23 §8.1, STIMA
    // 0.93 (regola zona_093): lo schema NATO è in pace. Allora i siti `solo_internazionale_in_pace` non si scelgono per una traccia sopra la RFT
    // (nel teatro non c'è spazio aereo internazionale: tutto ciò che sta a ovest del confine è RFT). Dall'allerta in su decidono le autorità
    // alleate (Fase Bravo, 23 §3.9) e il più vicino può essere chiunque, come prima
    void pace_tre_potenze(bool si) { pace_tre_potenze_ = si; }
    bool pace_tre_potenze() const { return pace_tre_potenze_; }
    int luftwaffe_tenuta_a_terra() const { return luftwaffe_a_terra_; }   // quante volte il più vicino sarebbe stato uno di quei siti
    int colpi() { const int n = colpi_; colpi_ = 0; return n; }   // quanti sono andati a segno da l'ultima volta: da consumare
    int pratiche() const { return static_cast<int>(pratiche_.size()); }
    // 0.92, per le prove: per ogni pratica di quella parte, quando arriva (o è arrivato) l'ordine di decollo
    std::vector<double> tempi_ordine(bool patto) const {
        std::vector<double> r;
        for (const auto& p : pratiche_)
            if (p.patto == patto) r.push_back(p.t_ordine);
        return r;
    }
    std::vector<const Radar*> radar_accesi() const;
    std::uint64_t impronta() const;
    // --- 0.82 (regola nato_082; dossier 30 §8.2, docs/09 D43 e D49) ---
    // I caccia NATO hanno un avvisatore radar: chi è agganciato o illuminato dal radar del Prizrak lo sa, lo riferisce e manovra per difendersi; chi
    // vede arrivare un missile (la fiamma, il fumo, l'avviso del gregario) rompe la formazione. Le armi e il permesso di usarle stanno in app/nato.*
    void nato_082(bool si, double rwr_reazione_s = 2.0, double evasione_g = 6.0, double evasione_s = 12.0, double visto_m = 6000.0, double visto_notte_m = 12000.0) {
        nato_082_ = si, rwr_reazione_s_ = rwr_reazione_s, evasione_g_ = evasione_g, evasione_s_ = evasione_s, visto_m_ = visto_m, visto_notte_m_ = visto_notte_m;
    }
    void agganciati(std::vector<int> id) { agganciati_ = std::move(id); }          // dal radar del Prizrak, in questo passo
    void missili_visti(std::vector<MissileVisto> m) { missili_ = std::move(m); }   // i missili del Prizrak in volo, in questo passo
    void fuoco_nato(bool si) { fuoco_nato_ = si; }                                 // lo schema permette ai caccia NATO di sparare: il capo si mette in coda
    // D49: un caccia della reazione colpito cade, o rientra danneggiato. Falso se quell'id non è un caccia in aria
    bool colpito(int id, bool abbattuto, double t);
    void rientra(int id, double t, const std::string& perche);                    // scorte finite, o un ordine
    const Caccia* trova(int id) const;
    // 0.82.1 (regola correzioni_0821, D52): quando il quadro perde una traccia e la ritrova con un altro numero lì vicino, la pratica passa al numero
    // nuovo e la coppia in aria resta sua; una velocità di traccia impossibile (una traccia appena nata fra due radar) non si insegue
    void correzioni_0821(bool si) { correzioni_0821_ = si; }
    // 0.85 (regola caccia_0850, D65): la traccia rinata si riconosce anche dall'ultimo punto visto della vecchia, non solo da dove la sua ultima
    // velocità la porterebbe: una pratica, una coppia. Vale per le due parti
    void caccia_0850(bool si) { caccia_0850_ = si; }
    // 0.102.2 (regola allarme_01022, D91): «nata quando la vecchia è sparita, o dopo» si misura con l'ora in cui il centro ha messo sul quadro la
    // traccia nuova, non con l'ora della sua prima battuta. Quando un'eco senza risposta finisce sotto l'etichetta d'un volo che le passa
    // accanto e rinasce, la traccia nuova prende la battuta che un altro radar aveva dato alla vecchia, più vecchia della sparizione: era
    // presa per un altro aereo, la pratica restava senza traccia fino a morire, la coppia in aria rientrava e ne partiva un'altra
    void allarme_01022(bool si) { allarme_01022_ = si; }
    // 0.92 (regola qualita_092): dove cadono, dentro le loro forbici, i ritardi delle pratiche: l'ordine di decollo per le due parti; il permesso,
    // gli avvisi e la decisione a terra per i caccia del Patto. Di serie di linea, cioè com'era
    void qualita(const ForbiceQualita& nato, const ForbiceQualita& patto) { ritardi_nato_ = nato, ritardi_patto_ = patto; }
    // 0.99 (regola forbici_099; dossier 23 §5.8, dossier 38 P8): ogni quanto parla la guida da terra del Patto, per la sua qualità. Sono solo le
    // frasi alla radio: la guida del caccia è sulla traccia, a ogni passo. < 0: GCI_PATTO_S, com'era
    void gci_patto(double ogni_s) { gci_patto_q_ = ogni_s; }
    double gci_patto_s() const;
    // --- 0.84 (regola patto_084; dossier 32 §4, §6; app/patto.*) ---
    // Le armi del Patto hanno la traiettoria vera: i SAM d'armata astratti di qui (un tempo e un esito) tacciono, li fa app/patto; e il caccia
    // che ha esaurito i segnali (razzi, raffica) non estrae più un esito: riceve l'ordine, e le sue armi vere le spara app/patto. La sequenza
    // resta quella del nodo 53: avvicinamento, identificazione a vista, permesso, razzi, raffica, e solo dopo il fuoco
    void patto_084(bool si) { patto_084_ = si; }
    std::vector<int> ordinati_patto() const;   // i caccia del Patto la cui pratica sul Prizrak è arrivata all'ordine di fuoco, e sono lì
    // --- 0.84.1 (regola segnali_0841; dossier 37 §8, S1–S11) ---
    // Lo scambio dei segnali fra intercettore e intercettato, per le due parti: le tre fasi (arrivo da dietro; capo a sinistra, sopra e davanti;
    // gregario sopra e dietro), la serie 1 «seguimi», la guida verso il campo, la serie 3 sopra la pista, la serie 2 quando si lascia; le
    // risposte del Prizrak lette da chi lo guarda, se le vede (S4); il Patto avvisa col cannone davanti al muso (S5) e solo se non lo si segue;
    // la NATO guarda, fotografa, chiama e fa la serie 1 una volta (PROPOSTA DI GIOCO: nessun caso trovato), poi scorta fino al confine
    void segnali_0841(bool si) { segnali_ = si; }
    bool segnali() const { return segnali_; }
    void gesto(Gesto g) { gesto_ = g; }   // il gesto del Prizrak riconosciuto in questo passo
    // lo stato dell'intercettato in questo passo: fermo a terra; e se la terra del Patto, cercando, trova chi sa della sortita (dentro la finestra
    // oraria del piano, senza un'esercitazione né la crisi)
    void intercettato(bool fermo_a_terra, bool terra_sa) { a_terra_ = fermo_a_terra, terra_sa_ = terra_sa; }
    void piste_vere(const std::vector<Campo>& piste);   // le piste del teatro: sostituiscono la base vicina dello stesso lato, o si aggiungono
    const std::vector<Campo>& campi() const { return campi_; }
    NumeriSegnali& numeri_segnali_prova() { return ns_; }   // per le prove: forzare un numero (i traccianti)
    void militari_nato(std::vector<int> id) { militari_nato_ = std::move(id); }   // gli aerei militari della NATO in cielo: per i caccia del Patto sono intrusi
    std::vector<int> ordinati_patto_contro(int id) const;   // come ordinati_patto, contro un intruso della NATO
    const std::vector<RigaVerbale>& verbale() const { return verbale_; }   // il verbale: resta, non si consuma
    const NumeriSegnali& numeri_segnali() const { return ns_; }
    // --- 0.84.2 (regola segnali_0842): ciò che mancava ---
    void segnali_0842(bool si) { segnali_0842_ = si; }
    // Il pilota del Prizrak risponde per radio sul canale di soccorso (37 §2.5, §8 S8): 1 WILCO, 2 CAN NOT, 3 MAYDAY. Vale per questo passo. Il
    // caccia della NATO che gli sta accanto la sente, e per lui vale come il gesto; quello del Patto non ascolta 121,5
    void radio_soccorso(int frase) { radio_ = frase; }
    // C'è un intercettore accanto al Prizrak che gli ha fatto la serie 1, e il Prizrak gli sta dietro (vicino e con la sua rotta)? Allora «WILCO»
    // è la frase che la situazione chiede. E c'è un intercettore accanto (per sapere se una frase ha senso)
    bool prizrak_segue(const BersaglioRadar& io) const;
    bool intercettore_accanto() const;
    // per le prove: accorcia i tempi della catena fino al decollo (l'età della traccia, l'ordine, la prontezza), non quelli dello scambio
    void prova_tempi_arrivo(double fattore) { prova_tempi_ = fattore; }
    // --- 0.95 (regola errore_095; docs/10 §4.4, app/errore.hpp): le porte 2 e 3 ---
    // Porta 2: un centro che ha appena visto un intruso (una pratica aperta su di lui, entro il tempo e la distanza dei dati) dà a un'eco civile
    // senza risposta, che compare vicino, l'identità che si aspetta: la pratica nuova è «creduta». Porta 3: quando il caccia la vede da vicino e
    // dice «un aereo di linea», il messaggio può non cambiare la decisione di terra (di notte più facilmente). Senza dati (nullptr), niente.
    // `civili`: gli id dei voli civili in aria, ordinati; `gradino`: 0 guerra fredda … 3 guerra convenzionale
    void errore_095(const DatiErrore* d, int gradino, std::vector<int> civili) { errore_ = d, gradino_errore_ = gradino, civili_ = std::move(civili); }
    struct Creduta {
        int id_vero = 0, porta = 2;   // porta 3: il caccia l'aveva vista giusta, e la terra non è cambiata
        bool patto = false, nesso = false;   // nesso: l'intruso che il centro aspettava era il Prizrak
        double t = 0.0;
    };
    std::vector<Creduta> credute() const;   // le pratiche aperte su un civile creduto un intruso, e non chiarite
    // per le prove: una pratica aperta su quell'id, creduta per porta 2 (come se il centro aspettasse il Prizrak)
    void prova_creduta(int id_vero, bool patto, double t);
    void fuori_corridoio(int id) { fuori_id_ = id; }   // T8: l'id del volo fuori corridoio del giorno (0 nessuno): chi lo identifica lo riaccompagna

private:
    struct Pratica {
        int numero = 0, id_vero = 0, sito = -1;
        bool patto = false, aperta = true, fatta = false, in_aria = false;
        double t_ordine = 0, t_visto = 0, t_gci = 0, t_avviso = -1.0, t_permesso = -1.0;
        double x = 0, y = 0, z = 0, vx = 0, vy = 0;
        bool ha_quota = false;
        int avvisi = 0;
        bool fuoco_ordinato = false;   // 0.84
        // 0.84.1: lo scambio dei segnali
        bool risposto = false, riferito_segue = false, rifiuto = false, non_posso = false, emergenza = false, senza_traccianti = false, chiusa_a_terra = false, negato = false;
        double t_non_segue = -1.0, t_segue = -1.0, t_terra = -1.0, t_serie3 = -1.0, pazienza_s = 0.0, t_dondolio = -1e9;
        int campo = -1, inadatti = 0, decisione = 0, estrazioni = 0, ripensamenti = 0;   // campo: dove lo si porta, indice di campi_; decisione: 1 è dei nostri, 2 a terra
        bool senza_risposta = false;   // 0.84.2: riferito «non risponde, mi segue»
        // 0.95: la porta 2 (creduta un intruso) e la 3 (il messaggio del caccia che non cambia la decisione); chiarita: il messaggio è arrivato
        bool creduta = false, chiarita = false, nesso = false;
        int porta = 0;
        double t_creduta = 0.0;
    };
    void guarda(bool patto, double t, const std::vector<Sospetto>& lista, bool notte);
    void scegli_sito(Pratica& p, double t, bool notte);
    void gci(Pratica& p, double t);
    void muovi(Caccia& c, double hdg_voluto, double z_voluta, double v_voluta, double bank_max, double dt);
    double caso(std::uint64_t a, std::uint64_t b) const;

    const Terreno* terreno_ = nullptr;
    const CalendarioAereo* calendario_ = nullptr;
    const DatiErrore* errore_ = nullptr;   // 0.95
    int fuori_id_ = 0;
    int gradino_errore_ = 0;
    std::vector<int> civili_;
    bool civile(int id) const { return std::binary_search(civili_.begin(), civili_.end(), id); }
    bool porta_tre(Pratica& p, const Caccia& c, double t, bool notte);   // 0.95: il «è un aereo di linea» arriva a terra? Vero se resta creduta
    std::string cartella_radar_;
    std::uint64_t seme_ = 0;
    ForbiceQualita ritardi_nato_, ritardi_patto_;
    double gci_patto_q_ = -1.0;   // 0.99: la cadenza della guida da terra del Patto per la sua qualità; < 0 GCI_PATTO_S
    std::vector<SitoAllarme> siti_;
    std::vector<Pratica> pratiche_;
    std::vector<std::unique_ptr<Caccia>> caccia_;
    struct RadarSam {
        std::unique_ptr<Radar> radar;
        int bersaglio = 0, lanciati = 0, sito = -1;
        double t_acceso = -1.0, t_agganciato = -1.0, t_lancio = -1.0, t_arrivo = -1.0, t_prossimo = 0.0;
    };
    std::vector<RadarSam> radar_sam_;
    void passo_sam(double t, double dt, const std::vector<BersaglioRadar>& tutti, const FirmaRadar& firma);
    std::vector<SitoSam> sam_;
    bool guerra_ = false;
    int avvicinamenti_ = 0;
    std::vector<int> avvicinati_;
    std::vector<FattoCaccia> fatti_;
    std::vector<FraseCaccia> frasi_;
    int colpi_ = 0, prossimo_id_ = 700;
    bool corridoio_ = false;
    double tensione_ = 0.0;
    bool pace_tre_potenze_ = false;
    int luftwaffe_a_terra_ = 0;
    bool nato_082_ = false, fuoco_nato_ = false, correzioni_0821_ = false, patto_084_ = false, caccia_0850_ = false, allarme_01022_ = false;
    double rwr_reazione_s_ = 2.0, evasione_g_ = 6.0, evasione_s_ = 12.0, visto_m_ = 6000.0, visto_notte_m_ = 12000.0;
    std::vector<int> agganciati_;
    std::vector<MissileVisto> missili_;
    bool evade(Caccia& c, const Pratica& p, double t, double dt, const std::vector<BersaglioRadar>& tutti, bool notte, double v_lavoro);
    // 0.84.1
    bool segnali_ = false, a_terra_ = false, terra_sa_ = true;
    Gesto gesto_ = Gesto::nessuno;
    std::vector<int> militari_nato_;
    std::vector<RigaVerbale> verbale_;
    NumeriSegnali ns_;
    struct Occhi {
        bool notte = false, acceso = false;
        double visibilita_m = 30000.0;
    };
    // la fase di scorta con la regola accesa. Vero se il caccia è stato tolto di mezzo (non succede: resta per simmetria)
    void scorta_0841(Caccia& c, Pratica& p, const BersaglioRadar& vero, double t, double dt, const Occhi& o);
    double in_posto(Caccia& c, const BersaglioRadar& b, double avanti, double destra, double su, double v_rel_max, double dt);
    Lettura dalla_cabina(const Caccia& c, const BersaglioRadar& b, const Occhi& o) const;
    void riga_caccia(const Caccia& c, const Pratica& p, const BersaglioRadar& b, double t, const Occhi& o, const std::string& gesto, const std::string& cabina, const std::string& seguito = {});
    void nota_verbale(const Caccia& c, const Pratica& p, double t, const std::string& testo);
    void gesto_visto(Caccia& c, Pratica& p, const BersaglioRadar& b, double t, const Occhi& o);
    void stacca(Caccia& c, const Pratica& p, const BersaglioRadar& b, double t, const Occhi& o, const std::string& perche);
    void rifiuta(Caccia& c, Pratica& p, double t, const std::string& fatto, const std::string& frase_patto);
    int altro_campo(const Caccia& c, const Pratica& p, bool piu_vicino) const;
    int campo_di(const Caccia& c, const Pratica& p) const { return p.campo >= 0 ? p.campo : siti_[static_cast<std::size_t>(c.sito)].base; }
    std::vector<Campo> campi_;   // i primi sono le basi del calendario, con lo stesso indice
    // 0.84.2
    bool segnali_0842_ = false, per_radio_ = false;
    int radio_ = 0;
    double prova_tempi_ = 1.0;
    void radio_sentita(Caccia& c, Pratica& p, const BersaglioRadar& b, double t, const Occhi& o);
    void radar_fallito(Caccia& c, const Pratica& p, double t, const std::string& fatto, const std::string& frase_patto, const std::string& frase_nato);
    // il circuito a ippodromo attorno a un aereo più lento, lungo quell'asse (gradi). Rende quanto manca al passaggio accanto: zero mentre gli passa accanto
    double ippodromo(Caccia& c, const BersaglioRadar& b, double asse_gradi, double lato_m, double su_m, double dt);
};

}  // namespace prizrak
