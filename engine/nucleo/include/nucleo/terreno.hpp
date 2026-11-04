#pragma once
// Terreno di un teatro: griglia regolare di quote e classi del suolo nel piano locale (x verso est, y verso nord,
// metri). File di tools/terreno (formato in tools/terreno/README.md): quote.ter «TER1», suolo.ter «SUO1»; riga 0 =
// nord, colonna 0 = ovest; (x0, y0) è il centro della cella nord-ovest. Senza file, un terreno procedurale di prova.

#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

enum class Suolo : std::uint8_t {
    campi = 0, prati = 1, latifoglie = 2, conifere = 3, acqua = 4, abitato = 5, industria = 6, roccia = 7
};

class Terreno {
public:
    static Terreno carica(const std::string& cartella);   // quote.ter e suolo.ter; lancia std::runtime_error
    static Terreno procedurale(int lato_celle = 513, double lato_m = 90.0, std::uint64_t seme = 1986);
    static Terreno piatto(int lato_celle, double lato_m, double quota);   // per le prove

    int colonne() const { return colonne_; }
    int righe() const { return righe_; }
    double lato() const { return lato_; }
    double lat_c() const { return lat_c_; }
    double lon_c() const { return lon_c_; }
    // Coordinate del centro della cella (colonna, riga)
    double x(int c) const { return x0_ + c * lato_; }
    double y(int r) const { return y0_ - r * lato_; }
    float quota_cella(int c, int r) const { return quote_[indice(c, r)]; }
    Suolo suolo_cella(int c, int r) const { return static_cast<Suolo>(suolo_[indice(c, r)]); }
    double quota(double x, double y) const;   // bilineare, bloccata ai bordi
    double quota_minima() const { return zmin_; }
    double quota_massima() const { return zmax_; }
    // I bordi della griglia, in metri: la zona in cui ci sono i dati
    double ovest() const { return x0_ - lato_ / 2.0; }
    double est() const { return x0_ + (colonne_ - 0.5) * lato_; }
    double nord() const { return y0_ + lato_ / 2.0; }
    double sud() const { return y0_ - (righe_ - 0.5) * lato_; }
    // Dal geografico al piano locale (equirettangolare attorno al centro)
    void metri(double lat, double lon, double& x, double& y) const;
    const std::string& origine() const { return origine_; }

private:
    std::size_t indice(int c, int r) const { return static_cast<std::size_t>(r) * colonne_ + c; }
    void calcola_estremi();

    int colonne_ = 0, righe_ = 0;
    double lato_ = 90.0, lat_c_ = 50.6, lon_c_ = 9.9, x0_ = 0.0, y0_ = 0.0;
    double zmin_ = 0.0, zmax_ = 0.0;
    std::vector<float> quote_;
    std::vector<std::uint8_t> suolo_;
    std::string origine_;
};

}  // namespace prizrak
