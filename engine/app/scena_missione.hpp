#pragma once
// La missione giocabile (nodo 6): briefing sul tavolo (tavola 7: ordine battuto a macchina col timbro, carta di
// lavoro a matite con rotta e minacce, foto di ricognizione a retino), il volo (VoloProva con la rotta e la difesa della
// missione), il debriefing (tavola 11: carta col volo previsto e volato e le scoperte, analisi battuta a macchina con la
// cronologia, esposizione per radar, precisione, carburante, esito, voto a penna, l'ultima immagine del registratore).
// Invio decolla dal briefing e ricomincia dal debriefing; E chiude la missione in volo.

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "disposizioni.hpp"
#include "fatti_sortita.hpp"
#include "libretto.hpp"
#include "opzioni.hpp"
#include "disegno_modello.hpp"
#include "profilo_rotta.hpp"
#include "grafica/caratteri.hpp"
#include "foglio_carta.hpp"
#include "foglio_telemetria.hpp"
#include "grafica/palette.hpp"
#include "missione.hpp"
#include "missione_rapida.hpp"
#include "obiettivi.hpp"
#include "replay.hpp"
#include "eventi_volo.hpp"
#include "scena.hpp"
#include "tavolo_luminoso.hpp"
#include "telemetria_volo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

class Quaderno;
class SegnoInVolo;
struct PossibileInVolo;

class ScenaReplay;
struct AnteprimaOpzioni;

inline constexpr double BASE_LAT = 50.810, BASE_LON = 10.840;   // Oggetto «Sosna», nel poligono di Ohrdruf: dossier 26

class ScenaMissione : public Scena {
public:
    enum class Fase : std::uint8_t { briefing, volo, debriefing, replay, scelta, opzioni, rapida, editor, addestramento, carico, quaderno };   // `quaderno` (1.14.0) in fondo: gli altri numeri restano quelli dell'impronta

    // cartella dei dati e file della missione; lancia std::runtime_error se mancano
    ScenaMissione(const std::string& dati, const std::string& missione, RegolazioniBrandeggio r = {}, const std::string& testo_missione = {});
    ~ScenaMissione() override;

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;
    const Palette& palette() const override;
    std::uint64_t impronta() const override;
    std::uint64_t passi() const override { return passi_; }
    Rettangolo area_sfera() const override;
    bool ingrandita() const override;   // nel replay Esc torna al debriefing; riprendendo il volo, come in volo
    void puntatore(const Puntatore& p) override;
    Rettangolo area_carta() const override;
    bool tono_morse() const override { return fase_ == Fase::volo && volo_->tono_morse(); }
    void suoni(StatoSuoni& s) override {
        if (fase_ == Fase::volo) volo_->suoni(s);
        suoni_di_carta(s);   // 1.14.0: il quaderno e i cartoncini, a terra
    }
    SuonoRadio suono_radio() const override { return fase_ == Fase::volo ? volo_->suono_radio() : SuonoRadio{}; }

