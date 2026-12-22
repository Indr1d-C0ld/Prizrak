// Il contenitore da ricognizione «Rakurs» nel volo (1.2.0, nodo 106, regola rakurs_106; docs/05 §2.2, §2.3, §3, §4.1, §4.2; dossier 40 §2.2–§2.5,
// §3, R6–R13; data/sensori/rakurs.toml). Le formule e i dati stanno in rakurs.hpp; qui lo stato del volo, i tasti della pagina RIC, la pagina, le
// strisce e l'ELINT.
//
// I sensori. Ognuno si sceglie col suo tasto della pagina RIC. A mano (AUTO spento) scelto vuol dire in ripresa; con AUTO, il contenitore riprende
// coi sensori scelti solo sopra i punti «B…» del piano (i bersagli: le missioni di oggi non hanno obiettivi di ricognizione) e apre e chiude da sé
// le finestrelle, un secondo prima. È la pratica reale: il pilota pensa al volo. Le macchine a pellicola e l'IR guardano dalle finestrelle: chiuse,
// non riprendono e non consumano. L'ELINT ha le sue antenne e ascolta sempre, se è scelto.
//
// La geometria. La panoramica e l'IR guardano in giù, col prisma che segue la prua e il beccheggio dell'aereo ma non il rollio (STIMA: lo
// stabilizzatore dell'AP-402M non è descritto); l'obliqua è fissa sulla cellula, 15° sotto l'orizzonte a destra o a sinistra, e risente di ogni
// manovra: per questo vuole ali livellate. Il fotogramma si prende a passo finito, dalla posa del passo, come il ФКП: uguale nel volo e nel replay.
//
// Quel che entra nel volo: la massa (carico.cpp) e le finestrelle aperte nella firma radar (firma_configurazione). Il resto ne resta fuori.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "grafica/camera.hpp"
#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr double STRISCIA_S = 0.5;          // un tratto di striscia ogni mezzo secondo (PROPOSTA DI GIOCO)
constexpr double CORSA_M = 1500.0;          // AUTO: riprende da 1,5 km prima a 1,5 km dopo il punto (PROPOSTA DI GIOCO)
constexpr double MARGINE_TRAVERSO_M = 200.0;

std::size_t si(SensoreRakurs s) { return static_cast<std::size_t>(s); }

}  // namespace

bool VoloProva::rakurs_a_bordo() const { return regole_.rakurs_106 && regole_.carico_075 && baie_dati_ && baia_rakurs(carico_montato_) >= 0; }

int VoloProva::rakurs_rimasti(SensoreRakurs s) const {
    switch (s) {
        case SensoreRakurs::panoramica: return rakurs_.rimasti[0];
        case SensoreRakurs::obliqua: return rakurs_.rimasti[1];
        case SensoreRakurs::ir: return static_cast<int>(std::max(0.0, dati_rakurs_.ir.pellicola_s - rakurs_.ir_s));
        default: return static_cast<int>(std::max(0.0, dati_rakurs_.elint.nastro_h * 3600.0 - rakurs_.elint_s));
    }
}

void VoloProva::rakurs_riparti() {
    rakurs_ = StatoRakurs{};
    resa_rakurs_.reset();
    rakurs_.rimasti = {dati_rakurs_.panoramica.fotogrammi, dati_rakurs_.obliqua.fotogrammi};
}

int VoloProva::rakurs_prossimo() const {
    // i punti «B…» del piano, dal prossimo in poi: i bersagli. Le missioni di oggi non hanno obiettivi di ricognizione
    for (std::size_t i = static_cast<std::size_t>(std::max(prossimo_, 0)); i < rotta_.size(); ++i)
        if (!rotta_[i].nome.empty() && rotta_[i].nome[0] == 'B') return static_cast<int>(i);
    return -1;
}

void VoloProva::rakurs_tasto(int tasto) {
    if (!rakurs_a_bordo()) return;
    StatoRakurs& r = rakurs_;
    const auto scegli = [&](SensoreRakurs s) {
        bool& q = r.scelto[si(s)];
        q = !q;
        const bool f = s == SensoreRakurs::panoramica || s == SensoreRakurs::obliqua;   // la panoramica, l'obliqua; l'IR, l'ELINT
        std::string riga = std::string("RAKURS: ") + nome_sensore(s) + (q ? (r.automatico && s != SensoreRakurs::elint ? (f ? " SCELTA PER AUTO" : " SCELTO PER AUTO") : f ? " ACCESA" : " ACCESO") : f ? " SPENTA" : " SPENTO");
        if (q && !r.automatico && s != SensoreRakurs::elint && r.finestrelle < 1.0 && !r.voluta) riga += " · FINESTRELLE CHIUSE";
        annota(riga);
    };
    switch (tasto) {
        case 0: scegli(SensoreRakurs::panoramica); break;
        case 1: scegli(SensoreRakurs::obliqua); break;
        case 2:
            r.lato = -r.lato;
            annota(r.lato > 0 ? "RAKURS: OBLIQUA A DESTRA" : "RAKURS: OBLIQUA A SINISTRA");
            break;
        case 3: scegli(SensoreRakurs::ir); break;
        case 4: scegli(SensoreRakurs::elint); break;
        case 5:
            if (r.automatico) annota("RAKURS: LE FINESTRELLE LE COMANDA AUTO");
            else {
                r.voluta = !r.voluta;
                annota(r.voluta ? "RAKURS: FINESTRELLE APERTE, LA FIRMA SALE" : "RAKURS: FINESTRELLE CHIUSE");
            }
            break;
        case 6:
            r.automatico = !r.automatico;
            annota(r.automatico ? "RAKURS AUTO: RIPRENDE SOPRA I PUNTI B DEL PIANO" : "RAKURS AUTO SPENTO: I SENSORI SCELTI RIPRENDONO SUBITO");
            break;
        case 7: pagina_[1] = TV; break;
        default: break;
    }
}

