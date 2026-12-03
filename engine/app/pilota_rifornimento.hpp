#pragma once
// Il pilota di prova che si aggancia (correzione 0.90.1; docs/11 §9, «il pilota di prova che si aggancia»): per le prove e le istantanee, non
// per il gioco. Vola es16 e i fogli come lui: decolla dalla Sosna (pilota_pista.hpp), va all'incontro, si mette in attesa scalato a destra, poi
// in fila, tira fuori la sonda, sale lungo il tubo e aggancia; tiene il contatto nel verde (o finché il travaso non è finito), arretra netto e si
// stacca; tre volte; poi si scosta, rientra e atterra. Legge la fase dell'esercizio per sapere che cosa fare.
//
// Tre anelli chiusi sullo stato vero, quelli misurati al primo passo della correzione (test/prove_rifornimento_0901.cpp):
// - la manetta sulla distanza lungo la linea della cisterna: una velocità di chiusura voluta dalla distanza (al contatto 1,5 m/s fissi), poi un
//   PI sullo scarto di velocità;
// - la cloche sull'errore verticale attraverso il fly-by-wire, che comanda un fattore di carico: una velocità verticale voluta, poi il carico;
// - il rollio sull'errore laterale: una velocità laterale voluta, poi l'inclinazione, più quella della cisterna quando vira.
// Vicino al contatto inseguono la bocca del cestello e la sua velocità (l'onda di prua la sposta). Il pilota «ha gli occhi buoni»: legge la posa
// della cisterna e del cestello dallo stato, come il pilota dei tratti legge il posto dei radar.

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <numbers>
#include <string>

#include "missione.hpp"
#include "pilota_pista.hpp"
#include "scena.hpp"
#include "volo_prova.hpp"

namespace prizrak {

struct PilotaRifornimento {
    double tieni_s = 8.0;   // a secco: secondi agganciati nel verde prima di arretrare
    double dietro_m = 8.0;  // la testa si ferma tanto dietro la bocca, sull'asse, prima di chiudere
    double pronto_m = 0.2, pronto_s = 1.0;   // si chiude dopo tanto tempo di seguito entro tanto dall'asse
    // 0.91: fermo dietro la bocca da più di 10 s senza mai stare entro i 0,2 m (il vento al traverso lascia uno scarto fisso), si accontenta
    // fino a 0,3 m in altri 30 s: senza, in es17 il pilota restava dietro la bocca per tutto il tratto dritto e perdeva il giro (misurato)
    double pronto_largo_m = 0.3, pronto_dopo_s = 10.0, pronto_rampa_s = 30.0;
    double k_su = 0.3, k_vz = 0.15, k_lat = 0.3, k_fi = 3.0, k_v = 0.25;   // i guadagni degli anelli (dal primo passo; k_vz più alto per il contatto)

    // diagnostica, per le prove
    int contatti_tentati = 0;
    double scarto_max_finale = 0.0;
    // 0.91: la soglia che si allarga aspettando (pronto_largo_m); spenta, il pilota della 0.90.1 com'era
    bool largo_ = false;
    bool baricentro_ = true;   // 0.91: lo smorzamento sul baricentro (sopra); spento, quello della 0.90.1
    // 0.91 (es17, es18; docs/11 §6.8, §7): quel che il pilota fa coi comandi veri, un passo per volta, così sta sul nastro. silenzio: dopo il
    // decollo spegne radioaltimetro e Doppler coi tasti della pagina STAT (AVI) dell'MFD destro; notte: accende l'IRST (la leva della console
    // destra), si guida sull'IRST da lontano e accende il faro della sonda solo nell'ultimo tratto (clic sul pannello LUCI); obbedisce: un
    // appuntamento annullato dal comando, autenticato, lo fa rientrare (uno non autenticato no)
    bool silenzio = false, notte = false, obbedisce = true;
    // diagnostica: quando e a che distanza l'IRST ha preso la cisterna la prima volta; quante volte il pilota ha mosso il faro
    double irst_presa_m = -1.0, irst_presa_t = -1.0;
    int faro_mosso = 0;
    bool annullato = false;
    // per le prove (0.91): una chiusura imposta al posto di quella nominale (il contatto troppo forte), e il rientro comandato
    double chiusura_forzata_ms = 0.0;
    bool ritira = false;
    // per le prove (0.91.1, D77): falso, il pilota non si aggancia mai: trovata la cisterna resta in attesa scalato a destra, finché la prova
    // non lo fa rientrare (ritira). Il carburante di es17 senza il rifornimento
    bool aggancia = true;
    bool finestra_chiusa = false;   // diagnostica: la finestra della cisterna si è chiusa prima della fine dell'esercizio, e il pilota rientra
    bool vista_cisterna_ = false;

