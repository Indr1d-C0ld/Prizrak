#pragma once
// La difesa aerea della slice (nodi 4 e 5): siti con i loro modelli (data/siti, data/modelli), radar ai ruoli
// (data/radar), catena d'ingaggio dell'I-HAWK (scoperta, valutazione, acquisizione dell'HPI, aggancio, pronto al
// lancio) coi tempi dello scenario (data/scenari), i MIM-23B dai lanciatori della sezione (data/armi/mim23b.toml),
// guidati finché il loro HPI illumina il Prizrak, l'esito sul Prizrak (data/danni/prizrak.toml), i danni al sito per
// ruolo (data/danni/sito_ihawk.toml) e ciò che riceve l'avvisatore SPO-15 «Beryoza» del Prizrak.
// Deterministica: avanza col passo della simulazione, estrazioni dal seme dello scenario.

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "danni_mondo.hpp"
#include "grafica/modello.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/radar.hpp"

namespace prizrak {

class Terreno;
class SchemaNato;
class Contromisure;
enum class StatoArmi : std::uint8_t;   // app/nato.hpp

enum class StatoBatteria : std::uint8_t { riposo, scoperta, valutazione, acquisizione, aggancio, lancio };
const char* nome_stato(StatoBatteria s);

// Avvisatore SPO-15 (dossier 02 §4.1; data/sensori/spo15.toml se c'è)
struct DatiBeryoza {
    double f_min_ghz = 4.4, f_max_ghz = 10.0;
    double sensibilita_dbm = -45.0;      // impulsi
    double sensibilita_cw_dbm = -60.0;   // onda continua (integrazione lunga)
    double guadagno_dbi = 0.0, perdite_db = 3.0;
    double el_min_deg = -30.0;
    double dinamica_db = 30.0, passo_db = 2.0;
    double el_max_deg = 30.0;
    // 0.104.1 (regola d93_01041, D93): la cartuccia del teatro, il nome del radar (DatiRadar::nome) e la sigla del pannello, indice in SIGLE
    static constexpr const char* SIGLE[6] = {"CAC", "LUN", "MED", "COR", "SCO", "ALT"};
    std::vector<std::pair<std::string, int>> cartuccia;
    int sigla(const std::string& radar) const;   // −1: non sta nella cartuccia, nessuna sigla
    static DatiBeryoza carica(const std::string& percorso);
};

// Il Relyef del Prizrak (data/sensori/relyef.toml) e chi lo ascolta (scenario, [[ascolto]]): dossier 06 §6.1, tutto STIMA
struct DatiRelyef {
    double f_ghz = 13.3, potenza_w = 100.0, guadagno_dbi = 30.0, lobo_mezzo_deg = 15.0, asse_giu_deg = 5.0, lobi_laterali_db = -25.0, dietro_db = -40.0, perdite_db = 3.0;
    static DatiRelyef carica(const std::string& percorso);
    double guadagno(double avanti, double destra, double giu) const;   // verso quella direzione, negli assi dell'aereo, versore
};
struct Ascoltatore {
    std::string nome;
    double x = 0, y = 0, z = 0, s_min_dbm = -60.0, guadagno_dbi = 10.0, identifica_s = 5.0;
    double sentito_s = 0.0, ultimo_t = -1e9;
    bool sente = false, identificato = false;
    std::string cosa;   // che cosa ha sentito quando ha identificato: «il Relyef», «il radar meteo»… (0.72.6)
    // 0.80: il radar aria-aria del Prizrak ha il suo conto, perché è una prova per conto suo: quanti secondi, quanti in aggancio
    double radar_s = 0.0, radar_aggancio_s = 0.0;
    bool radar_identificato = false;
    // 0.83: il disturbatore di bordo, anche lui col suo conto
    double disturbo_s = 0.0;
    bool disturbo_identificato = false;
};
// Il radar aria-aria del Prizrak in emissione (0.80, 08 §6.1): la potenza di picco, e il guadagno verso un punto del mondo (il lobo principale dove
// il fascio guarda, i laterali altrove). Lo dà il Prizrak prima del passo; chi ascolta usa la stessa formula a una via degli altri emettitori
struct EmissioneBordo {
    double f_ghz = 9.5, potenza_w = 5000.0, perdite_db = 3.0;
    bool aggancio = false;
    std::function<double(double, double, double)> guadagno_dbi;
};

// Una minaccia come la mostra la Beryoza in questo passo
struct Contatto {
    int radar = 0;              // indice in radar(), o −1 per i radar che si muovono (caccia, SAM, E-3)
    TipoRadar genere = TipoRadar::rotante;   // dai dati del radar, anche di quelli che si muovono: MED o SCO sull'SPO-15 (0.72.7)
    double rilevamento = 0.0;   // gradi rispetto alla prua, positivo a destra (con l'errore dell'apparato)
    double livello_db = 0.0;    // sopra la soglia
    bool aggancio = false;      // illuminatore in inseguimento su di noi
    char tipo = 0;              // lettera della libreria (П З Х Н F С) o 0
    std::int8_t sigla = -1;     // 0.104.1 (regola d93_01041): la sigla dalla cartuccia, indice in DatiBeryoza::SIGLE, o −1. Solo per il disegno
};

// Ciò che è successo in un passo, per gli effetti e per la scena
// colpito_altro (0.82, B10): il missile è scoppiato vicino a un altro aereo, quello che il suo illuminatore teneva per sbaglio: `elemento` è l'id dell'aereo
// colpito_ingaggiato (0.102, regola rete_102): il missile è scoppiato vicino all'aereo che la batteria aveva ingaggiato perché non identificato come
// amico (non un'eco sbagliata: una scelta). `elemento` è l'id dell'aereo
enum class TipoEvento : std::uint8_t { lancio, scoppio, abbattuto, danneggiato, distrutto_elemento, danneggiato_elemento, colpito_altro, colpito_ingaggiato };
struct EventoDifesa {
    TipoEvento tipo = TipoEvento::lancio;
    double x = 0, y = 0, z = 0;
    double distanza = 0.0;   // scoppio: distanza dal Prizrak
    int elemento = -1;       // per gli elementi del sito: indice in elementi()
    int altro = 0;           // 0.102: lancio contro un altro aereo, per scelta: il suo id. 0: contro il Prizrak (o l'eco presa per lui)
};

// Un elemento di un sito, col suo stato di danno
struct ElementoSito {
    std::size_t istanza = 0;
    int radar = -1;            // indice in radar(), o −1
    std::string ruolo, nome;
    int batteria = -1;         // la batteria I-HAWK di cui fa parte, o −1 (i TPS-43E); la 0 è quella della missione
    std::string posto;         // il sito, se è un altro del teatro; vuoto per quelli della missione
    int sezione = -1;          // lanciatori: l'elemento HPI della loro sezione (il più vicino)
    int missili = 0;           // lanciatori: missili sulle rotaie
    bool distrutto = false, danneggiato = false;
    std::vector<StatoComponente> componenti;   // dal nodo 74: lo stato di ogni componente della sua sagoma
    bool munizioni = false;    // dal nodo 74: colpite (un missile che brucia sulla rampa)
    // 0.104.1 (regola d93_01041, D93): il generatore che lo alimenta (indice in elementi(), o −1), dai nomi della pianta (STIMA); fermo il
    // generatore, l'elemento resta senza corrente: il suo radar si spegne e non si riaccende, e un HPI senza corrente non ingaggia
    int alimentato_da = -1;
    bool senza_corrente = false;
    // 1.5.0 (regola ricognizione_109): un'esca fredda al posto del pezzo vero, solo nella missione che lo dice (Occhio della Rhön): la forma del
    // lanciatore, niente missili, niente generatore (fai_esca)
    bool esca = false;
};

// Un MIM-23B in volo, con l'HPI che lo guida
struct MissileHawk {
    Ordigno o;
    int hpi = -1;              // indice in radar()
    int lanciatore = -1;       // indice in elementi()
    int bersaglio = 0;         // 0.82 (B10): l'id di chi l'illuminatore teneva al lancio; 0: il Prizrak, come sempre
    bool voluto = false;       // 0.102: quel bersaglio la batteria l'ha scelto (non identificato come amico), non è un'eco presa per sbaglio
};

// --- 0.102 (regola rete_102; dossier 39 §4, §5, §6 strada b): l'identità che scende dal centro alla batteria ---
// La batteria non correla coi piani di volo: riceve dal centro (CRC, poi battaglione su TADIL-B, poi batteria su ATDL-1 [A]) un simbolo d'amico, di
// sconosciuto o di ostile, e ha di suo soltanto l'IFF [A]. Senza collegamento va in autonomo e vede solo il proprio IFF [A]
enum class IdentitaRete : std::uint8_t { sconosciuto, amico, ostile };
const char* nome_identita(IdentitaRete i);

// I numeri del collegamento (data/scenari/<scenario>.toml, [rete]). Nessuno ha una fonte diretta: i ritardi reali fra centro e batteria non si sono
// trovati (dossier 39 §6, «che cosa resta senza fonte»)
struct DatiRete {
    std::array<double, 2> ritardo_s{15.0, 60.0};              // dal centro alla batteria: STIMA, dossier 04 §6.4 e 30 §7 («ordine ai SAM: 15–60 s»)
    double interruzione_media_s = 28800.0;                    // fra un'interruzione e la successiva, per batteria: STIMA senza fonte (la rete dati non ha riserva [A]; quanto spesso cade non si sa)
    std::array<double, 2> interruzione_durata_s{60.0, 300.0}; // quanto dura: STIMA senza fonte
    std::vector<std::vector<std::array<double, 2>>> corridoi; // MRR/LLTR: poligoni nel piano locale, dentro si resta in WEAPONS TIGHT [A]. Di serie nessuno: i corridoi veri del 1986 non si sono trovati
};

// Ciò che il centro sa d'una traccia in questo secondo, per chi la porta alle batterie. `id`: il numero di traccia sul collegamento (nel motore,
// l'id interno); `amico`: correlata col piano di volo o con una risposta al secondario; `nota`: la sapeva già da prima del volo (nessun ritardo)
struct IdentitaCentro {
    int id = 0;
    bool amico = false, nota = false;
};

// Che cosa è successo sul collegamento e alle tracce degli altri aerei, per il debriefing
struct FattoRete {
    enum class Tipo : std::uint8_t { perso, ritrovato, lancio_su_altro, cessato };
    Tipo tipo = Tipo::perso;
    double t = 0.0;
    int batteria = -1, id = 0;
    std::string perche;
};

// Dove è scoppiata una bomba rispetto al confine interno (0.73.1). Di serie: a ovest, lontano dalla linea, come ogni bomba fino alla 0.73.0
struct LatoColpo {
    bool est = false;
    double dal_confine_m = 1e18;
};

class DifesaAerea {
public:
    // cartella dati e file dello scenario; lancia std::runtime_error se mancano i file
    DifesaAerea(const std::string& dati, const std::string& scenario, const Terreno& terreno, bool altri_siti = false, const std::map<std::string, std::array<double, 2>>* spostati = nullptr);

