#include "tablet_mfd.hpp"
#include "scena_missione.hpp"
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <sstream>
#include <utility>
#ifdef __linux__
#include <sys/socket.h>
#endif

namespace prizrak {
namespace {
VoloProva* cabina(Scena& scena) {
    auto* v = dynamic_cast<VoloProva*>(&scena);
    if (auto* m = dynamic_cast<ScenaMissione*>(&scena)) {
        if (m->fase() != ScenaMissione::Fase::volo || m->in_pausa()) return nullptr;
        v = &m->volo();
    }
    if (!v || v->vista() == "esterna" || v->schiantato() || v->eiezione().partita()) return nullptr;
    return v;
}

void intero(std::uint8_t* p, std::uint32_t x) {
    for (int i = 3; i >= 0; --i, x >>= 8) p[i] = static_cast<std::uint8_t>(x);
}
}  // namespace

TabletMfd::TabletMfd() {
#ifdef __linux__
    if (const char* s = std::getenv("PRIZRAK_MFD_FD")) {
        const auto fine = s + std::char_traits<char>::length(s);
        int fd = -1, tipo = 0;
        socklen_t n = sizeof tipo;
        const auto r = std::from_chars(s, fine, fd);
        if (r.ec == std::errc{} && r.ptr == fine && fd >= 3 &&
            getsockopt(fd, SOL_SOCKET, SO_TYPE, &tipo, &n) == 0 && tipo == SOCK_DGRAM) fd_ = fd;
    }
#endif
}

// La revisione riguarda i comandi e non i pixel. La lancetta che avanza non annulla il tocco.
void TabletMfd::aggiorna(VoloProva* v) {
    std::string f;
    if (v) {
        f = v->vista();
        f += static_cast<char>(v->mfd_attivo());
        f += static_cast<char>(v->blocco_aperto());
        for (int i = 0; i < 2; ++i) {
            f += static_cast<char>(v->pagina(i));
            for (const auto& e : v->tasti_mfd(i)) {
                f += e.testo;
                f += '\0';
                f += e.lungo;
                f += static_cast<char>(e.stato);
            }
        }
    }
    if (f != firma_) {
        firma_ = std::move(f);
        ++revisione_;
        prossimo_ = {};
    }
}

void TabletMfd::ingressi(Scena& scena, ComandiBanco& c) {
#ifdef __linux__
    if (fd_ < 0) return;
    // Un comando per passo. ON/OFF in coda annullano anche un tocco già letto.
    struct Tocco { std::uint32_t id, frame, rev; int lato, tasto; };
    std::optional<Tocco> tocco;
    for (int i = 0; i < 32; ++i) {
        char buf[96];
        const auto n = recv(fd_, buf, sizeof buf, MSG_DONTWAIT);
        if (n <= 0) break;
        const std::string s(buf, static_cast<std::size_t>(n));
        if (s == "OFF" || s == "ON") {
            connesso_ = s == "ON";
            ricevuto_ = confermato_ = 0;
            ++revisione_;
            firma_.clear();
            inviati_.fill({});
            prossimo_ = {};
            tocco.reset();
        } else if (connesso_ && s.starts_with("T ")) {
            std::istringstream r(s.substr(2));
            Tocco x{};
            if (!(r >> x.id >> x.frame >> x.rev >> x.lato >> x.tasto) || !(r >> std::ws).eof() ||
                x.lato < 0 || x.lato > 1 || x.tasto < 0 || x.tasto > 9 || x.id <= ricevuto_) continue;
            ricevuto_ = x.id;
            if (!tocco) tocco = x;
        }
    }
    if (!connesso_) return;
    auto* v = cabina(scena);
    aggiorna(v);
    if (!tocco || !v || v->blocco_aperto()) return;
    const auto [id, frame, rev, lato, tasto] = *tocco;
    if (rev != revisione_ || !frame || numero_ - frame >= inviati_.size() ||
        Ora::now() - inviati_[frame % inviati_.size()] > std::chrono::milliseconds(400)) return;
    if (c.clic.tipo != ClicSchermo::Tipo::nessuno || c.mfd_attivo || c.mfd_tasto >= 0 || c.pagina_stato ||
        !c.vista.empty() || c.blocco_appunti || c.indietro || c.pausa || c.fine_missione || c.volo.riparti) return;
    const auto etichette = v->tasti_mfd(lato);
    if (etichette[tasto].testo.empty() || !etichette[tasto].stato) return;
    // La selezione precede il tasto in comandi_interfaccia. Entrambi sono già sul nastro.
    c.mfd_attivo = v->mfd_attivo() != lato;
    c.mfd_tasto = tasto;
    confermato_ = id;
    prossimo_ = {};
#else
    (void)scena;
    (void)c;
#endif
}

void TabletMfd::copia(const Tela& t, Rettangolo r, int lato) {
    if (r.w != 160 || r.h != 168 || r.x < 0 || r.y < 0 || r.x + r.w > t.larghezza() || r.y + r.h > t.altezza()) {
        pronta_ = false;
        return;
    }
    auto* p = dati_.data() + INIZIO + lato * LATO;
    for (int y = 0; y < r.h; ++y) std::copy_n(t.dati() + (r.y + y) * t.larghezza() + r.x, r.w, p + y * r.w);
}

void TabletMfd::disegna(Scena& scena, Tela& t, double alfa, const Diagnostica& d) {
    if (!connesso_) return scena.disegna(t, alfa, d);
    auto* v = cabina(scena);
    aggiorna(v);
    const auto ora = Ora::now();
    if (ora < prossimo_) return scena.disegna(t, alfa, d);
    prossimo_ = ora + std::chrono::milliseconds(50);
    pronta_ = false;
    if (v) v->copia_mfd_ = this;
    scena.disegna(t, alfa, d);
    if (v) v->copia_mfd_ = nullptr;
    auto* p = dati_.data();
    intero(p, ++numero_);
    intero(p + 4, revisione_);
    intero(p + 8, confermato_);
    intero(p + 12, !pronta_ ? 0u : v->blocco_aperto() ? 1u : 2u);
    if (!pronta_) std::fill(dati_.begin() + 16, dati_.end(), 0);
    else for (int i = 0; i < 256; ++i) {
        const auto rgb = scena.palette().rgb(i);
        std::copy(rgb.begin(), rgb.end(), p + 16 + 3 * i);
    }
#ifdef __linux__
    if (send(fd_, p, dati_.size(), MSG_DONTWAIT | MSG_NOSIGNAL) == BYTE)
        inviati_[numero_ % inviati_.size()] = ora;
#endif
}
}  // namespace prizrak
