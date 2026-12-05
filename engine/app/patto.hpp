#pragma once
// Difese e armi amiche, URSS e RDT (nodo 84, regola patto_084; docs/07_progetto_armi_e_balistica.md §6, dossier 32 per intero, 13 §8, 26, 23 §3).
// Due cose, senza stato del volo, perché si provino da sole:
//  - la CATENA del Patto (32 §5, §6, §7, §8): chi può aprire il fuoco, e perché. Una PROPOSTA DI GIOCO dichiarata (catalogo C10, parte del Patto;
//    C2 e A12 confermate dall'utente l'11/11/2026), costruita sui fatti del dossier: in pace il fuoco lo ordina solo un sovietico da Wünsdorf; una
//    risposta IFF giusta blocca il lancio; il Parol' del Prizrak è muto per chi interroga col Kremniy; la RDT non sa niente, chiede, e Wünsdorf
//    nega. Dentro il piano della sortita (corridoio, finestra, zona della base) nessuno spara, a qualsiasi tensione. Fuori, le armi a vista senza
//    interrogatore decidono con la probabilità del 32 §8.5: è la sola estrazione, ed è sulla DECISIONE di sparare, mai sull'esito del colpo;
//  - i REPARTI e le ARMI: lo stesso motore dei reparti NATO del nodo 82 (app/nato.*: ArmiNato) con lo scenario data/scenari/patto_fulda.toml e
//    il permesso chiesto alla catena invece che allo schema del dossier 30. Missili e proietti hanno la traiettoria vera del nodo 73, i sensi
//    sono radar, occhi e cercatori coi modelli che ci sono, gli effetti sul Prizrak sono quelli del nodo 74, le contromisure quelle dell'83.
// Al livello di gioco del piano 07 §2: nessun dettaglio di cercatori, spolette, testate o codici IFF oltre ciò che serve al comportamento.
// Deterministico: avanza col passo della simulazione; le estrazioni sono hash del seme.

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nato.hpp"

