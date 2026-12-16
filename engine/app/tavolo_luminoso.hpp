#pragma once
// Il rientro, il tavolo luminoso e il valore dell'informazione (nodo 108, 1.4.0, regola tavolo_108; docs/05 §7, §8.1, §12; dossier 40 §4.2,
// §4.6, §5.1, §5.2, R14, R19, R20, R24, R25, R28; dossier 18 §2.1, §2.5, §8.2–8.3, §11.1; decisioni C5 e C8 dell'utente). Qui i pezzi senza
// stato del volo, perché si provino da soli:
//  - DatiTavolo: i numeri di data/sensori/tavolo.toml, ognuno con la sua natura;
//  - i tempi del rientro (il rapporto dell'equipaggio, il film al laboratorio, lo sviluppo, il rapporto al comando), dal seme della sortita;
//  - la lente: ingrandisce i punti del fotogramma e, oltre il suo dettaglio, mostra la grana e non inventa niente;
//  - la marca del pilota (rilevato, riconosciuto, identificato, col numero) e il suo giudizio contro la verità e il grado del fotogramma;
//  - l'interprete del reggimento, assistenza dichiarata, coi suoi errori veri;
//  - il valore dell'informazione voce per voce: copertura × qualità × giustezza × peso, × tempestività × politico, nuovo contro noto;
//  - il lavoro del tavolo in un file di testo accanto al nastro (.tav): il nastro del volo non cambia formato.
// Il volo non legge niente di questo, e niente entra nell'impronta. Il valore non entra nel voto né nell'esito delle missioni di oggi.

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "fascicolo_bersaglio.hpp"
#include "fkp.hpp"

namespace prizrak {

struct DatiTavolo {
    // i tempi
    double equipaggio_min = 20.0, laboratorio_min = 60.0;
    std::array<double, 2> negativo_min{12.0, 15.0}, sviluppo_min{30.0, 60.0}, comando_h{1.0, 3.0};
    // le lenti
    std::vector<int> ingrandimenti{2, 4, 8, 10};
    int con_scala = 10, raggio_px = 46;
    double grana = 0.07;
    // le marche
    double tolleranza = 0.10;
    int conteggio_grande = 10;
    double raggio_marca_px = 7.0, raggio_gruppo_px = 14.0;
    // la giustezza
    double giusta = 1.0, esca_per_vera = -1.0, non_visto = -1.0, tipo_sbagliato = -0.5, oltre_il_grado = 0.5, classe_sbagliata = -0.5, vero_per_esca = -1.0,
           niente = -1.0, conteggio_sbagliato = -0.5;
    // il valore
    double peso_nucleari = 4.0, peso_aeroporti = 3.0, peso_difese = 2.0, peso_riserve = 1.0;
    std::vector<std::pair<std::string, std::string>> categorie{{"batteria_ihawk", "difese"}, {"radar", "difese"}, {"centro_mcc", "difese"},
                                                                {"colonna", "riserve"}, {"luogo", "riserve"}, {"aeroporto_elicotteri", "aeroporti"}};
    double mezza_vita_mobili_h = 2.0, mezza_vita_fissi_h = 48.0, nuovo_contro_noto = 2.0;
    std::array<double, 4> politico{1.0, 0.7, 0.4, 0.0};
    int livello_richiesto = 2;
    // l'interprete
    double limite = 1.3, errore_leva = 0.5, errore_ufficiale = 0.2, salta_leva = 0.15, salta_ufficiale = 0.03, minuti_leva = 3.0, minuti_ufficiale = 1.5;

