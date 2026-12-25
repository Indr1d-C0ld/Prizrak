#pragma once
// Il cockpit del Prizrak (docs/03_telaio_cockpit.md, data/cockpit/prizrak.toml): pannelli, strumenti e comandi
// disegnati sulla tela come nelle tavole 3, F7, F8 e F9 (tools/stile/tavola3_cockpit.py, pannelli.py) e C4
// (concept_torretta.py), per ogni vista dello schermo.
//
// Ordine di disegno di un fotogramma:
//   1. la scena disegna la zona «mondo» (o chiama disegna_fuori, il fuori di ripiego delle tavole);
//   2. Cockpit::disegna: tettuccio sopra il mondo, palpebra, pannelli, strumenti, cornici e tasti degli MFD;
//   3. la scena disegna le zone dinamiche, i rettangoli di zone_dinamiche(): l'HUD, l'interno degli MFD, SPO-15 e
//      firma, l'immagine del sensore, la carta.
// Cockpit::disegna non scrive mai dentro le zone dinamiche. Il colore è sempre un indice dei blocchi del cockpit: di
// notte la scena carica palette_notte_cockpit.pal e il disegno resta lo stesso (docs/03 §6).

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/geometria_clic.hpp"
#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

namespace prizrak {

// L'etichetta di un tasto d'MFD, scritta sullo schermo accanto al tasto (nodo 7)
struct EtichettaMfd {
    std::string testo;
    int stato = 1;        // 0 non funziona ancora (tenue), 1 disponibile, 2 acceso
    std::string lungo;    // per i tasti grandi della vista sensore; vuoto: come testo
};

// Lo stato degli strumenti in un fotogramma (unità sovietiche: km/h, metri)
struct StrumentiVolo {
    bool hud_griglia = false, hud_registra = false;   // 0.80.1, i comandi sull'unità dell'HUD: la griglia inserita, il registratore che prende immagini
    double o2_bar = 120.0;      // la bombola dell'ossigeno
    bool o2_flusso = true;      // la spia, al ritmo del respiro
    double velocita_kmh = 0.0, mach = 0.0, quota_m = 0.0, quota_radar_m = 0.0, variometro_ms = 0.0;
    double prua_deg = 0.0, beccheggio_deg = 0.0, rollio_deg = 0.0, nz = 1.0, alfa_deg = 0.0;
    double kpp_becc_deg = 0.0, kpp_rollio_deg = 0.0;   // quel che dice il giroscopio del KPP
    double bussola_deg = 0.0;                          // quel che dice la bussola
    double giri[2] = {0.0, 0.0};          // % per motore
    double temperatura_gas[2] = {0.0, 0.0};
    bool postbruciatore[2] = {false, false};
    double carburante_kg = 0.0, carburante_massimo_kg = 9300.0;
    bool carrello_giu = false, baie_aperte[2] = {false, false}, torretta_fuori = false;
    int armi_rimaste[4] = {0, 0, 0, 0};   // B1, B2, L1, L2
    int arma_scelta = 0;                  // 0–3
    std::string ekran;                    // testo della striscia dei guasti (vuoto: nessuno)
    std::string punto;                    // il quadrante del punto di rotta: nome e scarto sul piano (vuoto: niente rotta)
    bool punto_fuori_tempo = false;       // lo scarto è grande
    bool spia_pericolo = false, spia_attenzione = false;
    double ore = 22.0, minuti = 30.0;     // orologio di bordo
    bool notte = false;
    int luce_rossa = 0;   // la manopola ROSSA sulla console
    int luci_nav = 0, uv = 2;   // le altre manopole del pannello LUCI
    bool luci_formazione = false;
    // 0.90: la leva SONDA del pannello POMPE E SEQUENZA e il pulsante FARO SONDA del pannello LUCI; senza la regola del nodo 90 non si disegnano
    bool sonda_mostra = false, sonda_leva = false, sonda_fuori = false, faro_sonda = false;
    // 0.90.1: la spia «СЦЕПКА» del pannello del carburante (accesa a cestello agganciato) e il totalizzatore del travaso sotto il totale (PROPOSTA
    // DI GIOCO, docs/11 §6.7); senza la regola della 0.90.1 non si disegnano
    bool sczepka_mostra = false, sczepka = false;
    double travaso_kg = 0.0;
    int sportello_modo = 0;   // lo sportello del cannone: 0 chiuso, 1 auto, 2 aperto