    // che cosa vuole fare adesso: andare all'incontro, l'attesa scalato a destra, la fila, il contatto, tenere e staccarsi
    enum class Modo { incontro, attesa, fila, contatto, distacco };

    // Per es16 e i fogli come lui: la fase dell'esercizio dice il modo; il decollo e il rientro sono di pilota_pista.hpp
    ComandiBanco comandi(const VoloProva& v, const Missione& m) {
        using F = FaseEsercizio::Fine;
        ComandiBanco c;
        pista_.guarda(v);
        ++passi_;
        azioni(v, c);
        if (pista_.decollo(v, c)) return c;
        // 0.91: dopo il decollo, il silenzio e l'IRST
        if (!avviati_ && !v.aereo().a_terra() && v.aereo().stato().z - v.terreno().quota(v.aereo().stato().x, v.aereo().stato().y) > 300.0) {
            avviati_ = true;
            if (silenzio) {
                coda_.push_back({Azione::Tipo::stato, 0, {}, {}});
                coda_.push_back({Azione::Tipo::tasto, 7, {}, {}});
                for (int i = 0; i < 4; ++i) coda_.push_back({Azione::Tipo::tasto, 1, {}, {}});   // gen1 → radioaltimetro
                coda_.push_back({Azione::Tipo::tasto, 2, {}, {}});
                for (int i = 0; i < 9; ++i) coda_.push_back({Azione::Tipo::tasto, 1, {}, {}});   // → Doppler
                coda_.push_back({Azione::Tipo::tasto, 2, {}, {}});
                coda_.push_back({Azione::Tipo::tasto, 7, {}, {}});
            }
            if (notte) clic("console_d", "irst");
        }
        // 0.91: l'appuntamento annullato dal comando, con l'autentica: si rientra. Senza autentica no
        if (obbedisce && !annullato)
            for (const auto& o : v.ordini_volo())
                if (o.appuntamento && o.forma == OrdineVolo::Forma::richiamo && o.ricevuto() && o.autentico) annullato = true;
        if (notte) faro(v);
        const auto& fasi = m.dati().esercizio.fasi;
        const int k = m.esercizio().fase(), n = static_cast<int>(fasi.size());
        const FaseEsercizio* f = k < n ? &fasi[static_cast<std::size_t>(k)] : nullptr;
        for (const auto& q : m.dati().rotta)
            if (q.nome == "INCONTRO") incontro_ = {q.x, q.y}, ha_incontro_ = true;
        // 0.91.1: la cisterna vista nella sua finestra, e poi la finestra chiusa (o la cisterna andata): si rientra, come dice il manuale
        // (capitolo 16, «rientrate subito»). Senza, finito il tempo della cisterna il pilota la seguiva verso Brand
        {
            Cestello::PosaCisterna cz;
            const bool ha = v.posa_cisterna(cz);
            if (ha && cz.finestra) vista_cisterna_ = true;
            if (vista_cisterna_ && (!ha || !cz.finestra)) finestra_chiusa = true;
        }
        // a esercizio finito, o al rientro: sonda dentro, giù e di lato, poi a casa
        const bool rientro = annullato || ritira || finestra_chiusa || !f || f->fine == F::korobochka || f->fine == F::contatto || f->fine == F::fermo || f->fine == F::finale_km;
        if (rientro) {
            if (v.sonda().voluta() && ++sonda_attesa_ > 60) c.sonda = true, sonda_attesa_ = 0;
            if (!pista_.in_rientro()) {
                double dietro = 0.0, lato = 0.0, sotto = 0.0;
                if (v.rispetto_cisterna(dietro, lato, sotto) && std::hypot(dietro, lato) < 600.0) return scostati(v, c);
                pista_.rientra();
            }
            pista_.rientro(v, c);
            return c;
        }
        Modo modo = Modo::fila;
        if (f->fine == F::attesa) modo = Modo::attesa;
        if (f->fine == F::durata)
            for (const auto& q : f->misure)
                if (q.cosa == MisuraEsercizio::Cosa::cisterna_lato && q.valore > 50.0) modo = Modo::attesa;
        if (f->fine == F::contatto_cestello) modo = Modo::contatto;
        if (f->fine == F::distacco || f->fine == F::travaso_kg) modo = Modo::distacco;
        if (f->fine == F::in_aria || f->fine == F::quota) modo = Modo::incontro;
        if (!aggancia && (modo == Modo::fila || modo == Modo::contatto || modo == Modo::distacco)) modo = Modo::attesa;
        return vola(v, modo, c);
    }

