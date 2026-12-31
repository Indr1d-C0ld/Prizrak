#pragma once
// Il quaderno del pilota (nodo 120; docs/17_progetto_obiettivi_e_statistiche.md §3): il libretto, le statistiche e gli obiettivi, sfogliati nel gioco.
//
// È un pezzo a sé: legge i libretti della cartella (libretto.hpp), li conta (statistiche.hpp), valuta gli obiettivi (obiettivi.hpp) e disegna. Non conosce il
// volo né la simulazione. Scrive in pochi casi, e tutti li chiede chi gioca: il nome di un libretto (`nomina_libretto`), quale libretto è in uso
// (`Contesto::scegli`, che lo mette nelle opzioni) e, dalla 1.15.0, la telemetria rifatta da un nastro (`.tel`) e la sua tabella (`.csv`). Chi lo apre è
// ScenaMissione (scena_quaderno.cpp), che rigioca anche i nastri da cui rifare una telemetria.
//
// La sezione TELEMETRIA (nodo 121) è in quaderno_telemetria.cpp, i suoi grafici in foglio_telemetria.hpp.
//
// Le pagine si disegnano una volta sola, quando qualcosa cambia, e poi si copiano. Disegnandosi, ogni pagina lascia l'elenco delle sue `Cella`: quello che si può
// scegliere con le frecce e aprire con Invio o con un clic. Tastiera e mouse passano tutti e due da lì.

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "disegno_modello.hpp"
#include "disposizioni.hpp"
#include "foglio_telemetria.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "obiettivi.hpp"
#include "scena.hpp"
#include "spille.hpp"
#include "statistiche.hpp"

namespace prizrak {

class ServiziIngressi;
struct StatoTeatro;

class Quaderno {
public:
    enum class Sezione { libretto, statistiche, telemetria, obiettivi };
    // sopra le sezioni si aprono, uno sull'altro, l'elenco delle sortite di un numero, la scheda di una sortita, l'elenco dei libretti, la telemetria aperta da
    // una scheda, la scelta della sortita da guardare o da mettere a confronto
    enum class Vista { sezione, elenco, scheda, titolare, telemetria, scelta_telemetria };
    enum class Mostra { tutti, presi, da_prendere, vicini };
    struct Contesto {
        std::string cartella;      // dei libretti; vuota: non ce ne sono, e non si scrive niente
        std::string in_uso;        // il libretto in uso; vuoto: nessuno ancora
        std::string del_volo;      // dal debriefing: quello di chi ha volato, che è quello che si apre
        std::string aperta;        // la chiave di un volo dal giudizio ancora aperto: si vede che c'è, e nient'altro
        std::string missioni;      // la cartella delle missioni dell'editor, per i nomi
        const StatoTeatro* teatro = nullptr;
        const Terreno* terreno = nullptr;                     // per la carta della rotta: fino a `lascia`
        const Luoghi* luoghi = nullptr;
        const std::vector<std::array<double, 2>>* confine = nullptr;
        ServiziIngressi* servizi = nullptr;                   // per scrivere il nome; senza, non si scrive
        std::function<void(const std::string&)> scegli;       // da adesso è in uso questo
    };
    enum class Esito { resta, chiudi, rivedi, rifai };       // rifai: la telemetria dal nastro, con avanzamento(), rifatta() e smesso()

    Quaderno(const std::string& dati, const Catalogo* catalogo, const std::vector<std::uint8_t>& legno);
    void apri(Contesto c);                                    // rilegge i libretti; torna dov'era
    void apri_obiettivo(const std::string& id);               // sulla sua spilla (i cartoncini)
    void rileggi();                                           // i libretti sono cambiati
    Esito passo(const ComandiBanco& c);
    void disegna(Tela& t);
    void puntatore(int x, int y) { mx_ = x, my_ = y; }
    const std::string& nastro_da_rivedere() const { return nastro_; }   // il file, con la cartella
    std::uint32_t passo_da_rivedere() const { return passo_nastro_; }   // da quale passo; 0: da capo
    void lascia();                                            // si chiude: il terreno e i luoghi non servono più
    // La telemetria che si rifà da un nastro: chi rigioca dice a che punto è, e alla fine la dà, o dice perché no
    bool rifacendo() const { return rifa_.has_value(); }
    void avanzamento(double parte);                           // da 0 a 1
    void rifatta(const std::optional<TelemetriaVolo>& t, const std::string& perche = {});
    void messaggio(const std::string& m) { avviso_ = m, sporco_ = true; }
    bool scrive() const { return scrive_ != Scrive::no; }     // la tastiera scrive il nome
    int fruscii() { return std::exchange(fruscii_, 0); }      // le pagine voltate dall'ultima volta