    // --- aggiunti col cockpit (nodo 5) ---
    double manetta[2] = {0.0, 0.0};       // 0 = MIN, 1 = MAX; col postbruciatore la manetta va su PC (F8)
    double idraulica_bar[2] = {0.0, 0.0};
    bool motore_fermo[2] = {false, false}, fuoco_motore[2] = {false, false};   // nodo 10
    double serbatoi_kg[5] = {0, 0, 0, 0, 0};   // T0, T1, T2, T3, ALI; tutti 0: il totale ripartito sulle capacità
    bool baricentro_ok = true;            // spia BARIC. (sequenza automatica dei serbatoi)
    bool carrello_in_moto = false;        // spie rosse del carrello
    bool gamba_verde[3] = {false, false, false}, gamba_rossa[3] = {false, false, false};   // una spia per gamba: anteriore, sinistra, destra
    int flap_tacca = 0;
    double flap_gradi = 0.0;
    bool aerofreno_aperto = false;
    bool aut_richiesta = false, aut_ok = false;   // l'autenticazione: qualcuno chiede; riconosciuto
    int baie_modo = 0;                    // selettore delle baie: 0 AUT, 1 APR, 2 CHI
    bool armamento_inserito = false;      // coperchio rosso aperto e levetta su
    std::string arma_nome;                // arma della stazione scelta («KAB-500L»), per le strisce
    int ppr = 0, ppi = 0;                 // cartucce di chaff (PPR) e di bengala (PPI)
    bool avviso_lancio = false, disturbo_emette = false, disturbo_pronto = false;   // 0.83: la spia dell'avvisatore di lancio, il disturbatore che emette, e pronto
    int mfd_acceso[2] = {0, 2};           // tasto in alto acceso negli MFD sinistro e destro (la pagina); −1 nessuno
    int sensore_acceso = 0;               // tasto in alto acceso nella vista sensore (F6)
    std::string campo_torretta = "×3,5";  // etichetta del secondo tasto della vista sensore
    // SPO-15 nelle strisce delle viste alta, sensore e carta (nel frontale lo disegna la scena)
    bool spo_contatto = false, spo_aggancio = false;
    double spo_rilevamento_deg = 0.0;     // rispetto alla prua, positivo a destra
    std::string spo_tipo;                 // sigla del tipo («MED»)

    // --- aggiunti con le pagine degli MFD (nodo 7) ---
    std::array<EtichettaMfd, 10> tasti_mfd[2];   // sinistro e destro; 0–4 sopra, 5–9 sotto
    bool tasti_mfd_validi = false;        // false: le etichette fisse della tavola 3
    int mfd_attivo = -1;                  // quello con la cornice accesa: 0 sinistro, 1 destro, −1 nessuno

    // --- tutto il cockpit col mouse (nodo 44) ---
    // Dove stanno le leve e i selettori che non hanno dietro uno stato del simulatore; senza: la posizione iniziale di Cockpit::elementi()
    const std::map<std::string, int, std::less<>>* posizioni = nullptr;
    int posizione(std::string_view id) const;
    bool soccorso_due = false;   // la leva SOCCORSO a due posizioni, com'era fino alla 0.84.2 (per i nastri di prima: regola radio_0843 spenta)
    // Quel che leggono e dove stanno i comandi che hanno dietro un sistema
    std::string nav_riga[2] = {"PR 3  12,4 KM  02:47", "NAV INERZIALE"}, radio_riga = "CAN 05  122,500", iff_riga = "COD 17", nastro = "NASTRO 00:00", volt = "27 V";
    std::string sensore_raffr = "PRONTO", radar_nome = "GOT";
    bool generatore[2] = {true, true}, batteria = true, relyef = true;
    // 1.8.0, le due colonne nuove del frontale: il livello dell'olio dei motori (0–1) e i modi del SAU accesi
    double olio[2] = {1.0, 1.0};
    bool sau_orizzonte = false, sau_quota = false, sau_rotta = false, sau_suolo = false;
    std::string sau_nome = "SPENTO";   // il modo del SAU, per la striscia
    bool termico = false, sensore_caldo = false, accensione = false, radar_emette = false, trasmette = false, pompa_spenta[4] = {false, false, false, false};
    int radar_modo = 1, radar_stretto = 0;   // 0 spento, poi i modi del radar meteo
};

class Cockpit {
public:
    // Il quadrante del punto di rotta su quella palpebra: su quella in cornice, larga 640, accanto all'Ekran corto; su quella larga dopo quello lungo
    static Rettangolo quadrante_punto(const Rettangolo& palpebra);
    explicit Cockpit(const std::string& cartella_dati);   // lancia std::runtime_error