    // Un modo, da solo: per le prove che mettono il Prizrak già accanto alla cisterna
    ComandiBanco vola(const VoloProva& v, Modo modo, ComandiBanco c = {}) {
        // la sonda: fuori dalla fila in poi
        const bool vuole_sonda = modo == Modo::fila || modo == Modo::contatto || modo == Modo::distacco;
        if (vuole_sonda != v.sonda().voluta() && ++sonda_attesa_ > 30) c.sonda = true, sonda_attesa_ = 0;
        Cestello::PosaCisterna cp;
        const bool cisterna = v.posa_cisterna(cp);
        if (!cisterna || !cp.finestra) return all_incontro(v, c);
        const auto& s = v.aereo().stato();
        // la linea della cisterna, in pianta
        const double fh = std::hypot(cp.avanti[0], cp.avanti[1]);
        const A ax{cp.avanti[0] / fh, cp.avanti[1] / fh, 0.0}, dx{ax[1], -ax[0], 0.0};
        const A pc{s.x, s.y, s.z}, vc = vel_baricentro(v);
        const auto punto = [&](double dietro, double lato, double sotto) { return A{cp.pos[0] - ax[0] * dietro + dx[0] * lato, cp.pos[1] - ax[1] * dietro + dx[1] * lato, cp.pos[2] - sotto}; };
        const double fi_c = std::asin(std::clamp(-cp.destra[2], -1.0, 1.0)) * 180.0 / std::numbers::pi;
        const Cestello& ce = v.cestello();
        if (modo == Modo::attesa || modo == Modo::incontro) return segui(v, c, pc, vc, punto(100.0, 100.0, 50.0), cp.vel, ax, dx, fi_c, NIENTE);
        if (modo == Modo::fila || !v.cestello_attivo()) return segui(v, c, pc, vc, punto(100.0, 0.0, 50.0), cp.vel, ax, dx, fi_c, NIENTE);
        const A testa = v.testa_sonda(), vt = v.vel_testa_sonda();
        // 0.91: lo smorzamento sulla velocità del baricentro e non su quella della testa, che porta dentro la rotazione (la testa sta 11,9 m
        // davanti: una virata d'imbardata la sposta di lato). Leggero (es17 arriva alla cisterna con 1500–2000 kg, 18,6 t) il pilota della 0.90.1
        // entrava in un ciclo di rollio di ±30° e restava 4–5 m sopra l'asse del cestello per tutto il tratto dritto (misurato)
        // Sopra le 22 t (es16, che parte con 7000 kg e aggancia a 22,4–22,8 t) resta quello della 0.90.1; sotto le 21,5 t tutto sul baricentro
        // (es17 aggancia a 18,5, 19,9 e 21,2 t); in mezzo una miscela
        const double w = baricentro_ ? std::clamp((22000.0 - v.aereo().massa()) / 500.0, 0.0, 1.0) : 0.0;
        const A vd{vt[0] + (vc[0] - vt[0]) * w, vt[1] + (vc[1] - vt[1]) * w, vt[2] + (vc[2] - vt[2]) * w};
        const A b = ce.bocca(), asse = ce.asse();
        if (ce.agganciato()) {
            // agganciati: la testa a metà del verde lungo la linea del tubo; poi indietro netto, a 3,5 m/s
            if (agganciato_da_ < 0.0) agganciato_da_ = v.tempo();
            const auto& d = ce.dati();
            const double corda = (d.tubo_m - d.corsa_m + d.verde_margine_m + d.tubo_m - d.verde_margine_m) / 2.0;
            const A o = ce.uscita();
            const A t{o[0] - asse[0] * corda, o[1] - asse[1] * corda, o[2] - asse[2] * corda};
            const bool basta = v.rifornimento_kg() > 0.0 ? ce.chiuso() : v.tempo() - agganciato_da_ > tieni_s;
            if (modo == Modo::distacco && (basta || ce.luce_ferma() == Cestello::Luce::rossa)) {
                // indietro lungo il tubo a 3,5 m/s: il punto voluto è la testa sulla linea del tubo, che arretra
                const double ora = ce.corda();
                const A q{o[0] - asse[0] * ora, o[1] - asse[1] * ora, o[2] - asse[2] * ora};
                return segui(v, c, testa, vd, q, A{cp.vel[0] - asse[0] * 3.5, cp.vel[1] - asse[1] * 3.5, cp.vel[2] - asse[2] * 3.5}, ax, dx, fi_c, NIENTE);
            }
            return segui(v, c, testa, vd, t, cp.vel, ax, dx, fi_c, NIENTE);
        }
        agganciato_da_ = -1.0;
        // dopo un distacco: indietro, 25 m dietro il cestello
        if (modo == Modo::distacco) return segui(v, c, testa, vd, A{b[0] - asse[0] * 25.0, b[1] - asse[1] * 25.0, b[2] - asse[2] * 25.0}, cp.vel, ax, dx, fi_c, NIENTE);
        // il cestello non è pronto (tubo dentro, virata vicina, rossa): in fila, lontano
        if (ce.stato() != Cestello::Stato::pronto || ce.luce_ferma() == Cestello::Luce::rossa || cp.dritto_s < ce.dati().rossa_s + 5.0) {
            chiude_ = false, stabile_s_ = 0.0, dietro_s_ = 0.0;
            return segui(v, c, pc, vc, punto(100.0, 0.0, 50.0), cp.vel, ax, dx, fi_c, NIENTE);
        }
        // dietro il cestello: prima fermi 4 m dietro la bocca, sull'asse; stabili, si chiude a 1,5 m/s inseguendo la bocca
        const A rel{testa[0] - b[0], testa[1] - b[1], testa[2] - b[2]};
        const double lungo = rel[0] * asse[0] + rel[1] * asse[1] + rel[2] * asse[2];
        const A rad{rel[0] - asse[0] * lungo, rel[1] - asse[1] * lungo, rel[2] - asse[2] * lungo};
        const double radiale = std::sqrt(rad[0] * rad[0] + rad[1] * rad[1] + rad[2] * rad[2]);
        if (ce.tentativi() != tentativi_visti_) tentativi_visti_ = ce.tentativi(), chiude_ = false, stabile_s_ = 0.0, dietro_s_ = 0.0;   // un tentativo andato: da capo
        if (!chiude_) {
            const A t{b[0] - asse[0] * dietro_m, b[1] - asse[1] * dietro_m, b[2] - asse[2] * dietro_m};
            const A dv{vt[0] - ce.vel_bocca()[0], vt[1] - ce.vel_bocca()[1], vt[2] - ce.vel_bocca()[2]};
            const bool dietro = std::abs(lungo + dietro_m) < 1.0;
            dietro_s_ = dietro ? dietro_s_ + 1.0 / 60.0 : 0.0;
            const double soglia = largo_ ? pronto_m + (pronto_largo_m - pronto_m) * std::clamp((dietro_s_ - pronto_dopo_s) / pronto_rampa_s, 0.0, 1.0) : pronto_m;
            const bool fermo = dietro && radiale < soglia && std::sqrt(dv[0] * dv[0] + dv[1] * dv[1] + dv[2] * dv[2]) < 0.5;
            stabile_s_ = fermo ? stabile_s_ + 1.0 / 60.0 : 0.0;
            if (stabile_s_ > pronto_s) chiude_ = true, stabile_s_ = 0.0, dietro_s_ = 0.0, ++contatti_tentati;
            return segui(v, c, testa, vd, t, cp.vel, ax, dx, fi_c, NIENTE);
        }
        if (lungo > -1.5) scarto_max_finale = std::max(scarto_max_finale, radiale);
        // la chiusura: il punto voluto è la testa portata sull'asse del cestello, e si muove con la bocca più 1,5 m/s lungo l'asse (che sale):
        // così di lato e in quota resta sull'asse, e lungo l'asse va a 1,5 m/s
        if (radiale > 0.8 && lungo > -2.0) chiude_ = false;   // troppo fuori: si torna indietro e si ritenta
        const double vch = chiusura_forzata_ms > 0.0 ? chiusura_forzata_ms : ce.dati().chiusura_nominale_ms;
        const A t{b[0] + asse[0] * lungo, b[1] + asse[1] * lungo, b[2] + asse[2] * lungo};
        const A vb = ce.vel_bocca();
        return segui(v, c, testa, vd, t, A{vb[0] + asse[0] * vch, vb[1] + asse[1] * vch, vb[2] + asse[2] * vch}, ax, dx, fi_c, NIENTE);
    }

