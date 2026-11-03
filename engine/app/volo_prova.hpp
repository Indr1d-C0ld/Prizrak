#pragma once
// Volo (nodi 3–5): il Prizrak col modello di volo a 6 gradi di libertà sul terreno di Fulda (o procedurale), comandato
// dal pilota con cloche, pedaliera e manetta, fly-by-wire e autopilota, visto dal cockpit (grafica/cockpit.hpp) in
// tutte le viste del telaio: F1 frontale (mondo, HUD, MFD della carta e della torretta, SPO-15 e firma), F2 alta,
// F3 carta, F6 sensore, F7 pannello completo, F8 e F9 console. La torretta si stabilizza sul terreno (lasciato il
// comando, resta sul punto che guardava). Armi (nodo 5): baie (2,5 s), laser della torretta sul punto guardato (40 s di calore, 60 s per
// smaltirlo), due KAB-500L guidate sulla macchia con l'indice di sgancio nell'HUD, danni al sito, MIM-23B della
// batteria con l'esito sul Prizrak, esplosioni, fumo e scie. Schianto col terreno; R per ripartire.

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "grafica/caratteri.hpp"
#include "grafica/cockpit.hpp"
#include "grafica/effetti.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa_terreno.hpp"
#include "difesa.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/brandeggio.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/torretta.hpp"
#include "nucleo/volo.hpp"
#include "scena.hpp"

namespace prizrak {

class VoloProva : public Scena {
public:
    VoloProva(const std::string& cartella_dati, RegolazioniBrandeggio r = {});

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;
    const Palette& palette() const override { return pal_; }
    std::uint64_t passi() const override { return passi_; }
    std::uint64_t impronta() const override;
    const Terreno& terreno() const { return terreno_; }
    const Aereo& aereo() const { return aereo_; }
    bool schiantato() const { return schianto_; }
    const Torretta& torretta() const { return torretta_; }
    const std::optional<std::array<double, 3>>& punto_stabilizzato() const { return punto_; }
    const DifesaAerea* difesa() const { return difesa_.get(); }
    bool torretta_fuori() const { return torretta_fuori_ && torretta_moto_ <= 0.0; }
    // Punto di partenza (e di ripartenza con R): latitudine, longitudine, metri sul terreno, prua
    void imposta_partenza(double lat, double lon, double sul_terreno, double prua);
    // La torretta stabilizzata su un punto del mondo (asservimento a un bersaglio noto)
    void punta_torretta_su(double x, double y, double z) {
        punto_ = std::array<double, 3>{x, y, z};
        comandava_ = stabilizzata_ = false;
    }
    // Dove la linea di mira vera della torretta incontra il terreno (per le prove)
    std::optional<std::array<double, 3>> punto_guardato() const;

    // --- armi (nodo 5) ---
    static constexpr double BAIE_S = 2.5, LASER_MAX_S = 40.0, LASER_RAFFREDDA_S = 60.0;
    bool baie_aperte() const { return baie_aperte_ && baie_moto_ <= 0.0; }   // del tutto
    bool baie_in_moto() const { return baie_moto_ > 0.0; }
    bool laser_acceso() const { return laser_; }
    bool laser_in_raffreddamento() const { return raffredda_; }
    double calore_laser() const { return calore_s_; }   // secondi di designazione accumulati (0–40)
    const std::optional<std::array<double, 3>>& macchia() const { return macchia_; }
    bool mascherata() const;                            // le baie aperte coprono la linea di mira
    int kab_rimaste() const { return kab_rimaste_; }
    const std::vector<Ordigno>& bombe() const { return bombe_; }
    const std::optional<std::array<double, 3>>& impatto_previsto() const { return impatto_; }   // indice di sgancio
    double caduta_prevista() const { return caduta_s_; }
    // il bersaglio designato (dove la torretta è stabilizzata) e lo scarto dell'impatto previsto lungo la rotta
    std::optional<double> scarto_sgancio() const;
    bool abbattuto() const { return abbattuto_; }
    int danni() const { return danni_; }
    const std::string& ekran() const { return ekran_; }
    const Effetti& effetti() const { return effetti_; }
    const std::vector<std::string>& registro() const { return registro_; }   // esiti (sgancio, impatti, missili)

