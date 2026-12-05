// Difese e armi amiche, URSS e RDT (nodo 84, regola patto_084): la catena e i reparti. Vedi patto.hpp.

#include "patto.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

namespace prizrak {

namespace {

std::array<double, 2> coppia(const toml::node_view<const toml::node>& n, std::array<double, 2> se_manca, const std::string& p, const char* k) {
    if (!n) return se_manca;
    const auto* a = n.as_array();
    if (!a || a->size() != 2) throw std::runtime_error(p + ": «catena." + k + "» vuole due numeri: minimo e massimo");
    const std::array<double, 2> r{(*a)[0].value_or(0.0), (*a)[1].value_or(0.0)};
    if (r[0] < 0.0 || r[1] < r[0]) throw std::runtime_error(p + ": «catena." + k + "»: minimo e massimo non negativi, in ordine");
    return r;
}

}  // namespace

DatiCatena DatiCatena::carica(const std::string& p) {
    toml::table t;
    try {
        t = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(p + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    DatiCatena d;
    const auto* c = t["catena"].as_table();
    if (!c) return d;
    const toml::node_view<const toml::node> v(*c);
    d.rdt_chiede_dopo = coppia(v["rdt_chiede_dopo_s"], d.rdt_chiede_dopo, p, "rdt_chiede_dopo_s");
    d.wunsdorf_pace = coppia(v["wunsdorf_risponde_pace_s"], d.wunsdorf_pace, p, "wunsdorf_risponde_pace_s");
    d.wunsdorf_crisi = coppia(v["wunsdorf_risponde_crisi_s"], d.wunsdorf_crisi, p, "wunsdorf_risponde_crisi_s");
    d.rdt_richiede_ogni = v["rdt_richiede_ogni_s"].value_or(d.rdt_richiede_ogni);
    d.ordine_divisione = coppia(v["ordine_divisione_s"], d.ordine_divisione, p, "ordine_divisione_s");
    d.fattore_esercitazione = v["fattore_esercitazione"].value_or(d.fattore_esercitazione);
    d.divisore_crisi = v["divisore_crisi"].value_or(d.divisore_crisi);
    d.incontro_s = v["incontro_s"].value_or(d.incontro_s);
    d.zona_base_m = v["zona_base_m"].value_or(d.zona_base_m);
    d.zona_base_quota_m = v["zona_base_quota_m"].value_or(d.zona_base_quota_m);
    d.iff_ogni_s = v["iff_ogni_s"].value_or(d.iff_ogni_s);
    d.base_lat = v["base_lat"].value_or(d.base_lat);
    d.base_lon = v["base_lon"].value_or(d.base_lon);
    d.letale_per_raggio = v["letale_per_raggio"].value_or(d.letale_per_raggio);
    d.iff_portata_m = v["iff_portata_m"].value_or(d.iff_portata_m);
    if (!(d.divisore_crisi >= 1.0) || !(d.fattore_esercitazione >= 1.0) || !(d.iff_ogni_s > 0.0)) throw std::runtime_error(p + ": [catena]: divisore e fattore almeno 1, iff_ogni_s positivo");
    return d;
}

// --- la catena ---

void CatenaPatto::imposta(const DatiCatena& d, std::uint64_t seme) {
    *this = {};
    d_ = d, seme_ = seme;
}

// 0.92: la qualità sposta soltanto la posizione u dentro la forbice; di linea u resta quella, e il valore è quello di prima
double CatenaPatto::tra(const std::array<double, 2>& r, std::uint64_t k) const { return r[0] + (r[1] - r[0]) * ritardi_q_.sposta(uniforme_nato(seme_, 0x84C0ull, k)); }

const char* CatenaPatto::iff_caccia(const std::string& tipo) { return tipo == "MIG29" ? "parol" : "kremniy"; }

// 0.93 (regola zona_093): «guerra» e «crisi» dicono anche, con la zona delle operazioni, dentro o fuori; senza zona come prima
static std::string nome_guerra(const Protezione& p) { return p.zona == 1 ? "guerra nella zona delle operazioni" : "guerra"; }
static std::string nome_crisi(const Protezione& p) { return p.zona == 2 ? "crisi fuori dalla zona delle operazioni" : "crisi"; }

std::string CatenaPatto::causa() const {
    if (pr_.nato) return "aereo della NATO oltre il confine: nessuna risposta agli interrogatori";
    std::string c;
    const auto piu = [&c](const char* s) { c += (c.empty() ? "" : "; ") + std::string(s); };
    if (pr_.piano_spento) piu("piano spento per ordine");
    else {
        if (!pr_.corridoio) piu("fuori dal corridoio");
        if (!pr_.finestra) piu("fuori dalla finestra oraria");
    }
    if (pr_.codice_respinto) piu("codice respinto");
    piu(pr_.iff_parol ? "IFF acceso, ma chi spara non sente il Parol'" : "IFF spento o col codice sbagliato");
    return c;
}

void CatenaPatto::passo(double t, const Protezione& pr, const std::vector<PezzoNato>& pezzi, double bx, double by) {
    t_ = t, pr_ = pr;
    if (stati_.size() < pezzi.size()) stati_.resize(pezzi.size());
    const double lento = pr.esercitazione ? d_.fattore_esercitazione : 1.0;
    // qualcuno dei nostri lo ha: un radar di scoperta con la traccia, o un pezzo che lo tiene
    bool visto = false;
    const PezzoNato* rdt = nullptr;
    for (std::size_t k = 0; k < pezzi.size(); ++k) {
        const PezzoNato& p = pezzi[k];
        if (p.stato != StatoPezzo::in_posizione) continue;
        const bool lo_ha = p.fase == FasePezzo::scoperto || p.fase == FasePezzo::insegue || p.fase == FasePezzo::fuoco;
        if (!lo_ha) continue;
        visto = true;
        if (p.nazione == "rdt" && !rdt) rdt = &p;
        // l'interrogazione: ogni tanto, da chi ha un interrogatore. Il Parol' del bersaglio risponde a chi lo parla: è un'emissione (32 §7.3)
        StatoPezzoCatena& s = stati_[k];
        if (p.iff == "nessuno" || t - s.t_iff < d_.iff_ogni_s || std::hypot(p.x - bx, p.y - by) > d_.iff_portata_m) continue;
        s.t_iff = t;
        if (sente_parol(p.iff) && pr.iff_parol) {
            ++risposte_iff_;
            if (!s.bloccato_detto) {
                s.bloccato_detto = true;
                fatti_.push_back({TipoFattoPatto::iff_risposta, t, p.nome, p.nome + " interroga col Parol': risposta giusta, " + (pr.iff_pericolo ? "col segnale di PERICOLO" : "è dei nostri")});
            }
            if (pr.iff_pericolo && !soccorso_) {
                soccorso_ = true;
                fatti_.push_back({TipoFattoPatto::soccorso, t, "Wünsdorf", "IFF PERICOLO sentito da " + p.nome + ": Wünsdorf avvia il soccorso, nessuno ingaggia"});
            }
        } else if (!s.muto_detto && !pr.nato) {
            s.muto_detto = true;
            fatti_.push_back({TipoFattoPatto::iff_muto, t, p.nome, p.nome + (sente_parol(p.iff) ? " interroga col Parol': nessuna risposta" : " interroga col Kremniy: nessuna risposta (il Parol' non gli parla)")});
        }
    }
    // dentro o fuori dal piano
    if (pr.protetto()) {
        if (t_fuori_ >= 0.0 && !pr.nato) fatti_.push_back({TipoFattoPatto::rientrato, t, "Wünsdorf", pr.nel_piano() ? "di nuovo dentro il piano: oggetto pianificato" : "riconosciuto: è dei nostri"});
        t_fuori_ = -1.0, t_ordine_div_ = 1e18, ordine_rdt_ = false, ordine_div_detto_ = false, fuori_detto_ = false;
    } else if (visto && t_fuori_ < 0.0) {
        t_fuori_ = t;
        ++fuori_volte_;
        t_ordine_div_ = t + tra(d_.ordine_divisione, 16 + static_cast<std::uint64_t>(fuori_volte_)) * lento;
        if (!fuori_detto_) {
            fuori_detto_ = true;
            fatti_.push_back({TipoFattoPatto::fuori_piano, t, "Wünsdorf", pr.nato ? "traccia ignota oltre il confine: non è nel piano dei voli" : "traccia ignota fuori dal piano della sortita: " + causa()});
        }
    }
    if (!pr.protetto() && pr.livello == LivelloNato::allerta && t_fuori_ >= 0.0 && t >= t_ordine_div_ && !ordine_div_detto_) {
        ordine_div_detto_ = true;
        fatti_.push_back({TipoFattoPatto::ordine_divisione, t, "divisione", nome_crisi(pr) + ": la divisione ordina il fuoco sulla traccia ignota (" + causa() + ")"});
    }
    // la RDT: vede un ignoto (il suo interrogatore è muto col Parol'), chiede a Wünsdorf e aspetta (32 §5.1, §8.2)
    if (rdt && pr.livello != LivelloNato::guerra) {
        if (t_chiede_ < 0.0 && t_risposta_ < 0.0 && t >= t_prossima_richiesta_) {
            t_chiede_ = t + tra(d_.rdt_chiede_dopo, 32 + static_cast<std::uint64_t>(richieste_));
            chi_chiede_ = rdt->nome;
        }
    }
    if (t_chiede_ >= 0.0 && t >= t_chiede_) {
        t_chiede_ = -1.0;
        ++richieste_;
        t_risposta_ = t + tra(pr.livello == LivelloNato::pace ? d_.wunsdorf_pace : d_.wunsdorf_crisi, 48 + static_cast<std::uint64_t>(richieste_)) * lento;
        fatti_.push_back({TipoFattoPatto::rdt_chiede, t, chi_chiede_, chi_chiede_ + ": traccia senza risposta, chiede a Wünsdorf per GGS-51 e GS-31" + (pr.esercitazione ? " (esercitazione in corso: le linee sono cariche)" : "")});
    }
    if (t_risposta_ >= 0.0 && t >= t_risposta_) {
        t_risposta_ = -1.0;
        t_prossima_richiesta_ = t + d_.rdt_richiede_ogni;
        if (pr.protetto()) {
            ++negate_;
            fatti_.push_back({TipoFattoPatto::wunsdorf_nega, t, "Wünsdorf", "Wünsdorf a " + chi_chiede_ + ": oggetto proprio, non ingaggiare"});
        } else if (pr.livello == LivelloNato::pace) {
            ++negate_;
            fatti_.push_back({TipoFattoPatto::wunsdorf_nega, t, "Wünsdorf", "Wünsdorf a " + chi_chiede_ + ": traccia non pianificata, non ingaggiare: l'identificano i caccia"});
        } else {
            ordine_rdt_ = true;
            fatti_.push_back({TipoFattoPatto::wunsdorf_ordina, t, "Wünsdorf", "Wünsdorf a " + chi_chiede_ + ": traccia ignota, fuoco autorizzato (" + causa() + ")"});
        }
    }
}

Permesso CatenaPatto::permesso(int k, const PezzoNato& p, const DatiSistema& s, double t) {
    Permesso r;
    if (static_cast<std::size_t>(k) >= stati_.size()) stati_.resize(static_cast<std::size_t>(k) + 1);
    StatoPezzoCatena& st = stati_[static_cast<std::size_t>(k)];
    // 1. chi sente il Parol' giusto non lancia, a qualsiasi tensione (32 §7.3: una risposta corretta blocca il circuito di lancio)
    if (sente_parol(p.iff) && pr_.iff_parol) {
        r.perche = pr_.iff_pericolo ? "IFF PERICOLO: è dei nostri e chiede aiuto, il lancio è bloccato" : "IFF: risposta Parol' giusta, il lancio è bloccato";
        if (!st.bloccato_detto) st.bloccato_detto = true, fatti_.push_back({TipoFattoPatto::iff_blocco, t, p.nome, p.nome + ": " + r.perche});
        return r;
    }
    // 2. dentro il piano della sortita, o riconosciuto: nessuno spara, a qualsiasi tensione (32 §8.2)
    if (pr_.nel_piano()) {
        r.perche = "oggetto pianificato: dentro il corridoio e la finestra, non si ingaggia";
        return r;
    }
    if (pr_.protetto()) {
        r.perche = "riconosciuto come dei nostri: non si ingaggia";
        return r;
    }
    const std::string fuori = causa();
    const bool a_vista = s.p_fuoco_giorno >= 0.0;
    if (pr_.livello == LivelloNato::pace) {
        // in pace il fuoco lo ordina solo un sovietico da Wünsdorf (32 §5.1), e l'ordine arriva solo dopo che i caccia hanno esaurito i segnali
        if (!pr_.ordine_caccia || s.categoria != CategoriaNato::sam) {
            r.perche = "pace: il fuoco lo ordina solo Wünsdorf, e l'ordine non c'è";
            return r;
        }
        r.si = true, r.stato = StatoArmi::tight;
        r.perche = "ordine di Wünsdorf: " + fuori + "; non ha obbedito ai segnali dei caccia";
        return r;
    }
    const bool guerra = pr_.livello == LivelloNato::guerra;
    if (a_vista) {
        // le armi a vista (32 §8.5): una decisione per incontro, estratta dal seme. Chi lo perde per un poco ricomincia
        if (!st.deciso || t - st.t_ultimo > d_.incontro_s) {
            st.deciso = true;
            ++st.incontri;
            // 0.99 (regola forbici_099; dossier 38 E10): la qualità del Patto sposta la soglia dentro il rapporto 2 della fonte (ARI 1987–89 [M]);
            // lo stesso numero estratto, nessuna estrazione in più. Di linea la soglia è p, bit per bit. Se può sparare lo decide ciò che sta sopra
            const double soglia = fuoco_q_.soglia(pr_.notte ? s.p_fuoco_notte : s.p_fuoco_giorno);
            const double pf = soglia / (guerra ? 1.0 : d_.divisore_crisi);
            st.spara = uniforme_nato(seme_, 0x84F0ull + static_cast<std::uint64_t>(k), st.incontri) < pf;
            fatti_.push_back({st.spara ? TipoFattoPatto::a_vista_si : TipoFattoPatto::a_vista_no, t, p.nome,
                              p.nome + (st.spara ? ": lo vede, non lo riconosce e apre il fuoco" : ": lo vede e non apre il fuoco") + " (" + (guerra ? nome_guerra(pr_) : nome_crisi(pr_)) + ", " + (pr_.notte ? "di notte" : "di giorno") + ")"});
        }
        st.t_ultimo = t;
        r.si = st.spara, r.stato = guerra ? StatoArmi::free : StatoArmi::tight;
        r.perche = st.spara ? (guerra ? nome_guerra(pr_) : nome_crisi(pr_)) + ", fuoco a vista senza ordine: " + (p.iff == "nessuno" ? "nessun interrogatore" : "l'interrogatore non ha avuto risposta") + "; " + fuori
                            : "a vista: non lo riconosce come nemico e non apre il fuoco";
        return r;
    }
    if (guerra) {
        r.si = true, r.stato = StatoArmi::free;
        r.perche = nome_guerra(pr_) + ", fuoco sugli ignoti fuori dai corridoi: " + fuori;
        return r;
    }
    // crisi: i SAM vogliono l'ordine. La RDT quello di Wünsdorf, i sovietici quello della divisione
    if (p.nazione == "rdt" ? !ordine_rdt_ : t < t_ordine_div_) {
        r.stato = StatoArmi::tight;
        r.perche = nome_crisi(pr_) + (p.nazione == "rdt" ? ": la RDT aspetta l'ordine di Wünsdorf" : ": aspetta l'ordine della divisione");
        return r;
    }
    r.si = true, r.stato = StatoArmi::tight;
    r.perche = nome_crisi(pr_) + (p.nazione == "rdt" ? ", ordine di Wünsdorf: " : ", ordine della divisione: ") + fuori;
    return r;
}

Permesso CatenaPatto::permesso_caccia(const std::string& tipo, bool ordinato, double) const {
    Permesso r;
    if (sente_parol(iff_caccia(tipo)) && pr_.iff_parol) {
        r.perche = "IFF: risposta Parol' giusta, non spara";
        return r;
    }
    if (pr_.protetto()) {
        r.perche = pr_.nel_piano() ? "oggetto pianificato: non si ingaggia" : "riconosciuto come dei nostri: non si ingaggia";
        return r;
    }
    if (!ordinato) {
        r.perche = "identificazione e segnali: il fuoco solo con l'ordine";
        return r;
    }
    r.si = true, r.stato = pr_.livello == LivelloNato::guerra ? StatoArmi::free : StatoArmi::tight;
    r.perche = std::string(pr_.livello == LivelloNato::guerra ? nome_guerra(pr_) + ", ordine del posto di guida: " : pr_.segnali ? "ordine di Wünsdorf dopo segnali e raffiche ignorati: " : "ordine di Wünsdorf dopo razzi e raffica ignorati: ") + causa();
    return r;
}

std::uint64_t CatenaPatto::impronta() const {
    // zero finché la catena non ha cambiato niente nel mondo: chi chiede, aspetta e si sente dire di no non tocca il volo
    if (!ordine_rdt_ && !ordine_div_detto_ && !soccorso_) return 0;
    return (static_cast<std::uint64_t>(ordine_rdt_) | static_cast<std::uint64_t>(ordine_div_detto_) << 1 | static_cast<std::uint64_t>(soccorso_) << 2 | static_cast<std::uint64_t>(richieste_) << 8) * 1099511628211ull;
}

// --- i reparti ---

DifesaPatto::DifesaPatto(const std::string& dati, const Terreno& terreno, std::uint64_t seme, LivelloNato livello, const Sagome* sagome, const FirmeIR* firme, const DatiIrst* irst)
    : armi_(dati, terreno, seme ^ 0x8400ull, livello, sagome, firme, irst, "patto_fulda.toml") {
    catena_.imposta(DatiCatena::carica(dati + "/scenari/patto_fulda.toml"), seme);
    armi_.permessi(
        [this](int k, bool, const MondoNato& m) {
            const PezzoNato& p = armi_.pezzi()[static_cast<std::size_t>(k)];
            return catena_.permesso(k, p, armi_.dati().sistemi[static_cast<std::size_t>(p.sistema)], m.t);
        },
        [this](const CacciaNato& c, const MondoNato& m) { return catena_.permesso_caccia(c.tipo, ordinato(c.id), m.t); });
}

bool DifesaPatto::ordinato(int id) const { return std::find(ordinati_.begin(), ordinati_.end(), id) != ordinati_.end(); }

void DifesaPatto::passo(const MondoNato& m, const Protezione& pr) {
    catena_.passo(m.t, pr, armi_.pezzi(), m.prizrak.x, m.prizrak.y);
    armi_.passo(m);
}

std::uint64_t DifesaPatto::impronta() const { return armi_.impronta() ^ catena_.impronta(); }

}  // namespace prizrak
