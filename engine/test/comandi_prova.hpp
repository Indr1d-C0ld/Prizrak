#pragma once
// Dove sta un comando della cabina, per le prove che cliccano (nodo 113): il punto si chiede alla tabella del cockpit col nome del comando, così una
// prova non si riscrive quando un pannello cambia posto.

#include <stdexcept>
#include <string_view>

#include "grafica/cockpit.hpp"

namespace prizrak {

struct PuntoTela {
    int x = 0, y = 0;
};

// Il punto da cliccare: il centro; `verso` −1 o +1 per un selettore rotante, a sinistra o a destra della manopola
inline PuntoTela punto_comando(const Cockpit& c, std::string_view vista, std::string_view zona, std::string_view id, int verso = 0) {
    const Rettangolo z = c.zona(vista, zona);
    for (const auto& e : Cockpit::elementi()) {
        if (e.zona != zona || e.id != id || (e.zona_w > 0 && e.zona_w != z.w)) continue;
        const Rettangolo r = e.w > 0 ? Rettangolo{z.x + e.x, z.y + e.y, e.w, e.h} : z;
        return {r.x + r.w / 2 + verso * r.w / 4, r.y + r.h / 2};
    }
    throw std::logic_error("comando che la vista non ha");
}

// L'altezza a cui si prende l'impugnatura delle manette quando la manetta sta lì
inline PuntoTela punto_manetta(const Cockpit& c, double manetta) {
    const Rettangolo z = c.zona("console_s", "manette");
    const auto& m = c.geometria().manette;
    return {z.x + 92, z.y + m.presa_y - static_cast<int>(m.corsa * manetta)};
}

}  // namespace prizrak