bool VoloProva::rakurs_sopra_obiettivo(SensoreRakurs s, double anticipo_m) const {
    const auto& st = aereo_.stato();
    const double h = std::max(st.z - terreno_.quota(st.x, st.y), 1.0), p = posa_.prua * G;
    const DatiRakurs& d = dati_rakurs_;
    double da = 0.0, a = 0.0, corsa = CORSA_M;
    switch (s) {
        case SensoreRakurs::panoramica: a = h * std::tan(d.panoramica.utile_deg * G), da = -a; break;
        case SensoreRakurs::ir: a = h * std::tan(d.ir.utile_deg * G), da = -a; break;
        case SensoreRakurs::obliqua: {
            const auto tr = traverso_obliqua(h, d.obliqua.depressione_deg, d.obliqua.campo_deg);
            if (rakurs_.lato > 0) da = tr[0], a = tr[1];
            else da = -tr[1], a = -tr[0];
            corsa = std::max(CORSA_M, copertura_obliqua(h / std::sin(d.obliqua.depressione_deg * G), d.obliqua.campo_deg) / 2.0);
            break;
        }
        default: return true;
    }
    for (const Punto& q : rotta_) {
        if (q.nome.empty() || q.nome[0] != 'B') continue;
        const double dx = q.x - st.x, dy = q.y - st.y;
        const double lungo = dx * std::sin(p) + dy * std::cos(p), traverso = dx * std::cos(p) - dy * std::sin(p);
        if (lungo >= -corsa && lungo <= corsa + anticipo_m && traverso >= da - MARGINE_TRAVERSO_M && traverso <= a + MARGINE_TRAVERSO_M) return true;
    }
    return false;
}

