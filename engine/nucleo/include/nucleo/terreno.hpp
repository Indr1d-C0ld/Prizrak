#pragma once
// Terreno di un teatro: griglia regolare di quote e classi del suolo nel piano locale (x verso est, y verso nord,
// metri). File di tools/terreno (formato in tools/terreno/README.md): quote.ter «TER1», suolo.ter «SUO1»; riga 0 =
// nord, colonna 0 = ovest; (x0, y0) è il centro della cella nord-ovest. Senza file, un terreno procedurale di prova.
// Una griglia da 90 m non contiene una buca da 5: sopra ci sono i timbri dei crateri (dossier 16 §6.6). La griglia è una sola e si condivide; copiare un
// Terreno non la duplica, e ogni copia ha i suoi timbri: ogni volo ha il suo suolo rotto.

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace prizrak {

enum class Suolo : std::uint8_t {
    campi = 0, prati = 1, latifoglie = 2, conifere = 3, acqua = 4, abitato = 5, industria = 6, roccia = 7
};

class Terreno {
public:
    // Attorno ai dati, MARGINE_CELLE di griglia in più: una rampa di campi dalla quota del bordo a un piano alla quota media del bordo, che continua
    // oltre (quota() bloccata all'ultima cella). Così il suolo che si vede è quello che si tocca. Un multiplo di 32, i blocchi della resa non si spostano
    static constexpr int MARGINE_CELLE = 64;
    // quote.ter e suolo.ter; lancia std::runtime_error. Nastro prima della 0.66: tutte_le_piste falso, il terreno di allora (solo la Sosna è spianata)
    static Terreno carica(const std::string& cartella, int margine = MARGINE_CELLE, bool tutte_le_piste = true);
    static Terreno procedurale(int lato_celle = 513, double lato_m = 90.0, std::uint64_t seme = 1986);
    static Terreno piatto(int lato_celle, double lato_m, double quota, Suolo suolo = Suolo::prati);   // per le prove

    int colonne() const { return colonne_; }
    int righe() const { return righe_; }
    double lato() const { return lato_; }
    double lat_c() const { return lat_c_; }
    double lon_c() const { return lon_c_; }
    // Coordinate del centro della cella (colonna, riga)
    double x(int c) const { return x0_ + c * lato_; }
    double y(int r) const { return y0_ - r * lato_; }
    float quota_cella(int c, int r) const { return q_[indice(c, r)]; }
    Suolo suolo_cella(int c, int r) const { return static_cast<Suolo>(s_[indice(c, r)]); }
    double quota(double x, double y) const { return quota_griglia(x, y) + rilievo(x, y); }   // il suolo vero: la griglia e i crateri
    double quota_griglia(double x, double y) const;   // bilineare, bloccata ai bordi, senza crateri
    double quota_maglia(double x, double y) const;    // senza crateri, sui due triangoli della cella come li disegna ResaTerreno
    // I crateri (dossier 16 §6.1 e §6.6). Il centro si arrotonda a 10 cm e il diametro al cm, come il teatro li salva: dopo una sortita il suolo è lo stesso
    struct Timbro {
        double x = 0, y = 0, diametro = 0;
    };
    void timbra(double x, double y, double diametro);
    void togli_timbri();
    const std::vector<Timbro>& timbri() const { return timbri_; }
    double rilievo(double x, double y) const {
        return timbri_.empty() || x < tx0_ || x > tx1_ || y < ty0_ || y > ty1_ ? 0.0 : somma_timbri(x, y);
    }
    // La forma: conca parabolica fino al raggio, profonda D/4, labbro alto 0,08·D sull'orlo, coltre che cala fino a 3 raggi
    static double profilo(double r, double diametro);
    Suolo suolo_a(double x, double y) const;   // la cella più vicina
    bool spianata(double x, double y) const;   // dentro una spianata (data/terreno/.../spianate.toml), quella piana
    double quota_minima() const { return zmin_; }
    double quota_massima() const { return zmax_; }
    // I bordi della zona in cui ci sono i dati, in metri: la griglia va oltre, del margine
    double ovest() const { return x0_ + (margine_ - 0.5) * lato_; }
    double est() const { return x0_ + (colonne_ - margine_ - 0.5) * lato_; }
    double nord() const { return y0_ - (margine_ - 0.5) * lato_; }
    double sud() const { return y0_ - (righe_ - margine_ - 0.5) * lato_; }
    double quota_oltre() const { return quota_oltre_; }   // quella del piano
    // Dal geografico al piano locale (equirettangolare attorno al centro)
    void metri(double lat, double lon, double& x, double& y) const;
    void gradi(double x, double y, double& lat, double& lon) const;
    const std::string& origine() const { return origine_; }

private:
    std::size_t indice(int c, int r) const { return static_cast<std::size_t>(r) * colonne_ + c; }
    void calcola_estremi();
    void allarga(int margine);
    void sigilla();   // fatto il terreno: la griglia passa alla parte condivisa
    void spiana(const std::string& percorso, bool tutte_le_piste);   // prima di sigillare
    struct Spianata {
        double x = 0, y = 0, ux = 0, uy = 1, meta_l = 0, meta_w = 0;
    };
    std::vector<Spianata> spianate_;
    double somma_timbri(double x, double y) const;

    int colonne_ = 0, righe_ = 0, margine_ = 0;
    double quota_oltre_ = 0.0;
    double lato_ = 90.0, lat_c_ = 50.6, lon_c_ = 9.9, x0_ = 0.0, y0_ = 0.0;
    double zmin_ = 0.0, zmax_ = 0.0;
    std::vector<float> quote_;            // solo mentre si costruisce
    std::vector<std::uint8_t> suolo_;
    struct Griglia {
        std::vector<float> quote;
        std::vector<std::uint8_t> suolo;
    };
    std::shared_ptr<const Griglia> griglia_;
    const float* q_ = nullptr;
    const std::uint8_t* s_ = nullptr;
    std::vector<Timbro> timbri_;          // in ordine di creazione: la somma è sempre nello stesso ordine
    std::unordered_map<std::int64_t, std::vector<int>> celle_timbri_;
    double tx0_ = 0, tx1_ = 0, ty0_ = 0, ty1_ = 0;
    std::string origine_;
};

}  // namespace prizrak
