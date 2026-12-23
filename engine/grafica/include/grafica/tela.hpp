#pragma once
// Tela unica a 256 colori indicizzati (visione §8). Tutto il disegno avviene qui; la piattaforma converte
// gli indici con la palette solo al momento di presentare. Ripresa da melchior-688.

#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

// La misura della tela e la focale del mondo (nodo 111): stanno solo qui, e tutto il resto ne viene. La focale è in punti, una sola per ogni vista di
// cabina: la usano il mondo, il vetro dell'HUD, lo sguardo e la mira del casco, che entra nella simulazione. Una zona più larga vede di più, non più grande
struct MisuraTela {
    int w, h;
    double focale;
};
// La tela di oggi: 64° sui suoi 640 punti, cioè 320 / tan 32° = 512,107. Il numero è scritto in esadecimale perché è quello, fino all'ultima cifra
inline constexpr MisuraTela TELA_640{640, 480, 0x1.000db3ca8e8a3p+9};
// La tela nuova (docs/14, decisione dell'utente del 22/12/2026): 76° sui suoi 960 punti. Preparata, non ancora applicata: tocca al nodo 112
inline constexpr MisuraTela TELA_960{960, 540, 614.4};
#ifdef PRIZRAK_TELA_DI_PROVA
inline constexpr MisuraTela MISURA_TELA = TELA_960;   // la controprova: solo con l'opzione di CMake, mai nel gioco che si consegna
#else
inline constexpr MisuraTela MISURA_TELA = TELA_640;   // la riga che cambia
#endif
inline constexpr int LARGHEZZA_TELA = MISURA_TELA.w;
inline constexpr int ALTEZZA_TELA = MISURA_TELA.h;
inline constexpr double FOCALE_MONDO = MISURA_TELA.focale;

struct Rettangolo {
    int x = 0, y = 0, w = 0, h = 0;
};

class Palette;

class Tela {
public:
    Tela(int w = LARGHEZZA_TELA, int h = ALTEZZA_TELA);

    int larghezza() const { return w_; }
    int altezza() const { return h_; }
    const std::uint8_t* dati() const { return pix_.data(); }
    std::uint8_t at(int x, int y) const { return pix_[static_cast<std::size_t>(y) * w_ + x]; }

    void imposta_ritaglio(Rettangolo r);   // il disegno è limitato a questo rettangolo
    void togli_ritaglio();
    const Rettangolo& ritaglio() const { return rit_; }
    // Riga y per i cicli di disegno veloci: chi scrive resta dentro ritaglio() da solo.
    std::uint8_t* riga(int y) { return pix_.data() + static_cast<std::size_t>(y) * w_; }

    void riempi(std::uint8_t c);
    void pixel(int x, int y, std::uint8_t c);
    void rettangolo_pieno(int x, int y, int w, int h, std::uint8_t c);
    void cornice(int x, int y, int w, int h, std::uint8_t c);
    void linea_orizzontale(int x0, int x1, int y, std::uint8_t c);
    void linea_verticale(int x, int y0, int y1, std::uint8_t c);
    void linea(int x0, int y0, int x1, int y1, std::uint8_t c);   // Bresenham

    // Istantanea BMP a 8 bit con la palette indicata (verifiche senza finestra).
    void salva_bmp(const std::string& percorso, const Palette& pal) const;

private:
    int w_, h_;
    Rettangolo rit_;
    std::vector<std::uint8_t> pix_;
};

}  // namespace prizrak