void VoloProva::rakurs_passo() {
    const DatiRakurs& d = dati_rakurs_;
    StatoRakurs& r = rakurs_;
    const double ora = static_cast<double>(passi_) / 60.0, dt = 1.0 / 60.0, eps = 1e-6;
    const bool corrente = avionica_.bus();
    const auto& st = aereo_.stato();
    const auto v = aereo_.verso_mondo({st.u, st.v, st.w});
    const double v_suolo = std::hypot(v[0], v[1]);
    // chi riprende: scelto, con la pellicola, e con AUTO solo sopra un punto «B»
    bool serve_aperte = false;
    for (int k = 0; k < SENSORI_RAKURS; ++k) {
        const auto s = static_cast<SensoreRakurs>(k);
        const bool resta = rakurs_rimasti(s) > 0;
        const bool sopra = s == SensoreRakurs::elint || !r.automatico || rakurs_sopra_obiettivo(s, 0.0);
        r.ripresa[si(s)] = corrente && r.scelto[si(s)] && resta && sopra;
        // AUTO apre le finestrelle un secondo prima che serva, più il tempo dell'otturatore
        if (s != SensoreRakurs::elint && r.automatico && corrente && r.scelto[si(s)] && resta && rakurs_sopra_obiettivo(s, v_suolo * (d.apertura_s + 1.0))) serve_aperte = true;
        if (r.scelto[si(s)] && !resta && k < 3 && !r.finita_detta[static_cast<std::size_t>(k)]) {
            annota(std::string("RAKURS: ") + nome_sensore(s) + ", PELLICOLA FINITA");
            r.finita_detta[static_cast<std::size_t>(k)] = true;
        }
    }
    // le finestrelle: l'otturatore va dove si vuole in apertura_s; senza corrente resta dov'è
    if (corrente) {
        const bool vuole = r.automatico ? serve_aperte : r.voluta;
        const double passo = d.apertura_s > 0.0 ? dt / d.apertura_s : 1.0;
        r.finestrelle = std::clamp(r.finestrelle + (vuole ? passo : -passo), 0.0, 1.0);
    }
    const bool aperte = r.finestrelle >= 1.0 - eps;
    // i fotogrammi
    for (int k = 0; k < 3; ++k) {
        const auto s = static_cast<SensoreRakurs>(k);
        if (!r.ripresa[si(s)] || !aperte) {
            r.prossimo_s[static_cast<std::size_t>(k)] = ora;   // alla ripresa, subito
            continue;
        }
        if (s == SensoreRakurs::ir) r.ir_s += dt;
        if (ora + eps < r.prossimo_s[static_cast<std::size_t>(k)]) continue;
        rakurs_scatta(s);
        const double h = std::max(st.z - terreno_.quota(st.x, st.y), 1.0);
        double intervallo = d.ir.immagine_s;
        if (s == SensoreRakurs::panoramica) intervallo = intervallo_fotogrammi(d.panoramica.copertura_quota * h, d.panoramica.sovrapposizione, v_suolo, d.panoramica.intervallo_min_s);
        if (s == SensoreRakurs::obliqua)
            intervallo = intervallo_fotogrammi(copertura_obliqua(h / std::sin(d.obliqua.depressione_deg * G), d.obliqua.campo_deg), d.obliqua.sovrapposizione, v_suolo, d.obliqua.intervallo_min_s);
        r.prossimo_s[static_cast<std::size_t>(k)] = ora + std::min(intervallo, 60.0);
    }
    if (r.ripresa[si(SensoreRakurs::elint)]) r.elint_s += dt;
    // le strisce, e la qualità della ripresa di adesso per la pagina RIC: ogni mezzo secondo, per i sensori scelti
    if (ora + eps >= r.striscia_s) {
        r.striscia_s = ora + STRISCIA_S;
        const double h = std::max(st.z - terreno_.quota(st.x, st.y), 1.0);
        for (int k = 0; k < 3; ++k) {
            const auto s = static_cast<SensoreRakurs>(k);
            if (!r.scelto[si(s)]) {
                r.difetti[si(s)] = 0;
                continue;
            }
            const FotogrammaRakurs f = fotogramma_rakurs(s, false, false);
            r.difetti[si(s)] = f.difetti;
            if (!r.ripresa[si(s)] || !aperte) continue;
            StrisciaRakurs q;
            q.sensore = s, q.t = ora, q.x = st.x, q.y = st.y, q.prua = posa_.prua, q.difetti = f.difetti;
            if (s == SensoreRakurs::obliqua) {
                const auto tr = traverso_obliqua(h, d.obliqua.depressione_deg, d.obliqua.campo_deg);
                q.da_m = r.lato > 0 ? tr[0] : -tr[1], q.a_m = r.lato > 0 ? tr[1] : -tr[0];
            } else {
                const double mezza = s == SensoreRakurs::panoramica ? h * d.panoramica.striscia_quota / 2.0 : h * std::tan(d.ir.utile_deg * G);
                q.da_m = -mezza, q.a_m = mezza;
            }
            r.strisce.push_back(q);
        }
    }
    // l'ELINT: una riga per radar ogni ascolto_s, se lo sente
    if (r.ripresa[si(SensoreRakurs::elint)] && ora + eps >= r.ascolto_s) {
        r.ascolto_s = ora + d.elint.ascolto_s;
        const DatiRakurs::Elint& e = d.elint;
        const auto ascolta = [&](const Radar& rd, int indice) {
            const DatiRadar& dr = rd.dati();
            if (!rd.acceso() || dr.f_ghz < e.f_min_ghz || dr.f_ghz > e.f_max_ghz) return;
            const double dx = rd.x() - st.x, dy = rd.y() - st.y, dz = rd.z() - st.z;
            const double dist = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            const double el = std::asin(dz / dist) / G;
            if (std::abs(el) > e.el_deg + std::abs(posa_.rollio)) return;
            if (!Radar::linea_di_vista(terreno_, rd.x(), rd.y(), rd.z(), st.x, st.y, st.z)) return;
            // il lobo principale: un illuminatore se guarda noi; un radar che gira se il fascio ci è passato sopra nell'ultimo ascolto
            bool principale;
            if (dr.tipo == TipoRadar::inseguimento) principale = rd.emette_su(1);
            else {
                const double verso_p = std::fmod(std::atan2(st.x - rd.x(), st.y - rd.y()) / G + 360.0, 360.0);
                const double dietro = std::fmod(rd.antenna() - verso_p + 360.0, 360.0);
                principale = dietro <= 360.0 * dr.giri_min / 60.0 * e.ascolto_s + dr.fascio_az / 2.0 || dietro > 360.0 - dr.fascio_az / 2.0;
            }
            const double lambda = 0.299792458 / dr.f_ghz;
            const double pr = 10.0 * std::log10(dr.potenza_picco_kw * 1e6) + dr.guadagno_dbi + e.guadagno_dbi - e.perdite_db +
                              20.0 * std::log10(lambda / (4.0 * std::numbers::pi * dist)) + (principale ? 0.0 : dr.lobi_laterali_db);
            if (pr < e.sensibilita_dbm) return;
            RigaElint q;
            q.radar = indice, q.nome = dr.nome, q.t = ora, q.x = st.x, q.y = st.y, q.prua = posa_.prua, q.rx = rd.x(), q.ry = rd.y(), q.f_ghz = dr.f_ghz;
            q.regime = regime_ripetizione(static_cast<int>(dr.elaborazione), false);
            q.lato = std::remainder(std::atan2(dx, dy) / G - posa_.prua, 360.0) >= 0.0 ? 1 : -1;
            q.livello_db = pr - e.sensibilita_dbm;
            r.elint.push_back(std::move(q));
        };
        if (difesa_)
            for (std::size_t i = 0; i < difesa_->radar().size(); ++i) ascolta(*difesa_->radar()[i], static_cast<int>(i));
        if (nato_)
            for (const Radar* q : nato_->radar_accesi()) ascolta(*q, -1);
    }
}

void VoloProva::rakurs_scatta(SensoreRakurs s) {
    FotogrammaRakurs f = fotogramma_rakurs(s, true, true);
    const std::size_t k = si(s);
    f.numero = ++rakurs_.numeri[k];
    if (k < 2) --rakurs_.rimasti[k];
    rakurs_.fotogrammi.push_back(std::move(f));
}

std::vector<RigaElint> VoloProva::elint_recenti() const {
    // l'ultima riga di ogni radar sentito negli ultimi elenco_s, dalla più recente; un radar che vola si riconosce dal nome
    const double ora = static_cast<double>(passi_) / 60.0;
    std::vector<RigaElint> o;
    for (auto it = rakurs_.elint.rbegin(); it != rakurs_.elint.rend() && it->t >= ora - dati_rakurs_.elint.elenco_s; ++it) {
        const bool gia = std::any_of(o.begin(), o.end(), [&](const RigaElint& q) {
            return it->radar >= 0 ? q.radar == it->radar : q.radar < 0 && q.nome == it->nome && std::hypot(q.rx - it->rx, q.ry - it->ry) < 2000.0;
        });
        if (!gia) o.push_back(*it);
    }
    return o;
}