    static DatiTavolo carica(const std::string& file);   // senza il file, i valori qui sopra; lancia std::runtime_error se è rovinato
    std::string categoria(const std::string& classe_fascicolo) const;   // «difese»; vuota se la classe non c'è
    double peso(const std::string& classe_fascicolo) const;             // 0 se la classe non ha categoria
};

// --- i tempi del rientro (secondi dalla mezzanotte del giorno del volo) ---
struct TempiRientro {
    double atterraggio_s = 0.0;   // la fine del volo
    double equipaggio_s = 0.0;    // il rapporto rapido dell'equipaggio
    double laboratorio_s = 0.0;   // il film al laboratorio
    double negativo_s = 0.0;      // le prime letture sul negativo bagnato
    double sviluppo_min = 0.0;    // il salto
    double tavolo_s = 0.0;        // la pellicola asciutta sul tavolo: da qui l'orologio è fermo (missioni singole)
    double comando_s = 0.0;       // il rapporto completo al comando
};
TempiRientro tempi_rientro(double atterraggio_s, std::uint64_t seme, const DatiTavolo& d);
std::string ora_hhmm(double s);   // «21:07», anche oltre la mezzanotte

// --- i rulli del tavolo ---
enum class RulloTavolo : std::uint8_t { fkp, panoramica, obliqua, ir };
inline constexpr int RULLI_TAVOLO = 4;
const char* sigla_rullo(RulloTavolo r);    // «ФКП», «PAN», «OBL», «IR»
const char* nome_rullo(RulloTavolo r);     // «FOTOREGISTRATORE DELLA TORRETTA»

// Un fotogramma visto dal tavolo: del ФКП o d'un sensore del «Rakurs». Punta ai dati del volo, che devono restare vivi
struct FotoTavolo {
    RulloTavolo rullo = RulloTavolo::fkp;
    int indice = 0;                    // nel suo rullo
    int numero = 0;                    // quello stampato sulla pellicola
    double t = 0.0;                    // secondi dalla partenza
    int grado = 0;
    double grd_m = 0.0, grd_perp_m = 0.0, distanza_m = 0.0;
    bool termico = false, cielo = false;
    int w = 0, h = 0;
    const std::vector<std::uint8_t>* grigi = nullptr;
    const std::vector<OggettoFkp>* oggetti = nullptr;
    CameraScatto camera;
    double cx = 0.0, cy = 0.0;         // il centro sul terreno
    double pellicola_mm = 0.0;         // la larghezza del fotogramma sulla pellicola, per la scala della velina (0: non detta)
};

// --- la lente (R14) ---
// Un disco di raggio `raggio` punti dello schermo attorno al punto (u, v) del fotogramma, che sul tavolo è stampato a `scala` punti dello schermo
// per punto del fotogramma, ingrandito `ingr` volte. Il punto del fotogramma più vicino (niente filtri: l'ingrandimento del motore); se il
// dettaglio che resta è più grosso d'un punto, la media su `sfoca` punti; sopra, la grana della pellicola, fissa per punto della pellicola
// (quattro per punto del fotogramma). Restituisce (2·raggio+1)² grigi 0–15, 255 fuori dal disco o dal fotogramma. Niente dettaglio nuovo:
// solo i punti che c'erano, più grandi, e la grana
std::vector<std::uint8_t> lente(const std::vector<std::uint8_t>& grigi, int w, int h, double u, double v, double scala, double ingr, int raggio, int sfoca,
                                double grana, std::uint64_t seme);
// Quanti punti del fotogramma vanno mediati: il dettaglio che resta diviso la coppia di righe del fotogramma, al più 6
int sfocatura_punti(double grd_m, double grd_perp_m);
// Il raggio dal punto (u, v) del fotogramma sul terreno, con la quota del terreno: il punto toccato, o niente (cielo)
std::optional<std::array<double, 3>> punto_a_terra_scatto(const CameraScatto& c, int w, int h, double u, double v, const std::function<double(double, double)>& quota);
// Quanti metri fa un punto del fotogramma lì (di traverso alla vista); 0 se il raggio non tocca il terreno
double metri_per_punto(const CameraScatto& c, int w, int h, double u, double v, const std::function<double(double, double)>& quota);
// La scala del fotogramma al centro, 1:N, per la velina: N = metri per punto × punti / larghezza della pellicola; 0 se non si sa
double scala_fotogramma(const FotoTavolo& f, const std::function<double(double, double)>& quota);
// Il foglio della carta sovietica 1:50 000 (nomenclatura del 1:1 000 000, del 1:100 000 e del quarto: «М-32-56-А»)
std::string foglio_50000(double lat, double lon);
// Il quadrato chilometrico della carta di lavoro: «4357» (le decine e le unità dei chilometri est e nord, PROPOSTA DI GIOCO)
std::string quadrato_km(double x, double y);

// --- la marca ---
enum class AutoreMarca : std::uint8_t { pilota, interprete };
struct MarcaTavolo {
    AutoreMarca autore = AutoreMarca::pilota;
    RulloTavolo rullo = RulloTavolo::fkp;
    int fotogramma = 0;                // l'indice nel rullo
    double u = 0.0, v = 0.0;           // punti del fotogramma
    LetturaFkp livello = LetturaFkp::rilevato;
    std::string classe;                // riconosciuto e identificato: la chiave della classe (data/sensori/fkp.toml)
    std::string tipo;                  // identificato: il modello, dalle sagome del fascicolo; «esca» per dire che è finto
    int quanti = 1;
    bool operator==(const MarcaTavolo&) const = default;
};
inline const std::string TIPO_ESCA = "esca";

enum class GiudizioMarca : std::uint8_t { giusta, tipo_sbagliato, classe_sbagliata, esca_per_vera, vero_per_esca, niente, conteggio_sbagliato };
const char* nome_giudizio(GiudizioMarca g);
struct EsitoMarca {
    GiudizioMarca giudizio = GiudizioMarca::niente;
    double punti = 0.0;                // per pezzo
    bool oltre_il_grado = false;       // la marca dice più di quanto il fotogramma lasciava leggere: vale la metà
    int oggetto = -1;                  // l'oggetto del fotogramma (indice), per una marca singola
    LetturaFkp letto = LetturaFkp::niente;   // fin dove si poteva leggere
    int veri = 0, esche = 0;           // in un gruppo: quanti veri della classe e quante esche nel cerchio
    std::vector<std::string> pezzi;    // chi copre (OggettoFkp::chi), i veri
    std::vector<std::string> esche_prese;   // e le esche prese per vere
    std::string verita;                // a parole
};
// La tolleranza del conteggio (R19): 10 % dai conteggi grandi; sotto, il numero esatto
bool conteggio_giusto(int dichiarati, int veri, const DatiTavolo& d);
// Il giudizio d'una marca contro il fotogramma. `classe_di`: la classe d'un modello (per dire se un tipo sbagliato era della classe giusta)
EsitoMarca giudica_marca(const MarcaTavolo& m, const FotoTavolo& f, const DatiTavolo& d, const DatiFkp& df);

// --- l'interprete del reggimento (R25) ---
// Marca da solo ogni oggetto che si poteva leggere, una volta, sulla foto dove si legge meglio (la lettura più alta, poi il dettaglio più fine). Non vede i mezzi sotto rete; conta le esche quando la
// forma è giusta (dal riconoscimento in su); scambia i tipi al limite della risoluzione; un soldato di leva lascia qualcosa. Dal seme.
// `tipi`: le sagome del fascicolo (i modelli), da cui sceglie il tipo
std::vector<MarcaTavolo> marche_interprete(const std::vector<FotoTavolo>& foto, const DatiFkp& df, const DatiTavolo& d, bool ufficiale, std::uint64_t seme,
                                           const std::vector<std::string>& tipi);
// I minuti che l'interprete ci metterebbe (solo detto: l'orologio del tavolo è fermo nelle missioni singole)
double minuti_interprete(const std::vector<FotoTavolo>& foto, const DatiTavolo& d, bool ufficiale);

// --- il rapporto rapido (R24) ---
struct RigaRapido {
    int bersaglio = -1;                // −1 niente, 0 il bersaglio del fascicolo, 1 un altro oggetto
    std::string classe;                // la chiave della classe
    std::string quadrato;              // «4357»
    double ora_s = 0.0;                // dalla partenza
    bool operator==(const RigaRapido&) const = default;
};

// --- «visti» (docs/05 §6.3) ---
// Dalle prove in mano all'occidente (NATO e civili), PROPOSTA DI GIOCO sulla scala del dossier 23 §4.8: 0 non visti; 1 sospettati (rumore,
// emissione, testimoni); 2 tracciati (traccia, traccia registrata); 3 identificati a vista (una sagoma, un pezzo); 4 fotografati (foto, rottami)
enum class Visti : std::uint8_t { no, sospettati, tracciati, identificati, fotografati };
const char* nome_visti(Visti v);
Visti visti_da_prove(const std::vector<std::pair<int, std::string>>& gradi_e_chiavi);   // le prove dell'occidente: grado e chiave
double fattore_politico(Visti v, Gradino g, const DatiTavolo& d);
double tempestivita(double ritardo_h, bool mobile, const DatiTavolo& d);

// --- il valore dell'informazione (docs/05 §8.1, STIMA dichiarata da tarare) ---
struct RigaValore {
    std::string voce;                  // il modello
    int pezzi = 0, visibili = 0, coperti = 0;
    int grado_migliore = 0, grado_richiesto = 0;
    double copertura = 0.0, qualita = 0.0, giustezza = 0.0, peso = 0.0, nuovo = 1.0, valore = 0.0;
    double t_ripresa = -1.0;           // la prima ripresa buona, dalla partenza
    bool smentisce = false;            // il fascicolo sbagliava su questa voce
    bool fuori = false;                // la riga delle esche e delle marche senza oggetto
};
struct ContestoValore {
    const FascicoloBersaglio* fascicolo = nullptr;
    TempiRientro tempi;
    double partenza_s = 0.0;           // l'ora della partenza (dalla mezzanotte)
    Visti visti = Visti::no;
    Gradino gradino = Gradino::guerra_fredda;
    std::vector<RigaRapido> rapido;
};
struct ValoreInformazione {
    bool c_e = false;                  // c'è un bersaglio col suo fascicolo
    std::vector<RigaValore> voci;
    RigaValore fuori;
    std::vector<MarcaTavolo> marche;   // tutte, del pilota e poi dell'interprete
    std::vector<EsitoMarca> esiti;     // una per marca
    std::vector<bool> fuori_compito;   // la marca cade su un oggetto che non è del bersaglio
    std::vector<bool> rapido_giusto;
    double somma = 0.0, tempestivita = 1.0, politico = 1.0, totale = 0.0;
    double ritardo_h = 0.0, mezza_vita_h = 0.0, ora_rapporto_s = 0.0;
    bool dal_rapido = false;           // la tempestività viene dal rapporto rapido
};
ValoreInformazione valuta(const std::vector<FotoTavolo>& foto, const std::vector<MarcaTavolo>& marche, const ContestoValore& c, const DatiTavolo& d, const DatiFkp& df);

// --- il lavoro del tavolo, nel file accanto al nastro ---
struct LavoroTavolo {
    std::string versione;
    std::uint64_t impronta = 0;        // l'impronta finale del volo: il lavoro vale per quel volo
    std::uint64_t passi = 0;
    bool rapido_fatto = false, rapido_saltato = false, sviluppato = false, chiuso = false;
    std::vector<RigaRapido> rapido;
    std::vector<MarcaTavolo> marche;   // del pilota; quelle dell'interprete si rifanno dal seme
    bool interprete = false, grado_visibile = false;
    std::string in_testo() const;
    static LavoroTavolo da_testo(const std::string& testo);   // lancia std::runtime_error
    void salva(const std::string& file) const;
    static LavoroTavolo carica(const std::string& file);      // lancia std::runtime_error
    bool operator==(const LavoroTavolo&) const = default;
};
std::string file_tavolo(const std::string& nastro);   // «x.prz» → «x.tav»

}  // namespace prizrak
