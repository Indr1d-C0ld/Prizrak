#pragma once
// Gli obiettivi mentre si vola (nodo 120; docs/17_progetto_obiettivi_e_statistiche.md §3.4): che cosa è ancora possibile, per la pausa, e il segno «se finisce così»,
// spento di serie. Funzioni pure dei fatti del volo di adesso; non toccano la simulazione, il nastro né l'impronta.
//
// La verità non si anticipa: si guardano solo i campi che il pilota conosce da sé, dagli strumenti e da quello che ha fatto (`noto_in_volo`). Degli altri non si dice
// niente, nemmeno tacendo: un obiettivo non sparisce dall'elenco perché un radar ci ha visti, e se una sua condizione guarda un campo ignoto il segno non viene mai.

#include <optional>
#include <string>
#include <vector>

#include "fatti_sortita.hpp"
#include "obiettivi.hpp"

namespace prizrak {

bool noto_in_volo(const std::string& campo);
FattiSortita solo_noti(FattiSortita f);   // gli altri campi, assenti

// Un obiettivo che questo volo può ancora far avanzare. I nascosti non presi e quelli presi del tutto non ci sono mai
struct PossibileInVolo {
    int obiettivo = 0;       // indice nel catalogo
    int grado = 0;           // quello a cui si lavora, da 0
    double vicino = 0.0;     // da 0 a 1: quanto è avanti nel libretto, contando questo volo se le sue condizioni reggono
    bool regge = false;      // «se finisce così»: tutte le condizioni del catalogo sono note e vere, e il volo basta per il grado
    bool riuscita = false;   // serve anche che la missione riesca, che in volo non si sa
    std::string manca;       // la prima condizione nota che non è ancora vera; vuota: niente, per quel che si sa
};
std::vector<PossibileInVolo> possibili_in_volo(const Catalogo& c, const Valutazione& prima, const FattiSortita& fatti);   // i più vicini prima

// Il segno: chi comincia a reggere durante il volo si mette in coda, e aspetta un momento tranquillo. Una volta sola per obiettivo e per volo
class SegnoInVolo {
public:
    static constexpr int DURATA_PASSI = 240, CALMA_PASSI = 600;   // 4 secondi, e 10
    static constexpr double SUOLO_M = 300.0;
    void azzera() { *this = {}; }
    void valuta(const std::vector<PossibileInVolo>& p);
    // A ogni passo: `allarme` è quello che il pilota ha davanti (`VoloProva::allarme_in_cabina`), mai una traccia o un illuminatore che dalla cabina non si sentono:
    // il segno direbbe, comparendo, che nessuno ci segue
    void passo(bool allarme, double agl_m);
    const PossibileInVolo* in_vista() const { return resta_ > 0 ? &*mostra_ : nullptr; }

private:
    bool cominciato_ = false;
    std::vector<int> visti_;               // reggevano già al via, o sono già stati detti
    std::vector<PossibileInVolo> coda_;
    std::optional<PossibileInVolo> mostra_;
    int resta_ = 0, calma_ = 0;
};

}  // namespace prizrak
