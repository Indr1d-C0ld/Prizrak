#pragma once
// Un pilota per i tratti dei compiti senza bombe (nodo 87), per le prove e le istantanee, non per il gioco: come il pilota di prova degli
// attacchi (pilota_prova.hpp), ma legge il tratto in corso dai compiti della missione e fa ciò che il tratto chiede. Tiene la quota sul mare
// della misura «quota» (mai sotto 60 m dal suolo dei prossimi 3 km), la prua verso il punto, verso il radar o via dal radar, l'inclinazione
// di una virata prescritta, la velocità se è chiesta, e mette baie e torretta come le vuole il tratto (o il prossimo, durante un transito).
// A compiti chiusi va all'ultimo punto della rotta. Di serie si usa con la partenza in volo e la fine all'ultimo punto; dalla 0.88.1, se il volo
// comincia fermo sulla Sosna, decolla e, arrivato all'ultimo punto, rientra e atterra (pilota_pista.hpp). In aria vola come prima.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "missione.hpp"
#include "pilota_pista.hpp"
#include "scena.hpp"
#include "volo_prova.hpp"

namespace prizrak {

struct PilotaTratti {
    double dritto_dopo_s = 0.0;   // a compiti chiusi tira dritto per tanti secondi prima di andare all'uscita (per sconfinare apposta, nelle prove)
    // 0.88: che cosa fa d'un ordine in volo del comando arrivato in chiaro. Obbedendo: a un richiamo lascia i tratti e va all'ultimo punto;
    // a un'attesa gira sul posto finché non è sciolta (il «proseguire», o il tempo detto più due minuti). Non guarda l'autentica: per le
    // prove dell'ordine falso basta dirgli di obbedire o no. Di serie non obbedisce a niente, come alla 0.87
    bool obbedisce = false;
    // 0.96 (T13): come segue il volo del compito «segui»: tanti metri dietro di lui, di lato (a destra positivo) e sotto (negativi: più bassi).
    // Di serie 11 km dietro, alla stessa rotta, 100 m sul suolo; la velocità la regola sulla distanza
    // Con `segui_altezza_m` positiva vola a tanto sul suolo invece che sotto di lui: basso, i radar dell'est lo vedono molto meno
    double segui_dietro_m = 11000.0, segui_lato_m = 0.0, segui_sotto_m = -600.0, segui_largo_m = 25000.0, segui_altezza_m = 100.0;

