// Il cannone GSh-301 nel volo (nodo 79, regola cannone_079; docs/08_progetto_puntamento_e_cannone.md §4, §5.1, §5.2, §5.6, §6, §7 e la riga 79 del
// §8). Il modello dell'arma è in app/cannone.*: qui il grilletto, lo sportello coi suoi guasti e la sua resistenza, il rinculo, i proietti del
// nodo 73 nel mondo con gli effetti del nodo 74, la mira, la vampata e il rumore per chi guarda e ascolta, le prove, l'HUD e la pagina ARMA.
// Tutto al livello di gioco del piano 07 §2: la mira è una marca fatta volando il proietto del gioco, come l'indice di sgancio fa con la bomba;
// ПР, ОТВ e la pausa sono stato e si calcolano nel passo, croce, дорожка e marca si calcolano nel disegno, che non tocca niente.
// Con la regola spenta niente di qui gira: il grilletto apre lo sportello e dice «NON COLLEGATO», come alla 0.78.

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;

using V = std::array<double, 3>;
double punto(const V& a, const V& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double norma(const V& a) { return std::sqrt(punto(a, a)); }
V meno(const V& a, const V& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }

// v ruotato attorno all'asse k (non per forza unitario) dell'angolo |k|·t: Rodrigues
V ruota(const V& v, const V& om, double t) {
    const double w = norma(om);
    if (w * t < 1e-12) return v;
    const V k{om[0] / w, om[1] / w, om[2] / w};
    const double c = std::cos(w * t), s = std::sin(w * t), kv = punto(k, v);
    const V kxv{k[1] * v[2] - k[2] * v[1], k[2] * v[0] - k[0] * v[2], k[0] * v[1] - k[1] * v[0]};
    return {v[0] * c + kxv[0] * s + k[0] * kv * (1.0 - c), v[1] * c + kxv[1] * s + k[1] * kv * (1.0 - c), v[2] * c + kxv[2] * s + k[2] * kv * (1.0 - c)};
}

// la frazione del segmento a → b dove entra nella sfera; fuori da [0, 1]: non la tocca
double entra_nella_sfera(const V& a, const V& b, const V& c, double r) {
    const V d = meno(b, a), m = meno(a, c);
    const double dd = punto(d, d);
    if (dd < 1e-12) return punto(m, m) <= r * r ? 0.0 : 2.0;
    const double mm = punto(m, m) - r * r;
    if (mm <= 0.0) return 0.0;
    const double md = punto(m, d), disc = md * md - dd * mm;
    if (disc < 0.0) return 2.0;
    const double f = (-md - std::sqrt(disc)) / dd;
    return f >= 0.0 && f <= 1.0 ? f : 2.0;
}

bool esplosivo(TipoColpo t) { return t != TipoColpo::bt; }
}  // namespace

const char* VoloProva::lettera_sorgente(SorgenteDistanza s) {
    static constexpr const char* L[6] = {"Р", "Л", "Л", "В", "Б", "С"};
    return L[static_cast<int>(s)];
}

const char* VoloProva::nome_sorgente_distanza(SorgenteDistanza s) {
    static constexpr const char* N[6] = {"RADAR", "LASER IRST", "LASER TORR.", "QUOTA", "BASE", "FISSA"};
    return N[static_cast<int>(s)];
}