    std::vector<std::string> viste() const;                // id delle viste del telaio
    std::string tasto(std::string_view vista) const;       // «F1», «F7», …
    // Rettangolo di una zona di una vista («frontale», «mondo»); {0,0,0,0} se manca
    Rettangolo zona(std::string_view vista, std::string_view zona) const;

    // Disegna la vista: pannelli, strumenti, cornici degli MFD e dell'HUD. Le zone «mondo», «hud», l'interno degli
    // MFD e «minacce» restano alla scena, che le disegna prima (mondo) o dopo (il resto).
    void disegna(Tela& t, std::string_view vista, const StrumentiVolo& s) const;

    // Una zona dinamica: cosa ci va («hud», «mfd_s», «mfd_d», «spo15», «firma», «immagine», «carta») e dove
    struct ZonaDinamica {
        std::string id;
        Rettangolo r;
    };
    // I rettangoli che disegna lascia alla scena, nella vista indicata
    std::vector<ZonaDinamica> zone_dinamiche(std::string_view vista) const;
    // Il rettangolo di una zona dinamica («mfd_s» è lo schermo tra le righe delle etichette dei tasti, «minacce» il
    // riquadro che contiene «spo15» e «firma»); {0,0,0,0} se nella vista non c'è
    Rettangolo interno(std::string_view vista, std::string_view zona) const;

    // --- tasti degli MFD e ingrandimento delle zone (nodo 7, docs/03_telaio_cockpit.md §4.1) ---
    // Il tasto d'MFD sotto il punto (sul tasto o sulla sua etichetta): mfd 0 sinistro, 1 destro; tasto 0–4 sopra, 5–9 sotto
    bool tasto_mfd(std::string_view vista, int x, int y, int& mfd, int& tasto) const;
    // Disegna le fasce di tasti grandi con le etichette; colore: la rampa (blocco::AMBRA o blocco::HUD)
    void disegna_fasce(Tela& t, const Rettangolo& su, const Rettangolo& giu, const std::array<EtichettaMfd, 10>& tasti,
                       int colore) const;
    // Un pannello del frontale da solo, dove si vuole (1.11.0, accanto a un MFD a pieno schermo): «volo», «quadro_motori», «mfd_s», «mfd_d» com'è lì, senza
    // l'interno; «striscia_pieno» è la riga con Ekran, arma e SPO-15
    void disegna_zona(Tela& t, std::string_view zona, const Rettangolo& dove, const StrumentiVolo& s) const;
    // I vetri delle due colonne della vista sensore (1.11.0), relativi a «lato_s» e «lato_d»: lamiera e nomi li fa disegna(), i valori la scena
    struct LatiSensore {
        static constexpr Rettangolo PIANTA{10, 20, 88, 76}, AZIMUT{10, 100, 88, 15}, AZ{10, 119, 88, 15}, EL{10, 137, 88, 15}, CANALE{10, 188, 88, 15}, CAMPO{10, 218, 88, 15},
            AVVISO{10, 248, 88, 15}, STATO{10, 292, 88, 15}, IDENTITA{10, 311, 88, 15};
        static constexpr Rettangolo LASER{10, 20, 88, 15}, CALORE{16, 42, 22, 100}, DISTANZA{10, 188, 88, 15}, IMPATTO{10, 218, 88, 15}, ARMA{10, 262, 88, 15}, RIMASTE{10, 281, 88, 15},
            BOMBE{10, 300, 88, 31};
    };
    // Livello massimo di una zona secondo [ingrandimento]: 1 solo nella sua vista, 2 anche a 2×, 3 anche a pieno schermo
    int livello_massimo(std::string_view vista, std::string_view zona) const;
    // La zona ingrandibile sotto il punto; vuota se non ce n'è
    std::string zona_ingrandibile(std::string_view vista, int x, int y) const;

