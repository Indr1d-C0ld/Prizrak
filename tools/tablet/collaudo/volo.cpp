#include "tablet_mfd.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include <thread>
#include <iostream>

using namespace prizrak;
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string dati = argv[1];
    ScenaMissione m(dati, dati+"/missioni/porta_aperta.toml");
    ComandiBanco via;
    via.conferma = true;
    m.passo(via, 1./60);
    TabletMfd tablet;
    Tela t;
    int tocchi = 0;
    for (int i=0; i<2700 && m.fase()==ScenaMissione::Fase::volo; ++i) {
        auto ora = std::chrono::steady_clock::now();
        ComandiBanco c;
        tablet.ingressi(m,c);
        const int lato = tocchi % 2;
        const int prima = m.volo().pagina(lato);
        m.passo(c,1./60);
        if (c.mfd_tasto>=0) {
            if (m.volo().mfd_attivo()!=lato || m.volo().pagina(lato)==prima ||
                c.mfd_tasto!=(lato ? 9 : 1-(tocchi/2)%2)) {
                std::cerr << "Cambio inatteso al tocco " << tocchi+1 << '\n';
                return 1;
            }
            ++tocchi;
        }
        tablet.disegna(m,t,1,{});
        if (tocchi==100 && m.registro().passi()>=1200) break;
        std::this_thread::sleep_until(ora+std::chrono::microseconds(16667));
    }
    const auto& r = m.registro();
    std::cerr << tocchi << " tocchi, " << r.passi() << " passi, " << r.controlli().size() << " controlli\n";
    if (tocchi!=100 || r.controlli().size()<2) return 1;
    ScenaReplay replay(dati,RegistroComandi::da_byte(r.in_byte()));
    replay.completa();
    return replay.divergenza() || replay.dati_diversi();
}