    Fase fase() const { return fase_; }
    const VistaCarta& vista_editor() const { return vista_editor_; }
    const DatiMissione& missione_editor() const { return ed_; }
    ParametriRapida& rapida() { return rapida_; }
    // 0.84.1: la settima era il verbale dell'intercettazione; 0.96: dopo le prove il fascicolo, e il verbale in fondo; 1.1.0: dopo le prove le foto del ФКП
    static constexpr int PAGINE_DEBRIEFING = foglio_debriefing::N_PAGINE;
    static constexpr int PAGINA_TELEMETRIA = 3, PAGINA_FOTO = 6, PAGINA_FASCICOLO = 7, PAGINA_VERBALE = 8;
    int foto_debriefing() const { return foto_d_; }   // 1.1.0: il fotogramma scelto sulla pagina FOTO
    void foto_debriefing(int f) { foto_d_ = f; }
    // 1.2.0: sulla pagina FOTO il rullo: 0 il ФКП, 1 la panoramica, 2 l'obliqua, 3 l'IR a righe del «Rakurs», 4 l'ELINT con l'analisi a terra;
    // 1.3.0 (regola fascicolo_107): 5 l'identificazione, le dichiarazioni del pilota accanto alla verità e il fascicolo del bersaglio svelato
    // 1.4.0 (regola tavolo_108): 6 il valore dell'informazione, voce per voce e marca per marca, fuori dal voto e dall'esito
    static constexpr int RULLI_FOTO = 7, RULLO_ID = 5, RULLO_VALORE = 6;
    int rulli_foto() const;   // quanti ne ha questo volo: 1 senza il «Rakurs», 5 senza il fascicolo, 6 senza il tavolo, 7
    int larghezza_linguetta_rullo() const { return foglio_debriefing::LINGUETTA_RULLO; }
    // 1.3.0: il fascicolo del bersaglio sul tavolo del briefing, pagina per pagina (−1: chiuso). Da non confondere con la pagina FASCICOLO del
    // debriefing, che dice i giorni dopo
    static constexpr int PAGINE_FASCICOLO_B = 5;
    int fascicolo_briefing() const { return fascicolo_b_; }
    void apri_fascicolo(int pagina) { fascicolo_b_ = std::clamp(pagina, -1, PAGINE_FASCICOLO_B - 1); }
    static constexpr Rettangolo BOTTONE_FASCICOLO = briefing::FASCICOLO, FOGLIO_FASCICOLO = fascicolo::FOGLIO;   // dove stanno le cose: disposizioni.hpp
    int rullo_debriefing() const { return rullo_d_; }
    void rullo_debriefing(int r) { rullo_d_ = std::clamp(r, 0, RULLI_FOTO - 1); }
    int pagina_debriefing() const { return pagina_d_; }
    void pagina_debriefing(int p) { pagina_d_ = p; }
    int evento_debriefing() const { return evento_d_; }
    int eventi_debriefing() const { return static_cast<int>(eventi_d_.size()); }
    void evento_debriefing(int e) { evento_d_ = e; }
    void guerra_forzata(bool si) { guerra_forzata_ = si; }   // un nastro di quando era tutta guerra
    // --- il gradino di conflitto (nodo 85, regola conflitto_085; app/conflitto.hpp) ---
    // Il gradino scelto per il prossimo decollo, senza guardare se il foglio lo ammette: lo usano il nastro (che porta quello volato) e le prove.
    // Sulla scheda si sceglie solo fra gli ammessi
    void imposta_gradino(Gradino g) { dm_.gradino = g; }
    // Quello con cui si vola davvero: lo scelto, mai sotto lo stato del mondo (guerra aperta: convenzionale; tensione da 1: almeno crisi)
    Gradino gradino_del_volo() const;
    bool conflitto_acceso() const { return opzioni_.regole.conflitto_085 && !dm_.esercizio.attivo(); }
    // 0.93 (regola zona_093; docs/10 §3.9): la carta di lavoro disegna la zona delle operazioni quando si vola in guerra limitata e il foglio la ha
    bool zona_sulla_carta() const { return opzioni_.regole.zona_093 && conflitto_acceso() && gradino_del_volo() == Gradino::guerra_limitata && dm_.conflitto.zona.size() >= 3; }
    // --- la qualità dell'avversario (nodo 92, regola qualita_092; app/qualita.hpp) ---
    // La qualità della NATO per il prossimo decollo: la sceglie la riga AVVERSARIO della scheda (e resta per gli ordini che seguono), o il
    // nastro, la riga di comando, le prove. Quella del Patto la dà il foglio
    void imposta_avversario(Qualita q) { avversario_ = q, dm_.avversario = q; }
    Qualita avversario() const { return avversario_; }
    void cambia_avversario(int verso);
    bool qualita_accesa() const { return opzioni_.regole.qualita_092 && !dm_.esercizio.attivo(); }
    int riga_testa() const { return riga_testa_; }   // sulla scheda: 0 la SITUAZIONE, 1 l'AVVERSARIO (frecce su e giù)
    void riga_testa(int r) { riga_testa_ = r == 1 ? 1 : 0; }
    // 0.86 (regola voto_086, app/giudizio.hpp): il volo si giudica secondo il gradino, e il carico di serie viene dal gradino. Serve il gradino: a
    // regola conflitto_085 spenta, o in addestramento, vale il voto di prima
    bool voto_acceso() const { return opzioni_.regole.voto_086 && conflitto_acceso(); }
    // 0.87 (regola compiti_087): i compiti senza bombe. Hanno bisogno del giudizio per gradino: a regola spenta, o senza il voto della 0.86, il
    // foglio vola senza compiti (e dalla scheda non è offerto)
    bool compiti_accesi() const { return opzioni_.regole.compiti_087 && voto_acceso(); }
    // 0.88 (regola eventi_088; app/eventi_teatro.hpp): gli ordini in volo e gli eventi di teatro. Hanno bisogno del giudizio («Obbedienza») e
    // dei compiti: a regola spenta, o in addestramento, non c'è niente
    bool eventi_accesi() const { return opzioni_.regole.eventi_088 && compiti_accesi(); }
    // 0.89 (regola firma_089): il piano spento per ordine, la prova della difesa, il compito «non essere visto», l'aereo smarrito. Hanno bisogno
    // degli ordini e degli eventi della 0.88
    bool firma_accesa() const { return opzioni_.regole.firma_089 && eventi_accesi(); }
    // 0.96 (regola fascicolo_096; app/fascicolo.hpp): il fascicolo, l'incidente con allerta, il volo da seguire, T9. Hanno bisogno della 0.89
    bool fascicolo_acceso() const { return opzioni_.regole.fascicolo_096 && firma_accesa(); }
    // 1.5.0 (regola ricognizione_109; app/ricognizione.hpp): il tipo di missione «ricognizione». Ha bisogno del giudizio per gradino (0.86) e del
    // valore dell'informazione del tavolo (1.4.0): a regola spenta il foglio non è offerto
    bool ricognizione_accesa() const { return opzioni_.regole.ricognizione_109 && opzioni_.regole.tavolo_108 && voto_acceso(); }
    bool missione_di_ricognizione() const { return ricognizione_accesa() && dm_.ricognizione.attivo; }
    // il giudizio della ricognizione dal lavoro del tavolo di adesso: lo rifanno la fine del volo, la chiusura del rientro, il tavolo letto da un
    // file e il tavolo cambiato dalle prove (rigiudica). Fuori dalla simulazione e dall'impronta
    GiudizioRicognizione giudizio_ricognizione() const;
    void rigiudica();
    // le regole con cui vola questo decollo: quelle delle opzioni; in ricognizione il nome automatico è quello delle ricognizioni
    RegoleVolo regole_del_volo() const {
        RegoleVolo r = opzioni_.regole;
        if (missione_di_ricognizione()) r.nome_automatico = opzioni_.nome_automatico_ricognizione;
        return r;
    }
    const EventiFascicolo& eventi_096() const { return eventi_096_; }
    // Gli eventi di questa sortita: generati dal seme, dalla data e dal numero della sortita, con sopra quelli imposti (riga di comando
    // `--evento`, e le prove). Li rifà `nuova`, cioè a ogni briefing e a ogni decollo: sono una funzione pura, tornano uguali
    const EventiTeatro& eventi_teatro() const { return eventi_; }
    void forza_evento(const std::string& che_cosa) { eventi_forzati_.push_back(che_cosa); }
    void ricarica() { nuova(); }   // dal briefing: rifà il volo alla partenza con gli eventi imposti (le righe a matita cambiano)
    // Le righe a matita nel margine dell'ordine: il canale del comando, l'evento del giorno che il pilota sa prima di partire, e quando
    // vola il reparto di copertura. Corte: al più 27 lettere l'una
    std::vector<std::string> righe_evento() const { return righe_evento_; }
    // 1.5.1 (regola correzione_151): la foto del satellite del fascicolo, quando è anche ciò che il comando sa delle difese: in guerra fredda, col
    // bersaglio che è una batteria. L'ora del teatro della foto (giorno × 24 + ora) e i suoi giorni; vuoto se sono due informazioni diverse
    struct FotoFascicolo {
        double t = 0.0, giorni = 0.0;
    };
    std::optional<FotoFascicolo> foto_del_fascicolo() const;   // quella del bersaglio, se c'è un fascicolo
    bool difese_dal_fascicolo() const;                         // le difese e il bersaglio sono la stessa foto
    std::vector<std::string> righe_difese() const;   // 0.97: a matita sull'ordine, di quando è ciò che si sa delle difese
    int giorno_del_volo() const { return giorno_volo_; }
    // 0.94 (regola civili_094; T5, docs/10 §4.5): il traffico civile che l'orario promette per le ore della sortita e per le aerovie vicine alla
    // rotta, a matita sul foglio delle regole. Calcolato nel disegno, una volta per decollo, da un calendario fatto a parte: non tocca il volo
    bool civili_accesi() const { return opzioni_.regole.civili_094 && conflitto_acceso() && !dm_.esercizio.attivo(); }
    std::vector<std::string> righe_traffico_previsto();
    // l'avviso della schermata del carico, se il carico di adesso è contro le regole della notte; vuoto se no
    std::string avviso_del_carico() const;
    double pavimento_del_volo() const { return conflitto_acceso() ? std::max(dm_.tensione_minima, pavimento_tensione(gradino_del_volo())) : dm_.tensione_minima; }
    // La riga SITUAZIONE della scheda degli ordini: il gradino guardato, il più basso che il mondo lascia, e il cambio (−1, +1) coi tasti o col clic
    Gradino situazione() const { return situazione_; }
    Gradino situazione_minima() const { return gradino_del_mondo(stato_.guerra_aperta, stato_.tensione); }
    void cambia_situazione(int verso);
    void imposta_situazione(Gradino g) { situazione_ = std::max(g, situazione_minima()); }
    bool ordine_offerto(int i) const { return ordini_[static_cast<std::size_t>(i)].conflitto.ammette(situazione_); }
    bool foglio_regole() const { return foglio_regole_; }
    void foglio_regole(bool si) { foglio_regole_ = si; }
    // 0.92: sotto la SITUAZIONE c'è la riga AVVERSARIO, e le righe degli ordini scendono di 16 punti (riga_ordine)
    static constexpr Rettangolo RIGA_SITUAZIONE = ordini::SITUAZIONE, RIGA_AVVERSARIO = ordini::AVVERSARIO, FOGLIO_ORDINE = briefing::ORDINE;
    int figurine_scattate() const { return static_cast<int>(figurine_.size()); }
    VoloProva& volo() { return *volo_; }
    const VoloProva& volo() const { return *volo_; }
    const Missione& missione() const { return *missione_; }

