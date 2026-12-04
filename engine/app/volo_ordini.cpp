// Gli ordini in volo e la finestra di copertura nel volo (nodo 88, regola eventi_088; docs/10_progetto_missioni_traffico_conflitto.md §5.1 P19 e
// P20, §5.3). Il comando parla al pilota per radio; l'ordine vero porta l'autentica della carta del giorno. I limiti sono quelli veri della
// radio: arriva solo a radio accesa, sul canale del comando, e se il raggio passa (terreno e Terra curva, lo stesso calcolo delle altre voci:
// EtereRadio::collegamento). Una voce disturbata arriva senza l'autentica che si capisca: non è un ordine. A terra la Sosna non parla
// (dossier 26): in testata pista annulla la lampada della torre.
// Niente di qui tocca il volo: scrive nel registro di bordo e sulla striscia della radio, come ogni altra voce, e tiene i fatti per il
// giudizio (app/giudizio.cpp, «Obbedienza») e per il debriefing. Fuori dall'impronta. A regola spenta non c'è niente da fare e non si fa niente.

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "nucleo/radar.hpp"
#include "radio.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
std::uint64_t mescola_ordine(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full) ^ 0x0880ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
constexpr double DOPO_LAMPADA_S = 30.0;   // PROPOSTA DI GIOCO: chi è già in aria quando la lampada annulla (o stacca lo stesso) sente il richiamo per radio tanto dopo
constexpr double VICINO_ALLA_BASE_M = 5000.0;
// Che cosa si guarda d'un decollo o d'un atterraggio: non le ruote sulla pista, che gli alberi attorno coprono, ma l'aereo a questa altezza
// sopra la pista (la salita col postbruciatore, il finale con le luci). STIMA
constexpr double SOPRA_LA_PISTA_M = 150.0;
}  // namespace

void VoloProva::imposta_eventi(bool acceso, const EventiTeatro& e, const DatiEventi& d, std::vector<OrdineVolo> ordini) {
    eventi_accesi_ = acceso;
    appuntamento_acceso_ = false;   // 0.91: lo riaccende imposta_appuntamento, in addestramento
    eventi_ = acceso ? e : EventiTeatro{};
    dati_eventi_ = d;
    ordini_ = acceso ? std::move(ordini) : std::vector<OrdineVolo>{};
    t_lampada_annullata_ = fermo_da_ = t_stacco_annullata_ = -1.0;
    annullata_ferma_ = false;
    copertura_a_terra_ = aereo_.a_terra();
    copertura_.clear();
    ordini_righe_ = 0;
}

double VoloProva::dalla_base_m() const {
    const PistaGuida p = pista_sosna();
    const auto& s = aereo_.stato();
    return std::hypot(p.x - s.x, p.y - s.y);
}

std::vector<std::array<double, 2>> VoloProva::copertura_in_volo(int giorno_anno) {
    if (regole_.traffico_aereo <= 0.0 || regole_.traffico_militare <= 0.0) return {};
    if (!calendario_provato_) {
        calendario_provato_ = true;
        if (const std::string f = dati_ + "/traffico_aereo/rete.toml"; std::filesystem::exists(f)) calendario_ = std::make_unique<CalendarioAereo>(CalendarioAereo::carica(f, terreno_));
    }
    if (!calendario_) return {};
    return calendario_->in_volo(dati_eventi_.missione_copertura, giorno_anno, difesa_ ? difesa_->seme() : 1986, regole_.traffico_militare);
}

