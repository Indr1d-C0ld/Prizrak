#pragma once
// Il replay (nodo 8, visione §10.4): rigioca il nastro dei comandi su una missione viva, senza salvare stati. All'apertura
// lo rigioca tutto una volta, a tutta velocità: ne ricava la linea temporale e controlla le impronte ogni 10 s. Poi lo si
// guarda: vista divina (F4, vista_divina.cpp) con i fasci dei radar, le bolle di scoperta, i lobi della firma e le
// probabilità che salgono a ogni passaggio, oppure il cockpit e la vista esterna; pausa, velocità da ¼ a 16, salti agli
// eventi. Per tornare indietro si rigioca da capo, con la sua barra. R rientra in volo da quell'istante: la missione è viva
// davvero, e il suo nastro continua da lì.

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "nucleo/radar.hpp"
#include "replay.hpp"
#include "telemetria_volo.hpp"
#include "scena.hpp"
#include "scena_missione.hpp"

#include "eventi_volo.hpp"

namespace prizrak {

bool versione_prima_di_055(const std::string& versione);

class ScenaReplay : public Scena {
public:
    enum class Stato : std::uint8_t { analisi, riproduzione, ricerca, ripreso };
    enum class TipoEvento : std::uint8_t { rotta, scoperta, arma, minaccia, danno };
    struct EventoNastro {
        double t = 0.0;
        std::string testo;
        TipoEvento tipo = TipoEvento::rotta;
        ClasseEvento classe;   // quanto è grave, e che figurina ha: la stessa regola del debriefing
    };
    static constexpr double VELOCITA[] = {0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0};

    // cartella dei dati, il nastro, le regolazioni per quando si rientra in volo; lancia std::runtime_error se manca la
    // missione del nastro
    ScenaReplay(const std::string& dati, RegistroComandi nastro, RegolazioniBrandeggio r = {});

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;
    const Palette& palette() const override;
    std::uint64_t impronta() const override { return live_->impronta(); }
    bool tono_morse() const override { return ripreso() && live_->tono_morse(); }
    void suoni(StatoSuoni& s) override {
        if (live_) live_->suoni(s);
    }
    SuonoRadio suono_radio() const override { return ripreso() ? live_->suono_radio() : SuonoRadio{}; }
    std::uint64_t passi() const override { return passi_; }
    Rettangolo area_sfera() const override { return ripreso() ? live_->area_sfera() : Rettangolo{}; }
    bool ingrandita() const override { return ripreso() && live_->ingrandita(); }
    Rettangolo area_carta() const override { return ripreso() ? live_->area_carta() : Rettangolo{}; }
    void puntatore(const Puntatore& p) override {   // nel replay i tasti degli MFD non si premono: gli aiuti solo in volo
        if (ripreso()) live_->puntatore(p);
    }