namespace prizrak {

// I ritardi e le soglie della catena (data/scenari/patto_fulda.toml, [catena]): tutti STIMA o PROPOSTA DI GIOCO, dichiarati nel file
struct DatiCatena {
    std::array<double, 2> rdt_chiede_dopo{20.0, 60.0};
    std::array<double, 2> wunsdorf_pace{120.0, 300.0}, wunsdorf_crisi{60.0, 150.0};
    double rdt_richiede_ogni = 600.0;
    std::array<double, 2> ordine_divisione{60.0, 180.0};
    double fattore_esercitazione = 3.0, divisore_crisi = 5.0, incontro_s = 60.0;
    double zona_base_m = 20000.0, zona_base_quota_m = 3000.0, iff_ogni_s = 20.0;
    // la zona della base fino alla 0.88.2 (STIMA da 32 §8.4): la usano i nastri di prima, a regola zona_base_0883 spenta. Non è un dato da cambiare
    static constexpr double ZONA_BASE_PRIMA_0883_M = 12000.0;
    double letale_per_raggio = 0.4, iff_portata_m = 80000.0;
    double base_lat = 50.810, base_lon = 10.840;   // la base «Sosna» (dossier 26)
    static DatiCatena carica(const std::string& percorso);   // lancia std::runtime_error
};

// Che cosa protegge il bersaglio in questo passo: lo dice il volo. Per un aereo NATO che sconfina: `nato`, e tutto il resto falso
struct Protezione {
    LivelloNato livello = LivelloNato::pace;
    bool corridoio = true;        // dentro il corridoio, una via sicura o la zona della base
    bool finestra = true;         // dentro la finestra oraria della sortita
    bool codice_respinto = false; // l'autenticazione è stata respinta (codice sbagliato, scaduto, o nessuna risposta)
    bool riconosciuto = false;    // autenticato col codice o riconosciuto a vista da un caccia (il rollio d'ala): per mezz'ora è dei nostri
    bool iff_parol = false;       // il Parol' è acceso e risponde giusto (o è in PERICOLO)
    bool iff_pericolo = false;    // IFF PERICOLO: chi lo sente non spara e Wünsdorf avvia il soccorso
    bool esercitazione = false;   // un'esercitazione in corso: la catena tarda
    bool notte = false;
    bool ordine_caccia = false;   // la sequenza dei caccia è arrivata all'ordine di fuoco (segnali, razzi e raffica ignorati)
    bool nato = false;            // il bersaglio è un aereo NATO oltre il confine
    bool segnali = false;         // 0.84.1: la sequenza dei caccia è quella dei segnali (serie 1, raffiche davanti al muso), non razzi e raffica
    bool piano_spento = false;    // 0.89 (regola firma_089, P12): la sortita è fuori dal piano per ordine; solo per dire il perché nel debriefing
    // 0.93 (regola zona_093): la guerra limitata con la zona delle operazioni. 0 senza zona; 1 dentro (il livello è «guerra»), 2 fuori («allerta»).
    // Il livello lo mette già il volo; qui serve a dire il perché giusto
    std::uint8_t zona = 0;
    bool nel_piano() const { return corridoio && finestra && !nato; }
    bool protetto() const { return nel_piano() || (riconosciuto && !nato); }
};

enum class TipoFattoPatto : std::uint8_t { rdt_chiede, wunsdorf_nega, wunsdorf_ordina, ordine_divisione, iff_blocco, iff_risposta, iff_muto, soccorso, a_vista_si, a_vista_no, fuori_piano, rientrato };
struct FattoPatto {
    TipoFattoPatto tipo = TipoFattoPatto::rdt_chiede;
    double t = 0;
    std::string chi, testo;
};

class CatenaPatto {
public:
    void imposta(const DatiCatena& d, std::uint64_t seme);
    const DatiCatena& dati() const { return d_; }
    // Una volta per passo, prima dei reparti: i tempi della catena, le richieste della RDT, le interrogazioni
    // (bx, by): dov'è il bersaglio, per la portata degli interrogatori
    void passo(double t, const Protezione& pr, const std::vector<PezzoNato>& pezzi, double bx = 0.0, double by = 0.0);
    const Protezione& protezione() const { return pr_; }
    // Può sparare quel pezzo, adesso? Col perché, che finisce nel debriefing
    Permesso permesso(int k, const PezzoNato& p, const DatiSistema& s, double t);
    // E quel caccia? `ordinato`: la sua pratica è arrivata all'ordine di fuoco. `tipo`: MIG21, MIG23, MIG29 (per l'IFF che porta)
    Permesso permesso_caccia(const std::string& tipo, bool ordinato, double t) const;
    // Che cosa non ha funzionato nella protezione, in una riga: «fuori dal corridoio; IFF spento»…
    std::string causa() const;
    std::vector<FattoPatto>& fatti() { return fatti_; }   // da consumare
    int risposte_iff() const { return risposte_iff_; }     // quante volte il Parol' del bersaglio ha risposto: ognuna è un'emissione
    bool soccorso() const { return soccorso_; }
    bool ordine_rdt() const { return ordine_rdt_; }
    double t_ordine_divisione() const { return t_ordine_div_; }
    int richieste_rdt() const { return richieste_; }
    int negate() const { return negate_; }
    static bool sente_parol(const std::string& iff) { return iff == "parol" || iff == "entrambi"; }
    static const char* iff_caccia(const std::string& tipo);   // 32 §4: MiG-29 «parol», gli altri «kremniy»
    std::uint64_t impronta() const;
    // 0.92 (regola qualita_092): dove cadono i ritardi della catena dentro le loro forbici. Di serie, e a regola spenta, di linea
    void qualita(const ForbiceQualita& ritardi) { ritardi_q_ = ritardi; }
    // 0.99 (regola forbici_099; dossier 38 E10): la soglia del fuoco a vista per la qualità del Patto. Di serie, e a regola spenta, di linea
    void fuoco_vista(const FuocoVistaQualita& f) { fuoco_q_ = f; }
    const FuocoVistaQualita& fuoco_vista() const { return fuoco_q_; }

private:
    double tra(const std::array<double, 2>& r, std::uint64_t k) const;
    DatiCatena d_;
    ForbiceQualita ritardi_q_;
    FuocoVistaQualita fuoco_q_;
    std::uint64_t seme_ = 1986;
    Protezione pr_;
    double t_ = 0.0, t_fuori_ = -1.0, t_ordine_div_ = 1e18, t_chiede_ = -1.0, t_risposta_ = -1.0, t_prossima_richiesta_ = 0.0;
    bool ordine_rdt_ = false, ordine_div_detto_ = false, soccorso_ = false, fuori_detto_ = false;
    int richieste_ = 0, negate_ = 0, risposte_iff_ = 0, fuori_volte_ = 0;
    std::string chi_chiede_;
    struct StatoPezzoCatena {
        double t_iff = -1e18, t_ultimo = -1e18;
        bool bloccato_detto = false, muto_detto = false, deciso = false, spara = false;
        std::uint64_t incontri = 0;
    };
    std::vector<StatoPezzoCatena> stati_;
    std::vector<FattoPatto> fatti_;
};

// Le difese del Patto nel mondo: il motore dei reparti con la catena al posto dello schema
class DifesaPatto {
public:
    // Lancia std::runtime_error se lo scenario c'è ed è sbagliato
    DifesaPatto(const std::string& dati, const Terreno& terreno, std::uint64_t seme, LivelloNato livello, const Sagome* sagome, const FirmeIR* firme, const DatiIrst* irst);
    // `caccia`: i caccia del Patto in aria; `ordinati`: gli id di quelli la cui pratica è arrivata all'ordine di fuoco
    void passo(const MondoNato& m, const Protezione& pr);
    void caccia_ordinati(std::vector<int> id) { ordinati_ = std::move(id); }
    bool ordinato(int id) const;
    // 0.92 (regola qualita_092): la qualità del Patto, data dal foglio, per la catena e per la reazione dei pezzi
    void qualita(const QualitaParte& q) { armi_.qualita(q), catena_.qualita(q.ritardi), catena_.fuoco_vista(q.fuoco_vista); }
    ArmiNato& armi() { return armi_; }
    const ArmiNato& armi() const { return armi_; }
    CatenaPatto& catena() { return catena_; }
    const CatenaPatto& catena() const { return catena_; }
    std::uint64_t impronta() const;

private:
    ArmiNato armi_;
    CatenaPatto catena_;
    std::vector<int> ordinati_;
};

}  // namespace prizrak
