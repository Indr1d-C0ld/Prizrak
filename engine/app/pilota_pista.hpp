#pragma once
// Il decollo dalla Sosna e il rientro fino a fermarsi sulla pista (correzione 0.88.1), per i due piloti di prova: quello degli attacchi
// (pilota_prova.hpp) e quello dei tratti (pilota_tratti.hpp). Per le prove e le istantanee, non per il gioco.
//
// Vale solo per un volo che comincia fermo sulla pista: al primo passo il pilota guarda se è a terra, e se no (partenza in aria, come
// «Porta aperta» o i tratti con la partenza in volo) questa parte non fa mai niente e i comandi restano quelli di prima, bit per bit.
//
// Fa quello che fa un pilota con ciò che il mondo gli dà, senza niente di più:
// - il decollo: aspetta la lampada verde della torre (la Sosna non parla, dossier 26), toglie il freno di stazionamento, manetta a fondo
//   senza postbruciatore, tiene la riga di mezzo coi pedali, ruota a 280 km/h fino a 10° (il pilota da manuale di prove_suolo.cpp) e tira
//   su il carrello appena staccato, prima dei 500 km/h del comando. Se la lampada non diventa verde (sortita annullata, P19) resta fermo;
// - il rientro: la guida d'atterraggio sulla Sosna (nodo 60), che il piano finito accende da sé o che il pilota chiede col suo tasto, e
//   la korobochka che la guida disegna: i punti della guida a 600 m sulla pista, a 450 km/h; dalla terza virata carrello e flap; nel finale
//   il sentiero da 2°40′ con l'aerofreno, la velocità di finale della massa di adesso (dossier 25 §E3), la richiamata dai 9 m; a terra
//   manetta a zero, freni, paracadute sotto i 320 km/h, fino a fermarsi. La Sosna non ha il PRMG: il pilota di prova legge la guida come
//   la legge il cerchio di direzione dell'HUD, cioè dall'inerziale, e di notte ha le luci della pista, che si accendono per chi rientra.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "guida_atterraggio.hpp"
#include "scena.hpp"
#include "volo_prova.hpp"

namespace prizrak {

class PilotaPista {
public:
    // Al primo passo: parte fermo sulla pista? Se no, la classe non fa più niente
    void guarda(const VoloProva& v) {
        if (visto_) return;
        visto_ = true;
        da_terra_ = v.a_terra();
    }
    bool da_terra() const { return da_terra_; }
    bool in_rientro() const { return rientro_; }
    bool decollato() const { return fase_ == Decollo::fatto; }
    void rientra() {
        if (da_terra_) rientro_ = true;
    }
    // Per le prove dell'atterraggio da sole: un volo messo in aria vicino alla Sosna, che deve solo rientrare
    void solo_rientro() { visto_ = da_terra_ = rientro_ = true, fase_ = Decollo::fatto; }

    // Il decollo: vero finché il passo è suo, e `c` è già pieno
    bool decollo(const VoloProva& v, ComandiBanco& c) {
        if (!da_terra_ || fase_ == Decollo::fatto) return false;
        const auto& s = v.aereo().stato();
        const PistaGuida p = v.pista_sosna();
        GuidaAtterraggio g;
        g.scegli(p, s.x, s.y);
        const LetturaGuida l = g.leggi(s.x, s.y, s.z);
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        c.volo.cloche_analogica = c.volo.manetta_analogica = true;
        c.volo.cloche_x = std::clamp(-v.aereo().rollio() * 0.03, -0.5, 0.5);
        switch (fase_) {
            case Decollo::attesa:
                c.volo.manetta = 0.0;
                if (v.torre_verde()) {
                    fase_ = Decollo::corsa;
                    if (v.freno_stazionamento()) c.freno_fermo = true;
                }
                return true;
            case Decollo::corsa:
                c.volo.manetta = 1.0;
                c.volo.pedaliera = std::clamp(-l.lato * 0.02 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.1, -1.0, 1.0);
                c.volo.cloche_y = kmh >= 280.0 ? std::clamp((10.0 - v.aereo().beccheggio()) * 0.15, -0.3, 1.0) : 0.0;
                if (!v.a_terra() && s.z - p.z > 15.0) {
                    fase_ = Decollo::salita;
                    if (v.carrello_leva_giu()) c.carrello = true;
                }
                return true;
            case Decollo::salita: {
                // dritti sulla pista, 10° di muso, finché si è a 150 m dal suolo: poi il pilota della missione
                c.volo.manetta = 1.0;
                const double e = std::remainder(p.prua - v.aereo().prua(), 360.0);
                c.volo.cloche_x = std::clamp((std::clamp(e * 2.0, -20.0, 20.0) - v.aereo().rollio()) / 40.0, -1.0, 1.0);
                c.volo.cloche_y = std::clamp((10.0 - v.aereo().beccheggio()) * 0.1, -1.0, 1.0);
                if (s.z - v.terreno().quota(s.x, s.y) > 150.0) fase_ = Decollo::fatto;
                return true;
            }
            case Decollo::fatto: break;
        }
        return false;
    }