    // --- 1.4.0 (regola tavolo_108; scena_tavolo.cpp): il rientro, il tavolo luminoso e il valore dell'informazione ---
    // Dopo il volo, se ci sono fotogrammi da leggere, il rapporto rapido, lo sviluppo, il tavolo, la velina e lo schema; poi il debriefing. Sta
    // dentro la fase del debriefing: chi guarda la fase (le istantanee, le prove) vede il debriefing come prima. Si apre da solo solo nel gioco in
    // finestra (rientro_al_tavolo); dal debriefing si riapre col tasto sulla pagina FOTO, rullo VAL
    enum class Rientro : std::uint8_t { chiuso, rapido, sviluppo, tavolo, velina, schema };
    Rientro rientro() const { return rientro_; }
    void rientro_al_tavolo(bool si) { rientro_al_tavolo_ = si; }
    bool materiale_del_volo() const;              // ci sono fotogrammi del ФКП o del «Rakurs»
    void apri_rientro(Rientro passo = Rientro::rapido);
    void chiudi_rientro();                        // al debriefing, sulla pagina FOTO al rullo VAL; salva il tavolo accanto al nastro, se c'è
    const LavoroTavolo& lavoro_tavolo() const { return tavolo_; }
    LavoroTavolo& lavoro_tavolo() { return tavolo_; }
    const DatiTavolo& dati_tavolo() const;
    std::vector<FotoTavolo> foto_del_tavolo() const;   // tutti i fotogrammi, rullo per rullo
    TempiRientro tempi_del_rientro() const;
    double partenza_s() const { return dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2]; }
    std::vector<MarcaTavolo> marche_tavolo() const;    // del pilota, e dell'interprete se è chiamato
    ValoreInformazione valore_informazione() const;
    std::string riga_valore() const;   // 1.5.1: il valore da dire in una riga: gli EEI, l'esito e il voto in ricognizione, se no la formula del nodo 108
    Visti visti_del_volo() const;
    void carica_tavolo(const std::string& file);       // lancia std::runtime_error se non è di questo volo
    void salva_tavolo(const std::string& file) const;
    // il tavolo: il rullo, il fotogramma, la lente (per le prove e le istantanee)
    RulloTavolo rullo_tavolo() const { return rullo_t_; }
    void scegli_foto_tavolo(RulloTavolo r, int fotogramma) { rullo_t_ = r, foto_t_ = fotogramma, elint_t_ = false; }
    int foto_tavolo() const { return foto_t_; }
    void lente_tavolo(double u, double v, int ingrandimento);   // nel fotogramma scelto; 0: niente lente
    void lampo_tavolo(bool si) { lampo_t_ = si; }
    void negativo_tavolo(bool si) { negativo_t_ = si; }
    void elint_tavolo(bool si) { elint_t_ = si; }
    // le righe del rapporto rapido che il modulo offre: i quadrati e le ore dei fotogrammi
    std::vector<std::string> quadrati_rapido() const;
    std::vector<double> ore_rapido() const;
    static constexpr Rettangolo TAVOLO_FOTO = tavolo::FOTO, TAVOLO_STRISCIA = tavolo::STRISCIA;
    Rettangolo riquadro_foto_tavolo() const;           // dove sta il fotogramma scelto, a grandezza di tavolo
    Rettangolo foto_accanto(int verso) const;          // il fotogramma prima (−1) e dopo (1), per le strisce basse; vuoto se non ci sta
    void disegna_valore(Tela& t);                      // il debriefing alla pagina FOTO, rullo VAL, in ogni fase (per --istantanea-tavolo)
    double scala_foto_tavolo() const;

    // --- replay (nodo 8) ---
    // il nastro del volo: parte dal decollo e, a volo finito, ha l'impronta finale, l'esito e il voto
    const RegistroComandi& registro() const { return registro_; }
    // Un volo che segue le regole di una versione di prima (un nastro vecchio, che qui si può riprendere): va nell'intestazione del nastro, se non è
    // questa versione, e chi lo rivede sceglie le regole da lì (nodo 110). Prima di decolla()
    void segue_le_regole_di(const std::string& versione) { versione_regole_ = versione; }
    // Solo per le prove: il nastro a punti, com'era fino alla 1.5.1, dal prossimo decollo
    void registra_a_punti(bool si) { registro_.registra_a_punti(si); }
    std::uint64_t impronta_dati_0730() const { return impronta_dati_0730_; }   // l'impronta dei dati come fino alla 0.73.0 (impronta_dati)
    // Riparte come dopo l'Invio del briefing: stessi dati, interfaccia e difesa del primo decollo (per rigiocare il nastro)
    void decolla();
    // Il piano di volo con cui decollare, invece di quello della missione (dal nastro)
    void imposta_piano(std::vector<VoloProva::Punto> piano) { piano_da_nastro_ = true, piano_ = std::move(piano); }
    // Il carico e l'interfaccia del nastro (0.75): si decolla con quelli, non coi consigliati
    void imposta_decollo(const CaricoMissione& c, const InterfacciaDecollo& i) { decollo_da_nastro_ = true, carico_ = c, interfaccia_ = i; }
    // La schermata del carico (nodo 75): dal briefing, col bottone o col tasto 0 (mfd_tasto_10). Invio decolla, Esc torna al briefing
    const CaricoMissione& carico() const { return carico_; }
    CaricoMissione& carico_scelto() { return carico_; }
    const InterfacciaDecollo& interfaccia() const { return interfaccia_; }
    InterfacciaDecollo& interfaccia_scelta() { return interfaccia_; }
    Data data_missione() const { return data_da_testo(dm_.data); }
    double carburante_al_decollo() const;   // dalla base o già in volo
    void carico_consigliato_di_serie();   // quello della missione, o di baie.toml; con quel che alla data non c'è tolto
    struct RigaCarico {
        std::string sezione, nome, valore;
        bool attiva = true;   // si può cambiare
    };
    std::vector<RigaCarico> righe_carico() const;
    void cambia_riga_carico(int riga, int verso);
    int riga_carico() const { return riga_carico_; }
    static constexpr Rettangolo BOTTONE_CARICO = briefing::CARICO;   // sul tavolo, sopra l'ordine
    static constexpr Rettangolo BOTTONE_CONSIGLIATO = foglio_carico::CONSIGLIATO, BOTTONE_DECOLLA = foglio_carico::DECOLLA, BOTTONE_BRIEFING = foglio_carico::BRIEFING;
    static Rettangolo riga_scheda(int i) { return foglio_carico::riga(i); }   // un clic a sinistra della metà toglie, a destra aggiunge
    // sul briefing: la carta di lavoro in cui si cambia il piano
    static constexpr Rettangolo CARTA_BRIEFING = briefing::CARTA;   // dal livello 1; a tutto il teatro briefing::CARTA_INTERA (vista_briefing().area())
    // i filtri della carta di lavoro: si accendono e si spengono sulla legenda
    enum Filtro { F_CITTA, F_AEROPORTI, F_CENTRALI, F_REPARTI, F_MISSILI, F_DEPOSITI, F_RADAR, F_SAM, F_PORTATE, F_NEMICO, F_NOSTRI, F_CIVILI, F_NOMI, F_RILIEVO, F_RETE, F_RETICOLO, N_FILTRI };
    bool filtro(Filtro f) const { return filtri_[f]; }
    bool legenda_aperta() const { return legenda_aperta_; }
    // Gli ordini: la scheda per scegliere la missione, dai file di data/missioni. Senza, si resta su quella del costruttore
    void apri_scelta();
    void uscita_dei_nastri_vecchi();   // un nastro di prima della 0.70: l'ultimo punto dov'era allora
    struct VoceOrdine {
        std::string file, nome, sommario, difficolta;
        int ordine = 0;
        bool altri_siti = false, guerra = false;
        bool dell_editor = false;   // 0.89.1: dalla cartella delle missioni dell'editor; stanno dopo quelle del gioco
        Conflitto conflitto;   // i gradini a cui è offerta (nodo 85)
        // l'obiettivo: se è già fuori uso non è un ordine da dare, finché non lo riparano
        std::string posto, colonna, luogo;
        std::vector<std::string> primari;
        int mezzi = 0, strutture = 0;
        bool punto = false;
        bool gia_fuori_uso = false;
        double riparato_fra_h = 0.0;
        std::shared_ptr<const DatiMissione> foglio;   // 1.12.0: il foglio com'è nel file, per l'anteprima
    };
    const std::vector<VoceOrdine>& ordini() const { return ordini_; }
    // L'addestramento (nodo 71, app/scena_addestramento.cpp): gli esercizi di data/addestramento e il volo libero. Non sono sortite: il teatro non cambia
    void apri_addestramento();
    const std::vector<VoceOrdine>& esercizi() const { return esercizi_; }   // l'ultimo è il volo libero
    void scegli_esercizio(int i);   // carica quell'esercizio e va al briefing
    int esercizio_scelto() const { return esercizio_scelto_; }
    struct ParametriLibero {
        bool in_volo = false;
        int ora = 1;          // alba, giorno, tramonto, notte
        int meteo = 0;        // 0 quello del teatro; poi i regimi del file del meteo
    };
    ParametriLibero& volo_libero() { return libero_; }
    Rettangolo riga_esercizio(int i) const { return addestramento::esercizio(i, static_cast<int>(esercizi_.size())); }
    static Rettangolo riga_libero(int i) { return addestramento::libero(i); }
    static constexpr Rettangolo BOTTONE_ADDESTRAMENTO = ordini::ADDESTRAMENTO, VAI_ESERCIZIO = addestramento::VAI, TORNA_ESERCIZI = addestramento::TORNA;
    // Lo stato del teatro (nodo 27): con la scheda degli ordini le sortite si seguono, e quel che si rompe resta rotto. Si salva in teatro.txt, accanto ai nastri
    const StatoTeatro& stato_teatro() const { return stato_; }
    void imposta_stato(StatoTeatro s);
    const std::string& avviso_campagna() const { return avviso_campagna_; }   // 1.16.1: da che versione continua la guerra, o dov'è quella di prima
    int ordine_scelto() const { return ordine_scelto_; }
    void scegli_ordine(int i);   // carica quella missione e va al briefing
    const DatiMissione& dati_missione() const { return dm_; }
    // 0.89.1: la scheda è a pagine di otto righe, una per tasto da 1 a 8, e tiene tutti gli ordini, quelli del gioco e dopo quelli dell'editor. Dalla
    // 1.12.0 le righe sono alte uguali, e sotto l'ultima c'è la riga della pagina. `i` è l'indice fra tutti gli ordini: il rettangolo è quello della sua riga sulla sua pagina
    static constexpr int RIGHE_PAGINA_ORDINI = 8;
    Rettangolo riga_ordine(int i) const { return ordini::riga(i % RIGHE_PAGINA_ORDINI); }
    int pagine_ordini() const { return std::max(1, (static_cast<int>(ordini_.size()) + RIGHE_PAGINA_ORDINI - 1) / RIGHE_PAGINA_ORDINI); }
    int pagina_ordini() const { return ordine_scelto_ / RIGHE_PAGINA_ORDINI; }   // la pagina che si vede è quella della riga scelta
    // PagSu e PagGiù (i comandi `bersaglio_prima` e `bersaglio_dopo`), o un clic a sinistra o a destra della riga della pagina: la scelta va
    // sul primo ordine offerto della pagina nuova, o sulla sua prima riga
    void volta_pagina_ordini(int verso);
    static constexpr Rettangolo RIGA_PAGINA_ORDINI = ordini::PAGINA;
    // le scritte di una riga della scheda: il tasto, il numero e il nome; a destra la difficoltà, con «DALL'EDITOR» per le missioni dell'editor
    std::string testo_riga_ordine(int i) const;
    std::string etichetta_ordine(int i) const;
    std::string sommario_ordine(int i) const;   // il sommario, tagliato coi puntini solo se non ci sta (uno dell'editor)
    // 0.89.1: il sommario a penna sotto il voto nel debriefing, a capo sulla larghezza vera del carattere e a pagine, se non ci sta
    static constexpr int RIGA_PAGINA_SOMMARIO_Y = foglio_debriefing::RIGA_SOMMARIO.y;
    struct RigaPenna {
        std::string testo;
        int x = 0, y = 0, larghezza = 0;   // la larghezza che la riga non deve passare
    };
    std::vector<std::vector<RigaPenna>> pagine_sommario() const;
    // 0.91.1 (D77): come si impagina il sommario. Le fasi di un esercizio (la riga del nome, sotto le misure) e il voto; se con le misure non
    // stanno sopra la riga della pagina (es17: 11 fasi, la riga «11. Corsa» finiva sotto «PAG SU E GIÙ»), le fasi vanno a pagine anch'esse:
    // la prima pagina coi numeri del volo e le fasi che ci stanno, le altre dalla cima del foglio. Senza bisogno resta com'era dalla 0.89.1:
    // fasi e voto su ogni pagina, e a pagine solo le righe a penna
    struct ImpaginaFasi {
        std::vector<int> pagina, y;   // di ogni fase: la pagina e la riga del nome
        int pagina_voto = 0, y_voto = 0;   // la riga dell'esito a y_voto + 2, il voto a + 20, il voto cerchiato a + 26
        bool a_pagine = false;
    };
    static constexpr int CIMA_SOMMARIO = foglio_debriefing::CIMA_SOMMARIO, FONDO_FASI = foglio_debriefing::FONDO_FASI, ALTO_VOTO = foglio_debriefing::ALTO_VOTO;
    // pura (per le prove): alte, l'altezza di ogni fase; y0, la riga della prima. a_pagine falso: tutte di seguito sulla prima pagina
    static ImpaginaFasi impagina_fasi(const std::vector<int>& alte, int y0, bool a_pagine);
    struct Sommario {
        ImpaginaFasi fasi;
        std::vector<std::vector<RigaPenna>> penna;   // una voce per pagina, anche vuota
        int py = 0, vy = 0;
        bool cerchio = true;
    };
    Sommario impagina_sommario() const;
    std::vector<int> alte_fasi() const;   // l'altezza di ogni fase dell'esercizio nel sommario: 12, più 10 per riga di misure e 1 se fatta
    // le righe del sommario sull'obiettivo, a macchina: «Tratti validi 0 su 1 (richiamata).», «Bombe: 0 (annullata).» (regola correzione_0891)
    std::string riga_tratti() const;
    // il titolo a macchina del sommario, entro 35 lettere a regola accesa: «missione «Porta aperta», № 9», o senza «missione » se non ci sta
    static std::string titolo_sommario(const std::string& nome, int ordine, bool regola);
    std::string riga_bombe() const;
    int pagina_sommario() const { return pagina_sommario_d_; }
    static constexpr Rettangolo RIGA_PAGINA_SOMMARIO = foglio_debriefing::RIGA_SOMMARIO;
    static constexpr Rettangolo FOTO_PICCOLA = briefing::FOTO;
    static constexpr Rettangolo BOTTONE_LEGENDA = briefing::BOTTONE_LEGENDA, BOTTONE_MATITA = briefing::BOTTONE_MATITA, FOGLIO_LEGENDA = briefing::LEGENDA;
    int forma_matita() const { return matita_; }   // 0 spenta, poi le forme: croce, cerchio, triangolo, tratto
    static Rettangolo riga_legenda(int i) { return briefing::riga_legenda(i); }
    // A volo finito salva il nastro in questa cartella (replay/<missione>_<data>.prz); vuota: non salva
    bool aiuti() const { return opzioni_.aiuti; }
    const Opzioni* opzioni() const override { return &opzioni_; }
    Opzioni& opzioni_gioco() { return opzioni_; }
    PaginaOpzioni* pagina_opzioni() { return pagina_opzioni_.get(); }
    void cambia_uscita() override;
    void proponi_sfumata(int w, int h) override;
    bool proposta_aperta() const { return proposta_w_ > 0; }
    static constexpr Rettangolo RIEMPI = proposta_schermo::RIEMPI, LASCIA = proposta_schermo::LASCIA;
    void cambia_musica() override { opzioni_.musica = !opzioni_.musica; applica_opzioni(); }
    const char* brano() const override;
    // I comandi veri, da main: la pagina delle opzioni li cambia e li salva
    void usa_comandi(ServiziIngressi* s, const Comandi& attuali, const Comandi& serie);
    bool chiede_uscita() const override;   // anche dal volo ripreso in un nastro aperto dal debriefing (1.9.0; scena_libretto.cpp)
    // 1.9.0 (nodo 117; scena_libretto.cpp): il volo in corso si chiude come «CHIUDI IL VOLO», col nastro, la riga del libretto e il teatro avanti. Se la fine
    // era già in arrivo (abbattuto, col sedile) la si aspetta, ma non più di `attesa_s` secondi veri: poi il volo si perde, e lo si dice
    void gioco_chiuso() override { gioco_chiuso(ATTESA_CHIUSURA_S); }
    void gioco_chiuso(double attesa_s);
    static constexpr double ATTESA_CHIUSURA_S = 3.0;
    bool in_cattura() const override { return fase_ == Fase::opzioni && pagina_opzioni_->in_cattura(); }
    void file_ricevuto(const std::string& f) override;   // una missione o un nastro trascinati sulla finestra (0.70)
    bool in_pausa() const { return in_pausa_; }
    void salva_replay_in(std::string cartella) { cartella_replay_ = std::move(cartella); }
    const std::string& ultimo_replay() const { return ultimo_replay_; }   // il file scritto, o vuoto
    // --- 1.9.0 (nodo 117; scena_libretto.cpp, libretto.hpp, fatti_sortita.hpp): il libretto del pilota ---
    // I fatti dell'ultimo volo finito. La riga si scrive solo con la cartella dei replay, cioè solo nel gioco in finestra
    const FattiSortita& fatti_sortita() const { return fatti_sortita_; }
    const ContaVolo& conta_volo() const { return conta_; }
    void raccolta(bool si) { conta_.raccolta(si), raccolta_tel_.raccolta(si); }   // per le prove e le misure
    // --- 1.15.0 (nodo 121; telemetria_volo.hpp): la telemetria della sortita ---
    // Quella del volo com'è adesso; a volo finito, quella che va nel .tel accanto al nastro
    TelemetriaVolo telemetria_adesso() const;
    void scrive_telemetria(bool si) { scrive_tel_ = si; }   // per le prove: il volo è lo stesso col file e senza
    void raccolta_telemetria(bool si) { raccolta_tel_.raccolta(si); }   // idem, senza nemmeno guardare il volo
    const std::string& ultima_telemetria() const { return ultimo_tel_; }   // il file scritto, o vuoto
    void segna_ripreso() { ripreso_ = true, fissa_libretto(); }   // il volo in corso continua da un nastro: da ScenaReplay::riprendi()
    std::string cartella_libretti() const { return cartella_replay_.empty() ? std::string{} : cartella_replay_ + "/libretti"; }
    const std::string& numero_libretto() const { return numero_libretto_; }   // dove va la riga di questo volo; vuoto: non ce n'è ancora nessuno
    // --- 1.10.0 (nodo 118; scena_libretto.cpp, obiettivi.hpp): gli obiettivi ---
    // Le righe `O` che questo volo ha portato: finché il giudizio è aperto sono quelle che darebbe adesso, poi quelle scritte nel libretto. Il giudizio è
    // aperto solo se c'è pellicola da leggere: il tavolo luminoso si può riaprire dal debriefing, e l'esito cambia. Si ferma quando si lascia il debriefing.
    // Un volo ripreso da un nastro non ne dà; se il gioco muore prima, li scrive il volo dopo
    const std::vector<RigaLibretto>& obiettivi_presi() const { return obiettivi_presi_; }
    bool giudizio_fermo() const { return giudizio_fermo_; }
    Quaderno& quaderno();   // 1.14.0
    void quaderno_senza_attese();          // 1.15.0, per le istantanee e le prove: la carta della rotta si aspetta
    bool telemetria_da_rifare() const { return rifacimento_ != nullptr; }   // il nastro si sta rigiocando
    const PossibileInVolo* segno_in_vista() const;   // 1.14.0: il cartellino del segno in volo, se c'è; coll'opzione spenta mai
    const Catalogo* catalogo_obiettivi();   // letto alla prima richiesta; niente se non si legge, e lo si dice una volta su stderr
    // Il volo in corso com'è adesso, per dire quali obiettivi sono ancora possibili (`nel_volo`, obiettivi.hpp). Legge soltanto
    FattiSortita fatti_adesso() const;
    FattiSortita fatti_del_pilota() const;   // 1.14.0: gli stessi, ma solo i campi che si sanno in volo; costa un decimo di millisecondo, non secondi
    const std::string& cartella_dati() const { return dati_; }
    const VistaCarta& vista_briefing() const { return vista_briefing_; }
    const std::vector<double>& limiti_carta() const { return limiti_carta_; }   // x0, y0, x1, y1: la zona della carta, m
    ScenaReplay* replay() { return replay_.get(); }

