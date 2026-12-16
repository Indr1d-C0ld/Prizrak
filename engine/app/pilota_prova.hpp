#pragma once
// Un pilota di prova per le istantanee e le prove della missione (nodo 6), non per il gioco: segue i punti di rotta con
// la cloche analogica a una quota sul terreno (guardando il terreno 3 km avanti), e sul bersaglio fa la corsa del
// concept 02 §5: a 120 m a manetta piena, torretta fuori sull'elemento scelto, baie aperte, cabrata a 4 g, sgancio
// al consenso dell'HUD, baie chiuse e laser acceso. Poi non vira: sale a 45° a manetta ridotta, così
// resta indietro rispetto alla bomba e la linea di mira gira più piano del servo (passando sopra il bersaglio gira a
// V/h, oltre i 15°/s; in virata il bersaglio in coda va oltre i −160° del brandeggio). Dopo l'impatto, verso l'uscita.
// 0.88.1: una missione che parte dalla Sosna la decolla e, finito il piano, rientra e atterra fino a fermarsi (pilota_pista.hpp). Chi parte
// in aria («Porta aperta», l'impronta) vola come prima, comando per comando: la parte nuova guarda solo se al primo passo si è a terra.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

#include "missione.hpp"
#include "pilota_pista.hpp"
#include "scena.hpp"
#include "volo_prova.hpp"

namespace prizrak {

class PilotaProva {
public:
    explicit PilotaProva(std::string bersaglio = "HPI della sezione A", double quota_m = 200.0, double quota_attacco_m = 120.0)
        : bersaglio_(std::move(bersaglio)), quota_(quota_m), quota_attacco_(quota_attacco_m) {}

    // Le regole con cui vola il pilota di prova. Dal nodo 74 «non ti abbattono» (danni = 1, decisione dell'utente dell'8/11/2026): coi danni veri
    // il primo MIM-23B, a 11 m, gli incendia un motore che esplode un minuto dopo, e il riferimento deve coprire tutta la missione. I colpi
    // ai sistemi restano; il volo coi danni veri è una prova a parte (prove_effetti.cpp). I nastri di prima tengono le loro regole
    static void regole(RegoleVolo& r) { r.danni = 1; }

    // 0.89 (D71, «Lauda»): l'uscita bassa dopo lo sgancio. Invece della salita a 45° verso il bersaglio, si resta alla quota d'attacco
    // (120 m sul suolo più alto e sugli ostacoli dei prossimi 3 km) e si vira, al più di 60° dalla linea del bersaglio, verso il punto dopo B:
    // la torretta tiene il bersaglio di lato e il laser lo illumina finché la bomba cade, se la linea di vista c'è. Nessuna manovra
    // d'evasione dai missili (decisione dell'utente): è la stessa uscita con o senza un lancio. Di serie spenta: «Porta aperta» e le prove
    // di prima volano com'erano
    bool uscita_bassa = false;

    // 0.88.2: col foglio della missione il pilota sa quale colonna gli è assegnata ([obiettivi] colonna). Fino alla 0.88.1 la cercava col
    // nome del bersaglio («HPI della sezione A»), non la trovava mai e in «Colonna di Hersfeld» bombardava il punto B. Senza colonna nel
    // foglio («Porta aperta» e le altre) vola come con comandi(v), comando per comando
    ComandiBanco comandi(VoloProva& v, const Missione& m) {
        colonna_ = m.dati().colonna;
        return comandi(v);
    }