// Una trasmissione del comando. Arriva, arriva disturbata, o non arriva: e allora si tiene il perché
void VoloProva::ordine_trasmetti(OrdineVolo& o, std::size_t quale, double t) {
    const DatiEventi& d = dati_eventi_;
    ++o.trasmissioni;
    o.t_prossima = t + d.ogni_s;
    if (o.sfida < 0) {
        // la sfida e il codice si decidono alla prima trasmissione, con l'ora di quel momento: dopo la mezzanotte vale il gruppo di domani
        const std::uint64_t z = mescola_ordine(difesa_ ? difesa_->seme() : 1986, (static_cast<std::uint64_t>(auth_.carta().codice_missione) << 8) + quale);
        o.sfida = static_cast<int>(z % 10u);
        const int vero = auth_.carta().codice(o.sfida, ora_del_giorno());
        // quello falso sbaglia sempre: mai il codice vero per caso
        o.codice = o.autentico ? vero : (vero + 1 + static_cast<int>((z >> 8) % 9998u)) % 10000;
    }
    const auto& s = aereo_.stato();
    Ricezione meglio;
    meglio.stato = Ricezione::Stato::niente;
    meglio.perdita_db = 1e9;
    for (const auto& a : d.antenne) {
        const Ricezione r = EtereRadio::collegamento(terreno_, a[0], a[1], a[2], s.x, s.y, s.z, d.khz);
        if (r.perdita_db < meglio.perdita_db) meglio = r;
    }
    // la radio colpita perde 12 dB, come per ogni altra voce (volo_radio.cpp)
    if (radio_guasto_ > 0 && meglio.stato != Ricezione::Stato::niente) {
        meglio.perdita_db += 12.0;
        meglio.stato = meglio.perdita_db < 20.0 ? Ricezione::Stato::sporca : Ricezione::Stato::niente;
    }
    if (!radio_accesa()) {
        o.perche_no = radio_guasto_ >= 2 ? "la radio era muta" : "la radio era spenta";
        return;
    }
    if (radio_preimpostato() != d.preimpostato - 1) {
        o.perche_no = "la radio era su un altro canale";
        return;
    }
    if (d.antenne.empty() || meglio.stato == Ricezione::Stato::niente) {
        o.perche_no = "fuori portata: il terreno o l'orizzonte coprivano l'antenna del comando";
        return;
    }
    const bool disturbata = meglio.stato == Ricezione::Stato::sporca && o.forma != OrdineVolo::Forma::avviso;   // 0.91: anche l'appuntamento porta l'autentica
    if (disturbata) ++o.disturbate;
    else {
        ++o.arrivate;
        if (o.t_ricevuto < 0.0) o.t_ricevuto = t, o.x = s.x, o.y = s.y, o.dalla_base_m = dalla_base_m();
    }
    const std::string frase = o.frase(d, disturbata);
    annota(frase, o.breve(disturbata));
    // sulla striscia della radio, come le altre voci da terra sul canale scelto
    const double t_s = ora_del_giorno() * 3600.0;
    SentitaRadio q;
    q.numero = 0xB000000000000000ull + static_cast<std::uint64_t>(++ordini_righe_);
    q.testo = frase, q.t0 = t_s, q.t1 = t_s + 4.0, q.da_terra = true, q.canale = d.preimpostato - 1;
    q.stato = meglio.stato, q.perdita_db = meglio.perdita_db;
    if (!d.antenne.empty()) q.x = d.antenne.front()[0], q.y = d.antenne.front()[1], q.z = d.antenne.front()[2];
    sentite_.push_back(std::move(q));
    if (sentite_.size() > 40) sentite_.pop_front();
}

void VoloProva::ordini_passo(double t) {
    if (!ordini_attivi()) return;
    appuntamento_passo(t);   // 0.91: i tempi dell'appuntamento con la cisterna, dal calendario, una volta
    // --- la lampada della torre: in testata pista la sortita si annulla così (la Sosna non parla). Al posto del verde, il rosso a lampi ---
    if (eventi_.annullata && eventi_.in_pista && parte_a_terra_) {
        if (t_lampada_annullata_ < 0.0 && passi_ >= 20 * 60) {
            t_lampada_annullata_ = t;
            if (!decollato_) annota("TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO", {"TORRE: ROSSO A", "LAMPI, ANNULLATA"});
        }
        if (t_lampada_annullata_ >= 0.0 && !annullata_ferma_) {
            // fermi per un po' dopo la lampada, senza aver staccato: la sortita è chiusa lì
            const bool fermo = !decollato_ && aereo_.a_terra() && aereo_.velocita_suolo() < 1.0;
            if (!fermo) fermo_da_ = -1.0;
            else if (fermo_da_ < 0.0) fermo_da_ = t;
            if (fermo && t - fermo_da_ >= dati_eventi_.pista_fermo_s) annullata_ferma_ = true;
            // chi era già in aria, o stacca lo stesso, la lampada non la vede più: il comando lo richiama per radio
            if (decollato_ && t_stacco_annullata_ < 0.0) {
                t_stacco_annullata_ = t;
                OrdineVolo o;
                o.forma = OrdineVolo::Forma::richiamo, o.t_s = std::max(t, t_lampada_annullata_) + DOPO_LAMPADA_S;
                ordini_.push_back(std::move(o));
            }
        }
    }
    // --- gli ordini per radio: il comando ripete finché non ha risposta, un numero di volte ---
    for (std::size_t i = 0; i < ordini_.size(); ++i) {
        OrdineVolo& o = ordini_[i];
        // 0.91: l'appuntamento non chiede risposta, e il comando lo ripete come un ordine
        if (t < o.t_s || t < o.t_prossima || o.risposto() || o.trasmissioni >= (o.da_eseguire() || o.appuntamento ? dati_eventi_.trasmissioni : 1)) continue;
        ordine_trasmetti(o, i, t);
    }
    if (eventi_accesi_) copertura_passo(t);   // 0.91: con il solo appuntamento (addestramento) la finestra di copertura no
}

