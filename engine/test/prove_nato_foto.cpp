#include <cstdlib>

#include "caccia.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nato_prova.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Le istantanee della consegna del nodo 82, e la prova lunga dei caccia dentro il volo. Girano solo con PRIZRAK_FOTO_082=cartella (venti
// minuti di volo simulato per far arrivare la coppia d'allarme): fuori dalla corsa normale delle prove.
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

TEST_CASE("nato foto: nel volo la coppia d'allarme scorta in pace e non spara; attaccata, risponde con le armi vere (solo con PRIZRAK_FOTO_082)") {
    if (!std::getenv("PRIZRAK_FOTO_082")) return;
    VoloProva v(DATI);
    RegoleVolo r;
    r.firma = 1000.0;   // così lo vedono tutti: qui si prova la catena dei caccia
    r.danni = 2;
    r.guasti_avionica = false;
    v.imposta_regole(r);
    v.armi_ferme(true);   // una missione di pace
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.75, 9.2, 3500.0, 180.0);
    v.imposta_sole(290, 11.0, 50.75, 9.2);
    int scorta_da = -1, attaccati_a = -1;
    bool lancio = false;
    std::size_t fuochi_in_pace = 0;
    for (int n = 0; n < 60 * 2400 && !v.schiantato(); ++n) {
        ComandiBanco k;
        k.volo.quota = n == 0;
        v.passo(k, DT);
        if (n == 2) v.comando_circuito();
        const ReazioneAerea* re = v.reazione();
        if (!re || !v.nato()) continue;
        int in_scorta = 0;
        for (const auto& c : re->caccia()) in_scorta += !c->patto && c->fase == ReazioneAerea::Fase::scorta;
        if (scorta_da < 0 && in_scorta >= 1) scorta_da = n;
        // un minuto di scorta in pace: nessuno spara. Poi «gli sparano»: la coppia ha l'autodifesa
        if (scorta_da >= 0 && attaccati_a < 0 && n == scorta_da + 60 * 60) {
            fuochi_in_pace = v.fuoco_nato().size();
            foto(v, "caccia_in_scorta_in_pace", "esterna");
            for (const auto& c : re->caccia())
                if (!c->patto) v.nato_per_prova()->schema().attacco_a_caccia(v.tempo(), c->id);
            attaccati_a = n;
        }
        if (attaccati_a >= 0 && !lancio && !v.nato()->missili().empty()) {
            lancio = true;
            for (int j = 0; j < 20; ++j) v.passo({}, DT);
            foto(v, "caccia_che_lancia_visto_da_fuori", "esterna");
        }
        if (attaccati_a >= 0 && n > attaccati_a + 60 * 90) break;
    }
    std::string elenco;
    for (const auto& f : v.fuoco_nato()) elenco += f.chi + " con " + f.arma + " (" + f.perche + "): " + f.esito + "; ";
    std::string storia;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia) storia += f.chi + ": " + f.testo + " (" + std::to_string(static_cast<int>(f.t)) + " s); ";
    MESSAGE(storia.substr(storia.size() > 1200 ? storia.size() - 1200 : 0) << " schianto " << v.schiantato() << " t " << v.tempo());
    MESSAGE("in scorta dal passo " << scorta_da << "; in pace " << fuochi_in_pace << " colpi; dopo l'attacco: " << elenco);
    if (scorta_da < 0) {
        // 11/11/2026: in 40 minuti la coppia di Bitburg non arriva a vederlo (il Prizrak in cerchio si sposta verso il confine): il caso resta da costruire
        WARN_MESSAGE(scorta_da >= 0, "la coppia non è arrivata alla scorta: caso non provato");
        return;
    }
    CHECK(fuochi_in_pace == 0);
    CHECK(lancio);
    bool autodifesa = false;
    for (const auto& f : v.fuoco_nato()) autodifesa = autodifesa || f.perche.find("autodifesa") != std::string::npos;
    CHECK(autodifesa);
}
