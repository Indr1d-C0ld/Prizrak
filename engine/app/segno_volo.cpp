#include "segno_volo.hpp"

#include <algorithm>
#include <set>
#include <type_traits>

namespace prizrak {

bool noto_in_volo(const std::string& campo) {
    // l'ordine e il piano, gli strumenti, l'orologio, quello che si è acceso, aperto e lasciato. Il resto lo sanno loro, o lo dirà il giudizio
    static const std::set<std::string> NOTI = {
        "genere", "missione", "gradino", "avversario", "regole_std", "ripreso", "macchina", "es_n", "imbarcate",
        "durata_s", "km", "g_max", "g_min", "quota_max_m", "agl_media_m", "agl_min_m", "sotto300_s", "sotto150_s", "ias_max_ms", "mach_max", "alto_s", "basso_fila_s", "oltre_s",
        "emesso_oltre_s", "baie_s", "laser_s", "notte_s", "buio_s", "cella_s", "segue_suolo_s", "uno_spento_s", "spenti_s", "eclissi_s", "regime", "nebbia",
        "contatto_ms", "contatto_m", "fermo", "pancia", "gomme", "carburante_kg", "torre",
        "punti_tutti", "scarto_rotta_s", "scarto_punto_s", "scarto_b_s", "fix",
        "lasciate", "lanci_aria", "colpi", "raffiche", "bengala", "chaff", "pellicola",
        "tentativi", "prese", "kg_presi", "frasi_rif", "ordini_eseguiti", "risposta_s", "lampada"};
    return NOTI.contains(campo);
}

FattiSortita solo_noti(FattiSortita f) {
    per_ogni_campo(f, [](const char* nome, auto& campo) {
        if (!noto_in_volo(nome)) campo.reset();
    });
    return f;
}

namespace {

bool nota(const Condizione& c) {
    const auto& campi = campi_obiettivi();
    const auto n = [&](int i) { return i < 0 || noto_in_volo(campi[static_cast<std::size_t>(i)].nome); };
    return std::all_of(c.uno_di.begin(), c.uno_di.end(), [&](const Confronto& q) { return n(q.campo) && n(q.meno) && n(q.altro); });
}

std::optional<double> valore_di(const FattiSortita& f, int campo) {
    std::optional<double> v;
    int k = 0;
    per_ogni_campo(f, [&](const char*, const auto& x) {
        using T = typename std::decay_t<decltype(x)>::value_type;
        if constexpr (std::is_arithmetic_v<T>)
            if (k == campo && x) v = static_cast<double>(*x);
        ++k;
    });
    return v;
}

}  // namespace

std::vector<PossibileInVolo> possibili_in_volo(const Catalogo& c, const Valutazione& prima, const FattiSortita& fatti) {
    using Conta = Obiettivo::Conta;
    const FattiSortita f = solo_noti(fatti);
    std::vector<PossibileInVolo> o;
    for (std::size_t i = 0; i < c.obiettivi.size() && i < prima.stati.size(); ++i) {
        const Obiettivo& ob = c.obiettivi[i];
        const StatoObiettivo& s = prima.stati[i];
        const int grado = s.presi();
        if (ob.nascosto || grado >= static_cast<int>(ob.gradi.size())) continue;   // un nascosto è un singolo: preso, è preso del tutto
        const ObiettivoNelVolo n = nel_volo(ob, f, false, grado);
        // `condizioni`: quelle di ogni volo, forse «la guerra non si allarga» (che qui è ignota, e non c'è), quelle del catalogo, forse la soglia di un record
        bool perduto = false, note = true, vere = true;
        std::string manca;
        for (std::size_t k = 0; k < n.condizioni.size(); ++k) {
            const CondizioneNelVolo& q = n.condizioni[k];
            const bool di_ogni_volo = k < ob.base.size();
            const std::size_t j = k - ob.base.size();
            const bool si_sa = di_ogni_volo ? nota(ob.base[k]) : j < ob.condizioni.size() ? nota(ob.condizioni[j]) : noto_in_volo(campi_obiettivi()[static_cast<std::size_t>(ob.campo)].nome);
            if (!si_sa) {
                note &= di_ogni_volo;
                continue;
            }
            perduto |= q.stato == StatoCondizione::perduta;
            if (q.regge) continue;
            if (!di_ogni_volo) vere = false;
            if (manca.empty() && !di_ogni_volo) manca = q.testo;
        }
        if (perduto) continue;
        PossibileInVolo p;
        p.obiettivo = static_cast<int>(i), p.grado = grado, p.riuscita = ob.voli == Obiettivo::Voli::riuscite, p.manca = manca;
        // quanto porta questo volo
        const double soglia = ob.gradi[static_cast<std::size_t>(grado)], era = s.valore.value_or(0.0);
        double poi = era;
        bool si_conta = true;
        if (ob.conta == Conta::voli || ob.conta == Conta::fila) poi = era + 1.0;
        else if (ob.conta == Conta::somma) {
            const auto v = noto_in_volo(campi_obiettivi()[static_cast<std::size_t>(ob.campo)].nome) ? valore_di(f, ob.campo) : std::nullopt;
            si_conta = v.has_value(), poi = era + v.value_or(0.0) / ob.scala;
        } else if (ob.conta == Conta::record) poi = soglia;
        else si_conta = false;   // diversi, uguali, dopo: dipende da com'erano gli altri voli
        const bool basta = si_conta && (ob.conta == Conta::record || poi >= soglia - 1e-9);
        p.regge = note && vere && basta;
        p.vicino = ob.conta == Conta::record ? (vere ? 1.0 : 0.5) : std::clamp(poi / soglia, 0.0, 1.0) * (vere ? 1.0 : 0.75);
        o.push_back(std::move(p));
    }
    std::stable_sort(o.begin(), o.end(), [](const PossibileInVolo& a, const PossibileInVolo& b) { return a.vicino > b.vicino; });
    return o;
}

void SegnoInVolo::valuta(const std::vector<PossibileInVolo>& p) {
    const auto visto = [&](int i) { return std::find(visti_.begin(), visti_.end(), i) != visti_.end(); };
    // quello che non regge più si toglie dalla coda, e potrà tornarci
    std::erase_if(coda_, [&](const PossibileInVolo& q) {
        const bool via = std::none_of(p.begin(), p.end(), [&](const PossibileInVolo& x) { return x.obiettivo == q.obiettivo && x.regge; });
        if (via) std::erase(visti_, q.obiettivo);
        return via;
    });
    for (const PossibileInVolo& q : p) {
        if (!q.regge || visto(q.obiettivo)) continue;
        visti_.push_back(q.obiettivo);
        if (cominciato_) coda_.push_back(q);   // al via regge già tutto quello che chiede solo di non fare: non è una notizia
    }
    cominciato_ = true;
}

void SegnoInVolo::passo(bool allarme, double agl_m) {
    calma_ = allarme ? 0 : std::min(calma_ + 1, CALMA_PASSI);
    const bool tranquillo = calma_ >= CALMA_PASSI && agl_m >= SUOLO_M;
    if (resta_ > 0) {
        --resta_;
        if (allarme) resta_ = 0;       // il cartellino non copre mai un allarme
        if (resta_ == 0) calma_ = 0;   // e fra uno e l'altro altri dieci secondi: mai due di fila
        return;
    }
    if (!tranquillo || coda_.empty()) return;
    mostra_ = coda_.front(), resta_ = DURATA_PASSI;
    coda_.erase(coda_.begin());
}

}  // namespace prizrak
