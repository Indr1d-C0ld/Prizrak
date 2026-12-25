// La geometria dei clic: che cosa c'è sotto un punto (nodo 110). Le stesse regole per lo schermo di adesso e per quella congelata dei nastri di
// prima: cambiano solo i numeri. L'ordine conta: vale il primo che combacia, come sempre
#include "grafica/geometria_clic.hpp"

#include <algorithm>
#include <cmath>

namespace prizrak {

namespace {
bool dentro(const Rettangolo& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
Rettangolo spostato(const Rettangolo& a, const Rettangolo& z) { return {z.x + a.x, z.y + a.y, a.w, a.h}; }
}  // namespace

const GeometriaClic::Vista* GeometriaClic::vista(std::string_view id) const {
    for (const auto& v : viste)
        if (v.id == id) return &v;
    return nullptr;
}

Rettangolo GeometriaClic::zona(std::string_view vista_id, std::string_view zona_id) const {
    const Vista* v = vista(vista_id);
    if (!v) return {0, 0, 0, 0};
    for (const auto& z : v->zone)
        if (z.id == zona_id) return z.r;
    if (zona_id == "unita_hud") return v->unita_hud;
    return {0, 0, 0, 0};
}

Rettangolo GeometriaClic::interno(std::string_view vista_id, std::string_view zona_id) const {
    const bool m = zona_id == "mfd_s" || zona_id == "mfd_d";
    if (!m && zona_id != "spo15" && zona_id != "firma") return {0, 0, 0, 0};
    const Rettangolo z = zona(vista_id, m ? zona_id : std::string_view("minacce"));
    if (z.w == 0) return {0, 0, 0, 0};
    return spostato(m ? mfd.schermo : zona_id == "firma" ? minacce.firma : minacce.spo15, z);
}

int GeometriaClic::tasto_fascia(const Rettangolo& su, const Rettangolo& giu, int x, int y) const {
    const bool sopra = y >= su.y && y < su.y + su.h, sotto = y >= giu.y && y < giu.y + giu.h;
    if ((!sopra && !sotto) || x < su.x || x >= su.x + su.w) return -1;
    const int i = (x - su.x) / (colonna_fascia > 0 ? colonna_fascia : su.w / 5);   // cinque colonne; il tasto è più stretto della sua colonna: conta tutta la colonna
    return i > 4 ? -1 : (sopra ? i : i + 5);
}

int GeometriaClic::tasto_in_mfd(int x, int y) const {
    const bool sopra = y >= mfd.su0 && y < mfd.su1, sotto = y >= mfd.giu0 && y < mfd.giu1;
    if (!sopra && !sotto) return -1;
    for (int i = 0; i < 5; ++i)
        if (x >= mfd.x0 + i * mfd.passo && x < mfd.x0 + i * mfd.passo + mfd.largo) return sopra ? i : i + 5;
    return -1;
}

bool GeometriaClic::tasto_mfd(std::string_view vista_id, int x, int y, int& mfd_n, int& tasto_n) const {
    if (vista_id == "sensore") {
        tasto_n = tasto_fascia(zona(vista_id, "tasti_su"), zona(vista_id, "tasti_giu"), x, y);
        mfd_n = 1;
        return tasto_n >= 0;
    }
    for (int n = 0; n < 2; ++n) {
        const Rettangolo z = zona(vista_id, n == 0 ? "mfd_s" : "mfd_d");
        if (z.w == 0) continue;
        if (const int i = tasto_in_mfd(x - z.x, y - z.y); i >= 0) {
            mfd_n = n, tasto_n = i;
            return true;
        }
    }
    return false;
}

// Ogni comando della vista, nell'ordine in cui si cercano: f(id, tipo, rettangolo, zona) dice «basta»
template <class F>
void GeometriaClic::ogni_comando(std::string_view vista_id, const PosizioneManette* m, bool tabella_0830, F&& f) const {
    using T = TipoElementoPannello;
    // i tasti sulle impugnature, che stanno sopra la guida: dove li mettono le manette
    if (const Rettangolo z = zona(vista_id, "manette"); z.w > 0 && m)
        for (const TastoManetta& k : manette.tasti) {
            const int gy = m->postbruciatore[k.manetta] ? z.y + manette.pc_y
                                                        : z.y + manette.minimo_y - static_cast<int>(std::nearbyint(manette.corsa * std::clamp(m->manetta[k.manetta], 0.0, 1.0)));
            if (f(k.id, T::pulsante, Rettangolo{z.x + k.x - manette.tasto / 2, gy + k.dy - manette.tasto / 2, manette.tasto, manette.tasto}, z)) return;
        }
    for (const auto& e : tabella_0830 && elementi_0830 ? *elementi_0830 : *elementi) {
        const Rettangolo z = zona(vista_id, e.zona);
        if (z.w <= 0 || (e.zona_w > 0 && e.zona_w != z.w)) continue;
        if (f(e.id, e.tipo, e.w > 0 ? Rettangolo{z.x + e.x, z.y + e.y, e.w, e.h} : z, z)) return;
    }
    // sotto la firma le spie a pulsante: RAD, LAS e AP; il resto si legge
    if (const Rettangolo q = interno(vista_id, "firma"); q.w > 0) {
        for (const Spia& s : minacce.spie)
            if (f(s.id, T::pulsante, Rettangolo{q.x + s.x, q.y + minacce.spie_y, minacce.spie_w, minacce.spie_h}, q)) return;
        if (f(std::string_view("firma"), T::strumento, q, q)) return;
    }
    if (const Rettangolo k = interno(vista_id, "spo15"); k.w > 0) f(std::string_view("spo15"), T::strumento, k, k);
}

ComandoPannello GeometriaClic::comando_sotto(std::string_view vista_id, int x, int y, const PosizioneManette* m, bool tabella_0830) const {
    ComandoPannello c;
    ogni_comando(vista_id, m, tabella_0830, [&](std::string_view id, TipoElementoPannello tipo, const Rettangolo& r, const Rettangolo& z) {
        if (!dentro(r, x, y)) return false;
        c = {std::string(id), 0.0, tipo, r, 0};
        if (id == "manetta") c.valore = std::clamp((z.y + manette.presa_y - y) / static_cast<double>(manette.corsa), 0.0, 1.0);
        if (tipo == TipoElementoPannello::rotante) c.valore = x < r.x + r.w / 2 ? -1.0 : 1.0;
        return true;
    });
    if (c.id.empty()) return c;
    // quale dei rettangoli con quel nome
    ogni_comando(vista_id, m, tabella_0830, [&](std::string_view id, TipoElementoPannello, const Rettangolo& r, const Rettangolo&) {
        if (id != c.id) return false;
        if (dentro(r, x, y)) return true;
        ++c.parte;
        return false;
    });
    return c;
}

Rettangolo GeometriaClic::rettangolo_comando(std::string_view vista_id, std::string_view id, int parte, const PosizioneManette* m) const {
    Rettangolo prima{}, quella{};
    int k = 0;
    ogni_comando(vista_id, m, false, [&](std::string_view e, TipoElementoPannello, const Rettangolo& r, const Rettangolo&) {
        if (e != id) return false;
        if (k == 0) prima = r;
        if (k++ == parte) quella = r;
        return quella.w > 0;
    });
    return quella.w > 0 ? quella : prima;
}

int GeometriaClic::livello_massimo(std::string_view vista_id, std::string_view zona_id) const {
    if (const Vista* v = vista(vista_id))
        for (const auto& z : v->zone)
            if (z.id == zona_id) return z.livello;
    return 1;
}

std::string GeometriaClic::zona_ingrandibile(std::string_view vista_id, int x, int y) const {
    if (const Vista* v = vista(vista_id))
        for (const auto& z : v->zone)
            if (z.livello >= 2 && dentro(z.r, x, y)) return z.id;
    return {};
}

bool GeometriaClic::finestra(std::string_view vista_id, std::string_view zona_id, double u, double v, Rettangolo& so, Rettangolo& fi) const {
    const Rettangolo z = zona(vista_id, zona_id);
    if (z.w <= 0) return false;
    // se la zona raddoppiata non entra nello schermo si ingrandisce la parte attorno al punto
    const int x = z.x + static_cast<int>(std::floor(u * z.w)), y = z.y + static_cast<int>(std::floor(v * z.h));
    const int w = std::min(z.w, tela_w / 2), h = std::min(z.h, tela_h / 2);
    so = {std::clamp(x - w / 2, z.x, z.x + z.w - w), std::clamp(y - h / 2, z.y, z.y + z.h - h), w, h};
    // la finestra centrata sulla parte, dentro lo schermo
    fi = {std::clamp(so.x + w / 2 - w, 0, tela_w - 2 * w), std::clamp(so.y + h / 2 - h, 0, tela_h - 2 * h), 2 * w, 2 * h};
    return true;
}

}  // namespace prizrak