    void punto_incontro(double x, double y) { incontro_ = {x, y}, ha_incontro_ = true; }

    // 0.91: un clic su un comando dei pannelli, com'è sul nastro: la vista della console, il clic al centro del comando, di nuovo la frontale
    void clic(const std::string& vista, const std::string& id) {
        coda_.push_back({Azione::Tipo::vista, 0, vista, {}});
        coda_.push_back({Azione::Tipo::clic, 0, vista, id});
        coda_.push_back({Azione::Tipo::vista, 0, "frontale", {}});
    }
    bool occupato() const { return !coda_.empty(); }

private:
    using A = std::array<double, 3>;
    static constexpr double NIENTE = 1e9;

    struct Azione {
        enum class Tipo { stato, tasto, vista, clic } tipo;
        int tasto = 0;
        std::string vista, id;
    };
    std::deque<Azione> coda_;
    int passi_ = 0, ultimo_faro_ = -1000;
    bool avviati_ = false;

    // un'azione ogni due passi (i fronti dei tasti), messa nei comandi di questo passo
    void azioni(const VoloProva& v, ComandiBanco& c) {
        if (coda_.empty() || passi_ % 2) return;
        const Azione a = coda_.front();
        coda_.pop_front();
        switch (a.tipo) {
            case Azione::Tipo::stato: c.pagina_stato = true; break;
            case Azione::Tipo::tasto: c.mfd_tasto = a.tasto; break;
            case Azione::Tipo::vista: c.vista = a.vista; break;
            case Azione::Tipo::clic:
                for (const auto& e : Cockpit::elementi())
                    if (e.id == a.id) {
                        const Rettangolo z = v.cockpit().zona(a.vista, e.zona);
                        if (z.w <= 0) continue;
                        c.clic = {ClicSchermo::Tipo::sinistro, z.x + e.x + e.w / 2, z.y + e.y + e.h / 2};
                        break;
                    }
                break;
        }
    }

