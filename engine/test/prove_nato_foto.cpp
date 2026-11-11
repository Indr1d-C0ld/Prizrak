#include <cstdlib>

#include "doctest.h"
#include "grafica/tela.hpp"
#include "nato_prova.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Le istantanee della consegna del nodo 82, dalla cabina e dalla vista esterna di allora. Girano solo con PRIZRAK_FOTO_082=cartella.
namespace {
void foto(VoloProva& v, const std::string& nome, const std::string& vista = {}) {
    const char* c = std::getenv("PRIZRAK_FOTO_082");
    if (!c) return;
    if (!vista.empty()) {
        ComandiBanco k;
        k.vista = vista;
        v.passo(k, DT);
    }
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
    if (!vista.empty()) {
        ComandiBanco k;
        k.vista = "frontale";
        v.passo(k, DT);
    }
}
}  // namespace

TEST_CASE("nato foto: un pezzo a corto raggio che spara, un SAM nuovo in volo, l'SPO-15 sotto illuminazione (solo con PRIZRAK_FOTO_082)") {
    if (!std::getenv("PRIZRAK_FOTO_082")) return;
    // il Gepard davanti, in guerra
    {
        VoloProva v(DATI);
        RegoleVolo r = v.regole();
        r.guasti_avionica = false;
        r.danni = 2;
        v.imposta_regole(r);
        v.guerra_aperta(true);
        v.imposta_partenza(50.18, 9.60, 700.0, 90.0);
        bool fatta = false, fuori = false;
        for (int i = 0; i < 60 * 70; ++i) {
            ComandiBanco k;
            k.volo.quota = i == 0;
            if (i == 1) {
                const auto& s = v.aereo().stato();
                v.nato_per_prova()->aggiungi_pezzo("gepard", s.x + 9000.0, s.y + 250.0, "Gepard", 270.0);
            }
            v.passo(k, DT);
            const std::size_t colpi = v.nato() ? v.nato()->proietti().in_volo() : 0;
            if (!fatta && colpi >= 12) fatta = true, foto(v, "pezzo_corto_raggio_che_spara");
            if (fatta && !fuori && colpi >= 16) fuori = true, foto(v, "gepard_traccianti_da_fuori", "esterna");
        }
        CHECK(fatta);
    }
    // il Patriot davanti, in guerra: il missile in volo visto da fuori, e la cabina con l'SPO-15 acceso
    {
        VoloProva v(DATI);
        RegoleVolo r = v.regole();
        r.guasti_avionica = false;
        r.danni = 2;
        v.imposta_regole(r);
        v.guerra_aperta(true);
        v.imposta_partenza(50.18, 9.60, 4000.0, 90.0);
        bool spo = false, sam = false;
        for (int i = 0; i < 60 * 120; ++i) {
            ComandiBanco k;
            k.volo.quota = i == 0;
            if (i == 1) {
                const auto& s = v.aereo().stato();
                v.nato_per_prova()->aggiungi_pezzo("patriot", s.x + 45000.0, s.y + 300.0, "Patriot", 270.0);
            }
            v.passo(k, DT);
            if (!spo && v.difesa())
                for (const auto& c : v.difesa()->beryoza())
                    if (c.radar < 0 && c.aggancio && !v.nato()->missili().empty()) {
                        spo = true;
                        foto(v, "spo15_e_cabina_sotto_illuminazione");
                        break;
                    }
            if (!sam && v.nato())
                for (const auto& q : v.nato()->missili()) {
                    const auto& s = v.aereo().stato();
                    if (std::hypot(std::hypot(q.o.x - s.x, q.o.y - s.y), q.o.z - s.z) < 450.0) {
                        sam = true;
                        foto(v, "sam_nuovo_in_volo", "esterna");
                        break;
                    }
                }
        }
        CHECK(spo);
        CHECK(sam);
    }
}

// 0.82.1 (D52): il caso «nel volo la coppia d'allarme scorta in pace e non spara; attaccata, risponde con le armi vere» stava qui, girava solo con
// PRIZRAK_FOTO_082 e avvisava invece di fallire: la coppia non arrivava (il Prizrak non girava in cerchio, senza un punto il comando non fa niente, e
// andava dritto a sud per 400 km; e la guida da terra perdeva la coppia quando il quadro cambiava numero alla traccia). Ora è una prova che gira
// sempre e fallisce: prove_nato_caccia.cpp. Le istantanee con la vista che guarda il soggetto stanno lì (PRIZRAK_FOTO_0821).
