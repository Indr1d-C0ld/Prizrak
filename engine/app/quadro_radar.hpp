#pragma once
// Il quadro radar di un centro (nodo 49; progetto docs/06_progetto_mondo_vivo.md §3.3, dossier 23 §3.10 e §6.5–6.7): i radar danno le tracce, il centro le fonde per vicinanza
// e le confronta coi piani di volo. Chi risponde e ha un piano ha un nome; chi non risponde resta senza. Nessuno ha un cursore su qualcuno: quel che non esce da un radar
// qui non c'è, e un'eco nascosta sotto quella di un aereo di linea non è un problema di nessuno. Chi deve farci qualcosa arriva coi nodi 50 e 52.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "nucleo/radar.hpp"
#include "qualita.hpp"

namespace prizrak {

enum class Correlazione : std::uint8_t { in_corso, correlata, vfr, sconosciuta, oltre };   // oltre: non risponde, ma è dall'altra parte del confine

struct PianoDepositato {
    int codice = -1;
    const std::string* nominativo = nullptr;
    double x = 0, y = 0;   // dove dovrebbe essere adesso
    bool muto = false;     // ha il transponder guasto, e l'ha detto
    bool noto_est = false; // i piani che l'est conosce: chi vola nella RDT o nel corridoio
    double z = 0.0;        // 0.94: la quota del piano adesso, se si sa
    bool ha_z = false;
    // 0.102.1 (regola controllore_01021): un volo del calendario che sta in aria e che all'interrogatore occidentale deve rispondere (non è del
    // Patto, non ha il risponditore guasto). Il controllore civile dell'ovest ne ha la striscia: se di lui resta la sola eco, sa chi è
    bool atteso = false;
};

struct TracciaQuadro {
    int numero = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, t_prima = 0, t_ultima = 0, t_decide = 0, incertezza_m = 0;
    bool ha_quota = false;
    int codice = -1;
    Correlazione stato = Correlazione::in_corso;
    std::string nominativo;
    int id_vero = 0;   // solo per il debriefing, il replay e le prove: il centro non lo sa
    double t_ricontrolla = -1.0;   // etichette scambiate: al prossimo confronto tornano giuste
    // 0.102.2 (regola allarme_01022, D91): quando il centro l'ha messa sul quadro. t_prima è l'ora della prima battuta, che può essere più
    // vecchia: una traccia rinata prende la battuta che un altro radar aveva dato alla vecchia. Fuori dall'impronta
    double t_nata = 0.0;
    // 0.102.1 (regola controllore_01021): un'eco senza risposta che per chi guarda questo quadro è un volo noto con la risposta persa: gliela dà
    // solo un radar che la vede oltre la portata del suo secondario, e sta dove dice il piano d'un volo atteso. Resta «sconosciuta» per il quadro
    // (nessuno le ha dato un codice): cambia solo ciò che ne fa il controllore. Fuori dall'impronta, come i due tempi che servono a dirlo:
    // l'ultima battuta venuta da un radar per cui l'eco è oltre la portata del secondario, e l'ultima venuta da uno per cui è dentro
    bool risposta_persa = false;
    double t_oltre_ssr = -1e9, t_dentro_ssr = -1e9;
};

class QuadroRadar {
public:
    // militare: il confronto col piano e l'IFF richiede 1–3 minuti; civile: l'etichetta c'è appena il transponder risponde
    // est: conosce solo i piani di chi vola di là, e chi non risponde si guarda col confronto per posizione. nostro: dove una traccia ignota è un problema; vuoto: dappertutto
    QuadroRadar(std::string nome, bool militare, std::uint64_t seme, bool est = false, std::function<bool(double, double)> nostro = {});
    void aggiorna(double t, const std::vector<const Radar*>& radar, const std::vector<PianoDepositato>& piani);

