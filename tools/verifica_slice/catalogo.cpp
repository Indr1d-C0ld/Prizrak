#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include <iostream>
using namespace prizrak;
int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string dati = argv[1];
    const int gruppo = std::stoi(argv[2]);
    ScenaMissione m(dati, dati+"/missioni/porta_aperta.toml");
    Tela tela;
    int errori = 0;
    const bool corso = gruppo == 4;
    if (corso) m.apri_addestramento(); else m.apri_scelta();
    const auto lista = corso ? m.esercizi() : m.ordini();
    for (int i = 0; i < int(lista.size()); ++i) {
        const auto& q = lista[i];
        if (corso) {
            m.apri_addestramento();
            m.scegli_esercizio(i);
        } else {
            m.apri_scelta();
            m.imposta_situazione(Gradino(gruppo));
            if (!m.ordine_offerto(i)) continue;
            m.scegli_ordine(i);
        }
        bool ok = m.fase() == ScenaMissione::Fase::briefing;
        m.disegna(tela, 1, {});
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, 1./60);
        if (!corso && int(m.gradino_del_volo()) != gruppo) ok = false;
        for (int n = 0; n < 600 && m.fase()==ScenaMissione::Fase::volo; ++n) m.passo({}, 1./60);
        m.disegna(tela, 1, {});
        ok = ok && m.fase() == ScenaMissione::Fase::volo && m.registro().passi() == 600;
        auto r = RegistroComandi::da_byte(m.registro().in_byte());
        ok = ok && r.controlli().size() == 1;
        ScenaReplay replay(dati, std::move(r));
        replay.completa();
        if (replay.divergenza() || replay.dati_diversi()) ok = false;
        if (!ok) ++errori;
        std::cout << gruppo << '\t' << q.ordine << '\t' << q.nome << '\t' << m.registro().passi() << '\t'
                  << m.registro().controlli().size() << '\t' << (replay.divergenza()?"DIVERGE":"-") << '\t'
                  << (ok?"OK":"ERRORE") << std::endl;
    }
    return errori!=0;
}