double VoloProva::contrasto_pellicola(double x, double y, double dist, double lux_min, bool su_strada) const {
    // il contrasto dell'oggetto sul fondo (contrasto_fondo), la foschia di Koschmieder e la luce: sotto la soglia della pellicola il negativo è
    // sottoesposto e perde contrasto, fino a niente cinque diaframmi sotto (STIMA). Una nube in mezzo copre tutto
    const double qz = terreno_.quota(x, y), lux = lux_a(x, y, qz);
    const double luce = lux >= lux_min ? 1.0 : std::clamp(1.0 + std::log10(std::max(lux, 1e-9) / lux_min) / 1.5, 0.0, 1.0);
    if (!meteo_ora_.strati.empty()) {
        const auto& q = aereo_.stato();
        if (nube_fra(q.x, q.y, q.z - 1.0, x, y, qz)) return 0.0;
    }
    const double vista = std::min(45000.0, meteo_ora_.visibilita_m);
    return contrasto_fondo(x, y, su_strada) * luce * std::exp(-3.912 * dist / vista);
}

double VoloProva::contrasto_zima(double x, double y, double dist, double t_oggetto) const {
    // come contrasto_termico_t, col rivelatore dello Zima al posto di quello della torretta: sempre pronto, meno sensibile (sensibilita, STIMA)
    const double lato = terreno_.lato(), xo = terreno_.x(0) - lato / 2.0, yn = terreno_.y(0) + lato / 2.0;
    const int c = std::clamp(static_cast<int>((x - xo) / lato), 0, terreno_.colonne() - 1), r = std::clamp(static_cast<int>((yn - y) / lato), 0, terreno_.righe() - 1);
    const double dt = std::abs(t_oggetto - temperatura_suolo(static_cast<int>(terreno_.suolo_cella(c, r))));
    if (!meteo_ora_.strati.empty()) {
        const auto& q = aereo_.stato();
        if (nube_fra(q.x, q.y, q.z - 1.0, x, y, terreno_.quota(x, y))) return 0.0;
    }
    return std::min(dt / pl_.ir_pieno_k, 1.0) * dati_rakurs_.ir.sensibilita * std::exp(-termica_ora_.beta_m * dist);
}