    // Dopo il decollo, prima della rotta: il punto concordato per entrare in rotta ([partenza] del foglio, dove comincia chi parte in aria). È il
    // primo corridoio del piano della sortita (base, punto concordato, primo punto della rotta), che la difesa del Patto conosce: vero, e il
    // punto in (x, y), finché non si è passati a 3 km
    bool verso_concordato(const VoloProva& v, double& x, double& y) {
        if (!da_terra_ || fase_ != Decollo::fatto || concordato_) return false;
        const auto& cr = v.corridoi();
        if (cr.empty() || cr.front().size() < 3) {
            concordato_ = true;
            return false;
        }
        const auto& s = v.aereo().stato();
        if (std::hypot(cr.front()[1][0] - s.x, cr.front()[1][1] - s.y) < 3000.0) {
            concordato_ = true;
            return false;
        }
        x = cr.front()[1][0], y = cr.front()[1][1];
        return true;
    }

    // In rotta, fra il decollo e il rientro: la manetta per i 850 km/h del piano (CROCIERA_M_S di scena_missione.cpp), se il pilota della
    // missione non l'ha già messa lui
    void crociera(const VoloProva& v, ComandiBanco& c) const {
        if (!da_terra_ || c.volo.manetta_analogica) return;
        c.volo.manetta_analogica = true;
        c.volo.manetta = std::clamp(0.75 + 0.02 * (850.0 - v.aereo().velocita() * 3.6), 0.3, 1.0);
    }