    ComandiBanco comandi(VoloProva& v) {
        constexpr double G = std::numbers::pi / 180.0;
        ComandiBanco c;
        ++passi_;
        pista_.guarda(v);
        if (pista_.decollo(v, c)) return c;
        const auto& s = v.aereo().stato();
        const auto& rotta = v.rotta();
        const int k = v.prossimo_punto();
        // 0.88.1: dalla Sosna, a piano finito si torna a casa
        if (k >= static_cast<int>(rotta.size())) pista_.rientra();
        if (pista_.rientro(v, c)) return c;
        // il bersaglio della missione: il punto «B» e l'elemento scelto della difesa
        double bx = 0, by = 0, bz = 0, dist_b = 1e18;
        const Istanza* el = nullptr;
        // 0.88.1: l'elemento col nome scelto, anche d'un altro sito del teatro («Flechtdorf: HPI della sezione A»); se sono più d'uno, il più
        // vicino al punto B. Fino alla 0.88.0 valeva solo il nome esatto, che con gli altri siti accesi è l'HPI di Reiterswiesen anche quando il
        // bersaglio è un altro: «Cintura nord» volava sopra Flechtdorf senza attaccare. Con un solo elemento di quel nome è lo stesso di prima
        bool ha_b = false;
        double pbx = 0.0, pby = 0.0;
        for (const auto& q : rotta)
            if (q.nome == "B") ha_b = true, pbx = q.x, pby = q.y;
        if (const DifesaAerea* d = v.difesa()) {
            const std::string coda = ": " + bersaglio_;
            double meglio = 1e300;
            for (const auto& e : d->elementi())
                if (e.nome == bersaglio_ || (e.nome.size() > coda.size() && e.nome.compare(e.nome.size() - coda.size(), coda.size(), coda) == 0)) {
                    const Istanza& q = d->istanze()[e.istanza];
                    const double dd = ha_b ? std::hypot(q.x - pbx, q.y - pby) : 0.0;
                    if (dd <= meglio) meglio = dd, el = &q;
                }
            // dalla Sosna: un HPI a più di 5 km dal punto B non è il bersaglio della missione (Lauda, Waldheide, la colonna, la Wasserkuppe):
            // allora la colonna o il punto B, come per chi non ha un HPI. Fino alla 0.88.0 su quelle missioni il pilota passava B senza attaccare
            if (pista_.da_terra() && ha_b && meglio > 5000.0) el = nullptr;
        }
        // una colonna: il suo primo mezzo ancora intero (dalla 0.88.2 anche quella assegnata dal foglio). Un bersaglio senza nome nella
        // difesa: il punto B della rotta
        bool mobile = false;
        if (!el && v.colonne())
            for (std::size_t q = 0; q < v.colonne()->mezzi().size() && !el; ++q) {
                const auto& mz = v.colonne()->mezzi()[q];
                if (!mz.distrutto && (v.colonne()->colonne()[static_cast<std::size_t>(mz.colonna)].nome == bersaglio_ || (!colonna_.empty() && v.colonne()->colonne()[static_cast<std::size_t>(mz.colonna)].nome == colonna_))) el = &v.colonne()->istanze()[q], mobile = true;
            }
        Istanza punto_b;
        if (!el)
            for (const auto& q : rotta)
                if (q.nome == "B") {
                    punto_b.x = q.x, punto_b.y = q.y, punto_b.z = v.terreno().quota(q.x, q.y);
                    el = &punto_b;
                }
        if (el) {
            bx = el->x, by = el->y, bz = el->z;
            dist_b = std::hypot(bx - s.x, by - s.y);
        }
        const bool in_attacco = el && v.kab_rimaste() == 2 && dist_b < 16000.0 && k < static_cast<int>(rotta.size()) &&
                                rotta[static_cast<std::size_t>(k)].nome == "B";
        // rotta: virata coordinata verso il prossimo punto (o il bersaglio in attacco)
        double tx = s.x + std::sin(v.aereo().prua() * G), ty = s.y + std::cos(v.aereo().prua() * G);
        if (in_attacco) tx = bx, ty = by;
        else if (pista_.verso_concordato(v, tx, ty)) {   // 0.88.1: dalla Sosna, prima il punto concordato
        } else if (k < static_cast<int>(rotta.size())) tx = rotta[static_cast<std::size_t>(k)].x, ty = rotta[static_cast<std::size_t>(k)].y;
        const double voluta = std::atan2(tx - s.x, ty - s.y) / G;
        const double errore = std::remainder(voluta - v.aereo().prua(), 360.0);
        // 0.75: dopo lo sgancio, in picchiata oltre 10°, non più di 20° d'inclinazione, così la richiamata tira su invece di girare. Col carico
        // vero l'aereo è 534 kg più leggero dopo la KAB e torna dai 4 km più veloce: coi 50° la richiamata non bastava più (schianto a 247,7 s).
        // È un cambio del pilota di prova, non della fisica
        const double picchiata = -std::asin(std::clamp(v.aereo().velocita_verticale() / std::max(v.aereo().velocita(), 1.0), -1.0, 1.0)) / G;
        const double inclinazione = dopo_ >= 0 && picchiata > 10.0 ? 20.0 : 50.0;
        const double sbandamento = std::clamp(errore * 2.0, -inclinazione, inclinazione);
        c.volo.cloche_analogica = true;
        c.volo.cloche_x = std::clamp((sbandamento - v.aereo().rollio()) / 40.0, -1.0, 1.0);
        // quota sul terreno più alto dei prossimi 3 km
        const auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
        const double vh = std::max(std::hypot(vel[0], vel[1]), 1.0);
        double suolo = 0.0;
        for (double d = 0.0; d <= 3000.0; d += 250.0)
            suolo = std::max(suolo, v.terreno().quota(s.x + vel[0] / vh * d, s.y + vel[1] / vh * d));
        const double quota = in_attacco ? quota_attacco_ : quota_;
        double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (suolo + quota - s.z) -
                                   0.05 * v.aereo().velocita_verticale(),
                               -1.0, 4.0);
        // l'attacco, a manetta piena
        if (in_attacco) {
            c.volo.manetta_analogica = true;
            c.volo.manetta = 1.0;
            if (dist_b < 14000.0 && !v.torretta_fuori() && !torretta_chiesta_) c.torretta = torretta_chiesta_ = true;
            if (v.torretta_fuori() && !puntata_) {
                c.punta = std::array<double, 3>{bx, by, bz};
                c.campo_stretto = puntata_ = true;   // campo medio, ×3,5
            }
            if (mobile && puntata_) c.punta = std::array<double, 3>{bx, by, bz};   // un mezzo va tenuto: il pilota di prova ha gli occhi buoni
            // baie 2,5 s prima della cabrata, cabrata a 5,4 km: 4 g fino a 20°, poi dritti fino allo sgancio
            if (dist_b < 6000.0 && !v.baie_aperte() && !v.baie_in_moto()) c.baie = true;
            if (dist_b < 5400.0) cabrata_ = true;
            if (cabrata_) nz = v.aereo().beccheggio() < 20.0 ? 4.0 : std::cos(20.0 * G);
            if (cabrata_ && v.baie_aperte() && v.situazione_attacco().sgancio == VoloProva::SituazioneAttacco::Sgancio::pronto) {
                c.sgancio = true;
                dopo_ = static_cast<long long>(passi_);
            }
        }
        // dopo lo sgancio: baie chiuse e laser dopo un secondo, salita a 45° verso il bersaglio finché la bomba cade
        if (dopo_ >= 0) {
            const auto da = static_cast<long long>(passi_) - dopo_;
            if (da == 60) {
                if (v.baie_aperte()) c.baie = true;
                if (!v.laser_acceso()) c.laser = true;
            }
            if (da < 35 * 60 && v.impatti().empty() && !uscita_bassa) {
                const double e = std::remainder(std::atan2(bx - s.x, by - s.y) / G - v.aereo().prua(), 360.0);
                c.volo.cloche_x = std::clamp((std::clamp(e * 2.0, -20.0, 20.0) - v.aereo().rollio()) / 40.0, -1.0, 1.0);
                nz = std::clamp(1.0 + 0.08 * (45.0 - v.aereo().beccheggio()), 0.0, 4.0);
                c.volo.manetta_analogica = true;
                c.volo.manetta = 0.8;
            } else if (da < 35 * 60 && v.impatti().empty()) {
                // 0.89: l'uscita bassa. Verso il punto dopo B, ma mai a più di 60° dalla linea del bersaglio (il brandeggio della torretta)
                double ux = bx, uy = by;
                for (std::size_t q = 0; q + 1 < rotta.size(); ++q)
                    if (rotta[q].nome == "B") ux = rotta[q + 1].x, uy = rotta[q + 1].y;
                const double al_bersaglio = std::atan2(bx - s.x, by - s.y) / G, all_uscita = std::atan2(ux - s.x, uy - s.y) / G;
                const double voluta2 = al_bersaglio + std::clamp(std::remainder(all_uscita - al_bersaglio, 360.0), -60.0, 60.0);
                const double e = std::remainder(voluta2 - v.aereo().prua(), 360.0);
                c.volo.cloche_x = std::clamp((std::clamp(e * 2.0, -30.0, 30.0) - v.aereo().rollio()) / 40.0, -1.0, 1.0);
                double alto = suolo;
                for (double d = 0.0; d <= 3000.0; d += 250.0) alto = std::max(alto, v.luoghi().cima(s.x + vel[0] / vh * d, s.y + vel[1] / vh * d, 150.0));
                nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (alto + quota_attacco_ - s.z) - 0.05 * v.aereo().velocita_verticale(), -1.0, 4.0);
                c.volo.manetta_analogica = true;
                c.volo.manetta = 0.9;
            }
        }
        // 0.88.1, solo dalla Sosna: dopo l'impatto si esce bassi, alla quota d'attacco (120 m dal suolo), finché il bersaglio è entro 30 km. Con la
        // salita del rientro a 200 m l'HPI rimasto di «Cintura nord» lo agganciava, e le schegge di due MIM-23B gli toglievano l'idraulica
        if (pista_.da_terra() && dopo_ >= 0 && !v.impatti().empty() && dist_b < 30000.0) {
            // 0.88.2: qui, a 120 m, anche la cima degli ostacoli del mondo sugli stessi 3 km (torri, ciminiere, tralicci, cumuli: ciò che è
            // alto 25 m o più). Senza, in «Colonna di Hersfeld» il volo finiva nel cumulo di potassa di Hattorf, alto 120 m (diagnosi di
            // Hersfeld). Solo in quest'uscita bassa: in tutto il volo dalla Sosna cambia dove passa «Cintura nord» prima della bomba
            for (double d = 0.0; d <= 3000.0; d += 250.0) suolo = std::max(suolo, v.luoghi().cima(s.x + vel[0] / vh * d, s.y + vel[1] / vh * d, 150.0));
            nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (suolo + quota_attacco_ - s.z) - 0.05 * v.aereo().velocita_verticale(), -1.0, 4.0);
        }
        c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        pista_.crociera(v, c);   // 0.88.1: solo dalla Sosna
        return c;
    }

    const PilotaPista& pista() const { return pista_; }
    // 1.5.0: la quota sul terreno fuori dall'attacco, cambiata strada facendo (il pilota di ricognizione, pilota_ricognizione.hpp). Chi non la
    // chiama vola come prima
    void quota(double q) { quota_ = q; }

private:
    std::string bersaglio_;
    std::string colonna_;   // 0.88.2: la colonna del foglio, se c'è
    double quota_, quota_attacco_;
    std::uint64_t passi_ = 0;
    long long dopo_ = -1;   // passo dello sgancio
    bool torretta_chiesta_ = false, puntata_ = false, cabrata_ = false;
    PilotaPista pista_;   // 0.88.1: decollo e rientro, solo per chi parte fermo sulla pista
};

}  // namespace prizrak