private:
    void nuova();   // il volo alla partenza, la rotta, una missione nuova; poi il briefing
    void fine_volo();   // chiude il nastro, lo salva, passa al debriefing
    double tensione_giudizio_ = 0.0;   // 1.5.0: la tensione con cui fine_volo ha giudicato il volo, per rigiudicarlo dopo il tavolo
    void comandi_briefing(const ComandiBanco& c);
    std::vector<VoloProva::Punto> piano_originale() const;
    void disegna_briefing(Tela& t);
    // Il debriefing a pagine (scena_debriefing.cpp): sommario, eventi con le figurine, profilo, telemetria, radar, prove. Sotto, per tutte, la linea del tempo
    void disegna_debriefing(Tela& t);
    void debriefing_comandi(const ComandiBanco& c);
    void debriefing_prepara();
    void pagina_sommario(Tela& t);
    void pagina_eventi(Tela& t);
    void pagina_profilo(Tela& t);
    void pagina_telemetria(Tela& t);
    void telemetria_comandi(const ComandiBanco& c);
    const SerieTel* serie_del_volo();        // 1.15.0: la telemetria del volo finito, com'è nel suo .tel; niente se è vuota
    grafici::Asse asse_telemetria() const;
    std::shared_ptr<const SerieTel> serie_d_;
    grafici::Finestra finestra_d_;           // il tratto che si guarda
    int zoom_d_ = 0, scorre_d_ = 0;          // i tasti tenuti
    void pagina_radar(Tela& t);
    void pagina_prove(Tela& t);
    void pagina_verbale(Tela& t);   // 0.84.1 (S10): il verbale dell'intercettazione, riga per riga, coi perché
    void pagina_fascicolo(Tela& t);   // 0.96 (T12): i giorni dopo per versioni, ogni riga con la sua fonte
    int fascicolo_riga_d_ = 0;
    void pagina_foto(Tela& t);        // 1.1.0 (regola fkp_105): i fotogrammi del ФКП in fila, e che cosa se ne poteva leggere, accanto alla verità
    int foto_d_ = 0;
    int rullo_d_ = 0;                 // 1.2.0: quale rullo mostra la pagina FOTO
    void rullo_vuoto(Tela& t, SensoreRakurs s, int y0);   // 1.13.0: la scheda del sensore e il volo fatto, quando il rullo non ha fotogrammi
    void foto_rakurs(Tela& t);        // 1.2.0 (regola rakurs_106): i fotogrammi d'un sensore del «Rakurs», con l'annotazione a margine
    void foto_elint(Tela& t);         // 1.2.0: l'ELINT e l'analisi a terra, con le ellissi sulla carta
    void linguette_rullo(Tela& t);
    void foto_identificazione(Tela& t);   // 1.3.0 (regola fascicolo_107): il rullo ID
    void foto_valore(Tela& t);            // 1.4.0 (regola tavolo_108): il rullo VAL
    int valore_riga_ = 0;
    // 1.4.0: il rientro (scena_tavolo.cpp)
    void passo_rientro(const ComandiBanco& c);
    void disegna_rientro(Tela& t);
    void disegna_rapido(Tela& t);
    void disegna_sviluppo(Tela& t);
    void disegna_tavolo(Tela& t);
    void disegna_velina(Tela& t);
    void disegna_schema(Tela& t);
    void comandi_tavolo(const ComandiBanco& c);
    void comandi_rapido(const ComandiBanco& c);
    void stampa_foto_tavolo(Tela& t, const FotoTavolo& f, Rettangolo r, bool velina) const;
    void disegna_carta_muta(Tela& t, const VistaCarta& v);   // la carta di lavoro senza i segni delle difese e dei reparti
    std::string testo_marca(const MarcaTavolo& m) const;     // «STAZIONE RADAR ×2»
    void segni_tavolo(Tela& t, const FotoTavolo& f, Rettangolo r, double scala, bool velina) const;
    std::vector<std::string> tipi_tavolo() const;      // le sagome del fascicolo, più «esca»
    Rientro rientro_ = Rientro::chiuso;
    bool rientro_al_tavolo_ = false;
    LavoroTavolo tavolo_;
    mutable DatiTavolo dati_tavolo_;
    mutable bool dati_tavolo_letti_ = false;
    RulloTavolo rullo_t_ = RulloTavolo::fkp;
    int foto_t_ = 0;
    bool elint_t_ = false, lampo_t_ = false, negativo_t_ = false;
    double lente_u_ = -1.0, lente_v_ = -1.0;
    int ingr_t_ = 0;                  // 0 senza lente, se no l'ingrandimento
    mutable int disegni_t_ = 0;       // per il lampo: alterna ogni mezzo secondo di disegno (fuori dalla simulazione)
    bool menu_t_ = false;             // il menù della marca
    MarcaTavolo bozza_t_;
    int riga_menu_t_ = 0, riga_rapido_ = 0, campo_rapido_ = 0, dir_x_t_ = 0, dir_y_t_ = 0, velina_t_ = 0;
    std::string avviso_t_;
    // 1.3.0: il fascicolo del bersaglio per il volo che parte (VoloProva::prepara_fascicolo), dalla missione: classe, centro, arrivo
    void prepara_fascicolo();
    void disegna_fascicolo_briefing(Tela& t);
    int fascicolo_b_ = -1;
    std::array<int, 2> foto_f_{};   // 1.12.0: di quanto è scorsa la foto del satellite dal suo centro, se è più larga della finestra
