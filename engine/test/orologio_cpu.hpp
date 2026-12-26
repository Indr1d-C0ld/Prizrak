#pragma once
// L'orologio delle prove di costo: il tempo di CPU del processo, non quello del muro. Con altri programmi al lavoro il tempo del muro
// conta anche l'attesa del turno, e una prova di costo falliva senza che il gioco fosse più lento.
#include <chrono>
#include <ctime>

namespace prizrak {
struct OrologioCpu {
    using duration = std::chrono::nanoseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<OrologioCpu>;
    static constexpr bool is_steady = true;
    static time_point now() {
        return time_point(std::chrono::duration_cast<duration>(std::chrono::duration<double>(static_cast<double>(std::clock()) / CLOCKS_PER_SEC)));
    }
};
}  // namespace prizrak