    const std::string& nome() const { return nome_; }
    bool militare() const { return militare_; }
    const std::vector<TracciaQuadro>& tracce() const { return tracce_; }
    // 0.95 (regola errore_095, T8): l'eco correlata a quel volo non sta più dove il suo piano la vuole: il centro la rimette in esame, e al
    // prossimo giro la correla di nuovo, o la dice sconosciuta. Vero se ce n'era una
    bool rimetti_in_esame(int id_vero, double t) {
        bool c_e = false;
        for (TracciaQuadro& k : tracce_)
            if (k.id_vero == id_vero && k.stato == Correlazione::correlata) k.stato = Correlazione::in_corso, k.t_decide = t, c_e = true;
        return c_e;
    }
    // 0.102 (regola rete_102): quella traccia ha un piano che la spiega adesso? Lo stesso confronto di `aggiorna` per un centro dell'ovest (col
    // codice, il piano con quel codice; senza, un guasto annunciato che sta dove dice il piano), senza toccare niente. Per chi deve dire alle
    // batterie, all'inizio del volo, ciò che il centro sapeva già
    bool ha_un_piano(const TracciaQuadro& k, const std::vector<PianoDepositato>& piani) const;
    int quante(Correlazione c) const;
    // per il debriefing: se il Prizrak è mai stato sul quadro, e per quanto come traccia che nessuno sa dire chi sia
    bool prizrak_visto() const { return prizrak_visto_; }
    double prizrak_sconosciuto_s() const { return prizrak_sconosciuto_s_; }
    int fusioni() const { return fusioni_; }   // eco senza risposta presa per quella di un volo vicino, e sparita
    int scambi() const { return scambi_; }     // due etichette scambiate
    std::uint64_t impronta() const;
    // 0.92 (regola qualita_092): dove cade, dentro la forbice di 1–3 minuti, il confronto col piano di un centro militare. Di serie di linea
    void qualita(const ForbiceQualita& ritardi) { ritardi_q_ = ritardi; }
    bool est() const { return est_; }
    // 0.94 (regola civili_094; docs/10 §4.5, dossier 36 §3.3): i segni con cui un centro dell'est spiega un'eco che non risponde (un occidentale
    // non risponde mai al loro interrogatore). Oltre al posto e all'ora del piano che conosce: la quota, se il radar la misura (entro quota_m);
    // e un piano spiega un'eco sola (la prima che il centro ci ha messo sotto). Di serie spento: il centro fa quel che faceva alla 0.93
    void segni_patto(bool si, double quota_m, bool un_piano_un_eco) { segni_ = si, segni_quota_m_ = quota_m, un_piano_ = un_piano_un_eco; }
    // 0.102.1 (regola controllore_01021; dossier 23 §6.7, 36 §3.3; la condizione è PROPOSTA DI GIOCO): il quadro d'un centro civile dell'ovest
    // segna le echi senza risposta che sono voli noti con la risposta persa (TracciaQuadro::risposta_persa). Di serie spento
    void noti_senza_risposta(bool si) { noti_ = si; }
    int dubbi() const { return dubbi_; }   // 0.94: le volte che un'eco vicina a un piano noto è restata ignota per la quota o perché il piano era di un altro

private:
    std::string nome_;
    bool militare_, est_;
    ForbiceQualita ritardi_q_;
    std::function<bool(double, double)> nostro_;
    int fusioni_ = 0, scambi_ = 0;
    bool segni_ = false, un_piano_ = true;
    double segni_quota_m_ = 1500.0;
    int dubbi_ = 0;
    bool noti_ = false;
    bool risposta_persa(const TracciaQuadro& k, const std::vector<PianoDepositato>& piani) const;
    std::vector<const Radar*> arrivate_da_;   // 0.102.1: da quale radar viene ogni traccia arrivata
    std::uint64_t seme_;
    int ultimo_ = 0;
    double t_ = -1.0;
    std::vector<TracciaQuadro> tracce_;
    std::vector<TracciaRadar> arrivate_;
    bool prizrak_visto_ = false;
    double prizrak_sconosciuto_s_ = 0.0;
};

}  // namespace prizrak