    // Il rientro: vero dal momento in cui è chiesto (rientra()), fino a fermarsi
    bool rientro(const VoloProva& v, ComandiBanco& c) {
        if (!rientro_) return false;
        constexpr double GR = std::numbers::pi / 180.0;
        const auto& s = v.aereo().stato();
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        c.volo.cloche_analogica = c.volo.manetta_analogica = true;
        // la guida sulla Sosna: se il piano finito non l'ha accesa (i tratti vanno dritti all'ultimo punto), il tasto della guida, una volta
        const GuidaAtterraggio& g = v.guida();
        const bool guida = g.accesa() && g.pista().nostra;
        if (!guida && !chiesta_ && !g.accesa()) c.guida_atterraggio = chiesta_ = true;
        const PistaGuida p = guida ? g.pista() : v.pista_sosna();
        const LetturaGuida l = g.accesa() ? g.leggi(s.x, s.y, s.z) : LetturaGuida{};
        const double h = s.z - p.z;
        const auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
        const double scende = -vel[2];
        const double vf = velocita_atterraggio(v.aereo().massa(), v.aereo().dati().superficie)[0];
        // a terra: manetta a zero, la riga di mezzo coi pedali, l'aerofreno, i freni dopo tre secondi, il paracadute sotto i 320 km/h
        if (toccato_ || (guida && g.fase() == GuidaAtterraggio::Fase::finale && v.a_terra())) {
            toccato_ = true;
            c.volo.manetta = 0.0;
            c.volo.cloche_y = kmh < 200.0 ? -0.3 : 0.0;
            c.volo.cloche_x = std::clamp(-v.aereo().rollio() * 0.03, -0.5, 0.5);
            c.volo.pedaliera = std::clamp(-l.lato * 0.02 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.1, -1.0, 1.0);
            c.aerofreno = true;
            c.freni = ++a_terra_ > 180;
            if (!paracadute_ && kmh < 320.0) c.paracadute = paracadute_ = true;
            return true;
        }
        // Il finale si comincia solo stabilizzati: carrello e flap giù, al più la velocità di finale più 80, entro 1,5 km dalla riga di mezzo, sul
        // sentiero (da −1° a +1,5°) e ad almeno 3 km dalla soglia. Se la guida dà il finale a chi non è pronto (il piano finisce davanti alla
        // pista, bassi e veloci), si avvicina sul sentiero rallentando; se a 6 km non è pronto, passa sopra la pista e oltre, dove la guida
        // ricomincia la korobochka dalla prima virata
        const bool finale = guida && g.fase() == GuidaAtterraggio::Fase::finale;
        if (!finale) impegnato_ = riattacca_ = false;
        if (finale && !impegnato_ && !riattacca_) {
            const bool pronto = v.carrello_leva_giu() && flap_ >= 3 && kmh < vf + 80.0 && std::abs(l.lato) < 1500.0 && l.sentiero > -1.0 && l.sentiero < 1.5 && l.lungo > 3000.0;
            if (pronto) impegnato_ = true;
            else if (l.lungo < 6000.0) riattacca_ = true;
        }
        if (!impegnato_) {
            // la korobochka: verso il punto della guida (o la pista, finché la guida non c'è), a 600 m sulla pista e mai sotto i 150 m dal suolo
            // dei prossimi 3 km; 450 km/h, poi dalla terza virata la velocità di finale più 60 col carrello giù
            const double ux = std::sin(p.prua * GR), uy = std::cos(p.prua * GR);
            double tx = p.x, ty = p.y, z_voluta = p.z + 600.0;
            if (guida && !finale) {
                const auto q = g.punto_mondo(g.fase());
                tx = q[0], ty = q[1];
            } else if (finale && riattacca_) {
                tx = p.x + ux * (p.lunghezza / 2.0 + 4000.0), ty = p.y + uy * (p.lunghezza / 2.0 + 4000.0);   // oltre la pista
            } else if (finale) {
                tx = s.x + ux * 3000.0 - uy * std::clamp(l.lato, -3000.0, 3000.0), ty = s.y + uy * 3000.0 + ux * std::clamp(l.lato, -3000.0, 3000.0);   // verso la riga di mezzo
                z_voluta = std::min(z_voluta, p.z + GuidaAtterraggio::SOGLIA_M + std::max(l.lungo, 0.0) * std::tan(GuidaAtterraggio::SENTIERO * GR));
            }
            const bool lento = (guida && g.fase() == GuidaAtterraggio::Fase::virata4) || finale;
            const double voluta = std::atan2(tx - s.x, ty - s.y) / GR;
            const double errore = std::remainder(voluta - v.aereo().prua(), 360.0);
            c.volo.cloche_x = cloche_rollio(v, std::clamp(errore * 1.5, -40.0, 40.0));
            const double vh = std::max(std::hypot(vel[0], vel[1]), 1.0);
            double suolo = 0.0;
            for (double d = 0.0; d <= 3000.0; d += 250.0) suolo = std::max(suolo, v.terreno().quota(s.x + vel[0] / vh * d, s.y + vel[1] / vh * d));
            z_voluta = std::max(z_voluta, suolo + 150.0);
            const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * GR) + 0.006 * (z_voluta - s.z) - 0.06 * v.aereo().velocita_verticale(), -0.5, 3.0);
            c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
            const double v_voluta = lento ? vf + 60.0 : 450.0;
            c.volo.manetta = std::clamp(0.55 + 0.01 * (v_voluta - kmh), 0.0, 1.0);
            c.aerofreno = kmh > v_voluta + 20.0;
            if (lento) configura(v, c, kmh);
            return true;
        }
        // il finale: la riga di mezzo con una prua d'intercetta (30° al più) e il sentiero con la velocità verticale, come il pilota da manuale
        // di prove_suolo.cpp; la richiamata sull'assetto dai 9 m
        configura(v, c, kmh);
        // la rotta sul suolo, non la prua: col vento di traverso la prua giusta lascia l'aereo di lato (0.88.1, «Lauda»: 85 m fuori dalla riga
        // di mezzo per tutto il finale, e il contatto sull'erba)
        // La rotta sul suolo dallo spostamento di un passo (la velocità dell'aereo è rispetto all'aria)
        const double voluta_rotta = p.prua - std::clamp(l.lato * 0.08, -30.0, 30.0);
        const double dx = s.x - x_prima_, dy = s.y - y_prima_;
        const double rotta_suolo = x_prima_ > -1e17 && std::hypot(dx, dy) > 0.3 ? std::atan2(dx, dy) / GR : v.aereo().prua();
        x_prima_ = s.x, y_prima_ = s.y;
        const double errore = std::remainder(voluta_rotta - rotta_suolo, 360.0);
        const double sbandamento = h < RICHIAMATA_M ? 0.0 : std::clamp(errore * 1.5, -30.0, 30.0);
        c.volo.cloche_x = std::clamp(cloche_rollio(v, sbandamento), -0.5, 0.5);
        double voluta = std::sin(GuidaAtterraggio::SENTIERO * GR) * v.aereo().velocita();   // m/s di discesa del sentiero
        // lo scarto dal sentiero conta da lontano: a meno di un chilometro dalla soglia l'angolo cresce senza misura (0.88.1, visto in «Poligono
        // in casa»: un soffio a 200 m dalla soglia, e l'angolo faceva picchiare)
        if (h > 20.0 && l.lungo > 1000.0) voluta += std::clamp(l.sentiero * 8.0, -3.0, 3.0);
        c.volo.cloche_y = std::clamp((scende - voluta) * 0.12 + (v.aereo().nz() < 1.0 ? 0.05 : 0.0), -0.4, 0.4);
        if (h < RICHIAMATA_M) {
            if (assetto_sentiero_ < -90.0) assetto_sentiero_ = v.aereo().beccheggio();
            const double voluto = assetto_sentiero_ + std::min((RICHIAMATA_M - h) * RICHIAMATA_GRADI_M, RICHIAMATA_MAX);
            c.volo.cloche_y = std::clamp((voluto - v.aereo().beccheggio()) * RICHIAMATA_K - (v.aereo().beccheggio() - beccheggio_prima_) * 60.0 * RICHIAMATA_D, -0.4, 0.6);
        }
        beccheggio_prima_ = v.aereo().beccheggio();
        c.aerofreno = h > 2.0;
        c.volo.manetta = h < RICHIAMATA_M ? 0.0 : std::clamp(0.35 + (vf - kmh) * 0.03, 0.0, 1.0);
        return true;
    }