    // il faro della sonda solo nell'ultimo tratto: acceso con la testa a meno di 30 m dalla bocca, spento lontano (docs/11 §7.1)
    void faro(const VoloProva& v) {
        if (!coda_.empty() || passi_ - ultimo_faro_ < 180) return;
        bool vuole = false;
        if (v.cestello_attivo() && v.sonda().fuori()) {
            const auto t = v.testa_sonda(), b = v.cestello().bocca();
            vuole = std::hypot(t[0] - b[0], t[1] - b[1], t[2] - b[2]) < (v.faro_sonda() ? 40.0 : 30.0);
        }
        if (vuole != v.faro_sonda()) {
            clic("console_s", "faro_sonda");
            ultimo_faro_ = passi_, ++faro_mosso;
        }
    }

    // di notte, da lontano: la direzione della traccia dell'IRST più vicina a dove la cisterna dovrebbe essere (il rilevamento del briefing e il
    // piano del circuito), entro 25°. Il pilota non sa quale traccia sia vera: sceglie per direzione, come farebbe in cabina
    bool traccia_irst(const VoloProva& v, const A& p, A& mira) {
        const double atteso = std::atan2(mira[0], mira[1]);
        const TracciaIrst* meglio = nullptr;
        double scarto = 25.0 * std::numbers::pi / 180.0;
        for (const TracciaIrst& t : v.irst().tracce()) {
            const double d = std::abs(std::remainder(std::atan2(t.dir[0], t.dir[1]) - atteso, 2.0 * std::numbers::pi));
            if (d < scarto) scarto = d, meglio = &t;
        }
        if (!meglio) return false;
        if (irst_presa_m < 0.0 && meglio->vero == 1000 + v.calendario_cisterna_coda()) {
            Cestello::PosaCisterna cp;
            if (v.posa_cisterna(cp)) irst_presa_m = std::hypot(cp.pos[0] - p[0], cp.pos[1] - p[1], cp.pos[2] - p[2]), irst_presa_t = v.tempo();
        }
        mira = {meglio->dir[0] * 10000.0, meglio->dir[1] * 10000.0, 0.0};
        return true;
    }