bool VoloProva::ordine_risposta(double t) {
    if (!ordini_attivi() || !radio_accesa() || radio_preimpostato() != dati_eventi_.preimpostato - 1) return false;
    // l'ultimo ordine arrivato in chiaro e ancora senza risposta
    for (auto o = ordini_.rbegin(); o != ordini_.rend(); ++o) {
        if (!o->chiede_risposta() || !o->ricevuto() || o->risposto()) continue;   // 0.91: l'appuntamento non chiede risposta
        o->t_risposta = t;
        annota("RADIO: " + dati_eventi_.pilota + ", RICEVUTO, ESEGUO", {"AL COMANDO:", "RICEVUTO, ESEGUO"});
        return true;
    }
    return false;
}

// La finestra di copertura (P20, forma ridotta). A ogni decollo dalla Sosna e a ogni atterraggio: se il reparto di copertura è in volo, è
// attività normale per chi guarda. A campo fermo è un fatto che si nota, se un volo dei corridoi di Berlino è a portata di vista
void VoloProva::copertura_passo(double t) {
    const bool a_terra = aereo_.a_terra();
    if (a_terra == copertura_a_terra_) return;
    copertura_a_terra_ = a_terra;
    if (schianto_ || !calendario_ || dalla_base_m() > VICINO_ALLA_BASE_M) return;   // senza un calendario (guerra aperta, traffico spento) non c'è né il reparto né chi guarda
    const auto& s = aereo_.stato();
    const double t_s = ora_del_giorno() * 3600.0;
    const DatiEventi& d = dati_eventi_;
    FattoCopertura f;
    f.t = t, f.decollo = !a_terra;
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size() && !f.reparto_in_volo; ++n)
        f.reparto_in_volo = voli[n].missione == d.missione_copertura && voli[n].attivo(t_s) && !voli[n].colpito && !posa_volo(static_cast<int>(n), t_s, false).a_terra;
    if (!f.reparto_in_volo) {
        const bool notte = sole_el_ <= 0.0;
        // mai oltre la visibilità del momento (per le prove, quella imposta: la stessa con cui guardano i caccia)
        const double vista = std::min(notte ? d.vista_notte_m : d.vista_giorno_m, visibilita_prova_m_ >= 0.0 ? visibilita_prova_m_ : meteo_ora_.visibilita_m);
        const auto& aeroporti = calendario_->aeroporti();
        const auto del_corridoio = [&](int a) {
            return a >= 0 && a < static_cast<int>(aeroporti.size()) && std::find(d.corridoi.begin(), d.corridoi.end(), aeroporti[static_cast<std::size_t>(a)].id) != d.corridoi.end();
        };
        for (std::size_t n = 0; n < voli.size(); ++n) {
            const VoloCalendario& v = voli[n];
            if (v.patto || v.genere == GenereVolo::militare || !v.attivo(t_s) || v.colpito || !(del_corridoio(v.da) || del_corridoio(v.a))) continue;
            const PosaVolo p = posa_volo(static_cast<int>(n), t_s, false);
            if (p.a_terra || !calendario_->a_est(p.x, p.y)) continue;   // nel corridoio: sopra la RDT
            if (std::hypot(p.x - s.x, p.y - s.y, p.z - s.z) > vista) continue;
            if (!Radar::linea_di_vista(terreno_, p.x, p.y, p.z, s.x, s.y, s.z + SOPRA_LA_PISTA_M) || nube_fra(p.x, p.y, p.z, s.x, s.y, s.z + SOPRA_LA_PISTA_M)) continue;
            if (f.osservatori++ == 0) f.primo = mostra(v.nominativo);   // 0.94: il nome che si mostra
        }
        if (f.osservatori > 0) {
            // una prova della scala del nodo 54 (dossier 23 §4.8), non un numero nuovo: di notte luci su un campo che doveva essere fermo
            // (grado 2, una traccia: una riga nel rapporto d'un equipaggio); di giorno un aereo visto partire o posarsi (grado 3)
            const std::string che = f.decollo ? "un decollo" : "un atterraggio";
            prove_.aggiungi(notte ? 2 : 3, ParteProva::nato, t, std::string("corridoio:sosna:") + (f.decollo ? "decollo" : "atterraggio"),
                            f.primo + ", dal corridoio di Berlino: " + (notte ? "luci, " : "") + che + " su un campo a sud di Erfurt dove quel giorno non volava nessuno");
            fatti_cielo_.push_back({FattoCielo::Tipo::incontro, t, f.primo, "dal corridoio ha visto " + che + " alla base, a campo fermo", 1});
        }
    }
    copertura_.push_back(std::move(f));
}

}  // namespace prizrak