std::vector<std::uint8_t> VoloProva::rakurs_immagine(const Camera& cam, bool termico, int w, int h, double t_mondo) {
    // La stampa del fotogramma, con una resa sua (come il ФКП) e la luce del passo. La pellicola è in bianco e nero, 16 grigi; l'IR col caldo chiaro.
    // Solo disegno: la luce di disegno torna com'era
    const auto luce = il_;
    if (!resa_rakurs_) resa_rakurs_ = std::make_unique<ResaTerreno>(terreno_, luce_, nebbia_, precalcolo_resa_);
    resa_rakurs_->pixel_per_cella = resa_->pixel_per_cella;
    std::swap(resa_, resa_rakurs_);
    Tela fuori;
    const Rettangolo r{0, 0, w, h};
    std::vector<std::uint8_t> g(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    if (termico) {
        Illuminazione il = il_;
        il.termico = &termica_ora_;
        il.visibilita = 30000.0;
        il.dinamiche.clear();
        il.stelle = il.luna_su = il.sole_disco = il.ombre_rilievo = false;
        il.ombre_modelli = il.rosso = 0.0;
        il.nubi = meteo_ora_.strati;
        resa_->disegna(fuori, cam, il);
        using MT = ModelloTermico;
        const double tempo = static_cast<double>(passi_) / 60.0;
        mondo_sul_suolo(fuori, cam, il.visibilita, t_mondo);
        mondo_modelli(fuori, cam, t_mondo);
        if (!istanze_celle_.empty()) resa_->disegna_istanze(fuori, cam, istanze_celle_, 0.0);
        if (difesa_) resa_->disegna_istanze(fuori, cam, scaldate(difesa_->istanze(), MT::lamiera, -1.0, 10.0), tempo);
        if (!esche_istanze_.empty()) resa_->disegna_istanze(fuori, cam, scaldate(esche_istanze_, MT::lamiera, 0.0, 0.0), 0.0);
        if (colonne_) resa_->disegna_istanze(fuori, cam, scaldate(colonne_->istanze(), MT::corazza, 40.0, 10.0), tempo);
        resa_->disegna_istanze(fuori, cam, scaldate(istanze_luoghi(), MT::cemento, 3.0, 10.0), tempo);
        if (!squadre_vive_.empty()) resa_->disegna_istanze(fuori, cam, scaldate(squadre_vive_, MT::lamiera, 15.0, 5.0), tempo);
        // il guadagno: media ± 2σ, mai meno di una finestra di 4 K (come la torretta, senza il retino del suo rivelatore)
        double somma = 0.0, somma2 = 0.0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const double q = ResaTermica::gradi(fuori.riga(y)[x]);
                somma += q, somma2 += q * q;
            }
        const double n = static_cast<double>(w) * h, media = somma / n, sigma = std::sqrt(std::max(somma2 / n - media * media, 0.0));
        const double basso = media - 2.0 * std::max(sigma, 1.0), largo = 4.0 * std::max(sigma, 1.0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                g[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] =
                    static_cast<std::uint8_t>(std::lround(std::clamp((ResaTermica::gradi(fuori.riga(y)[x]) - basso) / largo, 0.0, 1.0) * 15.0));
    } else {
        disegna_mondo(fuori, cam);
        // la luminanza della palette di adesso, riportata al bianco del fosforo come il ФКП; l'esposizione la regola la macchina, fino a quattro
        // volte (due diaframmi, STIMA): di notte resta nero
        const double bianco = std::max(luminanza_[static_cast<std::size_t>(blocco::AMBRA + 7)], 1e-6);
        double massimo = 0.0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) massimo = std::max(massimo, luminanza_[fuori.riga(y)[x]] / bianco);
        const double guadagno = std::clamp(0.9 / std::max(massimo, 1e-6), 1.0, 4.0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                g[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] =
                    static_cast<std::uint8_t>(std::lround(std::clamp(luminanza_[fuori.riga(y)[x]] / bianco * guadagno, 0.0, 1.0) * 15.0));
    }
    std::swap(resa_, resa_rakurs_);
    il_ = luce;
    (void)r;
    return g;
}

FotogrammaRakurs VoloProva::fotogramma_rakurs(SensoreRakurs s, bool con_immagine, bool con_oggetti) {
    const DatiRakurs& d = dati_rakurs_;
    const DatiFkp& df = dati_fkp();
    const bool obl = s == SensoreRakurs::obliqua, ir = s == SensoreRakurs::ir;
    const DatiRakurs::Pellicola& p = obl ? d.obliqua : d.panoramica;
    FotogrammaRakurs f;
    f.sensore = s;
    f.t = static_cast<double>(passi_) / 60.0;
    f.passo = passi_;
    f.x = posa_.x, f.y = posa_.y, f.quota_m = posa_.z, f.prua = posa_.prua;
    f.quota_suolo_m = posa_.z - terreno_.quota(posa_.x, posa_.y);
    f.lato = obl ? rakurs_.lato : 0;
    if (s == SensoreRakurs::elint) return f;
    const double dep = p.depressione_deg * G;
    // l'asse: la panoramica e l'IR in giù col prisma che segue prua e beccheggio; l'obliqua fissa sulla cellula
    const auto asse = [&](const Posa& a) -> std::array<double, 3> {
        if (obl) return corpo_a_mondo(a.prua, a.becc, a.rollio, {0.0, rakurs_.lato * std::cos(dep), std::sin(dep)});
        const double b = std::max(a.becc - 90.0, -89.5) * G, pr = a.prua * G;
        return {std::sin(pr) * std::cos(b), std::cos(pr) * std::cos(b), std::sin(b)};
    };
    const auto d1 = asse(posa_), d0 = asse(posa_prec_);
    const std::array<double, 3> o{posa_.x, posa_.y, posa_.z - 1.0}, o0{posa_prec_.x, posa_prec_.y, posa_prec_.z - 1.0};
    const double dt = 1.0 / 60.0;
    const auto& st = aereo_.stato();
    const auto v = aereo_.verso_mondo({st.u, st.v, st.w});
    const double v_suolo = std::hypot(v[0], v[1]), h = std::max(f.quota_suolo_m, 1.0);
    f.vh = v_suolo / h;
    double rot2 = 0.0;
    for (int k = 0; k < 3; ++k) rot2 += (d1[static_cast<std::size_t>(k)] - d0[static_cast<std::size_t>(k)]) * (d1[static_cast<std::size_t>(k)] - d0[static_cast<std::size_t>(k)]);
    const double rot = std::sqrt(rot2) / dt;   // rad/s, il rateo dell'asse
    f.rateo_deg_s = rot / G;
    // la compensazione del moto in avanti; oltre vh_max non tiene dietro
    const double comp = ir ? 0.0 : p.compensazione * (p.vh_max > 0.0 && f.vh > p.vh_max ? p.vh_max / f.vh : 1.0);
    const double ifov = d.ir.ifov_mrad * 1e-3;
    const double buco_ir = std::max(0.0, v_suolo / d.ir.righe_s - ifov * h);   // fra due righe resta un buco: lo scorrimento oltre lo specchio
    const auto mosso_verso = [&](double x, double y, double z, double dist) {
        if (ir) return buco_ir + rot / d.ir.righe_s * dist;
        const double n1 = std::max(dist, 1.0), n0 = std::max(std::sqrt((x - o0[0]) * (x - o0[0]) + (y - o0[1]) * (y - o0[1]) + (z - o0[2]) * (z - o0[2])), 1.0);
        double w2 = 0.0;
        for (int k = 0; k < 3; ++k) {
            const double c = k == 0 ? x : k == 1 ? y : z;
            const double u1 = (c - o[static_cast<std::size_t>(k)]) / n1, u0 = (c - o0[static_cast<std::size_t>(k)]) / n0;
            const double q = (u1 - u0) * (1.0 - comp) - (d1[static_cast<std::size_t>(k)] - d0[static_cast<std::size_t>(k)]);
            w2 += q * q;
        }
        return std::sqrt(w2) / dt * p.posa_s * dist;
    };
    const auto grd_perp = [&](double dist) { return ir ? grd_righe(dist, d.ir.ifov_mrad) : grd_pellicola(dist, p.focale_mm, p.linee_mm); };
    using MT = ModelloTermico;
    const double t_mezzo = termico_.temperatura(MT::lamiera, cielo_ora_);   // la scena dell'IR: quanto un mezzo fermo si stacca dal suolo
    const double q_min = ir ? d.ir.quota_min : p.quota_min, q_max = ir ? d.ir.quota_max : p.quota_max;
    if (f.quota_suolo_m < q_min || f.quota_suolo_m > q_max) f.difetti |= D_QUOTA;
    if (!ir && !obl && f.vh > p.vh_max) f.difetti |= D_VH;
    if (ir && f.vh > ifov * d.ir.righe_s) f.difetti |= D_VH;
    if (obl && f.rateo_deg_s > p.rateo_max_deg_s) f.difetti |= D_RATEO;
    const auto centro = punto_a_terra(o, d1);
    if (centro) {
        const auto& c = *centro;
        f.cx = c[0], f.cy = c[1];
        f.distanza_m = std::sqrt((c[0] - o[0]) * (c[0] - o[0]) + (c[1] - o[1]) * (c[1] - o[1]) + (c[2] - o[2]) * (c[2] - o[2]));
        f.depressione_gradi = std::asin(std::clamp(-d1[2], -1.0, 1.0)) / G;
        f.lux = lux_a(c[0], c[1], c[2]);
        f.grd_perp_m = grd_perp(f.distanza_m);
        f.grd_suolo_m = grd_suolo(f.grd_perp_m, f.depressione_gradi);
        f.mosso_m = mosso_verso(c[0], c[1], c[2], f.distanza_m);
        f.contrasto = ir ? contrasto_zima(c[0], c[1], f.distanza_m, t_mezzo) : contrasto_pellicola(c[0], c[1], f.distanza_m, p.lux_min);
        f.grd_m = grd_efficace(std::sqrt(f.grd_perp_m * f.grd_suolo_m), f.mosso_m, f.contrasto, df);
        f.grado = grado_leggibilita(f.grd_m, df);
        const bool nube = !meteo_ora_.strati.empty() && nube_fra(o[0], o[1], o[2], c[0], c[1], c[2]);
        if (nube) f.difetti |= D_NUBE;
        if (!ir && f.lux < p.lux_min) f.difetti |= D_LUCE;
        if (!nube && !(f.difetti & D_LUCE) && f.contrasto < (ir ? CONTRASTO_TERMICO : CONTRASTO_FOSCHIA)) f.difetti |= ir ? D_TERMICO : D_FOSCHIA;
        if (f.mosso_m > f.grd_perp_m) f.difetti |= D_MOSSO;
    } else {
        f.cielo = true;
        f.difetti |= D_QUOTA;
    }
    if (!con_immagine && !con_oggetti) return f;
    // la camera: la stampa e gli oggetti dentro. Panoramica e IR: ±utile di traverso, l'alto del fotogramma in avanti
    const int w = ir ? d.ir.w : p.w, hh = ir ? d.ir.h : p.h;
    const double campo = obl ? p.campo_deg : 2.0 * (ir ? d.ir.utile_deg : p.utile_deg);
    const Camera cam = obl ? Camera({o[0], o[1], o[2]}, std::atan2(d1[0], d1[1]) / G, std::asin(std::clamp(d1[2], -1.0, 1.0)) / G, 0.0, {0, 0, w, hh}, campo)
                           : Camera({o[0], o[1], o[2]}, posa_.prua, std::max(posa_.becc - 90.0, -89.5), 0.0, {0, 0, w, hh}, campo);
    f.camera = obl ? CameraScatto{o[0], o[1], o[2], std::atan2(d1[0], d1[1]) / G, std::asin(std::clamp(d1[2], -1.0, 1.0)) / G, campo, true}
                   : CameraScatto{o[0], o[1], o[2], posa_.prua, std::max(posa_.becc - 90.0, -89.5), campo, true};   // 1.4.0: per il tavolo
    if (con_immagine) {
        f.w = w, f.h = hh;
        f.grigi = rakurs_immagine(cam, ir, w, hh, termico_.temperatura(MT::cemento, cielo_ora_));
    }
    if (!con_oggetti || !centro) return f;
    // gli oggetti, come nel ФКП: chi sta nel riquadro, non coperto dal terreno, con la lettura della sua coppia di linee
    const double raggio = std::min(df.raggio_max_m, obl ? copertura_obliqua(f.distanza_m, p.campo_deg) * 0.75 : f.quota_suolo_m * std::tan(campo * 0.5 * G) * 1.2 + 200.0);
    const std::vector<PezzoVisto> dentro = pezzi_nel_riquadro(cam, w, hh, campo, centro, raggio);
    std::vector<std::array<double, 2>> reti;
    for (const PezzoVisto& q : dentro)
        if (q.rete) reti.push_back({q.x, q.y});
    for (const PezzoVisto& q : dentro) {
        if (q.rete) continue;
        ++f.oggetti_tutti;
        if (static_cast<int>(f.oggetti.size()) >= df.oggetti_max) continue;
        OggettoFkp ob;
        ob.nome = q.nome, ob.x = q.x, ob.y = q.y, ob.z = q.z, ob.esca = q.esca, ob.relitto = q.relitto;
        ob.u = q.sx, ob.v = q.sy, ob.px_m = q.px_m, ob.chi = q.chi, ob.modello = q.modello ? q.modello->nome : std::string{};   // 1.4.0
        const ClasseFkp& cl = df.classe(q.modello ? q.modello->nome : q.nome, q.modello ? q.modello->categoria : std::string{}, q.marcia);
        ob.classe = cl.nome;
        double dim = 0.0;
        if (q.modello && q.modello->vertici.size() >= 3) {
            float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
            for (std::size_t i = 0; i + 2 < q.modello->vertici.size(); i += 3)
                for (int k = 0; k < 3; ++k) lo[k] = std::min(lo[k], q.modello->vertici[i + static_cast<std::size_t>(k)]), hi[k] = std::max(hi[k], q.modello->vertici[i + static_cast<std::size_t>(k)]);
            dim = std::max(0.0, static_cast<double>(std::min({hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]})));
        }
        if (q.mezzo >= 0 && colonne_ && dim <= 0.0) dim = colonne_->mezzi()[static_cast<std::size_t>(q.mezzo)].dimensione_m;
        ob.dimensione_m = dim;
        for (const auto& rr : reti)
            if (std::hypot(rr[0] - q.x, rr[1] - q.y) <= df.rete_m) ob.mimetizzato = true;
        const double z = q.z + std::min(dim, 2.0) * 0.5;
        ob.distanza_m = std::sqrt((q.x - o[0]) * (q.x - o[0]) + (q.y - o[1]) * (q.y - o[1]) + (z - o[2]) * (z - o[2]));
        bool coperto = false;
        for (double sp = 50.0; sp < ob.distanza_m - 40.0 && !coperto; sp += 25.0) {
            const double a = sp / ob.distanza_m;
            coperto = o[2] + (z - o[2]) * a < terreno_.quota(o[0] + (q.x - o[0]) * a, o[1] + (q.y - o[1]) * a);
        }
        ob.mosso_m = mosso_verso(q.x, q.y, z, ob.distanza_m);
        if (coperto) {
            ob.contrasto = 0.0;
        } else if (ir) {
            double t = termico_.temperatura(MT::cemento, cielo_ora_) + 3.0;
            if (q.mezzo >= 0 && colonne_) t = termico_.temperatura(MT::corazza, cielo_ora_) + (colonne_->mezzi()[static_cast<std::size_t>(q.mezzo)].distrutto ? 10.0 : 40.0);
            else if (q.termico == 0 && difesa_) {
                for (const Istanza& i : difesa_->istanze())
                    if (std::hypot(i.x - q.x, i.y - q.y) < 3.0) t = termico_.temperatura(MT::lamiera, cielo_ora_) + caldo_del_sito(i);
            } else if (q.termico == 1) t = termico_.temperatura(MT::lamiera, cielo_ora_) + (q.relitto ? 10.0 : 0.0);
            ob.contrasto = contrasto_zima(q.x, q.y, ob.distanza_m, t);
        } else {
            ob.contrasto = contrasto_pellicola(q.x, q.y, ob.distanza_m, p.lux_min, q.mezzo >= 0);
        }
        ob.grd_m = grd_efficace(grd_perp(ob.distanza_m), ob.mosso_m, ob.contrasto, df);
        ob.lettura = lettura_oggetto(dim, ob.grd_m, cl, ob.mimetizzato, df);
        f.oggetti.push_back(std::move(ob));
    }
    return f;
}