    // --- quello che si può scegliere ---
    enum class Che { linguetta, titolare, chiudi, foglio, filtro, ambito, numero, sortita, categoria, obiettivo, mostra, missione, rivedi, pilota, usa, nomina, nuovo, pagina, conferma, lascia,
                     telemetria, tel_foglio, tel_scegli, tel_sortita, tel_togli, tel_rivedi, tel_csv, tel_tutto, tel_zoom, tel_allinea, tel_scambia, tel_radar, tel_rifai, tel_smetti };
    struct Cella {
        Rettangolo r;
        Che che = Che::numero;
        int a = 0, b = 0;
        bool frecce = true;     // ci si arriva con le frecce; le altre hanno un tasto loro
        int lista = -1, riga = 0, righe = 0;   // in un elenco che scorre: quale, la sua riga e quante sono in tutto
    };
    const std::vector<Cella>& celle();                        // della pagina di adesso
    const std::vector<Numero>& numeri() { return celle(), numeri_; }   // `a` di una cella `numero` è l'indice qui
    void scegli_e_apri(const Cella& c);                       // come un clic

    // per le istantanee e le prove
    Sezione sezione() const { return sezione_; }
    Vista vista() const { return sopra_.empty() ? Vista::sezione : sopra_.back().vista; }
    void vai(Sezione s, int foglio = 0);
    int foglio() const { return foglio_; }
    int fogli_statistiche() const;                            // tre, o quattro se i libretti sono più d'uno
    void filtro(FiltroSortite f) { filtro_ = f, sporco_ = true; }
    FiltroSortite filtro() const { return filtro_; }
    void tutti_i_libretti(bool si);
    bool tutti_i_libretti() const { return tutti_; }
    void mostra(Mostra m) { mostra_ = m, sporco_ = true; }
    void categoria(int c) { categoria_ = c, sporco_ = true; }   // −1: tutte
    void apri_sortita(int i);                                 // indice in archivio().sortite
    void apri_titolare();
    void apri_numero(const Numero& n);
    void apri_telemetria(int sortita);                        // sopra la scheda da cui si viene
    void confronta(int sortita);                              // con quella che si guarda; −1: nessuna
    void apri_scelta(bool seconda);                           // l'elenco da cui si sceglie
    FoglioTelemetria& grafici() { return tel_; }
    int telemetria_prima() const { return trova(tel_a_); }    // indici in archivio().sortite, −1 nessuna
    int telemetria_seconda() const { return trova(tel_b_); }
    bool scrive_csv();
    const std::string& avviso() const { return avviso_; }
    const Archivio& archivio() const { return archivio_; }
    int pilota() const { return pilota_; }                    // quello che si guarda, in archivio().piloti; −1: nessun libretto
    const Valutazione* valutazione(int pilota);
    std::string obiettivo_scelto() const { return obiettivo_; }
    const Palette& palette() const { return carta_; }
    std::vector<std::string> perche_non_basta(const Obiettivo& o, int grado) const;   // il volo valido più recente, condizione per condizione

private:
    struct Posto {
        Che che = Che::numero;
        int a = -1, b = 0;
    };
    struct Luogo {
        Vista vista = Vista::sezione;
        Posto scelto;
        std::array<int, 3> cima{};   // la prima riga che si vede di ogni elenco
        Numero numero;               // elenco
        std::string sotto;           // elenco: filtro e ambito con cui si è aperto
        int sortita = -1;            // scheda
        int pagina = 0;              // scheda: se non sta in una
    };
    enum class Scrive { no, nome, nuovo };

