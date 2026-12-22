#pragma once
// Il fotoregistratore della torretta (ФКП) e la fisica dell'immagine (nodo 105, 1.1.0, regola fkp_105; docs/05 §2.1 e §3; dossier 40
// §2.1, §4.3, R1–R4, R18; dossier 18 §8.2 e §10; dossier 02 §1.6). Qui i pezzi senza stato del volo, perché si provino da soli:
//  - DatiFkp: i numeri di data/sensori/fkp.toml, ognuno con la sua natura ([A], [M], [B], CALCOLO, STIMA o PROPOSTA DI GIOCO);
//  - le formule: la risoluzione al suolo d'una coppia di righe, il mosso nella posa, il contrasto che la peggiora, il grado di leggibilità
//    0–9 sulla scala NIIRS (strumento dichiarato del gioco, R18) e, per un oggetto, fin dove arriva la lettura: rilevato (Johnson, un
//    ciclo sulla dimensione critica), riconosciuto (la classe) e identificato (il tipo) con le soglie per classe della tabella sovietica
//    (dossier 40 §4.3); mimetizzato vuol dire dettaglio 1,5 volte più fine;
//  - il fotogramma: lo schermo della torretta in quel momento, in 16 grigi, e quel che il motore ne calcola. Il calcolo non si mostra in
//    volo (decisione C8 dell'utente): serve al debriefing e ai nodi dopo. Niente di questo entra nell'impronta del volo.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

// Una classe d'oggetto della tabella sovietica delle scale (dossier 40 §4.3), o della tabella NATO dove quella non ha la voce (dossier 18 §8.2)
struct ClasseFkp {
    std::string nome;                     // la chiave: «radar», «rampe», «mezzi_fermi», …
    std::string titolo;                   // come la scrive il debriefing: «STAZIONE RADAR»
    std::vector<std::string> categorie;   // le categorie dei modelli che la danno (data/modelli, «categoria»)
    std::vector<std::string> nomi;        // pezzi del nome del modello, in minuscolo, che la danno
    double riconosce_m = 0.67;            // m al suolo per coppia di righe: fin qui si legge la classe
    double identifica_m = 0.31;           // e fin qui il tipo
    double riconosce_prima_m = 0.0;       // le soglie di prima della 1.5.1 (regola correzione_151 spenta), dove sono cambiate; 0: le stesse
    double identifica_prima_m = 0.0;
};

struct DatiFkp {
    // --- la pellicola e lo scatto (dossier 40 §2.1, R1–R3: il ФКП-ЕУ del MiG-29) ---
    int fotogrammi = 700;                 // 20 m di pellicola da 35 mm, fotogramma 25 × 25 mm: CALCOLO su dati [A]
    double posa_s = 0.05;                 // 1/20 s [A]
    double serie_s = 1.0;                 // tenendo il tasto, un fotogramma al secondo [A]
    double raffica_hz = 9.0;              // al grilletto 8–10 fotogrammi/s; 9 nel modo d'uso [A]
    double raffica_dopo_s = 2.0;          // e continua 2 s dopo il rilascio [A]
    double automatico_s = 1.75;           // in automatico, uno ogni 1,75 s… [A]
    double automatico_aggancio_s = 1.0;   // …e uno al secondo dopo l'aggancio [A]
    bool automatico = true;               // l'automatico acceso al decollo; si spegne dalla pagina REG (PROPOSTA DI GIOCO)
    // --- l'immagine (dossier 18 §10; dossier 02 §1.6; dossier 40 §4.3) ---
    double contrasto_rif = 0.3;           // sotto questo contrasto apparente servono dettagli più grossi: GRD × √(rif/C) (PROPOSTA DI GIOCO)
    double contrasto_min = 0.02;          // sotto, niente: la soglia di Koschmieder (3,912 = ln 50) [A]
    double johnson_rileva = 1.0;          // cicli sulla dimensione critica per rilevare [A]
    double mimetizzato = 1.5;             // un oggetto mimetizzato vuole dettagli 1,5 volte più fini [A] (uso PROPOSTA DI GIOCO, R18)
    double rete_m = 15.0;                 // un oggetto entro tanti metri da una rete mimetica del mondo è mimetizzato (STIMA)
    std::array<double, 8> niirs_m{9.0, 4.5, 2.5, 1.2, 0.75, 0.40, 0.20, 0.10};   // le soglie dei gradi da 1 a 9, m al suolo [A]
    int oggetti_max = 24;                 // gli oggetti scritti per fotogramma, dal centro verso il bordo (gli altri si contano soltanto)
    double raggio_max_m = 3000.0;         // il raggio attorno al centro dove si cercano i corpi del mondo (STIMA, per il costo)
    std::vector<std::string> reti{"rete mimetica"};   // i modelli che mimetizzano
    std::vector<ClasseFkp> classi;        // in ordine: vince la prima che combacia; l'ultima vale per tutto il resto