    // tutti: quel che c'è nel cielo, il Prizrak compreso (nodo 49); nullptr: lui solo
    void passo(double t, double dt, const BersaglioRadar& prizrak, const FirmaRadar& firma, double prua_prizrak,
               double rollio_prizrak, const std::vector<BersaglioRadar>* tutti = nullptr);

    const std::vector<Istanza>& istanze() const { return istanze_; }
    const std::vector<std::unique_ptr<Radar>>& radar() const { return radar_; }
    const std::vector<Contatto>& beryoza() const { return contatti_; }
    const DatiBeryoza& dati_beryoza() const { return beryoza_; }   // 0.94: per il lampo del radar meteo dei civili (solo disegno)
    const std::vector<ElementoSito>& elementi() const { return elementi_; }
    // 1.5.0: quel pezzo della batteria della missione è un'esca fredda (niente missili). Vero se c'era
    bool fai_esca(const std::string& nome);
    bool esca_istanza(std::size_t istanza) const;   // l'istanza è un'esca
    const std::vector<MissileHawk>& missili() const { return missili_; }   // in volo
    const std::vector<EventoDifesa>& eventi() const { return eventi_; }    // dall'ultima volta che si sono consumati
    void consuma_eventi() { eventi_.clear(); }
    int missili_lanciati() const { return lanciati_; }
    // Il Relyef acceso, deciso dal Prizrak prima del passo. Chi lo sente non lo dice al Prizrak: lo si legge solo nel debriefing
    void relyef(bool acceso) { relyef_acceso_ = acceso; }
    void radar_mobili(std::vector<const Radar*> r) { radar_mobili_ = std::move(r); }   // sui caccia: la Beryoza sente anche loro
    void radar_aerei(std::vector<const Radar*> r) { radar_aerei_ = std::move(r); }     // sull'E-3 (nodo 72): la traccia va al centro
    void radioaltimetro(bool acceso) { radioalt_acceso_ = acceso; }
    void doppler(bool acceso) { doppler_acceso_ = acceso; }
    void radar_meteo(bool acceso, double az_gradi, bool ridotta) { meteo_acceso_ = acceso, meteo_az_ = az_gradi, meteo_ridotta_ = ridotta; }   // il fascio spazza: az rispetto alla prua
    void rsbn(bool acceso) { rsbn_acceso_ = acceso; }
    void iff(bool interroga) { iff_acceso_ = interroga; }   // l'interrogazione Parol' in corso (0.78): un emettitore in più per chi ascolta
    void radar_bordo(std::optional<EmissioneBordo> e) { radar_bordo_ = std::move(e); }   // il radar aria-aria in emissione (0.80); niente: spento o zitto
    // 0.83 (regola contromisure_083): il disturbatore che emette è un emettitore in più per chi ascolta (06 §6.4); e se ha rotto l'aggancio
    // dell'HPI la batteria non lo tiene, salvo puntare la sorgente del disturbo finché emette (home-on-jam, 06 §6.5). nullptr e niente: come prima
    void disturbo(std::optional<EmissioneBordo> e) { disturbo_ = std::move(e); }
    void contromisure(const Contromisure* c) {
        cm_ = c;
        for (auto& r : radar_) r->celle_inseguimento(c ? 300 : 0, c ? 399 : -1);   // le nubi di chaff nella cella degli illuminatori
    }
    const std::vector<Ascoltatore>& ascoltatori() const { return ascolto_; }
    // La vista (dossier 07 §5.2, modello di Andrews): chi sta in una batteria guarda il cielo. Una volta al secondo, con la luce sul Prizrak, la visibilità e chi copre la linea.
    // Chi lo vede lo dice alla batteria: allerta e punto, come i due ascoltatori. Il pilota non lo sa: lo legge nel debriefing
    void scia(double area_m2) { vista_scia_m2_ = area_m2; }   // la scia del Prizrak, vista da chi guarda: dossier 07 §4.5
    void luci_bordo(double area_m2) { vista_luci_m2_ = area_m2; }   // di notte, le luci accese: come la fiamma, non chiedono contrasto
    // La vampata del cannone e i traccianti (0.79, 08 §6.1): di notte una luce in più per chi guarda, come le luci di bordo, finché dura. Zero: niente,
    // e il conto resta bit per bit quello di prima. Chi vede il Prizrak mentre c'è la vampata ha visto la raffica: resta scritto
    void vampata(double area_m2) { vista_vampata_m2_ = area_m2; }
    int vampate_viste() const { return static_cast<int>(chi_vampata_.size()); }
    const std::vector<std::string>& chi_ha_visto_la_vampata() const { return chi_vampata_; }
    // Il rumore della raffica (0.79, 08 §6.1): un canale «udito» per le batterie e per le colonne NATO. Chi sta entro la portata dal punto dello
    // sparo la sente e lo dice: allerta, come per chi vede. Restituisce quanti l'hanno sentita adesso; i nomi restano, una volta sola
    struct OcchiColonna;
    int senti_raffica(double t, double x, double y, double z, double portata_m, const std::vector<OcchiColonna>& colonne);
    const std::vector<std::string>& chi_ha_sentito() const { return chi_sentito_; }
    // Le colonne NATO guardano anch'esse (dossier 07 §5.2): dalla testa, con meno occhi di una batteria; il messaggio ci mette di più. Il posto è la testa, il nome la colonna
    struct OcchiColonna {
        std::string nome;
        double x = 0, y = 0, z = 0;
    };
    void osserva_colonne(double t, double dt, const std::vector<OcchiColonna>& chi, const BersaglioRadar& p, double lux, double visibilita_m, bool postbruciatore, bool notte, const std::function<bool(double, double, double, double, double, double)>& nube);
    void osserva(double t, double dt, const BersaglioRadar& p, double lux, double visibilita_m, bool postbruciatore, bool notte, const std::function<bool(double, double, double, double, double, double)>& nube);
    // Il missile del Prizrak in volo (0.77, 08 §6.1): la fiamma del motore e il fumo della scia si vedono come il Prizrak, con Andrews, da chi sta nelle
    // batterie. Chi lo vede lo dice alla batteria: allerta. Una volta al secondo per missile; `fiamma`: il motore spinge
    void osserva_missile(double t, double dt, double x, double y, double z, bool fiamma, double lux, double visibilita_m, bool notte, const std::function<bool(double, double, double, double, double, double)>& nube);
    int missili_visti() const { return missili_visti_; }
    // Il gancio per l'IA (0.77; l'IA che decide è del nodo 82): accende e spegne un radar del sito. Spento non emette, non traccia e il localizzatore
    // e la memoria delle antiradar non lo sentono più. Un radar fuori uso resta spento
    void accendi_radar(int indice, bool si);
    bool avvistato() const { return avvistato_; }
    const std::string& chi_ha_visto() const { return chi_ha_visto_; }
    bool colonna_ha_visto() const { return colonna_ha_visto_; }
    bool in_allerta() const { return t_ >= allerta_da_ && t_ < allerta_fino_; }
    bool punto_esm() const { return punto_esm_; }   // due ascoltatori lo sentono insieme: si sa dov'è
    // Un'arma esplosa sul terreno (x, y, z): danni agli elementi dei siti per ruolo e per distanza (data/danni). Un
    // radar fuori uso si spegne; l'HPI fuori uso non illumina più e la sua sezione non ingaggia; un lanciatore fuori
    // uso non lancia; senza BCC la batteria non valuta. Gli eventi si aggiungono a eventi().
    // Una bomba nella RDT la NATO non la vede: entro questa distanza dalla linea la sentono gli osservatori del confine (OP dell'11° ACR) e
    // accende l'allerta, non le armi. PROPOSTA DI GIOCO (0.73.1): a 10 km uno scoppio da 500 kg si sente e di notte si vede, ma non si sa di chi è
    static constexpr double SENTITA_DAL_CONFINE_M = 10000.0;
    void colpo(double x, double y, double z, const std::string& testata, const LatoColpo& lato = {});
    // Con la carica e le classi: pressione, schegge, schermi, massa e volume, come tutto il mondo. Chi non ha una tabella (i terrapieni) non si rompe
    void colpo(double x, double y, double z, const std::string& testata, double W_kg, const DanniCorpi& classi, const std::vector<Schermo>& schermi, const LatoColpo& lato = {});
    // Dal nodo 74 (regola effetti_074): la testata intera, con le schegge sulla sagoma a componenti del ruolo (data/danni/sagome.toml)
    void colpo(const ScoppioSchegge& s, const DanniCorpi& classi, const std::vector<Schermo>& schermi, const LatoColpo& lato = {});
    void segna_distrutto(const std::string& nome);   // fuori uso da una sortita di prima
    // dov'erano i siti nel catalogo: una batteria che si sposta non lascia lì i suoi modelli. Il posto: la chiave degli spostamenti; quella della missione è «missione»
    const std::vector<std::array<double, 2>>& centri_catalogo() const { return centri_catalogo_; }
    StatoBatteria stato_batteria(int b = 0) const { return batterie_[static_cast<std::size_t>(b)].stato; }
    double tempo_nello_stato(int b = 0) const { return t_ - batterie_[static_cast<std::size_t>(b)].t_stato; }
    int batterie() const { return static_cast<int>(batterie_.size()); }
    // il centro di controllo: quale batteria ha l'ordine, −1 se nessuna; e da quando il centro sa che c'è qualcuno
    bool ha_centro() const { return centro_.attivo; }
    const std::string& nome_centro() const { return centro_.nome; }
    int batteria_assegnata() const { return centro_.assegnata; }
    bool centro_sa() const { return centro_.sa; }
    std::string nome_batteria(int b) const;
    bool tracciato() const;   // almeno un radar ha la traccia del Prizrak
    std::uint64_t seme() const { return seme_; }
    std::uint64_t impronta() const;
    // In pace nessuno lancia per una traccia: la catena lavora, l'ordine di fuoco non arriva. Finché non cade una bomba, poi l'allarme fa il giro. Dossier 23 §8.1
    void armi_ferme(bool si) { armi_ferme_ = si; }
    bool armi_libere() const { return !armi_ferme_ || t_ >= colpita_da_; }
    // 0.88.1 (D31): i dati dei due apparati, per la prova che ciascuno ha il suo «else»
    const DatiRelyef& dati_rsbn() const { return rsbn_; }
    const DatiRelyef& dati_radar_meteo() const { return radar_meteo_; }
    // 0.82 (regola nato_082): lo schema d'ingaggio del dossier 30 §8.2 al posto dell'allarme che fa il giro in 20 s. Il sito attaccato risponde subito
    // (autodifesa); gli altri passano a WEAPONS TIGHT col ritardo dello schema. nullptr: come alla 0.81
    void schema_nato(const SchemaNato* s) { schema_ = s; }
    bool libera(int batteria) const;                       // quella batteria può lanciare adesso
    std::string perche_libera(int batteria) const;         // e perché (o perché no): per il debriefing
    // 0.93 (regola zona_093): lo stesso contro un bersaglio in quel punto; con la zona delle operazioni dello schema conta dove sta
    bool libera(int batteria, double bx, double by) const;
    std::string perche_libera(int batteria, double bx, double by) const;
    std::array<double, 2> centro_batteria(int batteria) const;
    const std::string& perche_ultimo_lancio() const { return perche_lancio_; }
    // 0.82 (B10): l'HPI a onda continua non ha cella di distanza: se all'acquisizione c'è un altro aereo più vicino di `m` al Prizrak, con
    // probabilità `p` prende quell'eco. 0: mai, come alla 0.81
    void eco_sbagliata(double m, double p) { eco_vicina_m_ = m, p_eco_sbagliata_ = p; }
    int eco_presa(int batteria = 0) const { return batterie_[static_cast<std::size_t>(batteria)].sbagliata; }   // l'id dell'altro aereo, o 0
    void fattore_allerta(double f) { allerta_ritardo_s_ *= f; }   // dalle regole del volo
    void balistica(std::optional<Ambito> a) { ambito_ = a; }      // dalla 0.73 i missili volano col motore comune; senza, come alla 0.72
    // dalla 0.73.1 un radar fuori uso non riporta più al centro né alla catena le tracce che aveva quando si è rotto; spento, come fino alla 0.73.0
    void correzioni_0731(bool si) { correzioni_0731_ = si; }
    void d93_01041(bool si) { d93_01041_ = si; }   // 0.104.1: un generatore fuori uso spegne i radar che alimenta
    // dal nodo 74 le sagome a componenti: gli elementi colpiti e il Prizrak preso dalle schegge del MIM-23B. nullptr: le tabelle per distanza, come alla 0.73
    void effetti_074(const Sagome* s) { sagome_ = s; }
    // i colpi del Prizrak per ogni scoppio che l'ha preso (evento «danneggiato» con l'indice qui in `elemento`)
    const std::vector<EsitoComponenti>& colpi_prizrak() const { return colpi_prizrak_; }
    void falsi_radar(bool si) { for (auto& r : radar_) r->falsi(si); }
    // --- 0.102 (regola rete_102) ---
    // Accesa: la catena e il centro non guardano più il solo «non risponde»: una traccia che il centro ha identificato come amica non è un problema
    // (per il centro subito, per la batteria col ritardo del collegamento e finché è collegata); la batteria può agganciare e, se lo stato delle armi
    // e l'identità lo permettono, ingaggiare anche un aereo che non è il Prizrak. Spenta (di serie): tutto come alla 0.101.1, bit per bit
    void rete_102(bool si) { rete_ = si; }
    bool rete_accesa() const { return rete_; }
    const DatiRete& dati_rete() const { return dati_rete_; }
    DatiRete& dati_rete() { return dati_rete_; }
    // la zona d'ingaggio (la MEZ) per chi non è il Prizrak: dentro, un punto del piano locale. Vuota: dappertutto
    void rete_zona(std::function<bool(double, double)> dentro) { rete_zona_ = std::move(dentro); }
    // quali id sono aerei (voli, caccia): solo su quelli l'illuminatore si aggancia. Echi falsi, missili e nubi di chaff no, come sempre. Vuota: nessuno
    void rete_aerei(std::function<bool(int)> aereo) { rete_aereo_ = std::move(aereo); }
    bool rete_con_aerei() const { return static_cast<bool>(rete_aereo_); }
    // una volta al secondo, da chi tiene il quadro del centro: l'identità d'ogni traccia. Chi manca è sconosciuto
    void identita_dal_centro(double t, const std::vector<IdentitaCentro>& tracce);
    IdentitaRete identita_al_centro(int id) const;        // quel che sa il centro adesso
    IdentitaRete identita(int batteria, int id) const;    // quel che ha sullo schermo la batteria: il suo IFF, e ciò che il collegamento le ha portato
    bool collegata(int batteria) const { return batterie_[static_cast<std::size_t>(batteria)].collegata; }
    // per le prove e per gli eventi: il collegamento di quella batteria tagliato (falso) o lasciato alla sua sorte (vero)
    void collegamento(int batteria, bool si) { batterie_[static_cast<std::size_t>(batteria)].tagliato = !si; }
    int inseguito_da(int batteria) const;                 // l'id che l'illuminatore assegnato tiene, o −1
    // lo stato delle armi della batteria contro un bersaglio in quel punto: dal livello (armi ferme o no, lo schema NATO, la zona delle operazioni),
    // fermo a quello dell'ultimo momento col collegamento se è in autonomo, e mai più di TIGHT dentro un corridoio
    StatoArmi stato_armi(int batteria, double bx, double by) const;
    bool nel_corridoio(double x, double y) const;
    // può lanciare contro quell'aereo (l'id nel cielo) in quel punto, e perché
    bool libera_su(int batteria, int id, double bx, double by, std::string* perche = nullptr) const;
    std::vector<FattoRete>& fatti_rete() { return fatti_rete_; }   // da consumare
    int interruzioni() const { return interruzioni_; }             // quante volte un collegamento è caduto, in tutto il volo
    int lanci_su_altri() const { return lanci_su_altri_; }         // quanti MIM-23B sono partiti contro un aereo che non è il Prizrak, per scelta
    void allerta_da_fuori(double t) {   // una chiamata da un altro centro: si sta all'erta, senza sapere dove. Dossier 23 §1.8, AMIS
        if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_;
        allerta_fino_ = t + allerta_ritardo_s_ + allerta_durata_s_;
    }

private:
    // Ogni batteria ha la sua catena d'ingaggio, i suoi radar, i suoi missili. Non si passano bersagli fra loro: il centro di controllo non è ancora nel motore
    struct Batteria {
        StatoBatteria stato = StatoBatteria::riposo;
        double t_stato = 0.0, t_ultima_traccia = -1e9, t_ultimo_lancio = -1e9;
        int hpi = -1;   // l'HPI assegnato (indice in radar_)
        int valutata = 0;   // la traccia che l'ICC sta valutando: un'altra si rivaluta da capo
        int sbagliata = 0;  // 0.82 (B10): l'altro aereo che l'HPI ha preso al posto del Prizrak
        int tentativi = 0;  // quante acquisizioni ha provato: per l'estrazione
        // 0.102: il collegamento col centro. `tagliato` da fuori; l'interruzione in corso o prossima va da t_giu a t_su (dal seme)
        bool collegata = true, tagliato = false;
        double t_giu = -1.0, t_su = -1.0, t_perso = -1e18;
        std::uint64_t cadute = 0;
    };
    // 0.102
    struct VoceRete {
        bool al_centro = false, alle_batterie = false;   // amico per il centro adesso; amico per le batterie prima dell'ultimo cambio
        double t_arriva = -1e18;                         // da quando il cambio è arrivato alle batterie
        std::uint64_t cambi = 0;
    };
    bool consegnata(const VoceRete& k) const { return t_ >= k.t_arriva ? k.al_centro : k.alle_batterie; }
    bool rete_salta(int batteria, int id) const;   // per quella batteria non è un bersaglio: amico per la rete, o già colpito
    bool rete_e_aereo(int id, int prizrak) const { return id > 0 && id != prizrak && rete_aereo_ && rete_aereo_(id); }
    bool libera_rete(int batteria, double bx, double by, std::string* perche = nullptr) const;   // contro il Prizrak, a regola accesa
    void aggiorna_rete(double t);
    bool rete_ = false;
    DatiRete dati_rete_;
    std::function<bool(double, double)> rete_zona_;
    std::function<bool(int)> rete_aereo_;
    std::map<int, VoceRete> voci_rete_;
    std::vector<int> rete_colpiti_;
    std::vector<FattoRete> fatti_rete_;
    int interruzioni_ = 0, lanci_su_altri_ = 0, prizrak_id_ = 1;
    bool centro_c_era_ = false;   // lo scenario ha un centro: senza, nessun collegamento da perdere
    void cambia(Batteria& b, StatoBatteria s);
    void catena(int indice, double t, const BersaglioRadar& p);
    void metti_fuori_uso(ElementoSito& e);
    void senza_corrente(ElementoSito& e);   // 0.104.1: il suo generatore è fermo
    std::vector<std::array<double, 2>> centri_catalogo_;
    void aggiorna_centro(double t, const BersaglioRadar& p);
    BersaglioRadar dove_mira(int id, const BersaglioRadar& p) const;   // la traccia di quell'id: un eco falso è dove lo dicono i radar. Altrimenti il Prizrak, senza l'errore della battuta
    double distanza_batteria(int indice, const BersaglioRadar& p) const;   // dal primo HPI vivo; −1 se non ne ha
    std::vector<const Radar*> radar_mobili_, radar_aerei_;
    struct Centro {
        bool attivo = false, sa = false;
        std::string nome;
        double ritardo_traccia_s = 20.0, ritardo_batteria_s = 30.0, perdita_s = 30.0, autodifesa_m = 15000.0;
        double t_prima = -1.0, t_ultima = -1e9, t_ordine = 0.0;
        int assegnata = -1;
        int mirato = 0;   // quale traccia ha dato l'ordine: 0 il Prizrak di cui si ha il punto
    } centro_;
    void ascolta(double t, const BersaglioRadar& p);
    void lancia(int indice, double t, const BersaglioRadar& p, int bersaglio = 0, bool voluto = false);
    const SchemaNato* schema_ = nullptr;
    std::string perche_lancio_;
    double eco_vicina_m_ = 0.0, p_eco_sbagliata_ = 0.0;
    const std::vector<BersaglioRadar>* cielo_ = nullptr;   // quel che c'è nel cielo in questo passo
    const BersaglioRadar* nel_cielo(int id) const;
    bool fuori_uso(int indice, const std::string& ruolo) const;   // c'è almeno un elemento di quel ruolo e sono tutti distrutti

