#pragma once
// Le opzioni del gioco e la loro pagina (nodo 45). Solo quel che ha già un effetto vero nel motore: interfaccia, schermo, sonoro, comando della torretta.
// Valori di serie: i predefiniti, e per il comando data/comandi/comandi.toml. Quel che si cambia sta in replay/opzioni.txt, accanto al teatro: non è un dato della
// distribuzione. Sul nastro vanno solo le regole del volo (regole.hpp); le altre non cambiano il volo, e il nastro tiene il comando di brandeggio già fatto.

#include <functional>
#include <string>
#include <vector>

#include "comandi_dati.hpp"
#include "disposizioni.hpp"
#include "regole.hpp"
#include "grafica/tela.hpp"
#include "nucleo/brandeggio.hpp"
#include "scena.hpp"

namespace prizrak {

struct Opzioni {
    bool aiuti = true;               // i cartellini
    double attesa_aiuto_s = 0.5;     // quanto fermo prima del cartellino
    bool uscita_nitida = true;       // multipli interi, o sharp bilinear (F10)
    int volume = 8;                  // 0–10: il Morse dell'ARK
    int volume_generale = 10;        // 0–10
    int volume_effetti = 8;          // 0–10: i suoni dell'aereo e del mondo
    bool voci_radio = true;          // in onda le voci vere; spente, il borbottio di prima
    bool musica = true;              // anche con Alt+M
    int volume_musica = 7;           // 0–10
    int scheda_musica = 0;           // 0 Roland MT-32, 1 Sound Blaster: lo stesso spartito
    double tono_hz = 1020.0;         // l'altezza del Morse
    int scala_finestra = 0;          // 1.8.0: quante volte 960 × 540; 0 = la più grande che entra nell'area utile (grafica/schermo.hpp)
    int scala_640 = 2;               // la scala dei motori fino alla 1.7.0, quando la tela era 640 × 480: si legge e si riscrive com'è, e non si usa
    bool sfumata_chiesta = false;    // la proposta di SFUMATA sugli schermi grandi si fa una volta sola
    bool schermo_intero = false, vsync = true;
    double gamma = 1.0;
    OpzioniGrafica grafica;
    RegoleVolo regole;
    bool tastiera_italiana = true;   // le scritte della mascherina
    // 1.5.0 (nodo 109, decisione C8; regola ricognizione_109): l'assistenza dichiarata «nome automatico» nelle missioni di ricognizione, spenta di
    // serie. Si può accendere, ed è segnata come quella delle altre missioni (RegoleVolo::nome_automatico): sul nastro va la regola del volo
    bool nome_automatico_ricognizione = false;
    RegolazioniBrandeggio brandeggio;
    std::string libretto;            // 1.9.0: il libretto in uso, il numero di un file di replay/libretti/ (libretto.hpp); vuoto: il più basso. Lo sceglie `prizrak --pilota "NOME"`

    bool cartoncini = true;          // 1.14.0: gli obiettivi presi, sul tavolo del debriefing
    bool segno_in_volo = false;      // 1.14.0: «se finisce così», in volo

    bool operator==(const Opzioni&) const = default;
    // Un file sbagliato non ferma niente: le righe che non capisce o fuori campo restano al valore di base
    static Opzioni leggi(const std::string& percorso, const Opzioni& base);
    void scrivi(const std::string& percorso) const;
    // 1.9.0: cambia la sola riga del libretto in uso, e del resto del file non tocca niente (il file può anche non esserci). Falso se non riesce a scrivere
    static bool scrivi_libretto(const std::string& percorso, const std::string& numero);
};

class PaginaOpzioni {
public:
    enum Scheda { generale, grafica, immagine, volo, mondo, torretta, comandi, joystick, N_SCHEDE };
    enum class Cattura { niente, tasto, pulsante, asse };
    enum SlotAsse { rollio, beccheggio, pedaliera, manetta, mira_x, mira_y, N_SLOT };
    struct Voce {
        std::string sezione;     // non vuota: comincia una sezione nuova
        std::string nome, descrizione;
        std::function<std::string()> valore;
        std::function<void(int)> cambia;   // −1 indietro, +1 avanti
        Scheda scheda = generale;
        Rettangolo r{};
    };
    // Una riga della scheda dei tasti: la lista è tutto il catalogo delle azioni, coi gruppi
    struct RigaComando {
        Azione azione = Azione::nessuna;
        std::string gruppo;      // non vuota: comincia un gruppo
        std::string nome, tasti, pulsanti;
        bool fissa = false;
    };
    // dove stanno le cose: disposizioni.hpp
    static constexpr Rettangolo PROVA = pagina_opzioni::PROVA, CURVA = pagina_opzioni::CURVA, LISTA = pagina_opzioni::LISTA;
    static constexpr Rettangolo SERIE = pagina_opzioni::SERIE, PROFILO = pagina_opzioni::PROFILO, COPIA = pagina_opzioni::COPIA, MASCHERINA = pagina_opzioni::MASCHERINA,
                                TORNA = pagina_opzioni::TORNA;
    static constexpr int X_VALORE = pagina_opzioni::X_VALORE, X_FINE = pagina_opzioni::X_FINE, X_TASTO = pagina_opzioni::X_TASTO, X_PULSANTE = pagina_opzioni::X_PULSANTE,
                         Y_LISTA = LISTA.y, ALTEZZA_RIGA = pagina_opzioni::ALTEZZA_RIGA, RIGHE_VISTE = pagina_opzioni::RIGHE_VISTE;
    static constexpr Rettangolo linguetta(int i) { return pagina_opzioni::linguetta(i); }