    // --- dove guarda la vista e la calotta (nodo 13) ---
    // Lo sguardo della vista dagli assi dell'aereo, in gradi: a destra e in basso. Con l'HUD, l'asse del collimatore resta al centro dell'HUD
    struct Sguardo {
        double destra = 0.0, giu = 0.0;
    };
    Sguardo sguardo(std::string_view vista) const;
    // I vertici del tettuccio nel modello (metri: avanti, a destra, in alto; data/modelli/prizrak.toml) e l'occhio del pilota
    struct Calotta {
        std::array<double, 3> occhio{4.475, 0.0, 2.10}, avanti{6.975, 0.0, 1.64}, cima{4.975, 0.0, 2.36}, dietro{2.975, 0.0, 1.93};
        std::array<double, 3> fianco{5.475, 0.56, 1.84}, coda{2.975, 0.25, 1.83};   // a destra; a sinistra si specchiano
        // 1.8.0: la mezza larghezza dell'archetto in cima, dove si attaccano i montanti (STIMA: nel modello finiscono in un punto solo). Così passano
        // fuori dal vetro dell'HUD
        double arco = 0.10;
    };
    const Calotta& calotta() const { return calotta_; }
    // La calotta sopra il mondo, prima di disegna(): nella zona dell'HUD si vede il fuori, e disegna() la lascia alla scena. Con la tabella di luce
    // anche la tinta dei pannelli di vetro; senza, solo il telaio
    void disegna_vetro(Tela& t, std::string_view vista, const Colormap* luce = nullptr) const;

    // --- il vetro combinatore dell'HUD (0.78.1, catalogo I10) ---
    // La lastra vista dall'occhio: coincide col campo dell'HUD, cioè con la zona «hud» della vista; guardando in basso (F7) è quella del
    // frontale, spostata con le righe del fuori. Vuoto nelle viste da cui non si vede (fianchi, console, carta, sensore). disegna() le mette
    // attorno bordo alto, montanti, traversa e bracci, tutti fuori da questo rettangolo; disegna_vetro() la tinta, a retino, dentro
    Rettangolo vetro_hud(std::string_view vista) const;
    // Il rettangolo che racchiude bordo alto, montanti e traversa (i bracci verso l'unità scendono più giù)
    Rettangolo telaio_vetro_hud(std::string_view vista) const;

    // --- comandi dei pannelli che rispondono al mouse (nodo 13) ---
    // Dal nodo 44 ogni parte del cockpit è qui: chi si legge e chi si muove. Il tipo: strumento, pulsante, leva (due posizioni; tre la leva SOCCORSO dalla 0.84.3: un clic gira fra tutte), rotante (più posizioni)
    // Dal nodo 110 (1.6.0) i tipi stanno in grafica/geometria_clic.hpp, con chi cerca che cosa c'è sotto un punto
    using TipoElemento = TipoElementoPannello;
    using ElementoPannello = prizrak::ElementoPannello;
    static const std::vector<ElementoPannello>& elementi();
    // 0.83.1: la tabella com'era fino alla 0.83.0, prima che le scritte dei pannelli fossero rimesse in ordine e alcuni comandi spostati. I clic
    // stanno sul nastro come punti dello schermo: i nastri di prima si rigiocano con questa (regola pannelli_0831), e ogni clic cade sul comando d'allora
    static const std::vector<ElementoPannello>& elementi_0830();
    // Il comando sotto il punto; id vuoto se non ce n'è. La «manetta» ha nel valore la posizione, 0–1; un rotante ha −1 o +1: da quale parte del centro è il clic.
    // Per i tasti sulle impugnature, che si muovono con loro, serve sapere dove sono le manette
    using ComandoPannello = prizrak::ComandoPannello;
    // `tabella_0830`: con la tabella e le manette d'allora (elementi_0830), per i nastri di prima della 0.83.1
    ComandoPannello comando_sotto(std::string_view vista, int x, int y, const StrumentiVolo* s = nullptr, bool tabella_0830 = false) const;