public:
    // 0.96: il fascicolo di questo volo, com'è sulla pagina (le prove lo leggono). Vuoto a regola spenta o prima della fine del volo
    std::vector<RigaFascicolo> fascicolo() const;
    FattiFascicolo fatti_fascicolo() const;
private:
    void disegna_linea_tempo(Tela& t);
    void disegna_figurina(Tela& t, int x, int y, int evento);
    // La scena di un evento si scatta quando succede: nel debriefing il mondo sarebbe già quello di fine volo
    struct ScattoAtteso {
        double t = 0.0;
        std::string testo;
        IconaEvento icona = IconaEvento::scena_aereo;
        int impatto = 0;   // il suo numero fra gli impatti, se è un impatto
    };
    using ChiaveFigurina = std::pair<double, std::string>;
    void figurine_del_volo();   // ne scatta al massimo una per passo
    std::vector<std::uint8_t> scatta_figurina(const ScattoAtteso& s, bool dal_vivo);
    std::deque<ScattoAtteso> scatti_attesi_;
    std::map<ChiaveFigurina, std::vector<std::uint8_t>> figurine_;
    std::size_t visti_missione_ = 0, visti_registro_ = 0;
    int impatti_visti_ = 0;
    bool guerra_forzata_ = false;
    // 0.88: gli eventi di teatro della sortita
    EventiTeatro eventi_;
    DatiEventi dati_eventi_;
    bool dati_eventi_letti_ = false;
    DatiFascicolo dati_fascicolo_;          // 0.96
    bool dati_fascicolo_letti_ = false;
    EventiFascicolo eventi_096_;
    std::vector<std::string> eventi_forzati_, righe_evento_;
    int giorno_volo_ = 290;
    bool previsto_fatto_ = false;                     // 0.94: il traffico previsto di questo decollo è già calcolato
    std::vector<std::string> righe_previsto_;
    void prepara_eventi(int giorno, Gradino gradino, int sortite);   // genera gli eventi, dà gli ordini al volo, scrive le righe a matita
    // 0.91: la quota del rifornimento fuori dalle nubi del giorno all'ora dell'incontro (secondi dalla mezzanotte): q0 se è libera; se no
    // 500 m sopra o sotto, poi 1000…, fra 2000 e 6000 (docs/11 §4.3); −1 se non c'è un livello libero
    double quota_libera(int giorno, double ora_s, double q0) const;
    void prepara_cisterna(int giorno, int sortite, std::uint64_t seme_sortita, std::vector<OrdineVolo>& ordini);   // 0.91: la cisterna e l'appuntamento
    Gradino situazione_ = Gradino::guerra_fredda;
    bool foglio_regole_ = false;   // sul briefing: il foglio 2 dell'ordine, con le regole di quella notte
    int dir_situazione_ = 0;
    Qualita avversario_ = Qualita::di_linea;   // 0.92: la riga AVVERSARIO della scheda
    int riga_testa_ = 0, dir_riga_testa_ = 0;
    struct EventoAnalisi {
        double t = 0.0;
        std::string testo;
        ClasseEvento classe;
    };
    std::vector<EventoAnalisi> eventi_d_;
    int pagina_d_ = 0, evento_d_ = 0, prima_riga_d_ = 0, dir_x_d_ = 0, dir_y_d_ = 0, verbale_riga_d_ = 0, pagina_sommario_d_ = 0;
    void disegna_penna_sommario(Tela& t, const Sommario& so);   // la pagina di righe a penna che si vede, e sotto la riga della pagina se sono più d'una
    // la carta di lavoro nel rettangolo r: suolo e curve, rotta, minacce; nel debriefing anche il volo e le scoperte
    void disegna_carta(Tela& t, const VistaCarta& v, bool debriefing);
    void disegna_legenda(Tela& t);
    void disegna_scelta(Tela& t);
    // 1.12.0 (nodo 114, scena_ordini.cpp): l'anteprima dell'ordine scelto, e i pezzi che servono anche alla partita veloce e all'addestramento
    void disegna_anteprima_ordine(Tela& t);
    void disegna_cartina(Tela& t, FoglioCarta& c, const Rettangolo& r, const std::vector<VoloProva::Punto>& rotta, const std::array<double, 2>& partenza, bool base);
    void disegna_fascia_luce(Tela& t, const Rettangolo& r, int giorno, double ora, bool scritte = true);
    static std::string luce_in_parole(int giorno, double ora);
    static std::vector<std::string> punto_dell_ordine(const std::vector<std::string>& righe, const std::string& nome);
    CaricoMissione carico_consigliato_per(const DatiMissione& d, Gradino g) const;
    std::string carico_in_parole(const CaricoMissione& c) const;
    FoglioCarta cartina_ordini_, cartina_rapida_, cartina_esercizi_, foglio_fascicolo_;
    // 1.12.0 (scena_briefing.cpp): i pezzi del tavolo, e il profilo della rotta (profilo_rotta.hpp), rifatto solo quando la rotta cambia
    void disegna_ordine(Tela& t);
    void disegna_appunti(Tela& t);
    void disegna_piano(Tela& t, const Rettangolo& r);
    void disegna_foto_briefing(Tela& t);
    void disegna_profilo(Tela& t);
    void disegna_comando(Tela& t);
    void disegna_cartoncino(Tela& t);
    std::vector<std::string> righe_appunti() const;
