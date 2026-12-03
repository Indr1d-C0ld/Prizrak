// Il rifornimento in volo, secondo nodo (0.91, regola rifornimento_091; progetto docs/11 §4.5, §6.5–§6.8, §7): l'appuntamento con la
// cisterna come ordine in volo, la radio del rifornimento, il parabrezza velato dal cherosene.
// - L'appuntamento (§6.8): gli ordini li prepara la scena dal foglio e dagli eventi della cisterna (genere 5); i loro tempi li fissa qui il volo,
//   dal calendario, come per l'aereo smarrito del nodo 89: «cisterna in zona» poco prima dell'incontro, lo spostamento e la quota prima dell'ora
//   del foglio, l'annullamento quando il comando sa del guasto (il decollo mancato o il guasto in trasferta, più il tempo di passarlo).
// - La radio (§6.8): di serie silenzio. Se il pilota parla (tasto 5, leva SILENZIO abbassata, sul canale della cisterna, il 20 del comando) il
//   gioco sceglie la frase secondo il momento: «Иду на контакт» avvicinandosi, «Контакт!» all'aggancio, «Иду на расцеп!» per staccarsi, il
//   ringraziamento a travaso finito. È un'emissione: i posti d'ascolto NATO la prendono entro 150 km dal confine (la regola del lampo dell'IFF,
//   nodo 80) e resta una prova di grado 4, «radio o emissione»: il punto di sospetto della chiamata in chiaro.
// - Il cherosene sul parabrezza (§4.5, §6.5): la vista davanti velata per qualche minuto. Solo disegno.
// Niente di qui tocca il volo: ordini, frasi e prove stanno fuori dall'impronta, come quelli del nodo 88. A regola spenta non si fa niente.

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
}

void VoloProva::appuntamento_passo(double t) {
    if (app_fissati_ || !ordini_attivi() || !eventi_.cisterna.c_e || !cisterna_091() || !calendario_) return;
    app_fissati_ = true;
    const auto& q = calendario_->cisterna();
    const DatiEventi& d = dati_eventi_;
    const EventiCisterna& c = eventi_.cisterna;
    const double ora_s = ora_del_giorno() * 3600.0;
    const auto in_missione = [&](double giorno_s) { return giorno_s - ora_s + t; };
    const std::string nominativo = calendario_->dati_rifornimento().nominativo;
    // l'ora del foglio: quella del calendario, meno lo spostamento
    const double incontro = q.incontro, foglio = q.incontro - c.sposta_s;
    for (OrdineVolo& o : ordini_) {
        if (!o.appuntamento) continue;
        o.nominativo_cisterna = nominativo;
        using A = OrdineVolo::Appuntamento;
        double quando = 0.0;
        switch (o.cosa) {
            case A::conferma: quando = incontro - d.cis_conferma_prima_s; break;
            case A::sposta: quando = foglio - d.cis_sposta_prima_s; break;
            case A::quota: quando = foglio - d.cis_sposta_prima_s + 20.0; break;
            case A::annulla:
                if (!o.autentico) quando = incontro - 120.0;   // l'annullamento falso: poco prima dell'incontro (PROPOSTA DI GIOCO)
                else if (c.guasto == GuastoCisterna::non_parte) quando = q.decollo + c.passa_s;
                else if (c.guasto == GuastoCisterna::rientra && q.guasto >= 0.0) quando = q.guasto + c.passa_s;
                else quando = incontro + d.cis_tubo_dopo_s;   // il tubo che non si svolge, o nessun livello libero dalle nubi
                break;
        }
        // mai prima di mezzo minuto da adesso: chi è ancora a terra lo sente appena in volo (la Sosna a terra non parla)
        o.t_s = std::max(in_missione(quando), t + 30.0);
    }
    std::stable_sort(ordini_.begin(), ordini_.end(), [](const OrdineVolo& a, const OrdineVolo& b) { return a.t_s < b.t_s; });
}