    // --- l'impaginazione delle scritte dei pannelli (0.83.1, catalogo I12) ---
    // Ogni scritta che disegna() mette su un pannello passa da un solo punto, che ne calcola il riquadro; impagina() rifà lo stesso percorso senza
    // disegnare e restituisce i riquadri, perché una prova possa dire che nessuna scritta esce dal suo gruppo o ne tocca un'altra
    // (test/prove_pannelli_scritte.cpp). Le regole stanno in testa a grafica/src/cockpit.cpp
    struct RiquadroPannello {
        // gruppo: la cornice bianca di un gruppo; titolo: il suo nome, nell'interruzione della linea; didascalia: il nome di un comando, sopra o
        // sotto; posizione: una posizione di un selettore rotante, sull'arco; scritta: ogni altra scritta sul fondo del pannello; lettura: una
        // scritta dentro un comando (il testo di un pulsante, di un display, di una lampada); interna: le cifre delle scale dentro uno strumento;
        // comando: un selettore, o un comando che contiene una scritta
        enum class Genere : std::uint8_t { gruppo, titolo, didascalia, posizione, scritta, lettura, interna, comando };
        Genere genere = Genere::scritta;
        std::string pannello;   // la zona del telaio
        std::string testo;      // la scritta; per un comando che cos'è («selettore», «pulsante», «display», «lampada»)
        Rettangolo r;           // per una scritta tutto l'inchiostro, con l'ombra se c'è
        int gruppo = -1;        // l'indice del riquadro del suo gruppo; −1: sta direttamente sul pannello
        int dentro = -1;        // per una lettura: l'indice del comando che la contiene
        int selettore = -1;     // per una posizione: l'indice del suo selettore
        int riga = 0;           // per una didascalia: +1 sotto il comando, −1 sopra
        // per un selettore: centro, raggio della manopola, raggio dell'arco delle posizioni e angolo della tacca (gradi, 0 in alto, positivo a
        // destra); per una posizione: l'àncora sull'arco e il suo angolo
        int cx = 0, cy = 0, raggio = 0, arco = 0;
        double angolo = 0.0;
    };
    // I riquadri delle scritte e dei comandi della vista in questo stato. Con `nuda`, lì si disegna la vista senza nessuna scritta: sotto il
    // riquadro di una scritta ci dev'essere solo il fondo
    std::vector<RiquadroPannello> impagina(std::string_view vista, const StrumentiVolo& s, Tela* nuda = nullptr) const;
    // Il tipo di un comando dal suo nome, anche per quelli che non sono nella tabella (i tasti sulle impugnature, le spie sotto la firma); falso: non c'è
    static bool tipo_comando(std::string_view id, TipoElemento& tipo);
    // La geometria dei clic di questo cockpit: le zone del file, le tabelle dei comandi, gli schermi (nodo 110). Le parti che stanno fuori dal cockpit
    // (pieno schermo, carta F3, blocco appunti) le aggiunge il volo: app/geometria_schermo.hpp
    const GeometriaClic& geometria() const { return geometria_; }
    // Il pannello sotto il punto, per l'aiuto: vuoto sul mondo, sull'HUD, sulla carta e sugli schermi, dove un cartellino starebbe davanti a quel che si guarda
    std::string pannello_sotto(std::string_view vista, int x, int y) const;

    // Il fuori di ripiego nella zona «mondo»: cielo, colline e campi della tavola 3 con prua, assetto e quota radar,
    // il fianco in virata della tavola F8/F9 nelle console; di notte terreno al livello di luce 3 e stelle. Per le
    // istantanee e per le viste che la scena non rende ancora.
    void disegna_fuori(Tela& t, std::string_view vista, const StrumentiVolo& s) const;

private:
    struct Zona {
        std::string id;
        Rettangolo r;
        std::string descrizione;
    };
    struct Vista {
        std::string id, nome, tasto;
        std::vector<Zona> zone;
        Sguardo sguardo;
    };
    const Vista* vista(std::string_view id) const;
    void disegna_vista(Tela& t, std::string_view vista, const StrumentiVolo& s, std::vector<RiquadroPannello>* riquadri, bool senza_scritte) const;

    std::vector<Vista> viste_;
    int riga_basso() const;
    void prepara_geometria();
    void prepara_fondi();
    void prepara_vetri();
    Tela fondo_motori_{160, 168}, fondo_armi_{160, 168}, fondo_striscia_{960, 48};   // disegnati una volta sola: vernice, ghiere, lamiera
    std::map<std::string, Tela, std::less<>> fondi_viste_;   // nodo 113: F6, F7, F8 e F9 per intero, coi pannelli al loro posto
    // Le parti piene della calotta e il ciglio, vista per vista: i tratti di riga che coprono, coi loro colori
    struct Fermo {
        struct Tratto {
            int y, x, n;
            std::size_t da;   // dove cominciano i suoi colori in `punti`
        };
        std::vector<Tratto> tratti;
        std::vector<std::uint8_t> punti;
    };
    std::map<std::string, Fermo, std::less<>> vetri_;
    GeometriaClic geometria_;
    Calotta calotta_;
    std::map<std::string, int, std::less<>> ingrandimento_;   // pannello → livello massimo
    Carattere b7_, b10_, cifre5_, fosforo_;
    Colormap luce_, nebbia_giorno_, nebbia_notte_;
};

}  // namespace prizrak