public:
    std::vector<RadarNoto> radar_noti() const;   // quelli che la carta del briefing segna, dove li segna
    const ProfiloRotta& profilo_rotta();
private:
    ProfiloRotta profilo_;
    std::vector<std::uint8_t> foto_g_;   // la foto ingrandita: ripresa di nuovo, più fitta, la prima volta che si apre
    int foto_gw_ = 0, foto_gh_ = 0;
    void sviluppa_foto(std::vector<std::uint8_t>& f, int w, int h);
    std::array<double, 3> centro_foto_{};
    bool foto_c_e_ = false;
    void passo_addestramento(const ComandiBanco& c);
    void disegna_addestramento(Tela& t);
    void disegna_striscia_esercizio(Tela& t);   // in volo: la fase, il compito e le misure
    void disegna_striscia_compiti(Tela& t);     // 0.87: lo stesso per i tratti d'un compito senza bombe
    int passo_pellicola() const;                 // 1.13.0: le miniature sulla pellicola, per il disegno e per il clic
    int viste_pellicola() const;
    double tempo_al_puntatore() const;           // 1.13.0: il momento del volo sotto il mouse, sui grafici del debriefing; −1 fuori
    void disegna_cursori(Tela& t, int y0, int y1);
    void valori_ai_cursori(Tela& t, int y, const std::function<std::string(const CampioneVolo&)>& valore);
    void tabella_oggetti(Tela& t, const std::vector<OggettoFkp>& oggetti, int tutti, const std::string& nessuno, const Rettangolo& r);
    void pagina_distanze(Tela& t);              // 0.87: nel debriefing, la tabella delle distanze di scoperta al posto delle strisce dei radar
    std::string scrivi_volo_libero();           // il file del volo libero, coi parametri scelti
    std::vector<VoceOrdine> esercizi_;
    std::vector<DatiEsercizio> fasi_esercizi_;   // per la scheda accanto alla lista: le fasi e le soglie
    int esercizio_scelto_ = 0, dir_esercizi_ = 0;
    ParametriLibero libero_;
    bool da_addestramento_ = false;   // dal debriefing si torna agli esercizi
    bool stato_esercizio_ = false;    // il volo ha il teatro vuoto dell'addestramento: al prossimo ordine va rimesso quello vero
    // La partita veloce e l'editor (nodo 64, app/scena_editor.cpp)
    void passo_rapida(const ComandiBanco& c);
    void disegna_rapida(Tela& t);
    const DatiMissione* anteprima_rapida();   // 1.12.0: il foglio di quel codice, rifatto quando il codice cambia; niente se non si può
    std::string codice_anteprima_, rapida_no_;
    std::shared_ptr<const DatiMissione> foglio_rapida_;
    void apri_editor(const std::string& file);
    void aggiorna_editor();
    void passo_editor(const ComandiBanco& c);
    void disegna_piano_editor(Tela& t);   // 1.13.0: le tratte accanto al teatro intero
    void disegna_editor(Tela& t);
    void ricalcola_tempi();
    std::vector<std::string> verifica_editor() const;
    std::string salva_editor();
    std::string cartella_missioni() const;
    void apri_file(const std::string& file);
    // 0.70: il bersaglio fra quelli veri del teatro, il testo dell'ordine, lo scambio
    void scegli_bersaglio(int verso);
    void passo_testo(const ComandiBanco& c);
    void disegna_testo(Tela& t);
    void scrivi(bool si);
    std::string importa_missione(const std::string& testo);   // la controlla e la mette fra quelle dell'editor; lancia std::runtime_error
    ServiziIngressi* servizi_ = nullptr;
    std::vector<Bersaglio> ed_bersagli_;
    int ed_bersaglio_ = -1, ed_riga_ = 0;   // la riga del testo: −1 il nome, poi quelle dell'ordine
    bool ed_scrive_ = false;
    ParametriRapida rapida_;
    std::string ed_file_, ed_messaggio_;
    int ed_scelto_ = -1, rapida_riga_ = 0;
    int ed_vertice_ = -1;   // 0.93: il vertice della zona delle operazioni scelto sulla carta dell'editor
    void zona_di_serie(DatiMissione& d) const;   // 0.93: la zona di data/scenari/zona_operazioni.toml, se il foglio non ne ha una
    VistaCarta vista_editor_;
    DatiMissione ed_;   // la missione com'è nel foglio dell'editor: senza gli anticipi del decollo
    static constexpr Rettangolo CARTA_EDITOR = editor::CARTA, BOTTONE_VELOCE = ordini::VELOCE, BOTTONE_EDITOR = ordini::EDITOR;
    void applica_partenza();   // dalla base o in aria: partenza e tempi del piano
    bool da_base_ = false, partenza_salvata_ = false, piano_da_nastro_ = false;
    double partenza_carta_[4] = {}, finestra_carta_ = 0.0, anticipo_piano_ = 0.0;
    std::vector<double> tempi_carta_;
    void prepara_missione();   // tutto quel che dipende dalla missione: la zona della carta, il piano, la foto; poi nuova()
    void scrivi_chiaro(Tela& t, const Carattere& f, int x, int y, const std::string& testo, std::uint8_t colore) const;   // col bordo color carta
    bool luogo_visibile(const Luogo& l) const;
    VistaCarta vista_iniziale(const Rettangolo& r) const;
    static double curve_lavoro_m(const VistaCarta& v);
    void scrivi(Tela& t, int x, int y, const std::string& riga, std::uint64_t seme, bool penna = false) const;

    std::string dati_, nome_missione_;
    std::string file_missione_, testo_missione_;   // origine di dm_: file oppure testo originale del nastro
    bool tensione_alzata_ = false;   // il volo ha la tensione delle forze della missione, non quella del teatro
    DatiMissione dm_;
    RegolazioniBrandeggio regolazioni_;
    RegistroComandi registro_;
    std::string versione_regole_;
    std::vector<VoloProva::Punto> piano_;   // la rotta del prossimo decollo: quella della missione, cambiata nel briefing
    CaricoMissione carico_;                 // il carico del prossimo decollo: il consigliato, cambiato nella schermata del carico
    InterfacciaDecollo interfaccia_;
    bool decollo_da_nastro_ = false;
    int riga_carico_ = 0, dir_carico_ = 0;
    void passo_carico(const ComandiBanco& c);
    void disegna_carico(Tela& t);
    // 1.12.0 (nodo 114): la pianta del velivolo con le baie aperte e quel che è appeso, dai modelli del gioco (disegno_modello.hpp), disegnati una volta sola
    void disegna_pianta_carico(Tela& t, double dx, double dy);
    const DisegnoModello& disegno_dell_arma(const std::string& id, bool pianta, double punti_m);
    std::map<std::string, DisegnoModello> disegni_carico_;
    bool data_del_foglio_ = false;           // si vola il giorno della `data` del file (gli esercizi, dalla 0.73.1)
    std::uint64_t impronta_dati_0730_ = 0;   // prima di impronta_dati_, che la riempie: come la calcolava la 0.73.0, per i nastri di prima
    std::uint64_t impronta_dati_ = 0;
    mutable double azione_fino_s_ = -1.0;   // solo per la musica: fuori dalla simulazione
    std::string cartella_replay_, ultimo_replay_;
    // 1.9.0: il libretto (scena_libretto.cpp). Fuori dall'impronta e dal nastro
    void raccogli_libretto(const std::optional<FattiVolo>& fatti);   // a volo giudicato, prima che il teatro vada avanti
    FattiSortita raccogli(const std::string& chiave, const FattiVolo* fatti, std::optional<Negabilita> adesso = {}) const;
    void scrivi_libretto(const std::string& quando);
    void rettifica_libretto();   // il tavolo ha cambiato qualcosa
    ContaVolo conta_;
    RaccoltaTelemetria raccolta_tel_;   // 1.15.0: come ContaVolo, guarda soltanto
    double passo_volo_s_ = 1.0 / 60.0;
    bool scrive_tel_ = true;
    std::string ultimo_tel_;
    void scrivi_telemetria();
    bool ripreso_ = false;
    FattiSortita fatti_sortita_;
    std::string numero_libretto_;   // il libretto in uso al decollo
    bool nel_libretto_ = false;     // la riga di questo volo c'è
    void fissa_libretto();
    void segna_obiettivi(bool fermo);   // 1.10.0: li valuta; col giudizio fermo scrive le righe O
    bool giudizio_aperto() const;       // il tavolo luminoso può ancora cambiarlo
    std::unique_ptr<const Catalogo> catalogo_;
    bool catalogo_provato_ = false, giudizio_fermo_ = false;
    std::vector<RigaLibretto> obiettivi_presi_;
    // Le opzioni e la loro pagina, che si apre dalla scheda degli ordini
    Opzioni opzioni_, opzioni_serie_;
    std::unique_ptr<PaginaOpzioni> pagina_opzioni_;
    Puntatore puntatore_opzioni_, punto_d_;   // punto_d_: il mouse sul debriefing, per i valori dei grafici
    int avviso_aiuti_ = 0;   // quanti fotogrammi resta scritto
    Comandi comandi_;
    // La proposta di SFUMATA (scena_missione_schermo.cpp): sopra gli ordini, finché non si risponde
    void comandi_proposta(const ComandiBanco& c);
    void rispondi_proposta(bool riempi);
    void disegna_proposta(Tela& t);
    int proposta_w_ = 0, proposta_h_ = 0, dir_proposta_ = 0;
    bool proposta_riempi_ = true;
    // La pausa: il volo non fa passi, quindi il nastro e la missione non vedono niente
    bool in_pausa_ = false, chiede_uscita_ = false, chiudi_volo_ = false;
    bool grilletto_arma_tenuto_ = false;   // il grilletto unico al passo prima (0.79)
    int riga_pausa_ = 0, dir_pausa_ = 0;
    Fase torna_da_opzioni_ = Fase::scelta;
    void comandi_pausa(const ComandiBanco& c);
    void disegna_pausa(Tela& t);
    void cambia_aiuti();
    void carica_opzioni();
    void applica_opzioni();   // a chi le usa, e sul file
    void disegna_opzioni(Tela& t);
    // 1.12.0 (scena_opzioni.cpp): la finestra sul gioco delle schede GRAFICA e IMMAGINE. Il suo volo non è quello della missione
    void disegna_anteprima_opzioni(Tela& t, const std::string& voce);
    const Palette& palette_opzioni() const;
    std::shared_ptr<AnteprimaOpzioni> anteprima_;
    static constexpr Rettangolo RIGA_OPZIONI = ordini::OPZIONI;
    std::vector<double> limiti_carta_;
    VistaCarta vista_briefing_;
    std::unique_ptr<ScenaReplay> replay_;
    std::unique_ptr<ScenaReplay> rifacimento_;   // 1.15.0: il nastro da cui si rifà una telemetria, rigiocato senza mostrarlo
    std::unique_ptr<VoloProva> volo_;
    std::unique_ptr<Missione> missione_;
    Fase fase_ = Fase::briefing;
    // --- 1.14.0 (nodo 120; scena_quaderno.cpp, quaderno.hpp, segno_volo.hpp): il quaderno del pilota ---
    void apri_quaderno(Fase da);
    void passo_quaderno(const ComandiBanco& c);
    void chiudi_replay();                     // al debriefing, o alla scheda della sortita da cui si era aperto
    bool volo_al_tavolo() const;              // il giudizio del volo del debriefing può ancora cambiare: non se ne dice niente
    void passo_cartoncini(const ComandiBanco& c);
    int cartoncino_di_adesso() const;         // −1: nessuno; dopo il terzo, «e altri N»
    std::string cartoncino_in_vista() const;  // l'identificativo dell'obiettivo
    void disegna_cartoncini(Tela& t);
    std::string richiamo_libretto() const;    // sul piede del debriefing
    const std::vector<PossibileInVolo>* possibili_adesso();
    void passo_segno();
    void segno_da_capo();                     // a ogni decollo
    void disegna_segno(Tela& t);
    void disegna_possibili(Tela& t);
    void suoni_di_carta(StatoSuoni& s);
    std::unique_ptr<Quaderno> quaderno_;      // nasce alla prima apertura, e ricorda dov'era
    Fase torna_da_quaderno_ = Fase::scelta;
    bool replay_dal_quaderno_ = false;
    std::unique_ptr<Valutazione> prima_del_volo_;
    std::vector<PossibileInVolo> possibili_;
    std::unique_ptr<SegnoInVolo> segno_;
    long segno_passi_ = 0, cartoncini_passi_ = 0;
    int fruscii_ = 0;
    Palette carta_;
    Carattere macchina_, stampino_, b7_, b10_, b10i_, a14_, cifre5_;
    FoglioCarta foglio_;
    std::array<bool, N_FILTRI> filtri_ = [] {
        std::array<bool, N_FILTRI> a{};
        a.fill(true);
        return a;
    }();
    bool legenda_aperta_ = false;
    std::vector<VoceOrdine> ordini_;
    StatoTeatro stato_;
    bool chiede_nuova_guerra_ = false;
    void aggiorna_ordini();
    void applica_quando();   // l'ordine e la data all'ora di guerra
    void salva_stato();
    void carica_stato();
    // 1.16.1 (D118, app/campagna.hpp): la guerra di un'altra versione continua, e quel che non si riporta si dice e si conserva
    std::string avviso_campagna_;        // la riga sulla scheda degli ordini, finché non se ne apre uno
    bool avviso_dato_ = false;           // una volta per avvio
    bool avviso_rosso_ = false;          // qualcosa non si è riportato
    bool campagna_da_copiare_ = false;   // teatro.txt non si è letto per intero e non ce n'è ancora una copia: non ci si scrive sopra
    std::string versione_campagna_;
    std::string copia_campagna();        // la fa, e ne dà il nome; vuoto se non ci riesce
    int ordine_scelto_ = 0;
    int matita_ = 0;
    std::vector<std::uint8_t> legno_;   // il tavolo, grande quanto la tela
    bool foto_grande_ = false;
    std::vector<std::uint8_t> foto_;    // la foto di ricognizione, già nella rampa della foto
    int foto_w_ = 0, foto_h_ = 0;
    double bx0_ = 0, by0_ = 0, bx1_ = 0, by1_ = 0;   // la zona della carta nel piano locale, m
    std::uint64_t passi_ = 0;
};

}  // namespace prizrak