    Stato stato() const { return stato_; }
    bool ripreso() const { return stato_ == Stato::ripreso; }
    void gioco_chiuso() override { gioco_chiuso(ScenaMissione::ATTESA_CHIUSURA_S); }   // 1.9.0: un volo ripreso in mano è un volo
    void gioco_chiuso(double attesa_s) { if (ripreso()) live_->gioco_chiuso(attesa_s); }
    // 1.9.0: ESCI DAL GIOCO dal menù di pausa di un volo ripreso. Fino alla 1.8.0 la riga non faceva niente
    bool chiede_uscita() const override { return ripreso() && live_->chiede_uscita(); }
    bool uscita() const { return uscita_; }                  // Esc: chi l'ha aperto torna al debriefing
    void completa();                                         // finisce subito l'analisi o il salto in corso
    void parti_da(std::uint32_t passo) { parti_da_ = passo; }   // 1.15.0: finita l'analisi, va lì e si ferma. Prima che finisca
    void salta(double secondi);                              // va a quell'istante del nastro
    void pausa(bool si) { pausa_ = si; }
    bool in_pausa() const { return pausa_; }
    double velocita() const { return VELOCITA[indice_velocita_]; }
    double tempo() const { return cursore_ / 60.0; }
    double durata() const { return nastro_.secondi(); }
    std::uint32_t cursore() const { return cursore_; }
    const std::string& vista() const { return vista_; }      // «divina», «pilota» o una vista del cockpit
    void scegli_vista(const std::string& id);
    void segui(bool si) { segui_ = si; }                     // la carta segue il Prizrak invece di mostrare tutta la zona
    int radar_scelto() const { return scelto_; }
    const std::vector<EventoNastro>& eventi() const { return eventi_; }
    const std::optional<double>& divergenza() const { return divergenza_; }   // il primo controllo che non torna, s
    // Il passo con cui il nastro torna: 1/60 esatto, o 16 667 µs per un nastro di prima della 0.72.7 registrato in finestra.
    // Il nastro non lo scrive: l'analisi lo prova a 1/60 e, se un controllo non torna, ricomincia a 16 667 µs. Solo per la diagnostica
    double passo_nastro() const { return live_->opzioni_gioco().regole.passo_esatto ? 1.0 / 60.0 : PASSO_FINESTRA_FINO_0726; }
    int tentativi() const { return tentativo_ + 1; }
    bool dati_diversi() const { return dati_diversi_; }      // il nastro è stato scritto con altri dati
    bool versione_diversa() const { return versione_diversa_; }
    const RegistroComandi& nastro() const { return nastro_; }
    // 1.15.0 (nodo 121): la telemetria del volo, com'era alla fine del nastro; niente finché l'analisi non è finita, e di un nastro che diverge
    const std::optional<TelemetriaVolo>& telemetria() const { return telemetria_; }
    double analizzato() const { return stato_ == Stato::analisi ? static_cast<double>(letto_) / std::max(nastro_.passi(), 1u) : 1.0; }   // da 0 a 1
    ScenaMissione& dal_vivo() { return *live_; }
    int cima_radar() const;              // 1.13.0: dove comincia il primo radar nel pannello
    void salva_replay_in(std::string cartella) { cartella_replay_ = std::move(cartella); }   // per quando si rientra in volo

private:
    struct Corsia {   // una striscia per radar sulla linea temporale
        std::string nome;
        std::vector<std::uint8_t> pd;   // per colonna: 0 niente, 1 valutato, 2–5 la Pd, 6 scoperto
    };
    void comandi(const ComandiBanco& c);
    void un_passo();
    void avanza_fino(std::uint32_t passo, double budget_ms);   // verso cursore_ == passo, entro il tempo dato
    void fine_analisi();
    bool riprova_passo();   // un nastro di prima che non torna: si rilegge con l'altro passo; false se non ce n'è un altro
    void evento_vicino(int verso);
    void riprendi();
    void clic(const ClicSchermo& k);
    // vista_divina.cpp
    void disegna_divina(Tela& t);
    void disegna_sfondo(Tela& t, double scala, double cx, double cy);
    void disegna_bolle(Tela& t);
    void disegna_lobi(Tela& t, int px, int py);
    void disegna_pannello(Tela& t);
    void disegna_tempo(Tela& t);
    void disegna_testata(Tela& t);
    void disegna_attesa(Tela& t);
    void disegna_figurina_evento(Tela& t);   // l'ultimo evento grave, in un angolo della carta
    int figurina_evento_ = -1;               // quale c'è nel foglio qui sotto
    std::vector<std::uint8_t> figurina_;
    void aggiorna_bolle();
    void a_schermo(double x, double y, int& px, int& py) const;

    std::string dati_;
    RegistroComandi nastro_;
    std::unique_ptr<ScenaMissione> live_;
    Carattere b7_, b10_, a14_, fosforo_;
    Stato stato_ = Stato::analisi;
    std::uint32_t cursore_ = 0, obiettivo_ = 0;
    std::uint64_t passi_ = 0;
    double dt_ = 1.0 / 60.0, accumulo_ = 0.0, alfa_ = 1.0;
    int indice_velocita_ = 2;
    bool pausa_ = false, uscita_ = false, segui_ = false;
    int dir_x_prima_ = 0, dir_y_prima_ = 0;
    std::string vista_ = "divina", cartella_replay_;
    int inquadratura_ = 0;
    int scelto_ = 0;
    std::vector<EventoNastro> eventi_;
    std::vector<Corsia> corsie_;
    int evento_grave() const;            // l'evento da mostrare nella figurina, −1 nessuno
    Rettangolo riquadro_figurina() const;
    std::vector<std::size_t> radar_nel_pannello(const DifesaAerea& d, const BersaglioRadar& b) const;
    std::optional<double> divergenza_;
    bool dati_diversi_ = false, versione_diversa_ = false;
    bool nastro_vecchio_ = false;   // di prima della 0.72.7: il passo si decide dai controlli
    int tentativo_ = 0;             // 0: 1/60; 1: 16 667 µs; 2: nessuno dei due torna, si rivede a 1/60 e si dice che diverge
    std::optional<TelemetriaVolo> telemetria_;
    std::uint32_t parti_da_ = 0;
    std::uint32_t letto_ = 0;       // fin dove è arrivata l'analisi, contando i tentativi: la barra non torna indietro
    // la carta: la scala e il centro di questo fotogramma, lo sfondo già disegnato
    double scala_ = 100.0, cx_ = 0.0, cy_ = 0.0;
    std::vector<std::uint8_t> sfondo_;
    double sfondo_scala_ = 0.0;
    long long sfondo_x_ = 0, sfondo_y_ = 0;
    // le bolle si ricalcolano a turno, pochi raggi a fotogramma: nello stato della simulazione non entrano
    std::vector<std::vector<Radar::RaggioBolla>> bolle_;
    std::size_t prossima_bolla_ = 0;
    bool bolle_vecchie_ = true;
};

}  // namespace prizrak