void VoloProva::disegna_strisce_rakurs(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t pieno, std::uint8_t bordo) const {
    const auto& v = rakurs_.strisce;
    const auto bordi = [&](const StrisciaRakurs& q, int& lx, int& ly, int& rx, int& ry) {
        const double p = q.prua * G, c = std::cos(p), s = std::sin(p);   // la destra della prua: (cos, −sin)
        schermo(q.x + q.da_m * c, q.y - q.da_m * s, lx, ly);
        schermo(q.x + q.a_m * c, q.y - q.a_m * s, rx, ry);
    };
    for (std::size_t i = 1; i < v.size(); ++i) {
        const StrisciaRakurs& b = v[i];
        // il tratto prima dello stesso sensore: i tre sensori a pellicola si alternano, quindi sta al più tre righe indietro
        const StrisciaRakurs* a = nullptr;
        for (std::size_t j = i; j-- > 0 && j + 4 > i;)
            if (v[j].sensore == b.sensore) {
                a = &v[j];
                break;
            }
        if (!a || b.t - a->t > 2.0 * STRISCIA_S + 1e-6) continue;
        int alx, aly, arx, ary, blx, bly, brx, bry;
        bordi(*a, alx, aly, arx, ary);
        bordi(b, blx, bly, brx, bry);
        if (a->buona() && b.buona()) {
            // piena: tante linee di traverso quante ne servono a non lasciare buchi
            const int n = std::min(2 * std::max({std::abs(blx - alx), std::abs(bly - aly), std::abs(brx - arx), std::abs(bry - ary)}) + 2, 800);
            for (int k = 0; k <= n; ++k) {
                const double u = static_cast<double>(k) / n;
                t.linea(alx + static_cast<int>(std::lround((blx - alx) * u)), aly + static_cast<int>(std::lround((bly - aly) * u)),
                        arx + static_cast<int>(std::lround((brx - arx) * u)), ary + static_cast<int>(std::lround((bry - ary) * u)), pieno);
            }
            t.linea(alx, aly, blx, bly, bordo);
            t.linea(arx, ary, brx, bry, bordo);
        } else if (static_cast<long long>(std::floor(b.t / STRISCIA_S)) % 2 == 0) {
            // tratteggiata: i due bordi, un tratto sì e uno no
            t.linea(alx, aly, blx, bly, bordo);
            t.linea(arx, ary, brx, bry, bordo);
        }
    }
}