void VoloProva::prepara_cannone() {
    proietti_ = Proietti{};
    colpi_in_volo_.clear();
    proietti_prima_.clear();
    mira_ = {};
    guasto_sportello_ = GuastoSportello::nessuno;
    sportello_danneggiato_ = false;
    cd_sportello_ = 0.0;
    sportello_ghiaccio_s_ = 0.0;
    sportello_fermo_prima_ = true, sportello_detto_ = false;
    massa_uscita_kg_ = 0.0;
    vampata_fino_s_ = -1e9;
    raffica_vista_ = raffica_sentita_ = false;
    traccianti_in_volo_ = 0;
    rapporto_ = {};
    colpi_arrivati_.clear();
    proietti_a_terra_.clear();
    colpi_aerei_.clear();
    bersagli_aria_.clear();
    if (!cannone_dati_) return;
    for (std::size_t i = 0; i < 4; ++i) tipo_proietto_[i] = proietti_.tipo(dati_colpi_[i].get());
    DatiCannone d = dati_cannone_;
    if (!regole_.guasti_avionica) d.p_mancata = d.p_inceppato = d.p_vibrazioni = d.p_usura_sportello = 0.0;   // la regola dei guasti vale anche qui
    cannone_.imposta(d, seme_sortita_ ^ 0x0790'C477ull, baie_dati_ ? carico_montato_.colpi : 0, carico_montato_.nastro);
    // l'usura dello sportello: un guasto per sortita, raro (08 §4.5, STIMA)
    if (regole_.cannone_079 && cannone_.estrai(Cannone::c_sportello) < d.p_usura_sportello)
        guasto_sportello_ = static_cast<GuastoSportello>(1 + std::min(2, static_cast<int>(3.0 * cannone_.estrai(Cannone::c_sportello_quale))));
}

std::array<double, 3> VoloProva::volata() const {
    const auto& s = aereo_.stato();
    const auto o = aereo_.verso_mondo(dati_cannone_.volata_m);
    return {s.x + o[0], s.y + o[1], s.z + o[2]};
}

std::optional<std::array<double, 3>> VoloProva::prova_corpo_del_mondo(double x, double y, double raggio) {
    if (!mondo_) return std::nullopt;
    mondo_->corpi_vicini(x, y, raggio, vicini_mondo_);
    std::optional<std::array<double, 3>> r;
    double meglio = 0.0;
    for (const auto& c : vicini_mondo_)
        if (c.modello && static_cast<double>(c.alto) * c.largo > meglio && c.alto > 4.0f) {
            meglio = static_cast<double>(c.alto) * c.largo;
            r = std::array<double, 3>{c.x, c.y, static_cast<double>(c.z)};
        }
    return r;
}

int VoloProva::colpi_su_aereo(int id) const {
    const auto it = colpi_aerei_.find(id);
    return it == colpi_aerei_.end() ? 0 : it->second;
}

std::uint64_t VoloProva::impronta_cannone() const {
    std::uint64_t h = cannone_.impronta();
    const auto mischia = [&h](double v) { h = (h ^ std::bit_cast<std::uint64_t>(v)) * 1099511628211ull; };
    for (const auto& c : proietti_.colpi()) mischia(c.x), mischia(c.y), mischia(c.z), mischia(c.vx), mischia(c.vy), mischia(c.vz);
    for (const auto& c : colpi_arrivati_) mischia(c.x), mischia(c.y), mischia(c.z), mischia(static_cast<double>(c.su));
    mischia(sportello_), mischia(massa_uscita_kg_), mischia(static_cast<double>(guasto_sportello_));
    mischia(static_cast<double>(rapporto_.su_mezzi + 16 * rapporto_.su_aerei + 256 * rapporto_.su_corpi));
    return h;
}

// --- lo sportello (08 §4.5) ---

void VoloProva::passo_sportello(bool vuole, double dt) {
    const DatiCannone& d = cannone_.dati();
    bool apre = vuole;
    if (guasto_sportello_ == GuastoSportello::bloccato_chiuso) apre = false;
    if (guasto_sportello_ == GuastoSportello::bloccato_aperto && sportello_ >= 1.0) apre = true;   // una volta aperto resta così fino alla fine
    const bool prova = apre && sportello_ <= 0.0;
    if (prova) {
        // il ghiaccio: sopra i 2 mm può non aprirsi alla prima; un secondo dopo riprova (STIMA)
        bool tenta = sportello_fermo_prima_;
        if (sportello_ghiaccio_s_ > 0.0) {
            sportello_ghiaccio_s_ -= dt;
            if (sportello_ghiaccio_s_ > 0.0) apre = false;
            else tenta = true;
        }
        if (apre && tenta && ghiaccio_mm_ > d.ghiaccio_mm && cannone_.estrai(Cannone::c_ghiaccio) < d.p_ghiaccio) {
            sportello_ghiaccio_s_ = 1.0;
            apre = false;
            annota("SPORTELLO: GHIACCIO, NON SI APRE. RIPROVA");
        }
    }
    sportello_fermo_prima_ = !prova;
    const double tempo = guasto_sportello_ == GuastoSportello::lento ? d.sportello_lento_s : SPORTELLO_S;
    if (avionica_.bus()) sportello_ = std::clamp(sportello_ + (apre ? dt : -dt) / tempo, 0.0, 1.0);
    // chi lo vuole aperto e non lo ottiene lo sente dire, una volta
    if (vuole && !apre && guasto_sportello_ == GuastoSportello::bloccato_chiuso && !sportello_detto_) {
        sportello_detto_ = true;
        voce_.chiedi(Frase::sportello_bloccato, static_cast<double>(passi_) / 60.0);
        annota("SPORTELLO BLOCCATO CHIUSO: IL CANNONE NON SPARA");
    }
    if (!vuole && guasto_sportello_ == GuastoSportello::bloccato_aperto && sportello_ >= 1.0 && !sportello_detto_) {
        sportello_detto_ = true;
        voce_.chiedi(Frase::sportello_bloccato, static_cast<double>(passi_) / 60.0);
        annota("SPORTELLO BLOCCATO APERTO: FIRMA E RESISTENZA FINO AL RIENTRO");
    }
    if (sportello_ > 0.0) rapporto_.sportello_aperto_s += dt;
    // la resistenza: ΔCdA per quanto è aperto, sulla superficie alare (08 §4.5, STIMA)
    const double cd = d.sportello_cda_m2 / aereo_.dati().superficie * sportello_;
    if (cd != cd_sportello_) {
        aereo_.aggiungi_resistenza(cd - cd_sportello_);
        cd_sportello_ = cd;
    }
}

void VoloProva::sportello_colpito() {
    if (guasto_sportello_ != GuastoSportello::nessuno) return;
    sportello_danneggiato_ = true;
    guasto_sportello_ = static_cast<GuastoSportello>(1 + std::min(2, static_cast<int>(3.0 * cannone_.estrai(Cannone::c_sportello_quale))));
    sportello_detto_ = false;
    annota("SCHEGGE NELLO SPORTELLO DEL CANNONE");
}

// --- il passo ---

void VoloProva::passo_cannone(const ComandiBanco& c, double dt) {
    const double ora = static_cast<double>(passi_) / 60.0;
    const DatiCannone& d = cannone_.dati();
    const bool puo = armamento_ && !aereo_.a_terra() && vpu_pronto() && sportello_ >= 1.0 && avionica_.bus() && !schianto_;
    // la logica del sistema di tiro sta nel calcolatore: senza, niente 3 s fra le raffiche, niente 3/4 e niente pausa a canna calda
    const bool logica = avionica_.funziona(Avionica::calcolatore);
    const Cannone::Esito e = cannone_.passo(dt, c.grilletto, puo, static_cast<ModoCannone>(std::clamp(modo_cannone_, 0, 2)), logica);
    const bool consumato = colpi_consumati_ != cannone_.sparati();
    colpi_consumati_ = cannone_.sparati();
    if (consumato && !e.sparato) applica_carico();   // una mancata accensione o il colpo esploso in camera: la cartuccia non è più intera
    Aereo::ForzaEsterna f;
    if (e.sparato) {
        colpo_partito(e);
        // il rinculo (33 §5.4): l'impulso del proietto e del gas, m·v0 + β·m_carica·v0, dato in questo passo lungo l'asse della canna, col suo
        // braccio dal baricentro: a muso a sinistra e un poco a cabrare. Il fly-by-wire lo sente dopo, dai suoi giroscopi
        const DatiArma& p = *dati_colpi_[static_cast<std::size_t>(e.tipo)];
        const double impulso = p.massa * p.v0 + d.beta_gas * d.carica_kg * p.v0, forza = impulso / dt;
        rapporto_.rinculo_n_s += impulso;
        f.attiva = true;
        f.fx = -forza;
        f.m = -d.volata_m[2] * forza;
        f.n = d.volata_m[1] * forza;
    }
    if (f.attiva || aereo_.forza_esterna().attiva) aereo_.forza_esterna(f);
    if (e.mancata) annota(e.fermo_per_mancate ? "CANNONE FERMO: TROPPE MANCATE ACCENSIONI" : "CANNONE: MANCATA ACCENSIONE, RIARMATO");
    if (e.inceppato) annota("CANNONE: NASTRO INCEPPATO, FERMO FINO AL RIENTRO");
    if (e.pausa_iniziata) {
        voce_.chiedi(Frase::cannone_pausa, ora);
        annota("CANNONE: PAUSA AUTOMATICA DI " + numero(cannone_.pausa_s(), 1) + " S, CANNA A " + numero(cannone_.indice(), 0));
    }
    if (e.caldo) voce_.chiedi(Frase::cannone_caldo, ora);
    if (e.acqua_finita) {
        voce_.chiedi(Frase::acqua_finita, ora);
        annota("CANNONE: ACQUA FINITA");
    }
    if (e.un_quarto) voce_.chiedi(Frase::munizioni_quarto, ora);
    if (e.vibrazioni) {
        // le scosse di una raffica lunga: un apparato a tratti (08 §4.2)
        static constexpr Avionica::Apparato QUALI[8] = {Avionica::hud, Avionica::mfd_sinistro, Avionica::mfd_destro, Avionica::radioaltimetro, Avionica::doppler, Avionica::spo15, Avionica::rsbn, Avionica::ark};
        avionica_.colpisci(QUALI[std::min(7, static_cast<int>(8.0 * cannone_.estrai(Cannone::c_vibrazioni_quale)))]);
        annota("RAFFICA LUNGA: LE SCOSSE HANNO TOCCATO UN APPARATO");
    }
    if (e.fine_raffica && e.colpi_raffica > 0) {
        ++rapporto_.raffiche;
        annota("CANNONE: RAFFICA DI " + std::to_string(e.colpi_raffica) + " · RESTANO " + std::to_string(cannone_.colpi()) + " · CANNA " + numero(cannone_.indice(), 0));
        segna("RAFFICA");
        // il rumore: chi sta entro la portata la sente (08 §6.1), batterie e colonne NATO
        if (difesa_) {
            std::vector<DifesaAerea::OcchiColonna> chi;
            if (colonne_) {
                const auto& cc = colonne_->colonne();
                for (int i = 0; i < static_cast<int>(cc.size()); ++i) {
                    const auto& col = cc[static_cast<std::size_t>(i)];
                    if (col.fazione != "nato" || col.quanti <= 0 || colonne_->mezzi()[static_cast<std::size_t>(col.primo)].distrutto) continue;
                    const auto q = colonne_->testa(i, ora);
                    chi.push_back({"COLONNA " + col.nome, q[0], q[1], terreno_.quota(q[0], q[1])});
                }
            }
            const auto& s = aereo_.stato();
            if (difesa_->senti_raffica(ora, s.x, s.y, s.z, d.rumore_m, chi) > 0) {
                ++rapporto_.raffiche_sentite;
                rapporto_.sentito = difesa_->chi_ha_sentito();
                prove_.aggiungi(1, ParteProva::nato, ora, "udito:raffica", "una raffica di cannone, sentita da " + rapporto_.sentito.front());
            }
        }
        // i gas di sparo: fuori dal motore per come è messo il cannone (decisione 9), salvo con lo sportello danneggiato
        if (sportello_danneggiato_ && cannone_.estrai(Cannone::c_autoaccensione_motore) < d.p_gas_motore) {
            aereo_.motore_pompaggio(0, 1.5);
            annota("GAS DI SPARO NEL MOTORE SINISTRO: POMPAGGIO");
        }
    }
    if (e.autoaccensione) autoaccensione_cannone();
    passo_proietti(dt);
    firma_cannone();
    if (passi_ % 6 == 0 || e.sparato || c.grilletto) calcola_mira_cannone();
}

void VoloProva::colpo_partito(const Cannone::Esito& e) {
    const auto& s = aereo_.stato();
    const DatiArma& p = *dati_colpi_[static_cast<std::size_t>(e.tipo)];
    const V pos = volata();
    // la linea della canna con lo scarto della dispersione: a destra e in su
    const double n = std::sqrt(1.0 + e.dev_a * e.dev_a + e.dev_b * e.dev_b);
    const V dir = aereo_.verso_mondo({1.0 / n, e.dev_a / n, -e.dev_b / n});
    const V va = aereo_.verso_mondo({s.u, s.v, s.w});
    const auto w = aereo_.vento();
    const int id = proietti_.spara(tipo_proietto_[static_cast<std::size_t>(e.tipo)], pos, {va[0] + w[0] + p.v0 * dir[0], va[1] + w[1] + p.v0 * dir[1], va[2] + p.v0 * dir[2]});
    colpi_in_volo_[id] = {e.numero, e.tipo};
    // il proietto e la carica lasciano l'aereo; bossolo e maglia restano (decisione 6)
    massa_uscita_kg_ += p.massa + cannone_.dati().carica_kg;
    applica_carico();
    ++rapporto_.colpi;
    vampata_fino_s_ = static_cast<double>(passi_) / 60.0 + cannone_.dati().vampata_s;
    // solo per chi guarda e ascolta dalla cabina: il lampo alla volata e il colpo (un campione provvisorio: manca una registrazione del GSh-301)
    lampo(pos[0], pos[1], pos[2], 250.0, 6.0, 0.06);
    if (e.numero % 2 == 1) suono("colpo_metallo", 0.8, 0.55);
}

void VoloProva::autoaccensione_cannone() {
    // 08 §4.2: il colpo in camera esplode per il calore, anche a tiro finito (giugno 1986 [M]). Sportello e struttura della spalla sinistra, a
    // volte il motore sinistro (dossier 27). Il cannone è finito
    const double ora = static_cast<double>(passi_) / 60.0;
    annota("CANNONE: COLPO ESPLOSO IN CAMERA");
    segna("ESPLOSIONE");
    suono("esplosione", 1.0, 1.2);
    const V pos = volata();
    lampo(pos[0], pos[1], pos[2], 400.0, 10.0, 0.3);
    sportello_danneggiato_ = true;
    guasto_sportello_ = sportello_ > 0.5 ? GuastoSportello::bloccato_aperto : GuastoSportello::bloccato_chiuso;
    sportello_detto_ = true;
    voce_.chiedi(Frase::sportello_bloccato, ora);
    struttura_.colpo(ZonaStruttura::ala_int_s, 0.5 + 0.5 * cannone_.estrai(Cannone::c_autoaccensione_t));
    if (cannone_.estrai(Cannone::c_autoaccensione_motore) < 0.3) {   // STIMA: «a volte»
        sistemi_.colpisci(SistemiAereo::Sistema::motore1, aereo_);
        annota("SCHEGGE NEL MOTORE SINISTRO");
    }
}

// --- i proietti nel mondo (08 §4.7) ---

void VoloProva::registra_colpo(int numero, TipoColpo tipo, double x, double y, double z, char su, bool esploso) {
    if (colpi_arrivati_.size() >= 600) colpi_arrivati_.erase(colpi_arrivati_.begin());
    colpi_arrivati_.push_back({numero, tipo, x, y, z, su, esploso});
    switch (su) {
        case 't': ++rapporto_.a_terra; break;
        case 'a': ++rapporto_.in_acqua; break;
        case 'c': ++rapporto_.su_corpi; break;
        case 'm': ++rapporto_.su_mezzi; break;
        case 's': ++rapporto_.su_siti; break;
        case 'v': ++rapporto_.su_aerei; break;
        default: ++rapporto_.persi; break;
    }
    if (su == 'p' || su == 'a' || su == 'v') return;
    if (!esploso) ++rapporto_.inesplosi;
    // a terra restano le prove: frammenti e inesplosi da 30 × 165, a gruppi di cento metri (come i crateri, nello stato del teatro)
    const bool est = lato_colpo(x, y).est;
    if (!est) ++rapporto_.a_ovest;
    for (auto& q : proietti_a_terra_)
        if (std::hypot(q[0] - x, q[1] - y) < 100.0) {
            q[2] += 1.0f;
            return;
        }
    proietti_a_terra_.push_back({static_cast<float>(x), static_cast<float>(y), 1.0f});
}

void VoloProva::scoppio_proietto(TipoColpo tipo, double x, double y, double z, const std::array<double, 3>& vel, Superficie su, double profondita, bool dentro, bool sito) {
    // L'effetto è quello del nodo 74, con la testata del proietto: scoppio e schegge per l'OFZ, il BR scoppia dopo essere entrato. Niente cratere
    // e niente strada interrotta: 49 g non scavano. Il registro non scrive ogni colpo: scrive la raffica e chi è stato colpito
    const DatiArma& d = *dati_colpi_[static_cast<std::size_t>(tipo)];
    const Testata te = Testata::di(d);
    Scoppio074 sc;
    sc.schegge.x = x, sc.schegge.y = y, sc.schegge.z = z;
    const double v = norma(vel);
    if (v > 1.0) sc.schegge.asse = vel;
    sc.schegge.v_asse = v;
    sc.schegge.rho = isa(z).rho;
    sc.schegge.testata = te;
    sc.profondita = profondita, sc.dentro = dentro, sc.superficie = su;
    sc.vx = vel[0], sc.vy = vel[1];
    sc.proietto = true;
    if (su == Superficie::acqua) effetti_.scia(x, y, z + 1.0);
    else effetti_.esplosione(x, y, z, 1.5, su == Superficie::suolo);
    if ((rapporto_.a_terra + rapporto_.su_corpi + rapporto_.su_mezzi + rapporto_.su_siti) % 4 == 0) suono_a("esplosione", x, y, z, 500.0, 0.3);
    lampo(x, y, z, 200.0, 4.0, 0.1);
    impatti_.push_back({x, y, z});
    const ScriviImpatto diario(*this, cannone_.dati().nome, x, y);   // 1.9.0
    raccogli_schermi(x, y, 40.0 * std::cbrt(std::max(te.w_aria, 0.001)));
    // un sito della difesa: solo se il colpo è lì (un proietto in un campo non è una bomba: non libera le armi di nessuno; la raffica sentita
    // mette in allerta, ed è un'altra cosa)
    if (difesa_) {
        bool vicino = sito;
        if (!vicino)
            for (const auto& el : difesa_->elementi()) {
                const Istanza& i = difesa_->istanze()[el.istanza];
                if (!el.distrutto && std::hypot(i.x - x, i.y - y) < 60.0) {
                    vicino = true;
                    break;
                }
            }
        if (vicino) difesa_->colpo(sc.schegge, danni_corpi_, schermi_, lato_colpo(x, y));
        if (vicino && regole_.nato_082) nato_colpo(x, y, z, te.w_aria);   // 0.82: una raffica su un sito è un attacco
    }
    colpo_mondo(x, y, z, te.w_aria, &sc);
    if (!colonne_) return;
    for (const auto& e : colonne_->colpo(sc.schegge, danni_corpi_, schermi_, sagome_)) {
        const auto& m = colonne_->mezzi()[static_cast<std::size_t>(e.mezzo)];
        const auto& col = colonne_->colonne()[static_cast<std::size_t>(m.colonna)];
        annota(std::string(e.distrutto ? "FUORI USO: " : e.immobilizzato ? "IMMOBILIZZATO: " : "DANNEGGIATO: ") + m.nome + (col.fazione == "patto" ? " · FUOCO AMICO" : "") + " · CANNONE");
        const Istanza& i = colonne_->istanze()[static_cast<std::size_t>(e.mezzo)];
        if (e.immobilizzato) ++rapporto_.mezzi_immobilizzati;   // 0.82 (D37)
        if (regole_.nato_082 && difesa_ && col.fazione == "nato") nato_colpo(i.x, i.y, i.z, te.w_aria);   // 0.82: e su una colonna pure
        if (!e.distrutto) {
            accendi_fuoco(i.x, i.y, i.z, 45.0);
            continue;
        }
        ++rapporto_.mezzi_fuori_uso;
        effetti_.esplosione(i.x, i.y, i.z, 6.0, false);
        accendi_fuoco(i.x, i.y, i.z, riparazioni_.relitto_s);
        if (e.munizioni || (e.fuoco && m.ruolo != "camion")) aggiungi_secondario(GenereSecondario::mezzo, 0xC0100000ull + static_cast<std::uint64_t>(e.mezzo), i.x, i.y, i.z, 3.0, 3, 0.3);
    }
}

void VoloProva::passo_proietti(double dt) {
    if (proietti_.in_volo() == 0) {
        traccianti_in_volo_ = 0;
        return;
    }
    const double ora = static_cast<double>(passi_) / 60.0;
    proietti_prima_.clear();
    for (const auto& c : proietti_.colpi()) proietti_prima_.push_back({c.id, c.x, c.y, c.z, c.percorso});
    std::vector<ColpoProietto> arrivati;
    proietti_.avanza(dt, ambito_armi(true, true), arrivati);

    // gli aerei del mondo, gli stessi che vede l'IRST: i voli del calendario, i caccia, gli E-3 (e quelli delle prove)
    bersagli_aria_.clear();
    if (sensori_dati_) {
        sorgenti_ir_aggiorna();
        bersagli_aria_ = sorgenti_ir_;
        if (!irst_acceso()) sorgenti_ir_.clear(), sorgenti_parol_.clear();   // come lo lascia passo_sensori a IRST spento
    }
    const auto& s = aereo_.stato();
    const DatiCannone& dc = cannone_.dati();
    // Per ogni proietto il segmento di questo passo, dalla posizione di prima a dove è adesso o a dove si è fermato: il primo che tocca fra
    // aerei, mezzi delle colonne ed elementi dei siti, in ordine di sparo. Sfere: STIMA di gioco (il corpo, non le estremità)
    for (const ProiettoPrima& pp : proietti_prima_) {
        const V a{pp.x, pp.y, pp.z};
        V b = a, vel{};
        bool in_volo = false;
        ColpoProietto* arr = nullptr;
        for (const auto& c : proietti_.colpi())
            if (c.id == pp.id) {
                b = {c.x, c.y, c.z}, vel = {c.vx, c.vy, c.vz};
                in_volo = true;
                break;
            }
        if (!in_volo)
            for (auto& q : arrivati)
                if (q.id == pp.id) {
                    arr = &q;
                    b = {q.x, q.y, q.z}, vel = {q.vx, q.vy, q.vz};
                    break;
                }
        if (!in_volo && !arr) continue;
        const auto chi = colpi_in_volo_.find(pp.id);
        const int numero = chi == colpi_in_volo_.end() ? 0 : chi->second.first;
        const TipoColpo tipo = chi == colpi_in_volo_.end() ? TipoColpo::ofz : chi->second.second;
        const DatiArma& d = *dati_colpi_[static_cast<std::size_t>(tipo)];
        const bool armato = esplosivo(tipo) && pp.percorso + norma(meno(b, a)) >= d.sp.armamento_m;
        double meglio = 2.0;
        char che = 0;
        int quale = -1;
        for (std::size_t k = 0; k < bersagli_aria_.size(); ++k) {
            const SorgenteIR& q = bersagli_aria_[k];
            // nel riferimento dell'aereo bersaglio, che in questo passo si è mosso
            const V a_rel{a[0] - (q.x - q.vx * dt), a[1] - (q.y - q.vy * dt), a[2] - (q.z - q.vz * dt)}, b_rel{b[0] - q.x, b[1] - q.y, b[2] - q.z};
            const double f = entra_nella_sfera(a_rel, b_rel, {0.0, 0.0, 0.0}, std::max(dc.raggio_aereo * q.apertura_m, 2.5));
            if (f < meglio) meglio = f, che = 'v', quale = static_cast<int>(k);
        }
        if (colonne_ && s.z - terreno_.quota(s.x, s.y) < 6000.0) {
            const auto& mz = colonne_->mezzi();
            const auto& is = colonne_->istanze();
            for (std::size_t k = 0; k < mz.size() && k < is.size(); ++k) {
                if (mz[k].distrutto || std::abs(is[k].x - b[0]) > 400.0 || std::abs(is[k].y - b[1]) > 400.0) continue;
                const double f = entra_nella_sfera(a, b, {is[k].x, is[k].y, is[k].z + 1.2}, std::max(0.5 * mz[k].dimensione_m, 1.5));
                if (f < meglio) meglio = f, che = 'm', quale = static_cast<int>(k);
            }
        }
        if (difesa_) {
            const auto& el = difesa_->elementi();
            for (std::size_t k = 0; k < el.size(); ++k) {
                const Istanza& i = difesa_->istanze()[el[k].istanza];
                if (el[k].distrutto || std::abs(i.x - b[0]) > 400.0 || std::abs(i.y - b[1]) > 400.0) continue;
                const double f = entra_nella_sfera(a, b, {i.x, i.y, i.z + 1.5}, 2.5);
                if (f < meglio) meglio = f, che = 's', quale = static_cast<int>(k);
            }
        }
        if (che != 0) {
            const V h{a[0] + (b[0] - a[0]) * meglio, a[1] + (b[1] - a[1]) * meglio, a[2] + (b[2] - a[2]) * meglio};
            if (in_volo) proietti_.togli(pp.id);
            else arr->id = -1;   // non va più al suolo: ha toccato prima questo
            colpi_in_volo_.erase(pp.id);
            if (che == 'v') {
                const SorgenteIR& q = bersagli_aria_[static_cast<std::size_t>(quale)];
                const int presi = ++colpi_aerei_[q.id];
                registra_colpo(numero, tipo, h[0], h[1], h[2], 'v', armato);
                effetti_.esplosione(h[0], h[1], h[2], 2.0, false);
                if (presi == 1) annota("CANNONE: A SEGNO SU UN AEREO");
                // quanto basta ad abbatterlo: STIMA di gioco, per colpo, dal seme. Un perforante, o un esplosivo non ancora armato, fa meno
                const bool grande = q.classe >= 0 && q.classe < static_cast<int>(firme_ir_.classi.size()) && firme_ir_.classi[static_cast<std::size_t>(q.classe)].filtro == "grandi";
                const double p = (grande ? dc.p_ofz_grandi : dc.p_ofz_caccia) * (armato && tipo != TipoColpo::br ? 1.0 : dc.fattore_perforante);
                const bool lo_abbatte = cannone_.estrai(Cannone::c_colpo_aereo) < p;
                if (regole_.nato_082 && !(q.id >= 1000 && calendario_)) {
                    // 0.82 (D49): un caccia della reazione o un E-3 in orbita. Il colpo che basterebbe lo fa cadere; il primo che non basta lo
                    // manda a casa danneggiato. E per lo schema è un attacco contro di lui
                    std::string chi;
                    bool caduto = false;
                    if ((lo_abbatte || presi == 1) && nato_aereo_colpito(q.id, lo_abbatte, chi, caduto)) {
                        if (caduto) {
                            ++rapporto_.aerei_abbattuti;
                            annota("ABBATTUTO A CANNONATE: " + chi);
                            const bool est = lato_colpo(q.x, q.y).est;
                            prove_.aggiungi(8, est ? ParteProva::patto : ParteProva::nato, ora, std::string(est ? "est_" : "") + "rottami:cannone:" + chi, "un aereo abbattuto, coi fori da 30 mm");
                        } else {
                            annota("CANNONE: DANNEGGIATO " + chi);
                        }
                    }
                }
                if (lo_abbatte && q.id >= 1000 && calendario_) {
                    // un volo del calendario: cade
                    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
                    for (const auto& vc : calendario_->voli())
                        if (1000 + vc.coda == q.id && vc.attivo(t_s)) {
                            calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
                            ++rapporto_.aerei_abbattuti;
                            annota("ABBATTUTO A CANNONATE: " + vc.nominativo);
                            registra_civile(q.id, ChiSpara::noi, 0, true, "GSh-301", "Prizrak", true, "il nostro cannone");   // 0.95
                            const bool est = lato_colpo(q.x, q.y).est;
                            prove_.aggiungi(8, est ? ParteProva::patto : ParteProva::nato, ora, std::string(est ? "est_" : "") + "rottami:cannone:" + vc.nominativo, "un aereo abbattuto, coi fori da 30 mm");
                            break;
                        }
                }
            } else if (che == 'm') {
                registra_colpo(numero, tipo, h[0], h[1], h[2], 'm', armato);
                if (armato) {
                    scoppio_proietto(tipo, h[0], h[1], h[2], vel, Superficie::parete, 0.0, tipo == TipoColpo::br, false);
                } else if (tipo == TipoColpo::bt) {
                    // il perforante senza carica: fora quel che la sua velocità gli fa forare (29 §3.2: 20 mm a 700 m per il 3UBR6 [M]; la curva con la
                    // velocità alla de Marre, esponente 1,43, STIMA). La corazza per ruolo è STIMA: un carro non lo sente, un camion sì
                    const auto& m = colonne_->mezzi()[static_cast<std::size_t>(quale)];
                    const double fora_mm = dc.bt_mm_a_700 * std::pow(std::max(norma(vel), 1.0) / 700.0, 1.43);
                    const double corazza_mm = m.ruolo.find("carro") != std::string::npos ? 100.0 : m.ruolo.find("camion") != std::string::npos || m.ruolo.find("cisterna") != std::string::npos ? 3.0 : 12.0;
                    if (fora_mm > corazza_mm && cannone_.estrai(Cannone::c_colpo_aereo) < dc.p_bt_mezzo) {
                        const auto& col = colonne_->colonne()[static_cast<std::size_t>(m.colonna)];
                        annota("FUORI USO: " + m.nome + (col.fazione == "patto" ? " · FUOCO AMICO" : "") + " · CANNONE");
                        colonne_->segna_distrutto(quale);
                        ++rapporto_.mezzi_fuori_uso;
                        accendi_fuoco(h[0], h[1], h[2], 45.0);
                    }
                }
            } else {
                registra_colpo(numero, tipo, h[0], h[1], h[2], 's', armato);
                if (armato) scoppio_proietto(tipo, h[0], h[1], h[2], vel, Superficie::parete, 0.0, tipo == TipoColpo::br, true);
            }
        }
    }
    // quelli che si sono fermati da sé: suolo, acqua, un tetto o una parete; inerti prima dell'armamento; persi a fine corsa
    for (const ColpoProietto& q : arrivati) {
        if (q.id < 0) continue;
        const auto chi = colpi_in_volo_.find(q.id);
        const int numero = chi == colpi_in_volo_.end() ? 0 : chi->second.first;
        const TipoColpo tipo = chi == colpi_in_volo_.end() ? TipoColpo::ofz : chi->second.second;
        colpi_in_volo_.erase(q.id);
        if (q.esito == EsitoOrdigno::perso || q.esito == EsitoOrdigno::autodistrutto || (q.superficie == Superficie::nessuna && q.esito != EsitoOrdigno::esploso_impatto && q.esito != EsitoOrdigno::inerte)) {
            registra_colpo(numero, tipo, q.x, q.y, q.z, 'p', false);
            continue;
        }
        const char su = q.superficie == Superficie::acqua ? 'a' : q.superficie == Superficie::tetto || q.superficie == Superficie::parete ? 'c' : 't';
        const bool scoppia = q.esito == EsitoOrdigno::esploso_impatto && esplosivo(tipo);
        registra_colpo(numero, tipo, q.x, q.y, q.z, su, scoppia);
        if (scoppia) scoppio_proietto(tipo, q.x, q.y, q.z, {q.vx, q.vy, q.vz}, q.superficie, q.profondita, q.dentro, false);
        else if (su != 'a') effetti_.scia(q.x, q.y, q.z + 0.5);   // la polvere del colpo
    }
    // i traccianti che bruciano ancora: una luce per chi guarda, e una fiammella per chi è in cabina (solo disegno)
    traccianti_in_volo_ = 0;
    for (const auto& c : proietti_.colpi()) {
        const auto chi = colpi_in_volo_.find(c.id);
        if (chi == colpi_in_volo_.end()) continue;
        const DatiArma& d = *dati_colpi_[static_cast<std::size_t>(chi->second.second)];
        if (d.tracciante <= 0.0 || c.t > d.tracciante) continue;
        ++traccianti_in_volo_;
        if ((passi_ + c.id) % 2 == 0) effetti_.fiamma(c.x, c.y, c.z);
    }
    // le prove a terra (08 §6.2): proietti da 30 × 165 dove qualcuno ha motivo di cercare, perché ha sentito, ha visto, o è stato colpito
    if (proietti_.in_volo() == 0) {
        const bool cercano = rapporto_.raffiche_sentite > 0 || rapporto_.raffiche_viste > 0 || rapporto_.su_corpi + rapporto_.su_mezzi + rapporto_.su_siti > 0;
        if (rapporto_.a_ovest > 0 && cercano) prove_.aggiungi(7, ParteProva::nato, ora, "frammenti:30x165", "proietti da 30 × 165 a terra: un calibro che la NATO non ha");
        if (rapporto_.a_terra + rapporto_.su_corpi + rapporto_.su_mezzi > rapporto_.a_ovest && rapporto_.su_corpi + rapporto_.su_mezzi > 0)
            prove_.aggiungi(7, ParteProva::patto, ora, "est_frammenti:30x165", "proietti da 30 × 165 su cose nostre: di chi era quell'aereo?");
    }
}

void VoloProva::firma_cannone() {
    // 08 §6.1: la vampata e i traccianti come luce per osserva e osserva_colonne, di notte; chi vede il Prizrak mentre spara ha visto la raffica
    if (!difesa_) return;
    const double ora = static_cast<double>(passi_) / 60.0;
    const DatiCannone& d = cannone_.dati();
    // 0.81: la fiamma d'un missile aria-aria appena lanciato è una luce in più, e chi la vede ha visto il lancio, non una raffica (volo_aria_aria.cpp)
    const double cannone_m2 = (ora < vampata_fino_s_ ? d.vampata_m2 : 0.0) + (traccianti_in_volo_ > 0 ? d.tracciante_m2 : 0.0);
    const bool missile = regole_.aria_aria_081 && ora < aa_vampata_fino_s_;
    difesa_->vampata(cannone_m2 + (missile ? 30.0 : 0.0));
    if (missile && cannone_m2 <= 0.0) return;
    if (difesa_->vampate_viste() > static_cast<int>(rapporto_.visto.size() + rapporto_aa_.visto.size())) {
        rapporto_.visto.clear();
        for (const std::string& chi : difesa_->chi_ha_visto_la_vampata())
            if (std::find(rapporto_aa_.visto.begin(), rapporto_aa_.visto.end(), chi) == rapporto_aa_.visto.end()) rapporto_.visto.push_back(chi);
        ++rapporto_.raffiche_viste;
        prove_.aggiungi(2, ParteProva::nato, ora, "occhi:vampata", "la vampata di un cannone nel cielo di notte, vista da " + rapporto_.visto.back());
    }
}

// --- la mira (08 §4.4) ---

VoloProva::PuntoMira VoloProva::vola_proietto(FineVolo fine, double valore, bool moto_proprio) const {
    // Il proietto che sta in camera, fatto volare col motore del nodo 73 nell'aria che il calcolatore conosce (vento misurato, niente corpi).
    // Con `moto_proprio` l'aereo intanto continua come sta andando adesso, con le sue velocità angolari, e la distanza è quella dall'aereo: è il
    // caso del bersaglio in aria che resta a quella distanza. Senza, la distanza è dal punto dello sparo: un punto fermo, a terra
    PuntoMira r;
    if (!cannone_dati_) return r;
    const auto& s = aereo_.stato();
    const DatiArma& d = *dati_colpi_[static_cast<std::size_t>(cannone_.colpi() > 0 ? cannone_.prossimo() : TipoColpo::ofz)];
    const V va = aereo_.verso_mondo({s.u, s.v, s.w});
    const auto w = vento_mis_.vento();
    const V bocca = volata(), asse = aereo_.verso_mondo({1.0, 0.0, 0.0});
    Proietti q;
    q.spara(q.tipo(&d), bocca, {va[0] + w[0] + d.v0 * asse[0], va[1] + w[1] + d.v0 * asse[1], va[2] + d.v0 * asse[2]});
    const Ambito amb = ambito_misurato();
    V io{s.x, s.y, s.z}, vo{va[0] + w[0], va[1] + w[1], va[2]};
    V avanti = asse, destra = aereo_.verso_mondo({0.0, 1.0, 0.0}), giu = aereo_.verso_mondo({0.0, 0.0, 1.0});
    const V om = moto_proprio ? aereo_.verso_mondo({s.p, s.qr, s.r}) : V{};
    const V io0 = io, avanti0 = avanti, destra0 = destra, giu0 = giu;
    V io_fine = io;
    constexpr double H = 1.0 / 60.0;
    std::vector<ColpoProietto> arr;
    V prima = bocca, fine_p = bocca;
    double t = 0.0;
    bool trovato = false;
    const auto misura = [&](const V& p, const V& chi) { return fine == FineVolo::piano ? -(p[2] - valore) : norma(meno(p, moto_proprio ? chi : bocca)) - valore; };
    for (int k = 0; k < 6 * 60 && !trovato; ++k) {
        const V io_prima = io;
        q.avanza(H, amb, arr);
        if (moto_proprio) {
            const V v2 = ruota(vo, om, H);
            io = {io[0] + 0.5 * (vo[0] + v2[0]) * H, io[1] + 0.5 * (vo[1] + v2[1]) * H, io[2] + 0.5 * (vo[2] + v2[2]) * H};
            vo = v2;
            avanti = ruota(avanti, om, H), destra = ruota(destra, om, H), giu = ruota(giu, om, H);
        }
        if (!arr.empty()) {
            // ha toccato il suolo: più in là non va
            fine_p = {arr[0].x, arr[0].y, arr[0].z};
            t = arr[0].t;
            io_fine = io;
            trovato = true;
            break;
        }
        const auto& c = q.colpi()[0];
        const V ora_p{c.x, c.y, c.z};
        if (fine != FineVolo::suolo) {
            const double m0 = misura(prima, io_prima), m1 = misura(ora_p, io);
            if (m1 >= 0.0) {
                const double f = m1 - m0 > 1e-9 ? std::clamp(-m0 / (m1 - m0), 0.0, 1.0) : 1.0;
                fine_p = {prima[0] + (ora_p[0] - prima[0]) * f, prima[1] + (ora_p[1] - prima[1]) * f, prima[2] + (ora_p[2] - prima[2]) * f};
                t = c.t - H * (1.0 - f);
                io_fine = {io_prima[0] + (io[0] - io_prima[0]) * f, io_prima[1] + (io[1] - io_prima[1]) * f, io_prima[2] + (io[2] - io_prima[2]) * f};
                trovato = true;
                break;
            }
        }
        prima = ora_p;
    }
    if (!trovato) return r;
    r.valido = true;
    r.mondo = fine_p;
    r.tempo_s = t;
    r.distanza_m = norma(meno(fine_p, moto_proprio ? io_fine : bocca));
    const V rel = meno(fine_p, moto_proprio ? io_fine : io0);
    if (moto_proprio) avanti = ruota(avanti0, om, t), destra = ruota(destra0, om, t), giu = ruota(giu0, om, t);   // gli assi all'istante esatto
    const double x = punto(rel, avanti), y = punto(rel, destra), z = punto(rel, giu), n = std::max(norma(rel), 1e-6);
    r.az = std::atan2(y, x) / G;
    r.el = std::asin(std::clamp(-z / n, -1.0, 1.0)) / G;
    return r;
}

VoloProva::PuntoMira VoloProva::previsione_cannone(double distanza_m, bool moto_proprio) const { return vola_proietto(FineVolo::distanza, distanza_m, moto_proprio); }

void VoloProva::calcola_mira_cannone() {
    // Stato del passo: la sorgente della distanza scelta da sé, la distanza, ПР e ОТВ. Il disegno legge soltanto
    mira_ = {};
    const ArmaScelta a = arma_scelta();
    mira_.attiva = vpu_ && avionica_.bus() && !schianto_ && (primo_scatto_ || a.cannone);
    if (!mira_.attiva) return;
    mira_.aria = aria_;
    const DatiCannone& d = cannone_.dati();
    const auto& s = aereo_.stato();
    const bool calcolatore = avionica_.funziona(Avionica::calcolatore);
    const bool pronto = armamento_ && !aereo_.a_terra() && vpu_pronto() && cannone_.colpi() > 0 && !cannone_.fermo() && !cannone_.in_pausa() && sportello_modo_ != 0 &&
                        guasto_sportello_ != GuastoSportello::bloccato_chiuso && calcolatore;
    if (aria_) {
        // in aria: la traccia agganciata dall'IRST col suo telemetro laser (0,3–3 km); il radar dal nodo 80. Senza distanza, la дорожка sulla base
        const Designato des = designato_aria();
        if (calcolatore && des.valido && des.errore_m >= 0.0) {
            mira_.sorgente = des.da == Sorgente::radar ? SorgenteDistanza::radar : SorgenteDistanza::laser_irst;   // 0.80: Р, il radar agganciato
            mira_.distanza_m = std::sqrt((des.x - s.x) * (des.x - s.x) + (des.y - s.y) * (des.y - s.y) + (des.z - s.z) * (des.z - s.z));
            mira_.croce = mira_.distanza_m <= d.croce_max_m;
            mira_.pr = pronto && mira_.croce && mira_.distanza_m >= d.aria_min_m;
            mira_.otv = mira_.distanza_m < d.aria_min_m;
        } else {
            mira_.sorgente = calcolatore ? SorgenteDistanza::base : SorgenteDistanza::fissa;
        }
        return;
    }
    if (!calcolatore) return;   // senza calcolatore resta la griglia
    // contro terra: dove cadono adesso i proietti, con la distanza della sorgente migliore
    const PuntoMira vero = vola_proietto(FineVolo::suolo, 0.0, false);
    PuntoMira p;
    bool irst = false;
    if (regole_.sensori_078 && sensori_dati_ && irst_acceso() && vero.valido && vero.distanza_m >= dati_irst_.laser_min_m && vero.distanza_m <= dati_irst_.laser_max_terra_m)
        irst = std::abs(vero.az) <= dati_irst_.az_max_deg && vero.el >= dati_irst_.el_min_a(vero.az) && vero.el <= dati_irst_.el_max_deg;
    if (irst) {
        // il telemetro laser dell'IRST lungo la linea di tiro: misura il terreno vero (max_terra_m di data/sensori/irst.toml)
        mira_.sorgente = SorgenteDistanza::laser_irst;
        p = vero;
    } else if (macchia_ && torretta_fuori() && !sistemi_.torretta_guasta()) {
        // il laser della torretta sul suo punto: la distanza è quella, e la marca è dove sono i proietti a quella distanza
        mira_.sorgente = SorgenteDistanza::laser_torretta;
        const V b = volata();
        p = vola_proietto(FineVolo::distanza, norma(meno({(*macchia_)[0], (*macchia_)[1], (*macchia_)[2]}, b)), false);
    } else if (avionica_.funziona(Avionica::radioaltimetro)) {
        // quota e beccheggio: il terreno come un piano alla quota che dà il radioaltimetro sotto l'aereo. Sbaglia dove il terreno non è piano
        mira_.sorgente = SorgenteDistanza::quota;
        p = vola_proietto(FineVolo::piano, terreno_.quota(s.x, s.y), false);
    } else {
        mira_.sorgente = SorgenteDistanza::fissa;
        p = vola_proietto(FineVolo::distanza, d.senza_distanza_m, false);
    }
    mira_.marca = p.valido;
    mira_.punto = p.mondo;
    mira_.distanza_m = p.distanza_m;
    mira_.tempo_s = p.tempo_s;
    // la torretta misura anche dove i proietti non arrivano: la distanza si legge lo stesso, senza marca
    if (!p.valido && mira_.sorgente == SorgenteDistanza::laser_torretta) mira_.distanza_m = norma(meno({(*macchia_)[0], (*macchia_)[1], (*macchia_)[2]}, volata()));
    if (!p.valido || mira_.sorgente == SorgenteDistanza::fissa) return;
    // ОТВ alla minima: 400 m fino a 30° di picchiata, di più se si scende più ripidi (STIMA: la richiamata chiede più spazio)
    const V va = aereo_.verso_mondo({s.u, s.v, s.w});
    const double picchiata = std::atan2(-va[2], std::max(std::hypot(va[0], va[1]), 1.0));
    const double minima = d.otv_m * std::clamp(std::sin(std::max(picchiata, 0.0)) / std::sin(30.0 * G), 1.0, 2.0);
    mira_.otv = mira_.distanza_m < minima;
    mira_.pr = pronto && !mira_.otv && mira_.distanza_m <= d.tiro_terra_max_m;
}

// --- in cabina ---

void VoloProva::disegna_mira_cannone(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) {
    // Solo disegno. La croce mobile con la scala circolare della distanza (aria, con la traccia), la дорожка (aria, senza), la marca contro terra;
    // la sorgente e la distanza; «ПАУЗА». Ogni punto è il proietto del gioco fatto volare da adesso
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const auto proietta = [&](const std::array<double, 3>& p, int& sx, int& sy) {
        const V3 q = cam.in_camera({p[0], p[1], p[2]});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    const auto dal_corpo = [&](double az, double el, int& sx, int& sy) {
        const double ce = std::cos(el * G);
        const auto d = corpo_a_mondo(a.prua, a.becc, a.rollio, {ce * std::cos(az * G), ce * std::sin(az * G), -std::sin(el * G)});
        return proietta({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0}, sx, sy);
    };
    const DatiCannone& d = cannone_.dati();
    std::string riga = lettera_sorgente(mira_.sorgente);
    const bool misurata = mira_.sorgente == SorgenteDistanza::laser_irst || mira_.sorgente == SorgenteDistanza::radar;   // in aria: il laser dell'IRST o il radar
    if (mira_.aria && misurata && mira_.croce) {
        const PuntoMira p = previsione_cannone(mira_.distanza_m);
        int sx = 0, sy = 0;
        if (p.valido && dal_corpo(p.az, p.el, sx, sy)) {
            // la croce, e attorno la scala della distanza: un arco che si chiude in senso orario da 0 a 1200 m, con le tacche ogni 300
            for (const int k : {-1, 1}) {
                t.linea_orizzontale(std::min(sx + k * 3, sx + k * 8), std::max(sx + k * 3, sx + k * 8), sy, chiaro);
                t.linea_verticale(sx, std::min(sy + k * 3, sy + k * 8), std::max(sy + k * 3, sy + k * 8), chiaro);
            }
            t.pixel(sx, sy, chiaro);
            const int passi = static_cast<int>(std::lround(48.0 * std::clamp(mira_.distanza_m / d.croce_max_m, 0.0, 1.0)));
            for (int k = 0; k <= passi; ++k) {
                const double an = 2.0 * std::numbers::pi * k / 48.0;
                t.pixel(sx + static_cast<int>(std::lround(13.0 * std::sin(an))), sy - static_cast<int>(std::lround(13.0 * std::cos(an))), verde);
            }
            for (int k = 0; k < 4; ++k) {
                const double an = 0.5 * std::numbers::pi * k;
                t.pixel(sx + static_cast<int>(std::lround(15.0 * std::sin(an))), sy - static_cast<int>(std::lround(15.0 * std::cos(an))), verde);
            }
        }
        riga += " " + numero(mira_.distanza_m, 0);
    } else if (mira_.aria && misurata) {
        riga += " " + numero(mira_.distanza_m / 1000.0, 1) + " KM";   // agganciato, ma ancora oltre i 1200 m: la croce non c'è
    } else if (mira_.aria && mira_.sorgente == SorgenteDistanza::base) {
        // прогноз-дорожка: due linee lungo la traiettoria prevista dei proietti, larghe a ogni distanza quanto la base del bersaglio
        int px[2] = {0, 0}, py[2] = {0, 0};
        bool prima = false;
        for (double dist = 200.0; dist <= d.croce_max_m + 1.0; dist += 100.0) {
            const PuntoMira p = previsione_cannone(dist);
            if (!p.valido) break;
            const double mezza = std::atan2(0.5 * d.base_m, dist) / G;
            int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
            if (!dal_corpo(p.az - mezza, p.el, x0, y0) || !dal_corpo(p.az + mezza, p.el, x1, y1)) break;
            if (prima) t.linea(px[0], py[0], x0, y0, verde), t.linea(px[1], py[1], x1, y1, verde);
            if (std::fmod(dist, 400.0) < 1.0) t.linea_orizzontale(std::min(x0, x1) - 2, std::min(x0, x1), y0, chiaro), t.linea_orizzontale(std::max(x0, x1), std::max(x0, x1) + 2, y1, chiaro);
            px[0] = x0, py[0] = y0, px[1] = x1, py[1] = y1;
            prima = true;
        }
        riga += " " + numero(d.base_m, 0);
    } else if (!mira_.aria && mira_.marca) {
        int sx = 0, sy = 0;
        if (proietta(mira_.punto, sx, sy)) {
            // la marca di mira: un cerchio col punto e le quattro tacche
            for (int k = 0; k < 24; ++k) {
                const double an = k * std::numbers::pi / 12.0;
                t.pixel(sx + static_cast<int>(std::lround(7.0 * std::cos(an))), sy + static_cast<int>(std::lround(7.0 * std::sin(an))), chiaro);
            }
            t.pixel(sx, sy, chiaro);
            for (const int k : {-1, 1}) {
                t.linea_orizzontale(std::min(sx + k * 8, sx + k * 11), std::max(sx + k * 8, sx + k * 11), sy, verde);
                t.linea_verticale(sx, std::min(sy + k * 8, sy + k * 11), std::max(sy + k * 8, sy + k * 11), verde);
            }
        }
        if (mira_.sorgente != SorgenteDistanza::fissa) riga += " " + numero(mira_.distanza_m, 0);
    }
    // la sorgente e la distanza, poi «ПАУЗА»: le prime righe della zona del tiro, in basso a sinistra (0.80.1; fino alla 0.80.0 al centro, sotto
    // il riquadro del ВПУ)
    (void)r;
    riga_tiro(riga, verde);
    if (cannone_.in_pausa() && (passi_ / 10) % 2 == 0) riga_tiro("ПАУЗА", chiaro);
}

void VoloProva::pagina_arma_cannone() {
    // 08 §5.2: il cannone completo. Colpi, nastro e colpo in camera, modo, sportello, ВПУ, mira e distanza, indice della canna e acqua
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    static constexpr const char* MODI[3] = {"ОТСЕЧКА 15", "АВТ 3/4", "УЧЕБ. 7"};
    static constexpr const char* NASTRI[4] = {"MISTO", "ALTO ESPL.", "PERFORANTE", "TRACCIANTI"};
    const std::string& n = carico_montato_.nastro;
    const int nastro = n == "alto_esplosivo" ? 1 : n == "perforante" ? 2 : n == "traccianti" ? 3 : 0;
    scrivi(4, 17, "GSH-301 " + std::to_string(cannone_.colpi()) + "/" + std::to_string(cannone_.dotazione()), 7);
    scrivi(4, 27, std::string(NASTRI[nastro]) + (cannone_.colpi() > 0 ? std::string(" · ") + nome_colpo(cannone_.prossimo()) : std::string()), 6);
    const char* stato = cannone_.esploso() ? "ESPLOSO" : cannone_.inceppato() ? "INCEPP." : cannone_.fermo() ? "FERMO" : cannone_.in_pausa() ? "ПАУЗА" : cannone_.blocco_s() > 0.0 ? "ATTESA" : "";
    scrivi(4, 37, MODI[std::clamp(modo_cannone_, 0, 2)], 6);
    if (*stato) scrivi(124, 37, stato, 7, Allinea::destra);
    const char* guasto = guasto_sportello_ == GuastoSportello::nessuno ? "" : guasto_sportello_ == GuastoSportello::lento ? " LENTO" : " BLOCC.";
    scrivi(4, 47, std::string("SPORT. ") + (sportello_modo_ == 0 ? "CHIUSO" : sportello_modo_ == 1 ? "AUTO" : "APERTO") + (sportello_ > 0.0 || *guasto ? guasto : ""), 6);
    scrivi(4, 57, vpu_pronto() ? "ВПУ PRONTO" : vpu_ ? "ВПУ " + numero(VPU_S - vpu_s_, 0) + " S" : "ВПУ SPENTO", vpu_pronto() ? 7 : 5);
    if (mira_.pr) scrivi(124, 57, "ПР", 7, Allinea::destra);
    else if (mira_.otv) scrivi(124, 57, "ОТВ", 7, Allinea::destra);
    std::string mira = aria_ ? "ВОЗД." : "ЗЕМЛЯ";
    if (mira_.attiva) mira += std::string(" ") + lettera_sorgente(mira_.sorgente) + (mira_.distanza_m > 0.0 ? " " + numero(mira_.distanza_m, 0) + " M" : "");
    scrivi(4, 67, mira, 6);
    const bool caldo = cannone_.indice() > cannone_.dati().soglia_caldo;
    scrivi(4, 77, "CANNA " + numero(cannone_.indice(), 0) + (cannone_.canna_deformata() ? " DEF." : ""), caldo ? 7 : 6);
    scrivi(124, 77, "ACQUA " + numero(cannone_.acqua_l(), 2), cannone_.acqua_l() > 0.0 ? 6 : 3, Allinea::destra);
}

}  // namespace prizrak