    // --- i dati ---
    void leggi_tutti();              // gli altri libretti, la prima volta che servono
    // Una sortita per nome: gli indici dell'archivio cambiano quando si leggono gli altri libretti
    struct Quale {
        std::string libretto;
        int posto = 0;
        bool operator==(const Quale&) const = default;
    };
    int trova(const Quale& q) const;
    Quale quale(int sortita) const;
    std::string accanto(const SortitaArchivio& s) const;     // dove sta, o starebbe, il suo nastro; vuoto se non si sa
    std::shared_ptr<const TelemetriaVolo> telemetria_di(int sortita, std::string* perche = nullptr);
    bool telemetria_in_vista() const { return vista() == Vista::telemetria || (sopra_.empty() && sezione_ == Sezione::telemetria); }
    void prepara_telemetria();                               // quale, se non è già scelta; e la legge
    void carica_telemetria(bool da_capo);
    std::vector<int> da_scegliere() const;                   // l'elenco della scelta, con la stessa missione in cima
    void comincia_a_rifare(int sortita, bool seconda);
    Esito passo_telemetria(const ComandiBanco& c);
    std::string nome_telemetria(int sortita, bool corto = false) const;
    std::string nastro_di(const SortitaArchivio& s) const;   // il file, se c'è ancora
    std::string nome_missione(const FattiSortita& f) const;
    std::string nome_del_pilota(int p) const;
    std::vector<int> sortite_di_adesso() const;              // secondo filtro e ambito
    std::string sotto_titolo() const;
    std::vector<int> registro() const;                       // dalla più recente
    std::vector<int> elenco_obiettivi();                     // secondo categoria e mostra
    bool coperto(int obiettivo);                             // nascosto, e chi si guarda non l'ha preso
    StatoObiettivo stato_di(int obiettivo);                  // personale, o il migliore fra i piloti
    int piloti_con(int obiettivo);

    // --- i comandi ---
    Luogo& luogo() { return sopra_.empty() ? base_[sezione_ == Sezione::statistiche ? 1 + static_cast<std::size_t>(foglio_) : sezione_ == Sezione::libretto ? 0 : sezione_ == Sezione::obiettivi ? 5 : 6] : sopra_.back(); }
    void componi(Tela& t);
    void aggiorna();                                         // rifà la pagina se è cambiata
    const Cella* scelta() const;
    void muovi(int dx, int dy);
    void scorri(int righe);
    void apri_cella(const Cella& c);
    void indietro();
    void segui(const Cella& c);
    void volta();                                            // la pagina cambia: fruscio
    void comincia_a_scrivere(Scrive che);
    void finisci_di_scrivere(bool conferma);
    void passo_scrittura(const ComandiBanco& c);
    void usa(int pilota);

    // --- il disegno (quaderno_fogli.cpp) ---
    void prepara_fondo(const std::vector<std::uint8_t>& legno);
    void disegna_libretto(Tela& t);
    void disegna_volo_e_mezzo(Tela& t);
    void disegna_missioni(Tela& t);
    void disegna_armi_e_avversari(Tela& t);
    void disegna_piloti(Tela& t);
    void disegna_obiettivi(Tela& t);
    void disegna_scheda_obiettivo(Tela& t, int i);
    void disegna_elenco(Tela& t);
    void disegna_scheda(Tela& t);
    void disegna_titolare(Tela& t);
    void disegna_telemetria(Tela& t);                        // quaderno_telemetria.cpp, coi tre qui sotto
    void disegna_senza_telemetria(Tela& t);
    void disegna_scelta(Tela& t);
    void disegna_anteprima(Tela& t, int i);
    void disegna_rifacimento(Tela& t);
    void disegna_cornice(Tela& t);                           // linguette, cartellino, piede
    void bottoni_statistiche(Tela& t);
    void titolo(Tela& t, int x, const std::string& s, const std::string& a_destra = {});
    void sezione(Tela& t, int x, int y, int w, const std::string& s, const std::string& a_destra = {});
    bool cella(Tela& t, Cella c, bool riga = true);          // la registra; vero se è quella scelta, e allora ne disegna il segno
    void riga_numero(Tela& t, int x, int y, int w, const Numero& n, const std::string& nome = {});
    int registra(const Numero& n);                           // in numeri_: l'indice per la cella
    void bottone(Tela& t, const Rettangolo& r, const std::string& s, Che che, int a = 0, int b = 0, bool acceso = false, bool frecce = false);
    void barra(Tela& t, int x, int y, int w, int h, int colore) const;
    void istogramma(Tela& t, const Rettangolo& r, const std::vector<Contributo>& v, Unita u, bool voto_sopra);
    void barra_di_scorrimento(Tela& t, int x, int y, int h, int cima, int viste, int righe) const;
    void nome_a_penna(Tela& t, int x, int y, int w, const std::string& nome, int colore) const;
    void campo_nome(Tela& t, int x, int y, int w);
    std::string entro(const Carattere& f, const std::string& s, int w) const;

