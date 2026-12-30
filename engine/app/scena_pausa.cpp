// La pausa (1.12.0, nodo 114): il taccuino del ginocchio sopra il volo fermo, in ogni vista. A sinistra le quattro voci, a destra dov'eri rimasto: solo cose
// che il pilota sa già, l'ordine, l'orologio di bordo e il piano. La legge dei comandi è quella di prima

#include <algorithm>
#include <cmath>
#include <string>

#include "fogli.hpp"
#include "scena_missione.hpp"
#include "testo.hpp"

namespace prizrak {

void ScenaMissione::disegna_pausa(Tela& t) {
    constexpr int NERI = blocco::NERI, AMBRA = blocco::AMBRA;
    // Il volo resta sotto, velato: si vede dov'eri
    for (int y = 0; y < t.altezza(); ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = 0; x < t.larghezza(); ++x)
            if (BAYER4[y & 3][x & 3] < 9) riga[x] = static_cast<std::uint8_t>(NERI);
    }
    const Rettangolo& fo = pausa::FOGLIO;
    if (spia_scritte) spia_scritte->posa(fo.x, fo.y, fo.w, fo.h);
    // la lastra: metallo verniciato di nero, lo smusso in luce sopra e a sinistra, le quattro viti
    for (int y = fo.y; y < fondo(fo); ++y)
        for (int x = fo.x; x < destra(fo); ++x) t.pixel(x, y, fogli::sfuma(x, y, NERI, 1.9 - 1.1 * (y - fo.y) / fo.h - 0.3 * (x - fo.x) / fo.w, 0, 2));
    for (int k = 0; k < 2; ++k) {
        t.linea_orizzontale(fo.x + k, destra(fo) - 1 - k, fo.y + k, fogli::tinta8(NERI + 5 - 2 * k)), t.linea_verticale(fo.x + k, fo.y + k, fondo(fo) - 1 - k, fogli::tinta8(NERI + 4 - k));
        t.linea_orizzontale(fo.x + k, destra(fo) - 1 - k, fondo(fo) - 1 - k, fogli::tinta8(NERI)), t.linea_verticale(destra(fo) - 1 - k, fo.y + k, fondo(fo) - 1 - k, fogli::tinta8(NERI));
    }
    for (const int x : {fo.x + 7, destra(fo) - 12})
        for (const int y : {fo.y + 7, fondo(fo) - 12}) {
            for (int j = -1; j < 6; ++j)
                for (int i = -1; i < 6; ++i)
                    if ((i > -1 && i < 5) || (j > -1 && j < 5)) t.pixel(x + i, y + j, fogli::tinta8(NERI + (i + j < 3 ? 5 : i + j < 6 ? 4 : 2)));
            t.linea(x, y + 4, x + 4, y, fogli::tinta8(NERI));
        }
    a14_.disegna(t, mezzo_x(fo), fo.y + 12, "PAUSA", fogli::tinta8(AMBRA + 7), Allinea::centro);
    t.linea_orizzontale(fo.x + 20, destra(fo) - 21, fo.y + 33, fogli::tinta8(AMBRA + 3));
    static constexpr const char* VOCI[pausa::RIGHE] = {"RIPRENDI", "OPZIONI", "CHIUDI IL VOLO", "ESCI DAL GIOCO"};
    static constexpr const char* TASTI[pausa::RIGHE] = {"ESC", "O", "", ""};
    for (int i = 0; i < pausa::RIGHE; ++i) {
        const Rettangolo r = pausa::riga(i);
        const bool qui = i == riga_pausa_;
        // un tasto a pressione: quello scelto è acceso d'ambra
        for (int y = r.y; y < fondo(r); ++y)
            for (int x = r.x; x < destra(r); ++x) t.pixel(x, y, fogli::sfuma(x, y, NERI, (qui ? 2.2 : 3.2) - 1.2 * (y - r.y) / r.h, 0, 4));
        t.linea_orizzontale(r.x, destra(r) - 1, r.y, fogli::tinta8(NERI + (qui ? 1 : 5))), t.linea_verticale(r.x, r.y, fondo(r) - 1, fogli::tinta8(NERI + (qui ? 1 : 5)));
        t.linea_orizzontale(r.x, destra(r) - 1, fondo(r) - 1, fogli::tinta8(NERI + (qui ? 4 : 0))), t.linea_verticale(destra(r) - 1, r.y, fondo(r) - 1, fogli::tinta8(NERI + (qui ? 4 : 0)));
        if (qui) t.cornice(r.x + 2, r.y + 2, r.w - 4, r.h - 4, fogli::tinta8(AMBRA + 5));
        t.rettangolo_pieno(r.x + 9, r.y + r.h / 2 - 3, 4, 6, fogli::tinta8(AMBRA + (qui ? 7 : 1)));
        b10_.disegna(t, r.x + 22, r.y + r.h / 2 - 5, VOCI[i], fogli::tinta8(qui ? AMBRA + 7 : NERI + 7));
        b7_.disegna(t, destra(r) - 9, r.y + r.h / 2 - 3, TASTI[i], fogli::tinta8(qui ? AMBRA + 5 : NERI + 5), Allinea::destra);
    }
    // dov'eri rimasto
    const Rettangolo& d = pausa::DATI;
    const VoloProva& v = *volo_;
    t.rettangolo_pieno(d.x, d.y, d.w, d.h, fogli::tinta8(NERI));
    t.cornice(d.x, d.y, d.w, d.h, fogli::tinta8(NERI + 4));
    int y = d.y + 8;
    for (const std::string& r : fogli::a_capo_punti(b10_, fogli::maiuscole(dm_.nome), d.w - 16)) {
        if (y > d.y + 20) break;
        b10_.disegna(t, d.x + 8, y, r, fogli::tinta8(AMBRA + 7)), y += 13;
    }
    y = d.y + 36;
    const auto riga = [&](const char* nome, const std::string& valore) {
        b7_.disegna(t, d.x + 8, y, nome, fogli::tinta8(NERI + 5));
        b7_.disegna(t, destra(d) - 8, y, fogli::entro(b7_, valore, 116), fogli::tinta8(NERI + 7), Allinea::destra);
        for (int x = d.x + 8; x < destra(d) - 8; x += 3) t.pixel(x, y + 11, fogli::tinta8(NERI + 3));
        y += 17;
    };
    const auto durata = [](double s) {
        const int m = static_cast<int>(s) / 60, h = m / 60;
        char b[24];
        if (h) std::snprintf(b, sizeof b, "%d H %02d MIN", h, m % 60);
        else std::snprintf(b, sizeof b, "%d MIN %02d S", m, static_cast<int>(s) % 60);
        return std::string(b);
    };
    riga("ORA DI BORDO", dm_.orologio(v.tempo()));
    riga("IN VOLO DA", durata(v.tempo()));
    const int p = v.prossimo_punto();
    if (p >= 0 && p < static_cast<int>(v.rotta().size())) {
        const auto& q = v.rotta()[static_cast<std::size_t>(p)];
        riga("PROSSIMO PUNTO", fogli::maiuscole(q.nome));
        riga("NEL PIANO ALLE", q.tempo_s >= 0.0 ? dm_.orologio(q.tempo_s) : std::string("SENZA ORA"));
    } else {
        riga("PROSSIMO PUNTO", "ROTTA FINITA");
    }
    // il carico per intero, su due righe se serve
    b7_.disegna(t, d.x + 8, y, "AL DECOLLO", fogli::tinta8(NERI + 5));
    const auto righe = fogli::a_capo_punti(b7_, carico_in_parole(carico_), 116);
    for (std::size_t i = 0; i < righe.size() && i < 3; ++i) b7_.disegna(t, destra(d) - 8, y + 10 * static_cast<int>(i), i == 2 && righe.size() > 3 ? righe[i] + "..." : righe[i], fogli::tinta8(NERI + 7), Allinea::destra);
    b7_.disegna(t, mezzo_x(fo), fondo(fo) - 25, "FRECCE E INVIO, O CLIC · IL VOLO È FERMO E IL NASTRO ASPETTA", fogli::tinta8(NERI + 6), Allinea::centro);
    disegna_possibili(t);   // 1.14.0
}

void ScenaMissione::comandi_pausa(const ComandiBanco& c) {
    const auto scegli = [&](int riga) {
        if (riga == 0) {
            in_pausa_ = false;
        } else if (riga == 1) {
            pagina_opzioni_->apri();
            torna_da_opzioni_ = Fase::volo;
            fase_ = Fase::opzioni;
        } else if (riga == 2) {
            in_pausa_ = false;
            chiudi_volo_ = true;
        } else {
            chiede_uscita_ = true;
        }
    };
    if (c.pausa || c.indietro) {
        in_pausa_ = false;
        return;
    }
    if (c.opzioni) {
        scegli(1);
        return;
    }
    if (c.volo.dir_y != 0 && dir_pausa_ == 0) riga_pausa_ = std::clamp(riga_pausa_ + (c.volo.dir_y > 0 ? 1 : -1), 0, pausa::RIGHE - 1);
    dir_pausa_ = c.volo.dir_y;
    if (c.conferma) scegli(riga_pausa_);
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro)
        for (int i = 0; i < pausa::RIGHE; ++i)
            if (contiene(pausa::riga(i), c.clic.x, c.clic.y)) {
                scegli(i);
                break;
            }
}

}  // namespace prizrak
