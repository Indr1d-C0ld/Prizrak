#pragma once
// I sistemi del Prizrak e i loro danni (nodo 10; dossier 09 §4.2, §8; dossier 16 §4): ogni scheggia che non abbatte colpisce un sistema
// preciso, e il danno è un processo nel tempo: un motore in fiamme che brucia finché non lo si spegne e lo si estingue, l'idraulica che perde
// fino a restare a secco, un serbatoio forato che si svuota finché non lo si isola, il rivestimento che riflette di più. Il pilota risponde
// dalla pagina STAT dell'MFD destro. Deterministici: avanzano col passo della scena, estrazioni da un contatore. Pesi e tempi in
// data/danni/prizrak.toml, tutti STIMA [B].

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace prizrak {

class Aereo;

// Pesi: motore 1, motore 2, idraulica 1, idraulica 2, carburante, rivestimento, torretta, baia
struct DatiSistemi {
    std::vector<double> colpi_distanza{15.0, 30.0, 50.0, 75.0, 100.0};   // m: il numero di colpi per distanza dello scoppio
    std::vector<double> colpi_numero{4.0, 3.0, 2.0, 1.0, 1.0};
    std::array<double, 8> pesi{0.14, 0.14, 0.10, 0.10, 0.22, 0.20, 0.05, 0.05};
    double p_fuoco = 0.35;              // un colpo a un motore lo incendia
    double n2_danneggiato = 0.8;        // giri massimi del motore colpito
    double fuoco_idraulica_s = 20.0, fuoco_esplosione_s = 60.0;
    double p_estinto_spento = 0.9, p_estinto_acceso = 0.3;
    double perdita_idraulica_s = 40.0;  // un impianto forato resta a secco in tanto
    double perdita_serbatoio_kg_s = 1.2;   // dossier 09 §8.4: foro da 2 cm
    double moltiplica_sigma = 2.0, sigma_massima = 30.0;   // per colpo al rivestimento (dossier 16 §4.7)
    double cd_per_colpo = 0.0008;       // i fori (dossier 09 §8.2)
    double riaccensione_s = 15.0, p_riaccensione = 0.8;
    // a stadi (dossier 27). Un colpo al motore, secondo Novak: distrutto subito, olio, compressore, superficiale. STIMA le soglie sopra P(k/h) 0,3
    bool stadi = true;                  // falso: come fino alla 0.58, per i nastri vecchi
    double p_grippa = 0.10, p_olio = 0.20, p_compressore = 0.25;
    double olio_svuota_s = 180.0;       // quanto ci mette a vuotarsi
    double olio_basso_s = 30.0;         // tanto senza danni, poi i cuscinetti scaldano (capitolato FAA 1966 [M]). A g negativi: 10 s
    double grippa_h_s = 1.0 / 120.0;    // il tasso di grippaggio a giri pieni: 1–5 minuti (dossier 16)
    double p_ariete = 0.15, p_fuoco_serbatoio = 0.15, p_ingestione = 0.25, p_sigilla = 0.6;   // Novak; sigillarsi è STIMA, nessun dato
    double sigilla_s = 15.0, ariete_fattore = 4.0, serbatoio_esplode_s = 90.0;
    double pompaggio_h_s = 1.0 / 25.0;  // col compressore colpito: uno ogni tanto, più spesso ad alta incidenza. STIMA
    double riaccensione_v_min = 97.0, riaccensione_quota_max = 10000.0;   // 350 km/h, 10 km (dossier 09 §4.2)
    static DatiSistemi carica(const std::string& percorso);   // la sezione [sistemi]; se manca, questi valori
};

class SistemiAereo {
public:
    enum class Sistema : std::uint8_t { motore1, motore2, idraulica1, idraulica2, carburante, rivestimento, torretta, baia };
    static constexpr int N_SISTEMI = 8;

    using Dati = DatiSistemi;

    struct Motore {
        bool danneggiato = false, fuoco = false, bruciato = false, estintore = true;
        double fuoco_s = 0.0, riaccensione_s = -1.0;   // negativo: nessuna riaccensione in corso
        bool idraulica_colpita = false;                // il fuoco è già arrivato al suo impianto
        // a stadi
        double olio = 1.0, perdita_olio = 0.0, olio_basso_s = 0.0, h_grippo = 0.0, u_grippo = 0.5;
        double h_pompaggio = 0.0, pompaggio_s = 0.0;
        int pompaggi = 0;
        bool compressore = false;
    };

    explicit SistemiAereo(Dati d = {}, std::uint64_t seme = 1986) : d_(std::move(d)), seme_(seme) {}

    void scarica(Aereo& a, double kg);   // lo scarico: da tutti i serbatoi, in proporzione
    void azzera(const Aereo& a);   // tutto integro, i serbatoi secondo il carburante dell'aereo
    // Uno scoppio che non abbatte, a quella distanza: tanti colpi, ognuno a un sistema estratto
    void scoppio(double distanza, Aereo& a);
    void usa_stadi(bool si) { d_.stadi = si; }
    // dal nodo 74: un motore o un serbatoio esploso resta esploso, spento e senza fuoco. Fino alla 0.73 esplodeva a ogni passo, che si
    // vedeva solo con «non ti abbattono» (il pilota di prova dal nodo 74)
    void esplosione_una_volta(bool si) { una_volta_ = si; }
    void ingerisci(int motore);   // un pezzo nella presa: la catena del dossier 16
    void fora_idraulica(int i);   // un impianto comincia a perdere: il carrello spinto troppo, per esempio
    void colpisci(Sistema s, Aereo& a);       // un colpo a quel sistema
    void incendia(int motore);                // per le prove e le istantanee
    // Un passo; vero se un motore in fiamme è esploso: l'aereo è perso
    bool passo(Aereo& a, double dt);

    // i comandi del pilota, dalla pagina STAT
    void interruttore_motore(int i, Aereo& a);   // acceso: lo spegne. Spento: prova a riaccenderlo
    void scarica_estintore(int i, const Aereo& a);   // una scarica sola; con il motore acceso spegne di rado
    // La pompa di un serbatoio, T0–T3: spenta, quel che c'è dentro non arriva ai motori. Riaccesa, torna
    void pompa(int i, Aereo& a);
    bool pompa_spenta(int i) const { return pompa_spenta_[i]; }
    // La sequenza dei serbatoi (0.72.4): AUT, il sequenziatore prende da tutti i serbatoi aperti in proporzione e il baricentro resta dov'è. MAN, escluso:
    // si vuota un serbatoio alla volta, T0, T1, T2, T3 e le ali, e il baricentro arretra; si rimedia chiudendo le pompe. L'ordine è PROPOSTA DI GIOCO
    void sequenza_manuale(bool m);
    bool sequenza_manuale() const { return sequenza_manuale_; }
    void isola_serbatoi(Aereo& a);               // chiude i serbatoi che perdono: smettono, e quel che c'è dentro non si usa più
    // Il rifornimento in volo (nodo 90, regola rifornimento_090; docs/11 §5.3, R12-A): i kg arrivati dalla sonda vanno nei serbatoi aperti e non
    // isolati, prima ai più vuoti in proporzione, in modo che restino tutti alla stessa frazione della loro capacità, e mai oltre la capacità.
    // Rimette nell'aereo solo ciò che è entrato e lo restituisce. In AUT il baricentro resta fermo; in MAN torna verso il nominale. Un
    // serbatoio isolato non si riempie (andrebbe fuori dal foro). Il serbatoio di baia non c'entra: è un carico, collegato all'uscita
    double rifornisci(Aereo& a, double kg);
    double spazio_serbatoi() const;              // quanti kg entrano ancora nei serbatoi che si riempiono
    // Con la regola accesa un carburante che sale fuori da `rifornisci` (non succede: è la chiusura del difetto di docs/11 §2.1) non è un
    // consumo negativo che gonfia i serbatoi pieni oltre la loro capacità: si riempie come sopra, e quel che non entra non c'è
    void riempimento_090(bool si) { riempimento_090_ = si; }

    const Motore& motore(int i) const { return motori_[i]; }
    double idraulica_bar(int i, const Aereo& a) const;
    double livello_idraulica(int i) const { return livello_[i]; }
    double serbatoio_kg(int i) const { return serbatoi_[i]; }
    bool serbatoio_isolato(int i) const { return isolato_[i]; }
    double perdita_kg_s() const;                 // quanto si sta perdendo ora
    double olio(int i) const { return motori_[i].olio; }
    bool olio_basso(int i) const { return motori_[i].olio < 0.25; }
    bool serbatoio_in_fiamme() const { return fuoco_serbatoio_ >= 0; }
    bool pompaggio(int i) const { return motori_[i].pompaggio_s > 0.0; }
    double vibrazione_motori_g() const;          // il sintomo: cuscinetti e pompaggi
    double dx_baricentro() const;                // il carburante non è più distribuito come doveva: m, positivo in avanti
    bool c_e_perdita() const { return perdita_kg_s() > 0.0; }
    double moltiplica_sigma() const { return sigma_ * sigma_residua_; }
    void imposta_sigma_residua(double s) { sigma_residua_ = s; }   // il rappezzo di una sortita di prima: non è un danno di questo volo
    double sigma_di_questo_volo() const { return sigma_; }
    bool idraulica_toccata(int i) const { return livello_[i] < 1.0 || perdita_idr_[i] > 0.0; }
    bool torretta_guasta() const { return torretta_guasta_; }
    bool baia_bloccata() const { return baia_bloccata_; }
    bool fuoco() const { return motori_[0].fuoco || motori_[1].fuoco; }
    int colpi() const { return colpi_; }
    // la riga più grave, per l'Ekran: vuota se è tutto a posto
    std::string ekran(const Aereo& a) const;
    bool grave(const Aereo& a) const;            // spia PERICOLO
    bool attenzione(const Aereo& a) const;       // spia ATTENZIONE
    // i messaggi dall'ultima volta, per il registro
    std::vector<std::string> messaggi();
    std::uint64_t impronta() const;              // 0 se non è mai successo niente

private:
    double estrai();
    void fuoco_a_idraulica(int i);

    Dati d_;
    bool una_volta_ = false;
    std::uint64_t seme_, contatore_ = 0;
    Motore motori_[2];
    double hash01(int a, int b, int c) const;
    int fuoco_serbatoio_ = -1;
    double fuoco_serbatoio_s_ = 0.0, sigilla_s_[5] = {-1.0, -1.0, -1.0, -1.0, -1.0};
    int colpi_motore_[2] = {0, 0}, colpi_serb_ = 0;
    double livello_[2] = {1.0, 1.0}, perdita_idr_[2] = {0.0, 0.0};   // 1 pieno; frazione al secondo
    double serbatoi_[5] = {0, 0, 0, 0, 0}, perdita_[5] = {0, 0, 0, 0, 0};
    bool isolato_[5] = {false, false, false, false, false};
    bool pompa_spenta_[4] = {false, false, false, false};
    bool sequenza_manuale_ = false;
    bool riempimento_090_ = false;
    double riempi(double kg);                    // nei serbatoi, alla stessa frazione e col tetto: quanti kg sono entrati
    double sigma_ = 1.0, sigma_residua_ = 1.0;
    bool torretta_guasta_ = false, baia_bloccata_ = false;
    int colpi_ = 0;
    std::vector<std::string> messaggi_;
    bool toccati_ = false;   // è mai successo qualcosa: da integri l'impronta è zero, e il volo quello di prima
};

}  // namespace prizrak