    // --- cockpit ---
    const std::string& vista() const { return vista_; }
    void scegli_vista(const std::string& id);   // un id del telaio; gli altri si ignorano
    const Cockpit& cockpit() const { return cockpit_; }
    Rettangolo area_torretta() const;           // dove si trascina l'immagine della torretta (mouse a sfera)
    StrumentiVolo strumenti() const;            // dal modello di volo e dai sistemi, per Cockpit::disegna

private:
    struct Posa {
        double x, y, z, prua, becc, rollio;
    };
    void riparti();
    void stabilizza_torretta(bool comando, double dt);
    std::optional<std::array<double, 3>> punto_a_terra(const std::array<double, 3>& da, const std::array<double, 3>& dir) const;
    // la camera sull'asse del corpo, girata a destra e abbassata (gradi), sul rettangolo r
    Camera camera_corpo(const Posa& a, const Rettangolo& r, double destra, double giu) const;
    void disegna_mondo(Tela& t, const Camera& cam);
    void disegna_torretta(Tela& t, const Rettangolo& r, const Posa& a, double az, double el);
    void disegna_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a);
    void disegna_spo15(Tela& t, const Rettangolo& r);
    void disegna_firma(Tela& t, const Rettangolo& r, const Posa& a);
    void disegna_carta(Tela& t, const Rettangolo& r, const Posa& a);
    void disegna_mfd_carta(Tela& t, const Rettangolo& r, const Posa& a);
    StrumentiVolo strumenti(const Posa& a) const;
    void crea_difesa();
    void passo_armi(const ComandiBanco& c, double dt);
    void esiti_difesa();
    void annota(const std::string& riga);
    void disegna_indice_sgancio(Tela& t, const Camera& cam, const Rettangolo& r);

    Palette pal_;
    Colormap luce_, nebbia_;
    Carattere a14_, b10_, b7_, fosforo_;
    Cockpit cockpit_;
    std::string vista_ = "frontale";
    Terreno terreno_;
    std::unique_ptr<ResaTerreno> resa_;
    Illuminazione il_;
    std::array<double, 256> luminanza_{};
    Aereo aereo_;
    Posa posa_{}, posa_prec_{};
    ComandiVolo volo_;                 // cloche, pedaliera e manetta dopo le rampe dei tasti
    double cloche_kx_ = 0.0, cloche_ky_ = 0.0, pedale_k_ = 0.0;   // contributo dei tasti
    bool schianto_ = false;
    Brandeggio brandeggio_;
    Torretta torretta_, precedente_;
    std::optional<std::array<double, 3>> punto_;   // punto del terreno su cui la torretta è stabilizzata
    bool comandava_ = false;                        // il brandeggio era comandato al passo prima
    bool stabilizzata_ = false;                     // al passo prima era già sul punto (anticipo del servo)
    std::uint64_t passi_ = 0;
    double ms_resa_ = 0.0;
    std::string dati_;
    std::unique_ptr<DifesaAerea> difesa_;
    std::string errore_difesa_;
    FirmaRadar firma_ = FirmaRadar::costante(1.0);
    bool firma_vera_ = false;
    bool torretta_fuori_ = false;
    double torretta_moto_ = 0.0;   // secondi che mancano alla fine dell'uscita o del rientro (4 s)
    double partenza_[4] = {50.53, 9.55, 500.0, 100.0};   // lat, lon, metri sul terreno, prua
    std::vector<std::array<double, 2>> scia_;   // posizioni ogni secondo, per la carta

    // armi (nodo 5)
    std::unique_ptr<DatiArma> kab_;
    int kab_rimaste_ = 2, bombe_lanciate_ = 0;
    std::vector<Ordigno> bombe_;
    bool baie_aperte_ = false;           // comandate
    double baie_moto_ = 0.0;             // secondi alla fine dell'apertura o della chiusura
    bool sgancio_chiesto_ = false;       // aspetta le baie aperte
    double chiudi_baie_tra_ = -1.0;      // sequenza automatica: richiude dopo lo sgancio
    bool laser_ = false, raffredda_ = false;
    double calore_s_ = 0.0;
    std::optional<std::array<double, 3>> macchia_;
    std::optional<std::array<double, 3>> impatto_;
    double caduta_s_ = 0.0;
    Effetti effetti_;
    std::vector<std::array<double, 3>> relitti_;   // colonne di fumo
    bool abbattuto_ = false;
    int danni_ = 0;
    std::string ekran_, avviso_;
    double avviso_s_ = 0.0;
    std::vector<std::string> registro_;
};

}  // namespace prizrak