    std::string dati_;
    const Catalogo* catalogo_ = nullptr;
    Carattere b7_, b10_, b10i_, a14_;
    Palette carta_;
    std::unique_ptr<Spille> spille_;
    std::string perche_senza_spille_;
    std::vector<std::uint8_t> fondo_;
    DisegnoModello pianta_;

    Contesto c_;
    std::string guardato_;           // il numero del libretto che si guarda
    std::vector<VoceCartella> libretti_;
    Archivio archivio_;
    int pilota_ = -1;
    bool tutti_letti_ = false;
    std::map<int, Valutazione> valutazioni_;
    std::map<std::string, std::string> missioni_;   // file → nome
    mutable std::map<std::string, std::string> nastri_;

    Sezione sezione_ = Sezione::libretto;
    int foglio_ = 0, categoria_ = -1;
    FiltroSortite filtro_ = FiltroSortite::tutte;
    Mostra mostra_ = Mostra::tutti;
    bool tutti_ = false;
    std::string obiettivo_;
    std::array<Luogo, 7> base_;      // uno per sezione, e uno per foglio delle statistiche: ognuno ricorda dov'era
    std::vector<Luogo> sopra_;

    // --- la telemetria ---
    struct Rifacimento {
        Quale quale;
        bool seconda = false;
        double parte = 0.0;
    };
    FoglioTelemetria tel_;
    Quale tel_a_, tel_b_, tel_ultima_;   // `ultima`: la più recente quando si è scelto; dopo un volo nuovo si sceglie di nuovo
    std::string perche_a_;               // perché la prima non c'è
    std::optional<Rifacimento> rifa_;
    std::map<std::string, std::shared_ptr<const TelemetriaVolo>> lette_;   // file → quello che c'è dentro
    int zoom_tenuto_ = 0, pedale_tenuto_ = 0;
    std::uint32_t passo_nastro_ = 0;
    bool chiede_di_rifare_ = false;

    Tela pagina_;
    bool sporco_ = true, chiude_ = false;
    std::vector<Cella> celle_;
    std::vector<Numero> numeri_;
    int mx_ = -1, my_ = -1;
    int dir_x_ = 0, dir_y_ = 0, tenuto_ = 0;   // le frecce, che tenute si ripetono: contate in passi
    Scrive scrive_ = Scrive::no;
    bool chiesto_ = false;           // il nome si chiede una volta sola, finché il gioco è aperto
    std::string bozza_, errore_, avviso_, nastro_;
    int fruscii_ = 0;
};

// Una condizione del catalogo in chiaro, coi numeri di un volo: «OLTRE IL CONFINE 3:12, SERVE ALMENO 5:00»
std::string condizione_in_chiaro(const std::string& condizione, const RigaLibretto& volo);
// Che cosa chiede una condizione, senza dire com'è andata: «OLTRE IL CONFINE ALMENO 5:00» (la pausa)
std::string condizione_in_chiaro(const std::string& condizione);

}  // namespace prizrak
