#pragma once
// L'immagine finita, dopo la tela e prima dello schermo: i bordi lisci e i tubi d'epoca. Non tocca la tela: niente simulazione, niente impronta, niente nastri.
// Bordi lisci: dietro ogni gradino ricostruisce la linea vera, e la ridisegna a risoluzione più alta. Retino e angoli netti restano come sono, perché non sono gradini.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace prizrak {

struct OpzioniImmagine {
    enum Tubo { nessuno, vga, svga, tv_composito, tv_antenna, verdi, ambra, a_mano, N_TUBI };
    enum Maschera { griglia, triadi, fessure, N_MASCHERE };
    enum Fosfori { a_colori, fosfori_verdi, fosfori_ambra, fosfori_bianchi, N_FOSFORI };

    bool bordi_lisci = true;
    int tubo = nessuno, maschera_tipo = griglia, fosfori = a_colori;
    double righe = 0.0, maschera = 0.0, curvatura = 0.0, bagliore = 0.0, persistenza = 0.0, sbavatura = 0.0;
    double convergenza = 0.0, vignetta = 0.0, rumore = 0.0, instabilita = 0.0;
    bool operator==(const OpzioniImmagine&) const = default;

    void scegli_tubo(int t);   // i valori di quel tubo; a_mano li lascia dove sono
    bool schermo() const;      // qualcosa da fare oltre ai bordi
    bool neutra() const { return !bordi_lisci && !schermo(); }   // i pixel nudi: la presentazione di sempre
};

class Immagine {
public:
    Immagine();
    ~Immagine();
    // indici: la tela, 640×480. lut: i 256 colori già pronti per lo schermo. k: quante volte più grande, da 1 a 8
    void elabora(const std::uint8_t* indici, const std::uint32_t* lut, const OpzioniImmagine& o, int k);
    const std::uint32_t* pixel() const { return uscita_; }
    int larghezza() const { return w_; }
    int altezza() const { return h_; }
    void salva_bmp(const std::string& percorso) const;   // 24 bit

    // Dal punto del vetro curvo al punto della tela. u e v da −1 a 1
    static void curva(double curvatura, double& u, double& v);

private:
    struct Rami;
    void prepara_colori(const std::uint32_t* lut, const OpzioniImmagine& o);
    void sorgente(const std::uint8_t* indici, const OpzioniImmagine& o);
    void ingrandisci(const std::uint8_t* indici, const OpzioniImmagine& o);
    void segna_retino(const std::uint8_t* indici);
    void bordi_orizzontali(const std::uint8_t* indici);
    void bordi_verticali(const std::uint8_t* indici);
    void calcola_bagliore();
    void aggiungi_bagliore(double forza);
    void righe_e_maschera(const OpzioniImmagine& o);
    void trema_e_converge(const OpzioniImmagine& o);
    void vetro(const OpzioniImmagine& o);

    int k_ = 0, w_ = 0, h_ = 0;
    std::uint64_t fotogramma_ = 0;
    std::uint32_t lut_grezza_[256]{}, colori_[256]{};
    std::vector<std::uint8_t> diverso_;           // 256×256: due colori che l'occhio distingue
    std::vector<std::uint8_t> retino_;            // i puntini del retino, che non si lisciano
    std::vector<std::uint32_t> fonte_, fosforo_;  // alla misura della tela
    std::vector<std::uint32_t> grande_, curvo_;   // a k volte
    std::vector<std::uint16_t> bagliore_, appoggio_;
    struct Punto { std::int32_t da; std::uint8_t fx, fy, luce, dentro; };
    std::vector<Punto> mappa_;
    double curvatura_mappa_ = -1.0, vignetta_mappa_ = -1.0;
    int k_mappa_ = 0;
    const std::uint32_t* uscita_ = nullptr;
    std::unique_ptr<Rami> rami_;
};

}  // namespace prizrak