bool VoloProva::radio_rifornimento(double t) {
    if (!cisterna_091() || !cestello_attivo() || !radio_accesa() || radio_preimpostato() != dati_eventi_.preimpostato - 1) return false;
    Cestello::PosaCisterna c;
    if (!posa_cisterna(c)) return false;
    const auto& s = aereo_.stato();
    if (std::hypot(s.x - c.pos[0], s.y - c.pos[1], s.z - c.pos[2]) > 2000.0) return false;   // lontano dalla cisterna il tasto fa quel che ha sempre fatto
    // la frase del momento (docs/11 §6.8): documentate «Контакт!», «Иду на расцеп!» e il ringraziamento [M]; «Иду на контакт» probabile [B]
    const Cestello& ce = cestello_;
    const char* frase = nullptr;
    const char* corta = nullptr;
    if (ce.agganciato()) {
        if (t_aggancio_ >= 0.0 && t - t_aggancio_ < 15.0) frase = "КОНТАКТ!", corta = "KONTAKT!";
        else frase = "ИДУ НА РАСЦЕП!", corta = "IDU NA RASCEP!";
    } else if (ce.chiuso() && ce.kg_dati() > 0.0) {
        frase = "СПАСИБО, РАСЦЕП ВЫПОЛНИЛ", corta = "SPASIBO";
    } else if (t_distacco_ >= 0.0 && t - t_distacco_ < 15.0) {
        frase = "ИДУ НА РАСЦЕП!", corta = "IDU NA RASCEP!";
    } else if (ce.stato() == Cestello::Stato::pronto) {
        frase = "ИДУ НА КОНТАКТ", corta = "IDU NA KONTAKT";
    }
    if (!frase) return false;
    ++frasi_rif_;
    frasi_dette_.push_back(frase);
    annota(std::string("RADIO: ") + dati_eventi_.pilota + ", «" + frase + "»", {"ALLA CISTERNA:", corta});
    // un'emissione in chiaro: chi ascolta dall'altra parte, sotto i 150 km dal confine, la prende (STIMA, la regola del lampo dell'IFF)
    if (calendario_) {
        constexpr double ASCOLTO_M = 150000.0;
        // la distanza vera dalla linea del confine, tratto bavarese compreso: dalla zona del rifornimento il confine più vicino è quello di Hof
        // (il Döbraberg, dossier 34 §7.3), a circa 65 km
        const bool sentito = !calendario_->a_est(s.x, s.y) || calendario_->dal_confine(s.x, s.y) <= ASCOLTO_M;
        if (sentito)
            prove_.aggiungi(4, ParteProva::nato, t, "radio:rifornimento:" + std::to_string(frasi_rif_),
                            std::string("una voce in russo sul canale di guida del Patto, da una zona d'esercitazione oltre il confine: «") + frase + "»");
    }
    return true;
}

void VoloProva::cisterna_dice(const std::string& testo, const std::vector<std::string>& breve) {
    // in modo normale (foglio con radio = true, mai in guerra) la cisterna parla sul canale del comando, il 20: si sente a radio accesa su quel
    // canale. Frasi composte nello stile delle radio procedurali (dossier 23), dichiarate composte (docs/11 §6.8)
    if (!cisterna_091() || !cis_radio_ || !radio_accesa() || radio_preimpostato() != dati_eventi_.preimpostato - 1 || !calendario_) return;
    const std::string frase = calendario_->dati_rifornimento().nominativo + ": " + testo;
    annota(frase, breve);
    const double t_s = ora_del_giorno() * 3600.0;
    SentitaRadio q;
    q.numero = 0xC000000000000000ull + static_cast<std::uint64_t>(++cis_parlato_);
    q.testo = frase, q.t0 = t_s, q.t1 = t_s + 3.0, q.canale = dati_eventi_.preimpostato - 1;
    Cestello::PosaCisterna c;
    if (posa_cisterna(c)) q.x = c.pos[0], q.y = c.pos[1], q.z = c.pos[2];
    sentite_.push_back(std::move(q));
    if (sentite_.size() > 40) sentite_.pop_front();
}

double VoloProva::luci_vicino_cisterna() const {
    if (!cisterna_091()) return 0.0;
    Cestello::PosaCisterna c;
    if (!posa_cisterna(c)) return 0.0;
    const auto& s = aereo_.stato();
    if (std::hypot(s.x - c.pos[0], s.y - c.pos[1], s.z - c.pos[2]) > 200.0) return 0.0;
    return cis_luci_ == 0 ? 2000.0 : cis_luci_ == 1 ? 200.0 : 50.0;
}

void VoloProva::cherosene_sul_vetro(Tela& t, const Rettangolo& mondo) const {
    if (mondo.w <= 0) return;
    if (parabrezza_incrinato_) {
        // le crepe del parabrezza colpito dal cestello, in basso a sinistra (dov'è la sonda): poche linee chiare a raggiera (solo disegno, STIMA)
        const auto chiaro = static_cast<std::uint8_t>(blocco::CEMENTO + (notte_ ? 3 : 12));
        const int cx = mondo.x + mondo.w / 5, cy = mondo.y + mondo.h * 4 / 5;
        static constexpr int RAGGI[7][2] = {{60, -40}, {90, 5}, {35, -75}, {-30, -55}, {70, 35}, {-50, 10}, {15, 45}};
        for (const auto& r : RAGGI) {
            const int x1 = std::clamp(cx + r[0], mondo.x, mondo.x + mondo.w - 1), y1 = std::clamp(cy + r[1], mondo.y, mondo.y + mondo.h - 1);
            t.linea(cx, cy, x1, y1, chiaro);
            t.linea(x1, y1, std::clamp(x1 + r[1] / 3, mondo.x, mondo.x + mondo.w - 1), std::clamp(y1 + r[0] / 4, mondo.y, mondo.y + mondo.h - 1), chiaro);
        }
    }
    if (cherosene_vetro_s_ <= 0.0) return;
    // un velo d'olio, giallastro, che si dirada negli ultimi secondi: di bayer, come il vetro appannato (STIMA, solo disegno)
    const double forza = std::clamp(cherosene_vetro_s_ / 30.0, 0.0, 1.0) * 0.7;
    const auto colore = static_cast<std::uint8_t>(blocco::CEMENTO + (notte_ ? 1 : 9));
    const int soglia = static_cast<int>(forza * 16.0);
    for (int y = mondo.y; y < mondo.y + mondo.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = mondo.x; x < mondo.x + mondo.w; ++x)
            if (BAYER4[y & 3][(x + y / 7) & 3] < soglia) riga[x] = colore;
    }
}

}  // namespace prizrak