    const Terreno& terreno_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<Istanza> istanze_;
    std::vector<std::unique_ptr<Radar>> radar_;
    std::vector<ElementoSito> elementi_;
    std::unique_ptr<DatiArma> hawk_;
    std::optional<Ambito> ambito_;
    TabelleDanni danni_prizrak_, danni_sito_;
    std::vector<MissileHawk> missili_;
    std::vector<EventoDifesa> eventi_;
    int lanciati_ = 0, colpi_ = 0;
    double intervallo_lanci_s_ = 5.0;
    double ingaggio_max_m_ = 1e12;
    std::vector<Batteria> batterie_;
    DatiBeryoza beryoza_;
    std::vector<Contatto> contatti_;
    std::uint64_t seme_ = 1986;
    double t_ = 0.0;
    double valutazione_s_ = 15.0, acquisizione_max_s_ = 15.0, lancio_dopo_s_ = 6.0, perdita_s_ = 10.0;
    DatiRelyef relyef_, radioalt_, doppler_, rsbn_, radar_meteo_, iff_;
    std::optional<EmissioneBordo> radar_bordo_, disturbo_;
    const Contromisure* cm_ = nullptr;
    bool meteo_acceso_ = false, meteo_ridotta_ = false;
    double meteo_az_ = 0.0;
    double vista_scia_m2_ = 0.0;
    double vista_luci_m2_ = 0.0;
    double vista_vampata_m2_ = 0.0;
    std::vector<std::string> chi_vampata_, chi_sentito_;
    std::vector<double> accumulo_colonne_, soglia_colonne_;
    int visti_colonne_ = 0;
    bool colonna_ha_visto_ = false;
    std::vector<Ascoltatore> ascolto_;
    bool relyef_acceso_ = false, radioalt_acceso_ = false, doppler_acceso_ = false, rsbn_acceso_ = false, iff_acceso_ = false, punto_esm_ = false;
    int ascolto_secondo_ = -1;
    struct Occhi {
        double accumulato = 0.0, soglia = -1.0, t_visto = -1e18;
        std::uint64_t volte = 0;
    };
    std::vector<Occhi> occhi_;
    bool avvistato_ = false;
    std::vector<double> accumulo_missile_, soglia_missile_;
    int missili_visti_ = 0;
    std::string chi_ha_visto_;
    double vista_beta_ = 50000.0, vista_beta_allerta_ = 140000.0, vista_frontale_m2_ = 12.0, vista_pianta_m2_ = 70.0, vista_postbruciatore_m2_ = 2000.0, vista_tiene_s_ = 30.0;
    double allerta_da_ = 1e18, allerta_fino_ = -1e18;
    void dopo_colpo(const LatoColpo& lato, bool nato_colpita);
    bool armi_ferme_ = false, correzioni_0731_ = true, d93_01041_ = true;
    const Sagome* sagome_ = nullptr;
    std::vector<StatoComponente> stati_prizrak_;
    std::vector<EsitoComponenti> colpi_prizrak_;
    double colpita_da_ = 1e18;
    double allerta_ritardo_s_ = 20.0, allerta_durata_s_ = 180.0, allerta_valutazione_s_ = 5.0, allerta_lancio_s_ = 3.0;
};

}  // namespace prizrak