    static A vel_baricentro(const VoloProva& v) {
        const auto& s = v.aereo().stato();
        const auto w = v.aereo().verso_mondo({s.u, s.v, s.w});
        const auto vento = v.aereo().vento();
        return {w[0] + vento[0], w[1] + vento[1], w[2]};
    }

    // I tre anelli: il punto p (baricentro o testa della sonda) con la sua velocità vp va in t, che si muove a vt. ax, dx: avanti e a destra
    // della cisterna in pianta; fi_c: l'inclinazione della cisterna; chiusura: se non NIENTE, la velocità lungo la linea voluta, fissa
    ComandiBanco segui(const VoloProva& v, ComandiBanco c, const A& p, const A& vp, const A& t, const A& vt, const A& ax, const A& dx, double fi_c, double chiusura) {
        constexpr double DT = 1.0 / 60.0, GR = std::numbers::pi / 180.0;
        const A e{t[0] - p[0], t[1] - p[1], t[2] - p[2]}, dv{vp[0] - vt[0], vp[1] - vt[1], vp[2] - vt[2]};
        const double e_av = e[0] * ax[0] + e[1] * ax[1], e_lat = e[0] * dx[0] + e[1] * dx[1], e_su = e[2];
        const double v_av = dv[0] * ax[0] + dv[1] * ax[1], v_lat = dv[0] * dx[0] + dv[1] * dx[1], v_su = dv[2];
        const double lontano = std::hypot(e_av, e_lat);
        c.volo.cloche_analogica = c.volo.manetta_analogica = true;
        if (!pronto_) pronto_ = true, integ_ = std::clamp(v.aereo().giri(), 0.1, 0.9);
        // lontano: dietro la cisterna lungo la strada del suo circuito. Il punto della strada più vicino a noi (fino a 4 minuti dietro di lei), e
        // si punta 25 s più avanti su quella strada, mai a meno di 8 s dalla cisterna; a 650 km/h indicati (la cisterna ne fa 550)
        if (lontano > 1500.0) {
            A mira{e[0], e[1], 0.0};
            const bool irst = notte && v.irst_acceso() && traccia_irst(v, p, mira);
            PosaVolo q;
            if (v.piano_cisterna(0.0, q)) {
                double s_min = 0.0, d_min = 1e30;
                for (double s = 0.0; s <= 240.0; s += 2.0) {
                    v.piano_cisterna(-s, q);
                    const double d = std::hypot(q.x - p[0], q.y - p[1]);
                    if (d < d_min) d_min = d, s_min = s;
                }
                v.piano_cisterna(-std::max(s_min - 25.0, 8.0), q);
                if (!irst) mira = {q.x - p[0], q.y - p[1], 0.0};
            }
            const double verso = std::atan2(mira[0], mira[1]) / GR, rotta = std::atan2(vp[0], vp[1]) / GR;
            c.volo.cloche_x = std::clamp((std::clamp(2.0 * std::remainder(verso - rotta, 360.0), -45.0, 45.0) - v.aereo().rollio()) / 40.0, -1.0, 1.0);
            const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio() * GR, -1.2, 1.2)) + 0.08 * (std::clamp(0.05 * e_su, -15.0, 15.0) - vp[2]), -0.5, 3.0);
            c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
            const double kmh = v.aereo().velocita_indicata() * 3.6;
            c.volo.manetta = std::clamp(0.45 + 0.01 * (650.0 - kmh), 0.0, 1.0);
            integ_ = std::clamp(v.aereo().giri(), 0.1, 0.9);
            return c;
        }
        // lungo la linea
        const double v_av_max = lontano > 300.0 ? 40.0 : lontano > 40.0 ? 12.0 : lontano > 12.0 ? 6.0 : 3.0;
        const double v_vuole = chiusura < NIENTE ? chiusura : std::clamp(0.15 * e_av, -v_av_max, v_av_max);
        const double ev = v_vuole - v_av;
        integ_ = std::clamp(integ_ + 0.02 * ev * DT, 0.05, 1.0);
        c.volo.manetta = std::clamp(integ_ + k_v * ev, 0.0, 1.0);
        c.aerofreno = ev < -8.0;
        // in quota
        const double vz_max = std::abs(e_su) > 50.0 ? 15.0 : 3.0;
        const double vz_vuole = std::clamp(k_su * e_su, -vz_max, vz_max);
        const double fi = v.aereo().rollio() * GR;
        const double nz = std::clamp(1.0 / std::cos(std::clamp(fi, -1.2, 1.2)) + k_vz * std::pow(std::clamp(21500.0 / v.aereo().massa(), 0.5, 1.0), 3.0) * (vz_vuole - v_su), -0.5, 3.0);   // più pesante, più dolce: a 25 t il guadagno alto oscilla
        c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        // di lato: lontano, verso il punto; vicino, una velocità laterale voluta e l'inclinazione (più quella della cisterna)
        double fi_vuole;
        if (lontano > 300.0) {
            const double verso = std::atan2(e[0], e[1]) / GR, rotta = std::atan2(vp[0], vp[1]) / GR;
            fi_vuole = std::clamp(2.0 * std::remainder(verso - rotta, 360.0), -45.0, 45.0);
        } else {
            const double vl_max = lontano > 40.0 ? 12.0 : 3.0;
            const double vl_vuole = std::clamp(k_lat * e_lat, -vl_max, vl_max);
            fi_vuole = std::clamp(fi_c + std::clamp(k_fi * (vl_vuole - v_lat), lontano > 40.0 ? -30.0 : -12.0, lontano > 40.0 ? 30.0 : 12.0), -50.0, 50.0);
        }
        // 0.91.1: lo smorzamento della velocità di rollio, come quello di pilota_pista.hpp (0,02 per grado al secondo), solo sotto le 18,2 t
        // (pieno sotto le 17,9). es17 con 2500 kg arriva al cestello a 17,9 t: lì, dietro la bocca, il rollio entrava in un ciclo di ±29° con un
        // periodo di 6–7 s, la prua ferma, e il pilota non chiudeva per tutto il primo tratto dritto (misurato). Sopra, il pilota della 0.91.0
        const double r = v.aereo().rollio();
        double vr = 0.0;   // grado al secondo
        if (t_rollio_ >= 0.0 && v.tempo() > t_rollio_ && v.tempo() - t_rollio_ < 0.1) vr = std::remainder(r - rollio_prima_, 360.0) / (v.tempo() - t_rollio_);
        rollio_prima_ = r, t_rollio_ = v.tempo();
        const double smorza = lontano > 300.0 ? 0.0 : 0.02 * std::clamp((18200.0 - v.aereo().massa()) / 300.0, 0.0, 1.0);
        c.volo.cloche_x = std::clamp((fi_vuole - r) / 40.0 - smorza * vr, -1.0, 1.0);
        return c;
    }
    double rollio_prima_ = 0.0, t_rollio_ = -1.0;

    // Prima della finestra della cisterna: verso il punto d'incontro del foglio, e lì un giro a sinistra 8 km a sud-ovest, a 4000 m
    ComandiBanco all_incontro(const VoloProva& v, ComandiBanco c) {
        constexpr double GR = std::numbers::pi / 180.0;
        const auto& s = v.aereo().stato();
        double x = s.x, y = s.y;
        if (ha_incontro_) x = incontro_[0] - 5600.0, y = incontro_[1] - 5600.0;
        const double d = std::hypot(x - s.x, y - s.y);
        const auto vel = vel_baricentro(v);
        const double rotta = std::atan2(vel[0], vel[1]) / GR, verso = std::atan2(x - s.x, y - s.y) / GR;
        const double fi_vuole = d < 4000.0 ? -30.0 : std::clamp(2.0 * std::remainder(verso - rotta, 360.0), -45.0, 45.0);
        c.volo.cloche_analogica = c.volo.manetta_analogica = true;
        c.volo.cloche_x = std::clamp((fi_vuole - v.aereo().rollio()) / 40.0, -1.0, 1.0);
        const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio() * GR, -1.2, 1.2)) + 0.08 * (std::clamp(0.05 * (4000.0 - s.z), -15.0, 15.0) - vel[2]), -0.5, 3.0);
        c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        const double kmh = v.aereo().velocita_indicata() * 3.6, voluta = d < 8000.0 ? 550.0 : 700.0;
        c.volo.manetta = std::clamp(0.45 + 0.01 * (voluta - kmh), 0.0, 1.0);
        c.aerofreno = kmh > voluta + 60.0;
        pronto_ = false;
        return c;
    }

    // Dopo l'ultimo distacco: giù di 300 m e 30° a destra, poi a casa
    ComandiBanco scostati(const VoloProva& v, ComandiBanco c) {
        constexpr double GR = std::numbers::pi / 180.0;
        const auto& s = v.aereo().stato();
        if (quota_scosta_ < 0.0) quota_scosta_ = s.z - 300.0, prua_scosta_ = v.aereo().prua() + 30.0;
        const auto vel = vel_baricentro(v);
        c.volo.cloche_analogica = c.volo.manetta_analogica = true;
        c.volo.cloche_x = std::clamp((std::clamp(2.0 * std::remainder(prua_scosta_ - v.aereo().prua(), 360.0), -30.0, 30.0) - v.aereo().rollio()) / 40.0, -1.0, 1.0);
        const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio() * GR, -1.2, 1.2)) + 0.08 * (std::clamp(0.05 * (quota_scosta_ - s.z), -10.0, 10.0) - vel[2]), -0.5, 3.0);
        c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        c.volo.manetta = 0.6;
        return c;
    }

    PilotaPista pista_;
    bool pronto_ = false, chiude_ = false;
    double dietro_s_ = 0.0;
    double integ_ = 0.3, stabile_s_ = 0.0, agganciato_da_ = -1.0, quota_scosta_ = -1.0, prua_scosta_ = 0.0;
    int sonda_attesa_ = 0, tentativi_visti_ = 0;
    std::array<double, 2> incontro_{};
    bool ha_incontro_ = false;
};

}  // namespace prizrak