    PaginaOpzioni(Opzioni& o, Opzioni serie);
    // I comandi veri: senza, le schede dei tasti e del joystick lo dicono. La cartella è quella delle copie: comandi.toml, profili/, mascherine/
    void collega(ServiziIngressi* s, Comandi* c, Comandi serie, std::string cartella);
    // Un passo: la prova del comando, i clic, i tasti; dice se qualche opzione è cambiata
    bool passo(const ComandiBanco& c, double dt);
    bool da_chiudere() const { return chiudi_; }
    void apri() { chiudi_ = false, prova_x_ = prova_y_ = 0.0; }
    void puntatore(int x, int y) { px_ = x, py_ = y; }

    Scheda scheda() const { return scheda_; }
    void scegli_scheda(Scheda s);
    const std::vector<Voce>& voci() const { return voci_; }
    int scelta() const { return scelta_; }
    int sotto_il_puntatore() const;
    double prova_x() const { return prova_x_; }
    double prova_y() const { return prova_y_; }
    double velocita_prova() const { return v_prova_; }
    // Quanto va la torretta con l'asse a quella deflessione, 0–1, con le regolazioni di adesso: dalla stessa legge che la muove in volo
    double velocita_asse(double deflessione) const;
    const Opzioni& opzioni() const { return o_; }

    // Le scelte di serie. Restano la scala dei motori vecchi, la domanda già fatta e il nome del pilota: non sono scelte su come si gioca
    void torna_di_serie();
    std::string valore_di_serie(std::size_t voce);   // 1.12.0: come si leggerebbe quella voce coi valori di serie; vuoto per quelle del joystick

    bool collegata() const { return s_ && c_; }
    std::vector<RigaComando> righe_comandi() const;
    int riga_scelta() const { return riga_; }
    int prima_riga() const { return prima_; }
    Cattura cattura() const { return cattura_; }
    bool in_cattura() const { return cattura_ != Cattura::niente; }
    const std::string& messaggio() const { return messaggio_; }
    const std::string& nome_profilo() const { return nome_profilo_; }
    std::vector<StatoDispositivo> dispositivi() const;
    const MappaJoystick* mappa_del_joystick() const;   // quella del primo collegato; nullptr se non ce n'è
    std::string profilo_del_joystick() const;
    std::string file_mascherina() const { return cartella_ + "/mascherine/mascherina_tastiera.pdf"; }
    void rifai_mascherina();

private:
    void comandi_cambiati();
    MappaJoystick* joystick_da_cambiare();
    void inizia_cattura(Cattura q);
    void fine_cattura();
    void assegna_tasto(int scancode);
    void assegna_pulsante(int numero);
    void assegna_asse(int numero);
    void gira_profilo(int verso);
    void salva_copia();
    void clic_comandi(int x, int y);

    Opzioni& o_;
    Opzioni serie_;
    std::vector<Voce> voci_;
    Brandeggio b_;
    Scheda scheda_ = generale;
    int scelta_ = 0, px_ = -1, py_ = -1, dir_x_ = 0, dir_y_ = 0;
    double prova_x_ = 0.0, prova_y_ = 0.0, v_prova_ = 0.0;
    bool chiudi_ = false;
    // i comandi
    ServiziIngressi* s_ = nullptr;
    Comandi* c_ = nullptr;
    Comandi serie_comandi_;
    std::string cartella_, messaggio_, nome_profilo_ = "DI SERIE";
    int riga_ = 0, prima_ = 0, indice_profilo_ = -1;
    Cattura cattura_ = Cattura::niente;
    Azione azione_cattura_ = Azione::nessuna;
    SlotAsse slot_cattura_ = rollio;
    std::vector<StatoDispositivo> base_cattura_;
};

}  // namespace prizrak