    static DatiFkp carica(const std::string& file);   // senza il file, i valori qui sopra e le classi di serie
    // Gli stessi dati con le soglie di prima della 1.5.1, per i nastri di prima
    DatiFkp prima_della_151() const;
    // La classe d'un modello del mondo, dal nome e dalla categoria. `in_marcia`: un mezzo d'una colonna che si muove
    const ClasseFkp& classe(const std::string& nome_modello, const std::string& categoria, bool in_marcia) const;
    bool e_rete(const std::string& nome_modello) const;
};

// Fin dove arriva la lettura d'un oggetto. Ogni gradino vuole il precedente
enum class LetturaFkp : std::uint8_t { niente, rilevato, riconosciuto, identificato };
const char* nome_lettura(LetturaFkp l);

// Quale dei quattro modi ha fatto lo scatto. Il segno sul bordo della pellicola: due punti per la raffica, uno per gli altri (R4)
enum class ModoFkp : std::uint8_t { singolo, serie, raffica, automatico };
const char* nome_modo(ModoFkp m);

// --- le formule (dossier 18 §10.1–10.3) ---
// Una coppia di righe sulla perpendicolare alla linea di vista: 2 · IFOV · D, con IFOV = campo verticale / righe. Il fattore di Kell
// non c'è, come nel dossier 18 §10.1
double grd_perpendicolare(double distanza_m, double campo_v_gradi, double righe);
// Lungo il terreno: GRD / sen(depressione); la depressione non scende sotto mezzo grado
double grd_suolo(double grd_perp_m, double depressione_gradi);
// Il dettaglio che resta: il mosso si somma in quadratura (PROPOSTA DI GIOCO), il contrasto sotto il riferimento allarga, sotto il minimo
// non resta niente (infinito)
double grd_efficace(double grd_m, double mosso_m, double contrasto, const DatiFkp& d);
// Il grado di leggibilità 0–9 dalla scala NIIRS (dossier 18 §8.2): 0 se non si legge niente (infinito o non finito)
int grado_leggibilita(double grd_m, const DatiFkp& d);
// La lettura d'un oggetto: rilevato se la dimensione critica ha almeno un ciclo (Johnson), riconosciuto e identificato con le soglie della classe.
// Mimetizzato: il dettaglio dev'essere 1,5 volte più fine per ogni gradino
LetturaFkp lettura_oggetto(double dimensione_m, double grd_efficace_m, const ClasseFkp& c, bool mimetizzato, const DatiFkp& d);

// Un oggetto del mondo dentro un fotogramma, con la verità accanto a ciò che la foto permette di leggere
struct OggettoFkp {
    std::string nome;           // la verità: il nome dell'elemento o del modello
    std::string classe;         // la classe della tabella (la chiave)
    double x = 0, y = 0, z = 0;
    double distanza_m = 0.0, dimensione_m = 0.0, grd_m = 0.0, mosso_m = 0.0, contrasto = 0.0;
    bool esca = false, relitto = false, mimetizzato = false;
    LetturaFkp lettura = LetturaFkp::niente;
    // 1.4.0 (nodo 108, il tavolo luminoso): dove cade nell'immagine (punti del fotogramma), quanti punti fa un metro lì, il modello e chi è
    // (un nome che resta lo stesso da un fotogramma all'altro). Servono a riportare una marca del tavolo sull'oggetto vero; il volo non li legge
    double u = -1.0, v = -1.0, px_m = 0.0;
    std::string modello, chi;
};

// 1.4.0: la camera dello scatto, per riportare un punto del fotogramma sul terreno (la marca del tavolo che non cade su un oggetto noto)
struct CameraScatto {
    double x = 0.0, y = 0.0, z = 0.0, prua = 0.0, becc = 0.0, campo = 0.0;
    bool c_e = false;
};

// Un fotogramma: lo schermo della torretta in quel momento (16 grigi, 0 nero) e i suoi numeri
struct FotogrammaFkp {
    int numero = 0;                    // 1 il primo della pellicola
    double t = 0.0;                    // secondi dalla partenza
    std::uint64_t passo = 0;
    ModoFkp modo = ModoFkp::singolo;
    double nastro_s = -1.0;            // dov'è il segno sul nastro del registratore; negativo: il nastro era fermo
    int canale = 0;                    // 0 TV, 1 BL, 2 termico
    int campo = 0;                     // il campo della TV: 0 largo, 1 medio, 2 stretto
    double campo_gradi = 0.0;          // orizzontale
    bool torretta_fuori = false;
    bool cielo = true;                 // la linea di mira non tocca il terreno
    double distanza_m = 0.0, depressione_gradi = 0.0, lux = 0.0;
    double grd_perp_m = 0.0, grd_suolo_m = 0.0, mosso_m = 0.0, contrasto = 0.0, grd_m = 0.0;
    int grado = 0;
    std::vector<OggettoFkp> oggetti;   // dal centro verso il bordo, al più DatiFkp::oggetti_max
    int oggetti_tutti = 0;             // quanti erano dentro, scritti o no
    int w = 0, h = 0;
    std::vector<std::uint8_t> grigi;   // w × h, da 0 a 15
    double cx = 0.0, cy = 0.0;         // 1.4.0: dove la linea di mira tocca il terreno
    CameraScatto camera;               // 1.4.0
};

}  // namespace prizrak
