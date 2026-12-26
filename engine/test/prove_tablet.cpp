#ifdef __linux__
#include "doctest.h"
#include "tablet_mfd.hpp"
#include "scena_missione.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <algorithm>
#include <chrono>
#include <thread>

using namespace prizrak;
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
struct BancoTablet {
    int fd[2]{-1,-1};
    TabletMfd tablet;
    Tela tela;
    std::array<std::uint8_t, TabletMfd::BYTE> b{};
    BancoTablet() {
        REQUIRE(socketpair(AF_UNIX, SOCK_DGRAM, 0, fd) == 0);
        tablet = TabletMfd(fd[0]);
        manda("ON");
    }
    ~BancoTablet() { close(fd[0]); close(fd[1]); }
    void manda(const std::string& s) {
        REQUIRE(send(fd[1], s.data(), s.size(), MSG_DONTWAIT) == static_cast<ssize_t>(s.size()));
    }
    std::uint32_t campo(int i) const {
        std::uint32_t x = 0;
        for (int j = 0; j < 4; ++j) x = 256*x + b[i*4+j];
        return x;
    }
    void mostra(Scena& s) {
        tablet.disegna(s, tela, 1, {});
        REQUIRE(recv(fd[1], b.data(), b.size(), MSG_DONTWAIT) == TabletMfd::BYTE);
    }
    std::string tocco(int id, int tasto) const {
        return "T " + std::to_string(id) + " " + std::to_string(campo(0)) + " " + std::to_string(campo(1)) + " 0 " + std::to_string(tasto) + "\n";
    }
    ComandiBanco leggi(Scena& s, ComandiBanco c = {}) {
        tablet.ingressi(s,c);
        return c;
    }
    // Un tocco che deve valere. Vale 400 ms veri dall'immagine: a macchina carica può scadere, e allora si tocca un'immagine nuova
    int accettato = 0;
    ComandiBanco tocca(Scena& s, int tasto) {
        ComandiBanco c;
        for (int id = 1; id <= 50 && c.mfd_tasto < 0; ++id) {
            if (id > 1) {
                std::this_thread::sleep_for(std::chrono::milliseconds(60));   // il tablet riceve al più venti immagini al secondo
                mostra(s);
            }
            manda(tocco(id,tasto));
            c = leggi(s);
            accettato = id;
        }
        return c;
    }
};
}

TEST_CASE("tablet: pannelli e palette della cabina, NAV una volta sola, precedenza al PC") {
    VoloProva v(DATI);
    BancoTablet b;
    b.leggi(v);
    b.mostra(v);
    REQUIRE(b.campo(3) == 2);
    for (int i = 0; i < 256; ++i) {
        const auto rgb = v.palette().rgb(i);
        REQUIRE(std::equal(rgb.begin(), rgb.end(), b.b.begin()+16+3*i));
    }
    for (int i = 0; i < 2; ++i) for (int y = 0; y < 168; ++y) {
        const auto p = b.tela.riga(372+y)+160*(2+i);
        REQUIRE(std::equal(p,p+160,b.b.begin()+TabletMfd::INIZIO+i*TabletMfd::LATO+y*160));
    }
    const auto vecchio = b.tocco(100,0);
    const auto c = b.tocca(v,1);
    REQUIRE(c.mfd_attivo);
    REQUIRE(c.mfd_tasto == 1);
    v.passo(c,DT);
    CHECK(v.mfd_attivo() == 0);
    CHECK(v.pagina(0) == VoloProva::NAV);
    b.mostra(v);
    CHECK(b.campo(2) == static_cast<std::uint32_t>(b.accettato));
    b.manda(vecchio);
    CHECK(b.leggi(v).mfd_tasto == -1);
    b.manda(b.tocco(100,0));
    CHECK(b.leggi(v).mfd_tasto == -1);
    ComandiBanco locale;
    locale.mfd_tasto = 2;
    b.manda(b.tocco(101,0));
    CHECK(b.leggi(v,locale).mfd_tasto == 2);
    b.manda(b.tocco(102,0));
    b.manda("OFF");
    CHECK(b.leggi(v).mfd_tasto == -1);
}

TEST_CASE("tablet: nastro senza rete e pausa, nessun tocco fuori volo") {
    ScenaMissione m(DATI,DATI+"/missioni/porta_aperta.toml");
    BancoTablet b;
    b.leggi(m);
    b.mostra(m);
    CHECK(b.campo(3) == 0);
    ComandiBanco via;
    via.conferma = true;
    m.passo(via,DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    b.mostra(m);
    REQUIRE(b.campo(3) == 2);
    const ComandiBanco tocco = b.tocca(m,1);
    REQUIRE(tocco.mfd_tasto == 1);
    m.passo(tocco,DT);
    REQUIRE(m.volo().pagina(0) == VoloProva::NAV);
    const auto reg = RegistroComandi::da_byte(m.registro().in_byte());
    REQUIRE(reg.passi() == 1);
    CHECK(reg.al_passo(0).mfd_tasto == 1);
    ScenaMissione copia(DATI,DATI+"/missioni/porta_aperta.toml");
    copia.passo(via,DT);
    copia.passo(reg.al_passo(0),DT);
    CHECK(copia.volo().pagina(0) == VoloProva::NAV);
    CHECK(copia.impronta() == m.impronta());
    ComandiBanco pausa;
    pausa.pausa = true;
    m.passo(pausa,DT);
    b.manda(b.tocco(100,0));
    CHECK(b.leggi(m).mfd_tasto == -1);
    b.mostra(m);
    CHECK(b.campo(3) == 0);
    CHECK(std::all_of(b.b.begin()+16,b.b.end(),[](auto x){ return x==0; }));
}

TEST_CASE("tablet: guardando di lato i pannelli restano vivi e la vista non cambia") {
    VoloProva v(DATI);
    v.scegli_vista("fianco_s");
    BancoTablet b;
    b.leggi(v);
    const auto h = v.impronta();
    b.mostra(v);
    CHECK(h == v.impronta());
    REQUIRE(b.campo(3) == 2);
    v.passo(b.tocca(v,1),DT);
    CHECK(v.vista() == "fianco_s");
    CHECK(v.pagina(0) == VoloProva::NAV);
    b.mostra(v);
    v.scegli_vista("esterna");
    b.mostra(v);
    CHECK(b.campo(3) == 0);
}
#endif
