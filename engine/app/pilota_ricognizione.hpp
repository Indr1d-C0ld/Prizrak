#pragma once
// Il pilota di prova delle missioni di ricognizione (nodo 109, 1.5.0, regola ricognizione_109), per le istantanee, le prove e il nastro della
// missione, non per il gioco. Vola la rotta come il pilota di prova (pilota_prova.hpp), che senza KAB non attacca; in più:
//  - al primo secondo apre la pagina RIC del «Rakurs» (STAT, PAG) e sceglie IR a righe ed ELINT, con AUTO: il contenitore riprende sopra i punti
//    «B» del piano e apre e chiude da sé le finestrelle (nodo 106);
//  - tiene la quota bassa nelle valli (`bassa_m` sul terreno più alto dei prossimi 3 km) e sale a `sopra_m` entro `salita_m` dal punto B, perché
//    l'IR a righe sotto i 200 m non riprende;
//  - a 4 km da B mette fuori la torretta sul punto dello schizzo, a 3 km dichiara «è lui» sulla pagina FASC (preparata dopo la RIC: tre criteri
//    spuntati), e la ritira mezzo secondo dopo (decisione C8: in ricognizione l'identificazione la dichiara il pilota);
//  - non tocca la radio: nessuna emissione sua.
// Senza il Rakurs nel carico i tasti della pagina RIC non fanno niente, e vola come il pilota di prova a quella quota.

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>

#include "pilota_prova.hpp"

namespace prizrak {

class PilotaRicognizione {
public:
    PilotaRicognizione(double bassa_m = 90.0, double sopra_m = 215.0, double salita_m = 1200.0, double manetta = -1.0, double manetta_sopra = -1.0, bool dichiara = true)
        : pilota_("", bassa_m), bassa_(bassa_m), sopra_(sopra_m), salita_(salita_m), manetta_(manetta), manetta_sopra_(manetta_sopra), dichiara_(dichiara) {}

    ComandiBanco comandi(VoloProva& v, const Missione& m) {
        ++passi_;
        const auto& s = v.aereo().stato();
        double db = 1e18;
        for (const auto& q : v.rotta())
            if (q.nome == "B" && std::hypot(q.x - s.x, q.y - s.y) < db) db = std::hypot(q.x - s.x, q.y - s.y), bx_ = std::array<double, 2>{q.x, q.y};
        // sopra B solo all'andata: passato B di 300 m, di nuovo giù nelle valli, a manetta piena, per uscire presto dalla vista dei radar
        if (db < 300.0) passato_ = true;
        const bool su = db < salita_ && !(passato_ && db > 300.0);
        pilota_.quota(su ? sopra_ : bassa_);
        ComandiBanco c = pilota_.comandi(v, m);
        // fino a B, dritti su B anche quando il piano lo dà già passato (il raggio del punto): l'IR a righe vuole il bersaglio sotto. La stessa
        // legge di virata del pilota di prova
        if (!passato_ && db < 6000.0 && bx_.has_value()) {
            constexpr double G = std::numbers::pi / 180.0;
            const double voluta = std::atan2((*bx_)[0] - s.x, (*bx_)[1] - s.y) / G;
            const double errore = std::remainder(voluta - v.aereo().prua(), 360.0);
            c.volo.cloche_x = std::clamp((std::clamp(errore * 2.0, -50.0, 50.0) - v.aereo().rollio()) / 40.0, -1.0, 1.0);
        }
        // la manetta: data solo sul tratto dritto del bersaglio (il prossimo punto è B o quello dopo), da `salita` prima a 3 km dopo; fuori, quella di
        // crociera del pilota di prova, che con le sue virate non regge velocità più alte
        const int kp = v.prossimo_punto();
        const auto& r = v.rotta();
        const bool dritto = kp >= 0 && kp < static_cast<int>(r.size()) && (r[static_cast<std::size_t>(kp)].nome == "B" || (kp > 0 && r[static_cast<std::size_t>(kp - 1)].nome == "B")) &&
                            (db < 2.0 * salita_ || passato_) && !(passato_ && db > 3000.0);
        if (manetta_sopra_ >= 0.0 && dritto) {
            c.volo.manetta_analogica = true;
            c.volo.manetta = manetta_sopra_;
        } else if (manetta_ >= 0.0) {
            c.volo.manetta_analogica = true;
            c.volo.manetta = manetta_;
        }
        // la dichiarazione (decisione C8: in ricognizione l'identificazione la dichiara il pilota). A 4 km da B la torretta fuori sul punto dello
        // schizzo (B), a 3 km, se guarda, «è lui» sulla pagina FASC già pronta; subito dopo la torretta dentro: fuori alza la firma da sotto
        if (dichiara_ && !passato_) {
            if (!fuori_ && db < 4000.0 && !v.torretta_fuori()) c.torretta = fuori_ = true;
            if (v.torretta_fuori() && bx_ && !detto_) c.punta = std::array<double, 3>{(*bx_)[0], (*bx_)[1], v.terreno().quota((*bx_)[0], (*bx_)[1])};
            if (fuori_ && !detto_ && v.torretta_fuori() && db < 3000.0) c.azione = tasto_mfd_s(8), detto_ = true, dentro_ = static_cast<int>(passi_) + 30;
        }
        if (dentro_ >= 0 && static_cast<int>(passi_) == dentro_ && v.torretta_fuori()) c.torretta = true;
        // la pagina FASC dopo la RIC: CART di nuovo, quattro volte la sottopagina fino ai CRITERI, i tre criteri spuntati, la riga su «è lui»
        if (dichiara_) {
            static constexpr int FASC[] = {0, 5, 5, 5, 5, 8, 7, 8, 7, 8, 7};
            const long long f = static_cast<long long>(passi_) - 120;
            if (f >= 0 && f % 10 == 0 && f / 10 < 11) c.azione = tasto_mfd_s(FASC[f / 10]);
        }
        // la pagina RIC al primo secondo: STAT, PAG, IR, ELINT, AUTO, poi TV (come --ric della riga di comando)
        static constexpr int TASTI[] = {3, 4, 6, 7};
        const long long k = static_cast<long long>(passi_) - 60;
        if (k == 0) c.pagina_stato = true;
        else if (k == 1) c.mfd_tasto = 9;
        else if (k >= 2 && k < 6) c.mfd_tasto = TASTI[k - 2];
        return c;
    }

    // un tasto dell'MFD sinistro premuto col mouse: 0–4 in alto, 5–9 in basso. Dalla 1.6.0 (nodo 110) il pilota dice quale tasto, non dov'è sullo schermo
    static AzioneInterfaccia tasto_mfd_s(int k) {
        AzioneInterfaccia a;
        a.tipo = AzioneInterfaccia::Tipo::tasto, a.parte = 0, a.n = k;
        return a;
    }

private:
    PilotaProva pilota_;
    double bassa_, sopra_, salita_, manetta_, manetta_sopra_;
    bool passato_ = false, dichiara_ = true, fuori_ = false, detto_ = false;
    int dentro_ = -1;
    std::optional<std::array<double, 2>> bx_;
    std::uint64_t passi_ = 0;
};

}  // namespace prizrak