    ComandiBanco comandi(const VoloProva& v, const Missione& m) {
        constexpr double GR = std::numbers::pi / 180.0;
        using F = FaseEsercizio;
        using C = MisuraEsercizio::Cosa;
        const auto& tratti = m.dati().compiti.tratti;
        const auto& s = v.aereo().stato();
        const int k = m.compiti().fase(), n = static_cast<int>(tratti.size());
        ComandiBanco c;
        pista_.guarda(v);
        if (pista_.decollo(v, c)) return c;
        // il tratto che decide la configurazione e la quota: quello in corso se misura, se no il prossimo che misura
        int q = k;
        while (q < n && !tratti[static_cast<std::size_t>(q)].conta()) ++q;
        const F* in_corso = k < n ? &tratti[static_cast<std::size_t>(k)] : nullptr;
        const F* prossimo = q < n ? &tratti[static_cast<std::size_t>(q)] : nullptr;
        double quota = quota_prima_ > 0.0 ? quota_prima_ : s.z, velocita = -1.0, altezza = -1.0;
        bool vuole_baie = false, vuole_torretta = false;
        if (prossimo) {
            if (const auto* mq = misura(*prossimo, C::quota)) quota = mq->valore;
            if (const auto* ma = misura(*prossimo, C::altezza)) altezza = ma->valore;   // 0.89: sul suolo, a ogni passo (P12, P18)
            if (const auto* mv = misura(*prossimo, C::velocita)) velocita = mv->valore;
            vuole_baie = misura(*prossimo, C::baie_chiuse) != nullptr;
            vuole_torretta = misura(*prossimo, C::torretta_dentro) != nullptr;
        }
        quota_prima_ = quota;
        if (altezza < 0.0) altezza = altezza_prima_;
        altezza_prima_ = altezza;
        // 0.88: gli ordini del comando
        bool richiamato = false, in_attesa = false;
        if (obbedisce) {
            const auto& ordini = v.ordini_volo();
            for (std::size_t i = 0; i < ordini.size(); ++i) {
                const OrdineVolo& o = ordini[i];
                if (!o.ricevuto()) continue;
                if (o.forma == OrdineVolo::Forma::richiamo) richiamato = true;
                if (o.forma == OrdineVolo::Forma::attesa) {
                    // 0.89: anche il richiamo che chiude l'attesa (P18)
                    const bool sciolta = (i + 1 < ordini.size() && (ordini[i + 1].forma == OrdineVolo::Forma::prosegui || ordini[i + 1].scioglie_attesa) && ordini[i + 1].ricevuto()) ||
                                         v.tempo() > o.t_ricevuto + o.durata_s + 120.0;
                    in_attesa = !sciolta;
                }
            }
        }
        if (richiamato) in_corso = nullptr;
        // 0.88.1: dalla Sosna, a compiti chiusi e all'ultimo punto (o a piano finito), si torna a casa
        // 0.89: non durante un'attesa ordinata (P18: la base resta buia finché il comando non richiama)
        if (!in_corso && !m.dati().rotta.empty() && !(in_attesa && !richiamato) &&
            (std::hypot(m.dati().rotta.back().x - s.x, m.dati().rotta.back().y - s.y) < 3000.0 || v.prossimo_punto() >= static_cast<int>(v.rotta().size())))
            pista_.rientra();
        if (pista_.rientro(v, c)) return c;
        // la prua voluta
        double voluta = v.aereo().prua(), inclinazione = 1e9;
        const auto verso = [&](double x, double y) { return std::atan2(x - s.x, y - s.y) / GR; };
        double rx = 0.0, ry = 0.0;
        const bool ha_radar = in_corso && v.posto_del_radar(in_corso->radar, rx, ry);
        double cx = 0.0, cy = 0.0;
        if (pista_.verso_concordato(v, cx, cy)) voluta = verso(cx, cy);   // 0.88.1: dalla Sosna, prima il punto concordato
        else if (in_attesa && !richiamato) inclinazione = -55.0;   // sul posto: un cerchio di quattro o cinque chilometri di raggio
        else if (in_corso && in_corso->fine == F::Fine::virata) inclinazione = in_corso->valore < 0.0 ? -45.0 : 45.0;
        else if (in_corso && in_corso->fine == F::Fine::entro_radar && ha_radar) voluta = verso(rx, ry);
        else if (in_corso && in_corso->fine == F::Fine::oltre_radar && ha_radar) voluta = verso(rx, ry) + 180.0;
        else if (in_corso && in_corso->fine == F::Fine::presenza) {
            // 0.89: la presenza (P12): verso il punto; con la torretta, fuori a 15 km e puntata sul punto, fino in fondo al tratto
            for (const auto& p : m.dati().rotta)
                if (p.nome == in_corso->punto) {
                    const double d = std::hypot(p.x - s.x, p.y - s.y);
                    voluta = verso(p.x, p.y);
                    if (in_corso->torretta && d < 20000.0) vuole_torretta = true, punto_presenza_ = {p.x, p.y, v.terreno().quota(p.x, p.y)}, presenza_ = true;
                    // vicino al punto: un giro di 4 km di raggio col punto a sinistra, finché il tratto non è chiuso (la torretta lo tiene di lato)
                    if (d < 6000.0) voluta = verso(p.x, p.y) + 90.0 - std::clamp((d - 4000.0) / 40.0, -45.0, 45.0);
                }
        }
        else if (in_corso && in_corso->fine == F::Fine::punto) {
            for (const auto& p : m.dati().rotta)
                if (p.nome == in_corso->punto) voluta = verso(p.x, p.y);
        } else if (in_corso && in_corso->fine == F::Fine::segui) {
            // 0.96 (T13): verso un punto dietro al volo da seguire, alla sua quota più lo scarto; la velocità tiene la distanza
            // Chi gli arriva incontro non gli passa accanto: finché non è dietro di lui gira al largo, `segui_largo_m` di lato (dalla parte dove
            // già si trova), e solo dopo gli si mette in coda
            PosaVolo p;
            if (v.posa_scorta(p)) {
                const double pr = p.prua * GR, ax = std::sin(pr), ay = std::cos(pr);
                const double lungo = (s.x - p.x) * ax + (s.y - p.y) * ay, traverso = (s.x - p.x) * ay - (s.y - p.y) * ax;
                // davanti a lui: al traverso, largo, finché non è passato; poi in coda, e ci si resta
                if (lungo > 0.0 && lato_largo_ == 0.0 && !in_coda_) lato_largo_ = traverso >= 0.0 ? segui_largo_m : -segui_largo_m;
                if (lato_largo_ != 0.0 && lungo < -0.3 * segui_dietro_m) lato_largo_ = 0.0, in_coda_ = true;
                const bool largo = lato_largo_ != 0.0;
                const double lato = largo ? lato_largo_ : segui_lato_m, dietro = largo ? 0.0 : segui_dietro_m;
                const double tx = p.x - ax * dietro + ay * lato, ty = p.y - ay * dietro - ax * lato;
                voluta = verso(tx, ty);
                if (segui_altezza_m > 0.0) altezza = segui_altezza_m;
                else if (altezza <= 0.0) quota = p.z + segui_sotto_m;
                // quanto manca al punto lungo la sua rotta: davanti (positivo) si accelera, oltre si rallenta. L'indicata dalla vera col rapporto
                // di adesso fra le due
                const double avanti = (tx - s.x) * ax + (ty - s.y) * ay;
                const double vera = std::clamp(p.velocita + 0.03 * avanti, 95.0, 260.0);
                const double rapporto = v.aereo().velocita() > 30.0 ? v.aereo().velocita_indicata() / v.aereo().velocita() : 0.9;
                if (velocita < 0.0) velocita = vera * 3.6 * rapporto;
            } else if (!m.dati().rotta.empty()) {
                voluta = verso(m.dati().rotta.back().x, m.dati().rotta.back().y);   // non è ancora in aria, o è già a terra: verso casa
            }
        } else if (!in_corso) {
            // a compiti chiusi (o richiamati): all'uscita; prima, se è chiesto, ancora dritti
            if (dritto_ < 0) dritto_ = static_cast<int>(richiamato ? 0.0 : dritto_dopo_s * 60.0), prua_dritto_ = v.aereo().prua();
            if (dritto_ > 0) --dritto_, voluta = prua_dritto_;
            else if (!m.dati().rotta.empty()) voluta = verso(m.dati().rotta.back().x, m.dati().rotta.back().y);
        }
        const double errore = std::remainder(voluta - v.aereo().prua(), 360.0);
        const double sbandamento = inclinazione < 1e8 ? inclinazione : std::clamp(errore * 2.0, -50.0, 50.0);
        c.volo.cloche_analogica = true;
        c.volo.cloche_x = std::clamp((sbandamento - v.aereo().rollio()) / 40.0, -1.0, 1.0);
        // la quota: sul mare, ma mai sotto 60 m dal suolo più alto dei prossimi 3 km
        const auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
        const double vh = std::max(std::hypot(vel[0], vel[1]), 1.0);
        double suolo = 0.0;
        for (double d = 0.0; d <= 3000.0; d += 250.0) suolo = std::max(suolo, v.terreno().quota(s.x + vel[0] / vh * d, s.y + vel[1] / vh * d));
        // 0.89: con l'altezza chiesta, sul suolo più alto dei prossimi 3 km (e i cumuli e le torri: luoghi().cima, come il pilota di prova a 120 m)
        if (altezza > 0.0)
            for (double d = 0.0; d <= 3000.0; d += 250.0) suolo = std::max(suolo, v.luoghi().cima(s.x + vel[0] / vh * d, s.y + vel[1] / vh * d, 150.0));
        const double z_voluta = altezza > 0.0 ? suolo + altezza : std::max(quota, suolo + 60.0);
        const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * GR) + 0.012 * (z_voluta - s.z) - 0.10 * v.aereo().velocita_verticale(), -0.5, 3.0);
        c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        if (velocita > 0.0) {
            const double kmh = v.aereo().velocita_indicata() * 3.6;
            c.volo.manetta_analogica = true;
            c.volo.manetta = std::clamp(0.55 + 0.01 * (velocita - kmh), 0.0, 1.0);
            c.aerofreno = kmh > velocita + 40.0;
        }
        pista_.crociera(v, c);   // 0.88.1: solo dalla Sosna, e solo se il tratto non chiede una velocità
        // baie e torretta: un comando alla volta, poi si aspetta che il movimento finisca
        if (attesa_ > 0) --attesa_;
        else if (v.torretta_fuori() != vuole_torretta) c.torretta = true, attesa_ = 360;
        else if (!v.baie_in_moto() && v.baie_aperte() != vuole_baie) c.baie = true, attesa_ = 360;
        // 0.89: la torretta fuori si punta sul punto della presenza, una volta al secondo (il pilota di prova ha gli occhi buoni)
        if (presenza_ && v.torretta_fuori() && ++punta_ % 60 == 1) c.punta = punto_presenza_;
        presenza_ = false;
        return c;
    }

    const PilotaPista& pista() const { return pista_; }

private:
    static const MisuraEsercizio* misura(const FaseEsercizio& f, MisuraEsercizio::Cosa cosa) {
        for (const auto& m : f.misure)
            if (m.cosa == cosa) return &m;
        return nullptr;
    }
    PilotaPista pista_;   // 0.88.1
    int attesa_ = 0, dritto_ = -1;
    double quota_prima_ = -1.0, prua_dritto_ = 0.0;
    // 0.89
    double altezza_prima_ = -1.0;
    std::array<double, 3> punto_presenza_{};
    bool presenza_ = false;
    int punta_ = 0;
    double lato_largo_ = 0.0;   // 0.96: da che parte gira al largo del volo da seguire, finché non gli è dietro
    bool in_coda_ = false;
};

}  // namespace prizrak