// --- la pagina RIC (docs/05 §4.1), sulla griglia 128×90 ---
void VoloProva::pagina_ric() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    // in negativo: gli avvisi (LUCE, RCS)
    auto negativo = [&](int x, int y, const std::string& s, Allinea al = Allinea::destra) {
        const int w = fosforo_.misura(s) + 2, x0 = al == Allinea::destra ? x - w + 1 : x - 1;
        t.rettangolo_pieno(x0, y - 1, w, 9, static_cast<std::uint8_t>(C + 7));
        fosforo_.disegna(t, x0 + 1, y, s, static_cast<std::uint8_t>(C));
    };
    t.riempi(static_cast<std::uint8_t>(C));
    if (!rakurs_a_bordo()) {
        scrivi(64, 40, "NESSUN RAKURS", 6, Allinea::centro);
        return;
    }
    const DatiRakurs& d = dati_rakurs_;
    const StatoRakurs& r = rakurs_;
    const bool corrente = avionica_.bus();
    // lo stato di ogni sensore: PRONTO, RIPR (in ripresa), FINITO, SPENTO; i fotogrammi o i minuti che restano; il primo difetto della ripresa
    for (int k = 0; k < SENSORI_RAKURS; ++k) {
        const auto s = static_cast<SensoreRakurs>(k);
        const int y = 2 + 9 * k;
        const int resta = rakurs_rimasti(s);
        std::string stato = !corrente ? "SPENTO" : resta <= 0 ? "FINITO" : r.ripresa[si(s)] && (s == SensoreRakurs::elint || r.finestrelle >= 1.0) ? "RIPR" : r.scelto[si(s)] ? (r.automatico ? "AUTO" : "ATTESA") : "PRONTO";
        std::string nome = sigla_sensore(s);
        if (s == SensoreRakurs::obliqua) nome += r.lato > 0 ? " D" : " S";
        scrivi(4, y, nome, r.scelto[si(s)] ? 7 : 5);
        scrivi(40, y, stato, stato == "RIPR" ? 7 : 5);
        std::string q;
        if (s == SensoreRakurs::ir) q = minuti_secondi(resta);
        else if (s == SensoreRakurs::elint) q = std::to_string(resta / 3600) + "H" + (resta % 3600 / 60 < 10 ? "0" : "") + std::to_string(resta % 3600 / 60);
        else q = std::to_string(resta);
        scrivi(124, y, q, 6, Allinea::destra);
        if (r.scelto[si(s)] && r.difetti[si(s)] && s != SensoreRakurs::elint) {
            std::string dif = difetti_testo(r.difetti[si(s)]);
            if (const auto v = dif.find(','); v != std::string::npos) dif = dif.substr(0, v) + "+";
            negativo(96, y, dif);
        }
    }
    // le finestrelle e l'avviso della firma
    const std::string fin = r.finestrelle >= 1.0 ? "FIN APERTE" : r.finestrelle <= 0.0 ? "FIN CHIUSE" : "FIN IN MOTO";
    scrivi(4, 38, fin, r.finestrelle > 0.0 ? 7 : 5);
    if (r.finestrelle > 0.0) negativo(124, 38, "RCS X" + numero(d.rcs_inferiore, 1));
    // la barra V/H: la zona buona piena, quella del mosso a tratteggio (per l'IR il limite dello specchio, per la panoramica la compensazione);
    // per l'obliqua il rateo
    {
        const auto& st = aereo_.stato();
        const auto v = aereo_.verso_mondo({st.u, st.v, st.w});
        const double h = std::max(st.z - terreno_.quota(st.x, st.y), 1.0), vh = std::hypot(v[0], v[1]) / h;
        const double limite = r.scelto[si(SensoreRakurs::ir)] && !r.scelto[si(SensoreRakurs::panoramica)] ? d.ir.ifov_mrad * 1e-3 * d.ir.righe_s : d.panoramica.vh_max;
        const double fondo = 2.0 * limite;
        scrivi(4, 47, "V/H", 6);
        const int x0 = 24, w = 60, xl = x0 + static_cast<int>(w * limite / fondo);
        t.rettangolo_pieno(x0, 48, xl - x0, 5, static_cast<std::uint8_t>(C + 4));
        for (int x = xl; x < x0 + w; x += 3) t.linea_verticale(x, 48, 52, static_cast<std::uint8_t>(C + 4));
        t.cornice(x0 - 1, 47, w + 2, 7, static_cast<std::uint8_t>(C + 5));
        const int xv = x0 + std::clamp(static_cast<int>(w * vh / fondo), 0, w - 1);
        t.linea_verticale(xv, 45, 55, static_cast<std::uint8_t>(C + 7));
        if (r.scelto[si(SensoreRakurs::obliqua)]) {
            const double rateo = fotogramma_rakurs(SensoreRakurs::obliqua, false, false).rateo_deg_s;
            scrivi(124, 47, "R" + numero(std::min(rateo, 9.9), 1), rateo > d.obliqua.rateo_max_deg_s ? 7 : 5, Allinea::destra);
        } else {
            scrivi(124, 47, numero(std::min(vh, 9.9), 1), 5, Allinea::destra);
        }
    }
    // la luce: il Sole e la Luna; «LUCE» in negativo sotto la soglia della macchina scelta più esigente
    {
        scrivi(4, 56, "SOL " + numero(sole_el_, 0) + " LUN " + numero(luna_.el_gradi, 0), 6);
        double soglia = -1.0;
        if (r.scelto[si(SensoreRakurs::obliqua)]) soglia = d.obliqua.lux_min;
        else if (r.scelto[si(SensoreRakurs::panoramica)]) soglia = d.panoramica.lux_min;
        const auto& st = aereo_.stato();
        if (soglia > 0.0 && lux_a(st.x, st.y, terreno_.quota(st.x, st.y)) < soglia) negativo(124, 56, "LUCE");
    }
    // il prossimo punto da riprendere, se il piano ne ha
    if (const int k = rakurs_prossimo(); k >= 0) {
        const Punto& q = rotta_[static_cast<std::size_t>(k)];
        const auto& st = aereo_.stato();
        scrivi(4, 65, "PROSS " + q.nome + " " + numero(std::hypot(q.x - st.x, q.y - st.y) / 1000.0, 1) + " KM", 6);
    } else {
        scrivi(4, 65, "NESSUN PUNTO B", 4);
    }
    // l'ELINT: solo il radar e il lato, senza posizione (R11)
    if (r.scelto[si(SensoreRakurs::elint)]) {
        const auto sentiti = elint_recenti();
        // una riga sola, il più recente; gli altri si contano (in fondo stanno le scritte dei tasti)
        if (sentiti.empty()) scrivi(4, 74, "ELI: NIENTE", 4);
        else {
            const RigaElint& e = sentiti.front();
            const std::string reg = e.regime == "CONTINUA" ? "CW" : e.regime == "BASSA" ? "BAS" : "MED";
            scrivi(4, 74, numero(e.f_ghz, 1) + "G " + reg + (sentiti.size() > 1 ? " +" + std::to_string(sentiti.size() - 1) : std::string()), 7);
            scrivi(124, 74, e.lato > 0 ? "DESTRA" : "SINISTRA", 7, Allinea::destra);
        }
    }
}

}  // namespace prizrak