private:
    // La cloche di lato per un'inclinazione voluta, con lo smorzamento della velocità di rollio: senza, sotto i 500 km/h il rollio dondola di
    // ±20° (e la difesa lo legge come il dondolio delle ali, il segnale della serie 1)
    double cloche_rollio(const VoloProva& v, double voluto) {
        const double r = v.aereo().rollio(), p = rollio_prima_ < -900.0 ? 0.0 : std::remainder(r - rollio_prima_, 360.0) * 60.0;
        rollio_prima_ = r;
        return std::clamp((voluto - r) / 40.0 - p * 0.02, -1.0, 1.0);
    }

    // carrello giù e flap a fondo (tre tacche, una per passo), quando la velocità lo permette: 500 km/h il carrello, 500 i 30° dei flap
    void configura(const VoloProva& v, ComandiBanco& c, double kmh) {
        if (kmh > 480.0) return;
        if (!v.carrello_leva_giu()) c.carrello = true;
        else if (flap_ < 3) c.flap_giu = true, ++flap_;
    }

public:
    // la richiamata: da quanti metri (del baricentro sulla pista), quanti gradi di muso per metro e al più, con che guadagni
    static constexpr double RICHIAMATA_M = 10.0, RICHIAMATA_GRADI_M = 1.0, RICHIAMATA_MAX = 6.0, RICHIAMATA_K = 0.12, RICHIAMATA_D = 0.03;

private:
    enum class Decollo { attesa, corsa, salita, fatto };
    bool visto_ = false, da_terra_ = false, rientro_ = false, chiesta_ = false, toccato_ = false, paracadute_ = false, impegnato_ = false, riattacca_ = false, concordato_ = false;
    Decollo fase_ = Decollo::attesa;
    int flap_ = 0, a_terra_ = 0;
    double assetto_sentiero_ = -99.0, beccheggio_prima_ = 0.0, rollio_prima_ = -999.0, x_prima_ = -1e18, y_prima_ = -1e18;
};

}  // namespace prizrak
