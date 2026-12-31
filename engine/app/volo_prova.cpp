#include "tablet_mfd.hpp"
#include "volo_prova.hpp"

#include "giudizio.hpp"

#include <map>
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <numbers>

#include "grafica/tela.hpp"
#include "replay.hpp"
#include "testo.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

// Il baricentro sopra il ventre del modello (data/modelli/prizrak.toml), m. 1,4: pancia e coda del modello stanno dove la fisica le fa toccare
// (ContattoSuolo::scafo: 1,25 m sotto il baricentro al centro, 0,5 m in coda, dove il modello è a 0,18 e 0,88 m sopra il ventre). STIMA; fino alla 0.69 era 1,5
constexpr double BARICENTRO_SUL_VENTRE_M = 1.4;

// Quanto la ruota di una gamba del modello, tutta fuori (90°), sta sotto il ventre: la parte girata come la gira il disegno
double fondo_gamba(const Modello& m, std::size_t k) {
    const auto& pt = m.parti[k];
    const double an = 90.0 * std::numbers::pi / 180.0, c = std::cos(an), s = std::sin(an);
    const double n = std::max(std::sqrt(static_cast<double>(pt.asse[0] * pt.asse[0] + pt.asse[1] * pt.asse[1] + pt.asse[2] * pt.asse[2])), 1e-9);
    const double ax = pt.asse[0] / n, ay = pt.asse[1] / n, az = pt.asse[2] / n;
    double fondo = 0.0;
    for (int fi = pt.prima; fi <= pt.ultima; ++fi)
        for (const int vi : m.facce[static_cast<std::size_t>(fi)]) {
            const std::size_t j = static_cast<std::size_t>(vi) * 3;
            const double vx = m.vertici[j] - pt.perno[0], vy = m.vertici[j + 1] - pt.perno[1], vz = m.vertici[j + 2] - pt.perno[2];
            const double d = ax * vx + ay * vy + az * vz;
            const double z = pt.perno[2] + vz * c + (ax * vy - ay * vx) * s + az * d * (1 - c);   // Rodrigues, la sola z
            fondo = std::max(fondo, -z);
        }
    return fondo;
}

constexpr double G = std::numbers::pi / 180.0;
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
// Le inquadrature della vista esterna: da dove si guarda l'aereo, in metri avanti, a destra e in su lungo la sua prua. Sopra e sotto
// non sono sulla verticale esatta: la camera prenderebbe la prua dal nulla. Da sotto si sta avanti, così il muso resta in alto sullo schermo.
struct InquadraturaEsterna {
    const char* nome;
    double avanti, destra, su;
};
constexpr InquadraturaEsterna INQUADRATURE[] = {{"INSEGUIMENTO", -38.0, 0.0, 9.0}, {"DESTRA", 10.0, 32.0, 4.0},   {"DAVANTI", 38.0, 0.0, 5.0},
                                                {"SINISTRA", 10.0, -32.0, 4.0},    {"SOPRA", -8.0, 0.0, 45.0},    {"SOTTO", 8.0, 0.0, -40.0}};

// Il terreno è grande e non cambia: per ogni cartella di dati si carica una volta, e ogni scena nuova, una missione dopo l'altra, lo condivide
struct TeatroCaricato {
    std::shared_ptr<const Terreno> terreno;
    std::shared_ptr<const ResaTerreno::Precalcolo> resa;
    std::shared_ptr<const Luoghi> luoghi;
    std::shared_ptr<Popolamento> mondo;
};
bool terreno_di_allora = false;   // un nastro di prima della 0.66: le piste non erano spianate
TeatroCaricato& teatro(const std::string& d) {
    static std::map<std::pair<std::string, bool>, TeatroCaricato> caricati;
    TeatroCaricato& c = caricati[{d, terreno_di_allora}];
    if (!c.terreno) {
        const std::string fulda = d + "/terreno/fulda";
        const bool veri = std::filesystem::exists(fulda + "/quote.ter") && std::filesystem::exists(fulda + "/suolo.ter");
        auto terreno = std::make_shared<const Terreno>(veri ? Terreno::carica(fulda, Terreno::MARGINE_CELLE, !terreno_di_allora) : Terreno::procedurale());
        c.luoghi = Luoghi::carica(d, *terreno);   // se lancia, non resta un teatro a metà
        c.mondo = Popolamento::carica(d, *terreno);
        // 1.16.0: un lotto sbagliato si salta e si dice, una volta sola; nel volo lo ricorda la riga di diagnostica
        for (const std::string& e : c.mondo->errori_lotti()) std::fprintf(stderr, "prizrak: data/mondo/lotti: %s\n", e.c_str());
        c.resa = ResaTerreno::precalcola(*terreno);
        c.terreno = std::move(terreno);
    }
    return c;
}

}  // namespace

void VoloProva::usa_terreno_di_allora(bool si) { terreno_di_allora = si; }

VoloProva::VoloProva(const std::string& d, RegolazioniBrandeggio r)
    : pal_(Palette::carica(d + "/stile/palette_giorno.pal")),
      luce_(Colormap::carica(d + "/stile/luce.cmap", LIVELLI_LUCE)),
      nebbia_(Colormap::carica(d + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA)),
      a14_(Carattere::carica(d + "/stile/caratteri/gost_a14.fnt")),
      b10_(Carattere::carica(d + "/stile/caratteri/gost_b10.fnt")),
      b7_(Carattere::carica(d + "/stile/caratteri/gost_b7.fnt")),
      fosforo_(Carattere::carica(d + "/stile/caratteri/fosforo_5x7.fnt")),
      cockpit_(d),
      terreno_possesso_(std::make_shared<Terreno>(*teatro(d).terreno)),
      terreno_(*terreno_possesso_),
      luoghi_(teatro(d).luoghi),
      mondo_(teatro(d).mondo),
      aereo_(DatiAereo::carica(d + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(d + "/aerei/prizrak/comandi_volo.toml")),
      struttura_(DatiStruttura::carica(d + "/aerei/prizrak/struttura.toml"), 1986),
      conf_(DatiConfigurazione::carica(d + "/aerei/prizrak/configurazione.toml")),
      brandeggio_(r) {
    resa_ = std::make_unique<ResaTerreno>(terreno_, luce_, nebbia_, teatro(d).resa);
    precalcolo_resa_ = teatro(d).resa;   // 1.1.0: per la resa del ФКП
    // il giorno della tavola 5: Sole a 205° e 30°, foschia a 45 km
    const double az = 205.0 * G, el = 30.0 * G;
    il_.sole = {std::sin(az) * std::cos(el), std::cos(az) * std::cos(el), std::sin(el)};
    il_.ambiente = 9.0;
    il_.diffusa = 19.0;
    il_.visibilita = 45000.0;
    il_giorno_ = il_;
    pal_giorno_ = pal_;
    pal_crepuscolo_ = Palette::carica(d + "/stile/palette_crepuscolo.pal");
    pal_notte_ = Palette::carica(d + "/stile/palette_notte_cockpit.pal");
    nebbia_giorno_ = nebbia_;
    nebbia_crepuscolo_ = Colormap::carica(d + "/stile/nebbia_crepuscolo.cmap", LIVELLI_NEBBIA);
    nebbia_notte_ = Colormap::carica(d + "/stile/nebbia_notte.cmap", LIVELLI_NEBBIA);
    meteo_dati_ = Meteo::carica(d + "/scenari/meteo.toml");
    // 0.94 (regola civili_094): i nomi inventati delle compagnie e i numeri dei segni del civile. Senza i file, i nomi veri e i valori di serie
    nomi_voli_ = NomiVoli::carica(d + "/traffico_aereo/nomi_inventati.toml");
    segni_civili_ = DatiSegniCivili::carica(d + "/traffico_aereo/segni_civili.toml");
    errore_ = DatiErrore::carica(d + "/scenari/errore_095.toml");   // 0.95
    dati_fkp_ = DatiFkp::carica(d + "/sensori/fkp.toml");            // 1.1.0: il ФКП e la fisica dell'immagine
    dati_fkp_prima_ = dati_fkp_.prima_della_151();
    dati_rakurs_ = DatiRakurs::carica(d + "/sensori/rakurs.toml");   // 1.2.0: il contenitore «Rakurs»
    dati_fasc_ = DatiFascicoli::carica(d + "/fascicoli");             // 1.3.0: il fascicolo del bersaglio
    if (meteo_dati_.ha_regime(regime_fisso_)) meteo_ora_ = meteo_dati_.fisso(regime_fisso_);
    if (const std::string f = d + "/scenari/luce.toml"; std::filesystem::exists(f)) {
        const toml::table l = toml::parse_file(f);
        pl_.log_buio = l["livelli"]["log_buio"].value_or(pl_.log_buio);
        pl_.log_chiaro = l["livelli"]["log_chiaro"].value_or(pl_.log_chiaro);
        pl_.ld_max = l["taratura"]["ld_max"].value_or(pl_.ld_max);
        pl_.albedo = l["taratura"]["albedo"].value_or(pl_.albedo);
        pl_.bl_portata_chiaro = l["canali"]["bl_portata_chiaro"].value_or(pl_.bl_portata_chiaro);
        pl_.bl_portata_stelle = l["canali"]["bl_portata_stelle"].value_or(pl_.bl_portata_stelle);
        pl_.bl_portata_buio = l["canali"]["bl_portata_buio"].value_or(pl_.bl_portata_buio);
        pl_.ir_campo = l["termico"]["campo"].value_or(pl_.ir_campo);
        pl_.ir_campo_v = l["termico"]["campo_v"].value_or(pl_.ir_campo_v);
        pl_.ir_righe = l["termico"]["righe"].value_or(pl_.ir_righe);
        pl_.ir_righe_min = l["termico"]["righe_min"].value_or(pl_.ir_righe_min);
        pl_.ir_raffreddamento = l["termico"]["raffreddamento_s"].value_or(pl_.ir_raffreddamento);
        pl_.ir_bombola = l["termico"]["bombola_s"].value_or(pl_.ir_bombola);
        pl_.ir_uso_max = l["termico"]["uso_continuo_s"].value_or(pl_.ir_uso_max);
        pl_.ir_pausa = l["termico"]["pausa_s"].value_or(pl_.ir_pausa);
        pl_.ir_guasto_sortita = l["termico"]["guasto_per_sortita"].value_or(pl_.ir_guasto_sortita);
        pl_.ir_beta_km = l["termico"]["beta_km"].value_or(pl_.ir_beta_km);
        pl_.ir_pieno_k = l["termico"]["contrasto_pieno_k"].value_or(pl_.ir_pieno_k);
        pl_.ir_netd_k = l["termico"]["rumore_k"].value_or(pl_.ir_netd_k);
        if (const auto* cl = l["termico"]["clima"].as_array())
            for (std::size_t m = 0; m < 12 && m < cl->size(); ++m)
                if (const auto* riga = cl->get(m)->as_array())
                    for (std::size_t k = 0; k < 4 && k < riga->size(); ++k) pl_.clima[m][k] = riga->get(k)->value_or(0.0);
        pl_.bengala_cd = l["bengala"]["candele"].value_or(pl_.bengala_cd);
        pl_.bengala_s = l["bengala"]["durata_s"].value_or(pl_.bengala_s);
        pl_.bengala_discesa = l["bengala"]["discesa_m_s"].value_or(pl_.bengala_discesa);
        pl_.bengala_quota = l["bengala"]["quota_m"].value_or(pl_.bengala_quota);
        pl_.bengala_ritardo = l["bengala"]["ritardo_s"].value_or(pl_.bengala_ritardo);
        pl_.bengala_ritmo = l["bengala"]["ritmo_s"].value_or(pl_.bengala_ritmo);
        pl_.bengala_raggio = l["bengala"]["raggio_m"].value_or(pl_.bengala_raggio);
        pl_.bengala_quanti = l["bengala"]["quanti"].value_or(pl_.bengala_quanti);
        pl_.vis_buio = l["livelli"]["visibilita_buio_m"].value_or(pl_.vis_buio);
        pl_.vis_chiaro = l["livelli"]["visibilita_chiaro_m"].value_or(pl_.vis_chiaro);
        pl_.ecl_massimo = l["eclissi"]["massimo_ut"].value_or(pl_.ecl_massimo);
        pl_.ecl_totale = l["eclissi"]["totale_h"].value_or(pl_.ecl_totale);
        pl_.ecl_parziale = l["eclissi"]["parziale_h"].value_or(pl_.ecl_parziale);
        pl_.ecl_resta = l["eclissi"]["resta"].value_or(pl_.ecl_resta);
        pl_.tv_pieno = l["canali"]["tv_pieno_lux"].value_or(pl_.tv_pieno);
        pl_.tv_cieco = l["canali"]["tv_cieco_lux"].value_or(pl_.tv_cieco);
        pl_.bl_troppa = l["canali"]["bl_troppa_lux"].value_or(pl_.bl_troppa);
        pl_.bl_pieno = l["canali"]["bl_pieno_lux"].value_or(pl_.bl_pieno);
        pl_.bl_minimo = l["canali"]["bl_minimo"].value_or(pl_.bl_minimo);
        pl_.bl_largo = l["canali"]["bl_campo_largo"].value_or(pl_.bl_largo);
        pl_.bl_stretto = l["canali"]["bl_campo_stretto"].value_or(pl_.bl_stretto);
        pl_.canopy = l["canopy"]["trasmissione"].value_or(pl_.canopy);
        pl_.citta_resta = l["oscuramento"]["citta_resta"].value_or(pl_.citta_resta);
    }
    for (int i = 0; i < 256; ++i) {
        const auto c = pal_.rgb(i);
        luminanza_[static_cast<std::size_t>(i)] = (0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0;
    }
    // la luminanza vera del terreno a ogni livello: da qui la taratura. Le quattro palette danno al terreno gli stessi colori
    {
        const auto lineare = [](int c) {
            const double u = c / 255.0;
            return u <= 0.04045 ? u / 12.92 : std::pow((u + 0.055) / 1.055, 2.4);
        };
        const int basi[] = {blocco::BOSCO + 7, blocco::BOSCO + 8, blocco::PRATO + 9, blocco::PRATO + 10, blocco::SABBIA + 9, blocco::ROCCIA + 9, blocco::CEMENTO + 6};
        for (int l = 0; l < LIVELLI_LUCE; ++l) {
            double y = 0.0;
            for (const int b : basi) {
                const auto c = pal_notte_.rgb(luce_(l, static_cast<std::uint8_t>(b)));
                y += 0.2126 * lineare(c[0]) + 0.7152 * lineare(c[1]) + 0.0722 * lineare(c[2]);
            }
            y_livello_[static_cast<std::size_t>(l)] = y / 7.0;
        }
    }
    // la rampa della lampada rossa di cabina (nodo 35): gli otto colori di riserva, che la scena non usa
    for (Palette* p : {&pal_giorno_, &pal_crepuscolo_, &pal_notte_, &pal_})
        for (int i = 0; i < 8; ++i) p->imposta(blocco::RISERVATI + i, static_cast<std::uint8_t>(3 + i * i * 4), static_cast<std::uint8_t>(i * i / 3), static_cast<std::uint8_t>(i * i / 4));
    dati_ = d;
    sistemi_ = SistemiAereo(SistemiAereo::Dati::carica(d + "/danni/prizrak.toml"));
    avionica_ = Avionica(DatiAvionica::carica(d + "/danni/prizrak.toml"));
    avionica_.azzera();
    carica_fari(d);
    if (const std::string f = d + "/aerei/prizrak/firma.toml"; std::filesystem::exists(f)) {
        firma_ = FirmaRadar::carica(f);
        firma_vera_ = true;
    }
    if (const std::string f = d + "/danni/strutture.toml"; std::filesystem::exists(f)) danni_strutture_ = TabelleDanni::carica(f);
    danni_corpi_ = DanniCorpi::carica(d + "/danni/corpi.toml");
    sagome_ = Sagome::carica(d + "/danni/sagome.toml");
    dati_fuoco_ = DatiFuoco::carica(d + "/danni/fuoco.toml");
    if (const std::string f = d + "/danni/mezzi.toml"; std::filesystem::exists(f)) danni_mezzi_ = TabelleDanni::carica(f);
    if (const std::string f = d + "/modelli/m35_camion.toml"; std::filesystem::exists(f)) modello_squadra_ = std::make_unique<Modello>(Modello::carica(f));
    if (const std::string f = d + "/danni/riparazioni.toml"; std::filesystem::exists(f)) {
        const toml::table r = toml::parse_file(f);
        if (const auto* o = r["ore"].as_table())
            for (const auto& [ruolo, ore] : *o) riparazioni_.ore[std::string(ruolo.str())] = ore.value_or(24.0);
        riparazioni_.fra_sortite_h = r["tempo"]["fra_le_sortite_h"].value_or(riparazioni_.fra_sortite_h);
        riparazioni_.colonna_ferma_h = r["tempo"]["colonna_ferma_h"].value_or(riparazioni_.colonna_ferma_h);
        riparazioni_.raggio_citta_m = r["rete"]["raggio_citta_km"].value_or(riparazioni_.raggio_citta_m / 1000.0) * 1000.0;
        riparazioni_.raggio_centrale_m = r["rete"]["raggio_centrale_km"].value_or(riparazioni_.raggio_centrale_m / 1000.0) * 1000.0;
        riparazioni_.bordo_m = r["rete"]["bordo_km"].value_or(riparazioni_.bordo_m / 1000.0) * 1000.0;
        riparazioni_.trasformatori_persi = r["rete"]["trasformatori_persi"].value_or(riparazioni_.trasformatori_persi);
        riparazioni_.squadre = r["squadre"]["quante"].value_or(riparazioni_.squadre);
        if (const auto* o = r["ricambi"].as_table())
            for (const auto& [g, n] : *o) riparazioni_.ricambi[std::string(g.str())] = n.value_or(0);
        if (const auto* a = r["spostamenti"]["dopo_il_tiro_km"].as_array(); a && a->size() == 2) riparazioni_.tiro_min_m = (*a)[0].value_or(8.0) * 1000.0, riparazioni_.tiro_max_m = (*a)[1].value_or(20.0) * 1000.0;
        riparazioni_.buco_m = r["spostamenti"]["verso_il_buco_km"].value_or(riparazioni_.buco_m / 1000.0) * 1000.0;
        riparazioni_.raggio_buco_m = r["spostamenti"]["raggio_buco_km"].value_or(riparazioni_.raggio_buco_m / 1000.0) * 1000.0;
        riparazioni_.raggio_deposito_m = r["depositi"]["raggio_km"].value_or(riparazioni_.raggio_deposito_m / 1000.0) * 1000.0;
        riparazioni_.serbatoi_persi = r["depositi"]["serbatoi_persi"].value_or(riparazioni_.serbatoi_persi);
        riparazioni_.relitto_s = r["incendi"]["relitto_min"].value_or(riparazioni_.relitto_s / 60.0) * 60.0;
        riparazioni_.serbatoio_s = r["incendi"]["serbatoio_h"].value_or(riparazioni_.serbatoio_s / 3600.0) * 3600.0;
        riparazioni_.raggio_fumo_m = r["incendi"]["raggio_fumo_km"].value_or(riparazioni_.raggio_fumo_m / 1000.0) * 1000.0;
        riparazioni_.sole_minimo_gradi = r["tempo"]["sole_minimo_gradi"].value_or(riparazioni_.sole_minimo_gradi);
        const auto fl = r["flotta"];
        riparazioni_.macchine = fl["macchine"].value_or(riparazioni_.macchine);
        riparazioni_.motore_h = fl["motore_h"].value_or(riparazioni_.motore_h);
        riparazioni_.motore_bruciato_h = fl["motore_bruciato_h"].value_or(riparazioni_.motore_bruciato_h);
        riparazioni_.idraulica_h = fl["idraulica_h"].value_or(riparazioni_.idraulica_h);
        riparazioni_.carburante_h = fl["carburante_h"].value_or(riparazioni_.carburante_h);
        riparazioni_.torretta_h = fl["torretta_h"].value_or(riparazioni_.torretta_h);
        riparazioni_.baia_h = fl["baia_h"].value_or(riparazioni_.baia_h);
        riparazioni_.avionica_h = fl["avionica_h"].value_or(riparazioni_.avionica_h);
        riparazioni_.rivestimento_h = fl["rivestimento_h"].value_or(riparazioni_.rivestimento_h);
        riparazioni_.officina_h = fl["rivestimento_officina_h"].value_or(riparazioni_.officina_h);
        riparazioni_.residuo = fl["rivestimento_residuo"].value_or(riparazioni_.residuo);
    }
    if (const std::string f = d + "/armi/kab500l.toml"; std::filesystem::exists(f)) {
        kab_073_ = std::make_unique<DatiArma>(DatiArma::carica(f));
        kab_072_ = std::make_unique<DatiArma>(DatiArma::carica(f, true));
        prudente_073_ = std::make_unique<DatiArma>(*kab_073_);
        prudente_072_ = std::make_unique<DatiArma>(*kab_072_);
        prudente_073_->cono -= CONSENSO_CONO_DEG;
        prudente_072_->cono -= CONSENSO_CONO_DEG;
        kab_ = kab_073_.get();
        kab_prudente_ = prudente_073_.get();
    }
    // il carico di missione (nodo 75): le armi che possono stare nelle baie, le baie, il carico consigliato di serie
    if (const std::string f = d + "/aerei/prizrak/baie.toml"; std::filesystem::exists(f)) {
        baie_ = DatiBaie::carica(f);
        baie_.rakurs = dati_rakurs_.massa_kg;   // 1.2.0: la massa del «Rakurs» sta coi suoi dati
        armeria_ = Armeria::carica(d + "/armi");
        baie_dati_ = true;
        // il riferimento delle tabelle d'inerzia: il consigliato pieno, con le armi che ha (dossier 09 §7.1), senza guardare la data
        CaricoMissione rif;
        std::array<int, 4> pieni{};
        for (std::size_t i = 0; i < 4; ++i)
            if (const Armeria::Voce* v = armeria_.trova(baie_.consigliato[i])) rif.baie[i].arma = v->id, rif.baie[i].quante = pieni[i] = 1;
        riferimento_ = masse_carico(rif, pieni, {}, baie_.consigliati_colpi, armeria_, baie_);
        carico_montato_ = carico_consigliato(armeria_, baie_, Data{});
        for (const auto& v : armeria_.armi) {
            auto q = std::make_unique<DatiArma>(v.d);
            q->tipo = TipoArma::bomba;
            q->guida = TipoGuida::nessuna;
            q->fasi.clear();
            q->ritardo_accensione = 0.0;
            q->frenata.presente = false;
            q->finezza_max = 0.0;
            q->sp.armamento_s = q->sp.armamento_m = 1e9;   // la spoletta non si arma mai: tocca inerte
            q->sp.autodistruzione = 0.0;
            // dove il nodo 77 ha tarato la resistenza (Kh-29, Kh-58), la copia con quella della 0.76: un nastro di prima che le getta le vede cadere come allora
            if (!v.d.cd_076.x.empty()) {
                auto q76 = std::make_unique<DatiArma>(*q);
                q76->cd = v.d.cd_076;
                inerti_076_[v.id] = std::move(q76);
            }
            inerti_[v.id] = std::move(q);
        }
        // la KAB-1500L per il consenso, col cono più stretto come la KAB-500L (0.77)
        if (const Armeria::Voce* v = armeria_.trova("kab1500l")) {
            kab1500_prudente_ = std::make_unique<DatiArma>(v->d);
            kab1500_prudente_->cono -= CONSENSO_CONO_DEG;
        }
    }
    // il localizzatore (0.77): FINZIONE sul modello della Fantasmagoriya
    if (const std::string f = d + "/sensori/localizzatore.toml"; std::filesystem::exists(f)) dati_loc_ = DatiLocalizzatore::carica(f);
    // i sensori passivi aria-aria (0.78): l'IRST sul modello dell'OLS-27, la firma infrarossa degli aerei del mondo, chi risponde al Parol'
    if (const std::string f = d + "/sensori/irst.toml", g = d + "/sensori/firma_ir.toml", h = d + "/sensori/iff_parol.toml";
        std::filesystem::exists(f) && std::filesystem::exists(g) && std::filesystem::exists(h)) {
        dati_irst_ = DatiIrst::carica(f);
        firme_ir_ = FirmeIR::carica(g);
        dati_iff_ = DatiIff::carica(h);
        sensori_dati_ = true;
    }
    // il radar aria-aria (0.80), sul modello dell'N010; l'avvisatore degli aerei dei nostri è lo stesso SPO-15
    if (const std::string f = d + "/radar/prizrak_radar.toml"; std::filesystem::exists(f)) {
        dati_rb_ = DatiRadarBordo::carica(f);
        if (const std::string g = d + "/sensori/spo15.toml"; std::filesystem::exists(g)) spo_amici_ = DatiBeryoza::carica(g);
        radar_dati_ = true;
    }
    carica_contromisure();   // 0.83
    // i missili aria-aria (0.81): cercatori, trapezio, eiettore. Il missile in volo ha il cono del giroscopio, non quello di designazione
    if (const std::string f = d + "/sensori/aria_aria.toml"; std::filesystem::exists(f)) {
        dati_aa_ = DatiAriaAria::carica(f);
        aa_dati_ = true;
        for (const Armeria::Voce& v : armeria_.armi)
            if (const DatiMissileAA* m = dati_aa_.trova(v.id); m && famiglia_aa(v.d) != FamigliaAA::nessuna) {
                auto q = std::make_unique<DatiArma>(v.d);
                q->cono = m->giroscopio_deg;
                aa_volo_[v.id] = std::move(q);
            }
    }
    // il cannone GSh-301 (0.79) e i suoi quattro proietti
    if (const std::string f = d + "/armi/gsh301.toml"; std::filesystem::exists(f)) {
        bool tutti = true;
        for (int i = 0; i < 4; ++i) tutti = tutti && std::filesystem::exists(d + "/armi/" + file_colpo(static_cast<TipoColpo>(i)) + ".toml");
        if (tutti) {
            dati_cannone_ = DatiCannone::carica(f);
            for (int i = 0; i < 4; ++i) dati_colpi_[static_cast<std::size_t>(i)] = std::make_unique<DatiArma>(DatiArma::carica(d + "/armi/" + file_colpo(static_cast<TipoColpo>(i)) + ".toml"));
            cannone_dati_ = true;
        }
    }
    // i modelli per la vista esterna (nodo 6)
    auto modello = [&](const char* nome) -> std::unique_ptr<Modello> {
        const std::string f = d + "/modelli/" + nome + ".toml";
        return std::filesystem::exists(f) ? std::make_unique<Modello>(Modello::carica(f)) : nullptr;
    };
    mod_prizrak_ = modello("prizrak");
    mod_kab_ = modello("kab500l");
    mod_mim_ = modello("mim23b");
    geometria_ = geometria_schermo(cockpit_);
    carta_ = carta_intera();
    carta_640_ = VistaCarta(terreno_.ovest(), terreno_.sud(), terreno_.est(), terreno_.nord(), geometria_nastro_640().zona("carta", "carta"));
    riparti();
}

void VoloProva::imposta_partenza_a_terra(double lat, double lon, double prua, double carburante_kg) {
    parte_a_terra_ = true;
    carburante_terra_ = carburante_kg;
    partenza_[0] = lat, partenza_[1] = lon, partenza_[2] = 0.0, partenza_[3] = prua;
    riparti();
}

void VoloProva::imposta_partenza(double lat, double lon, double sul_terreno, double prua) {
    parte_a_terra_ = false;
    partenza_[0] = lat;
    partenza_[1] = lon;
    partenza_[2] = sul_terreno;
    partenza_[3] = prua;
    riparti();
}

namespace {
// il genere per i danni, dal file del modello; vuoto: non si rompe
std::string genere_struttura(const std::string& m) {
    if (m == "blocco_caserma" || m == "hangar" || m == "sala_macchine" || m == "torre_controllo") return "edificio";
    if (m == "radome" || m == "torre_guardia" || m == "rampa_s75" || m == "cabina_fan_song") return "leggero";
    if (m == "serbatoio") return "serbatoio";
    if (m == "trasformatore") return "trasformatore";
    if (m == "portale_at") return "leggero";
    if (m == "ponte_stradale") return "ponte";
    if (m == "ricovero_gama") return "rinforzato";
    if (m.starts_with("ciminiera") || m.starts_with("torre_")) return "torre";
    return {};
}
}  // namespace

void VoloProva::crea_difesa() {
    // la difesa della slice, se ci sono i dati (scenario, siti, modelli, radar); altrimenti si vola senza
    difesa_.reset();
    centri_.clear();
    radar_civili_.clear();
    awacs_.clear();
    fatti_cielo_.clear();
    incontri_visti_.clear();
    scie_sentite_.clear();
    collisione_con_.clear();
    prove_.svuota();
    prove_letti_ = 0;
    coincidenze_ = {};   // 0.94
    civili_colpiti_.clear(), porte_viste_.clear(), civili_cielo_.clear();   // 0.95
    colpi_canna_civili_.clear();   // 0.100
    fuori_corridoio_ = -1, attribuzione_fuori_ = {}, in_ombra_di_.clear(), ombra_id_ = 0, ombra_s_ = 0.0;
    incidente_ = {}, accanto_.clear(), candidati_.clear(), accanto_visti_.clear(), accanto_indizi_ = accanto_avvistamenti_ = 0, tensione_incidente_ = 0.0, scorta_ = {};   // 0.96
    coincidenze_.imposta(segni_civili_.finestra_s, segni_civili_.distanza_m);
    spo_meteo_uditi_.clear();
    caccia_s_ = 0.0;
    voli_vivi_.reset();
    reazione_.reset();
    reazione_provata_ = false, piste_date_ = false;
    avvistati_.clear();
    // 0.89: i registri della prova e di chi ha visto; la prova ricomincia da capo
    prova_firma_ = {};
    avvistamenti_.clear();
    piano_spento_.fase = 0, piano_spento_.obiettivo_passato = false;
    firma_a_terra_ = true, firma_ordini_fissati_ = false;
    caduti_visti_.clear();
    voli_piazzali_.clear();
    etere_.reset();
    etere_provato_ = false;
    sentite_.clear();
    appelli_.clear();
    sentite_n_ = sentite_soccorso_ = 0;
    aereo_.scia(0.0, 0.0, 0.0, 0.0);
    if (calendario_toccato_ && calendario_) {
        calendario_->rifai();
        calendario_toccato_ = false;
    }
    colonne_.reset();
    nato_.reset();
    nato_provato_ = false;
    patto_provato_ = false;
    azzera_contromisure();
    lista_pronta_ = false;
    errore_difesa_.clear();
    guerra_azzera_098();   // 0.98
    fronte_azzera_101();   // 0.101
    const std::string sc = dati_ + "/scenari/slice_fulda.toml";
    if (terreno_.origine() == "procedurale" || !std::filesystem::exists(sc)) {
        prepara_strutture();
        applica_stato();
        return;
    }
    // 1.1.0 (regola fkp_105): la difesa e le colonne si posano sul terreno di questo volo, con i soli crateri delle sortite di prima. Al secondo
    // decollo dello stesso volo (il replay dopo l'analisi, una ripartenza) il terreno aveva ancora le buche del volo appena finito, e l'HPI
    // stava 1,2 m più in basso: niente di quel che decide il volo, ma un'altra immagine (i fotogrammi del ФКП non tornavano uguali)
    if (regole_.fkp_105) azzera_danni();
    try {
        std::map<std::string, std::array<double, 2>> spostati;
        for (const auto& q : stato_.spostati) spostati[q.posto] = {q.dx, q.dy};
        // 0.97 (regola avversario_097): in crisi le batterie I-HAWK stanno dove la dispersione le ha portate, oltre agli spostamenti di guerra
        for (const auto& [posto, d] : avv_.batterie_vere)
            if (d[0] != 0.0 || d[1] != 0.0) spostati[posto][0] += d[0], spostati[posto][1] += d[1];
        // 1.5.0 (regola ricognizione_109): la batteria che il foglio della missione sposta, solo in quella missione
        if (regole_.ricognizione_109)
            for (const auto& [posto, d] : mondo_missione_.sposta) spostati[posto][0] += d[0], spostati[posto][1] += d[1];
        difesa_ = std::make_unique<DifesaAerea>(dati_, sc, terreno_, altri_siti_, &spostati);
        if (regole_.ricognizione_109)
            for (const std::string& n : mondo_missione_.esche) difesa_->fai_esca(n);
        if (regole_.allerta != 1.0) difesa_->fattore_allerta(regole_.allerta);
    } catch (const std::exception& e) {
        errore_difesa_ = e.what();
    }
    colonne_ = std::make_unique<Colonne>(dati_, terreno_, 1986);
    prepara_strutture();
    applica_stato();
    prepara_esche();   // 0.97: solo disegno
}

void VoloProva::carica_fari(const std::string& dati) {
    fari_.clear();
    const std::string f = dati + "/sensori/fari.toml";
    if (!std::filesystem::exists(f)) return;
    const toml::table t = toml::parse_file(f);
    ark_min_khz_ = t["ark_min_khz"].value_or(ark_min_khz_);
    ark_max_khz_ = t["ark_max_khz"].value_or(ark_max_khz_);
    rsbn_canali_ = t["rsbn_canali"].value_or(rsbn_canali_);
    const double lom_p = t["lom_portata_km"].value_or(150.0) * 1000.0, lmm_p = t["lmm_portata_km"].value_or(50.0) * 1000.0;
    const double lom_d = t["lom_distanza_m"].value_or(4000.0), lmm_d = t["lmm_distanza_m"].value_or(1000.0);
    guerra_p_spento_ = t["guerra"]["p_spento"].value_or(guerra_p_spento_);
    guerra_p_falso_ = t["guerra"]["p_falso"].value_or(guerra_p_falso_);
    guerra_falso_min_ = t["guerra"]["falso_min_gradi"].value_or(guerra_falso_min_);
    guerra_falso_max_ = t["guerra"]["falso_max_gradi"].value_or(guerra_falso_max_);
    const auto* lista = t["faro"].as_array();
    if (!lista) return;
    const auto& cat = luoghi_->tutti();
    for (const auto& n : *lista) {
        const auto* q = n.as_table();
        if (!q) continue;
        Faro b;
        b.conf = (*q)["conf"].value_or(std::string{"B"});
        b.anno = (*q)["anno"].value_or(std::string{});
        const std::string luogo = (*q)["luogo"].value_or(std::string{});
        double cx = 0.0, cy = 0.0, pista = 0.0;
        if (!luogo.empty()) {
            const auto it = std::find_if(cat.begin(), cat.end(), [&](const Luogo& l) { return l.nome == luogo; });
            if (it == cat.end()) throw std::runtime_error(f + ": un faro su un luogo che non c'è: " + luogo);
            b.luogo = static_cast<int>(it - cat.begin());
            b.nome = luogo;
            cx = it->x, cy = it->y, pista = it->pista_m;
        } else {
            b.nome = (*q)["nome"].value_or(std::string{});
            terreno_.metri((*q)["lat"].value_or(0.0), (*q)["lon"].value_or(0.0), cx, cy);
        }
        b.nemico = (*q)["fazione"].value_or(std::string{}) == "nato";
        // un trasmettitore dove sta: una radio, o il faro di un aeroporto loro
        if (const int khz = (*q)["khz"].value_or(0); khz > 0) {
            Faro c = b;
            c.x = cx, c.y = cy, c.z = terreno_.quota(cx, cy) + 20.0;
            c.khz = khz, c.id = (*q)["id"].value_or(std::string{}), c.portata_m = (*q)["portata_km"].value_or(100.0) * 1000.0, c.in_lista = true;
            fari_.push_back(std::move(c));
        }
        // sull'asse della pista, prima della soglia: da dove si arriva volando con quella prua
        const double prua = (*q)["prua_pista"].value_or(0.0) * G;
        const auto sull_asse = [&](Faro q2, double d) {
            q2.x = cx - std::sin(prua) * (pista / 2.0 + d), q2.y = cy - std::cos(prua) * (pista / 2.0 + d);
            q2.z = terreno_.quota(q2.x, q2.y) + 20.0;
            return q2;
        };
        if (const int khz = (*q)["lom_khz"].value_or(0); khz > 0) {
            Faro c = sull_asse(b, (*q)["lom_m"].value_or(lom_d));
            c.khz = khz, c.id = (*q)["lom_id"].value_or(std::string{}), c.portata_m = lom_p, c.in_lista = true;
            fari_.push_back(std::move(c));
        }
        if (const int khz = (*q)["lmm_khz"].value_or(0); khz > 0) {
            Faro c = sull_asse(b, (*q)["lmm_m"].value_or(lmm_d));
            c.khz = khz, c.id = (*q)["lmm_id"].value_or(std::string{}), c.portata_m = lmm_p;
            fari_.push_back(std::move(c));
        }
        if (const int ch = (*q)["rsbn_canale"].value_or(0); ch > 0) {
            Faro c = b;
            // l'RSBN ha la sua posizione, se la fonte la dà
            double rx = cx, ry = cy;
            if ((*q)["rsbn_lat"].value_or(0.0) != 0.0) terreno_.metri((*q)["rsbn_lat"].value_or(0.0), (*q)["rsbn_lon"].value_or(0.0), rx, ry);
            c.x = rx, c.y = ry, c.z = terreno_.quota(rx, ry) + 20.0;
            c.rsbn = ch, c.id = (*q)["rsbn_id"].value_or(std::string{}), c.in_lista = true;
            fari_.push_back(std::move(c));
        }
    }
}

void VoloProva::effetti_avionica() {
    // quel che un apparato muto si porta via: il SAU coi suoi modi, il Relyef che lo guida, il calcolatore con la rotta, il laser senza corrente
    const bool sau_ok = avionica_.funziona(Avionica::sau), calc_ok = avionica_.funziona(Avionica::calcolatore), inerz_ok = !avionica_.nav_persa();
    const ModoSau m = aereo_.modo_sau();
    if (!sau_ok && m != ModoSau::spento) aereo_.sau(ModoSau::spento);
    if ((!calc_ok || !inerz_ok) && (m == ModoSau::rotta || m == ModoSau::circuito)) aereo_.sau(ModoSau::spento);
    // senza dati d'aria non tiene né quota né rotta: li prende dalle stesse prese delle lancette
    if (avionica_.dati_aria_persi() && aereo_.modo_sau() != ModoSau::spento) aereo_.sau(ModoSau::spento);
    if (!sau_ok || !calc_ok) ippodromo_.attivo = false;
    // il Relyef vuole il radioaltimetro: senza, non sa quanto è alto sul terreno
    if (suolo_attivo_ && (!sau_ok || !avionica_.funziona(Avionica::relyef) || !avionica_.funziona(Avionica::radioaltimetro))) {
        suolo_attivo_ = suolo_cabrata_ = false;
        aereo_.sau_traiettoria_via();
    }
    if (!avionica_.bus()) laser_ = laser_da_auto_ = false;
    for (const auto& q : avionica_.messaggi()) annota(q);
}

void VoloProva::cambia_luce(Luce l) {
    if (l == luce_ora_) return;
    luce_ora_ = l;
    pal_ = l == Luce::notte ? pal_notte_ : l == Luce::crepuscolo ? pal_crepuscolo_ : pal_giorno_;
    nebbia_ = l == Luce::notte ? nebbia_notte_ : l == Luce::crepuscolo ? nebbia_crepuscolo_ : nebbia_giorno_;
    for (int i = 0; i < 256; ++i) {
        const auto c = pal_.rgb(i);
        luminanza_[static_cast<std::size_t>(i)] = (0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0;
    }
}

double VoloProva::livello_per_lux(double lux) const {
    // Ward, «A Contrast-Based Scalefactor for Luminance Display», Graphics Gems IV (1994): lo schermo mostra quello che l'occhio vedrebbe, alla stessa soglia di contrasto.
    // Luminanza del mondo in cd/m² dal lux e dalla riflettanza; poi, a metà scala dello schermo, la legge. Sullo schermo il nero non è zero: è il primo colore della rampa
    const double lw = std::max(lux, 0.0) * pl_.albedo / std::numbers::pi;
    const double m = std::pow((1.219 + std::pow(pl_.ld_max / 2.0, 0.4)) / (1.219 + std::pow(lw, 0.4)), 2.5) / pl_.ld_max;
    const double y = y_livello_[0] + m * lw;
    int l = 0;
    while (l < LIVELLI_LUCE - 2 && y_livello_[static_cast<std::size_t>(l + 1)] < y) ++l;
    const double a = y_livello_[static_cast<std::size_t>(l)], b = y_livello_[static_cast<std::size_t>(l + 1)];
    return l + std::clamp(b > a ? (y - a) / (b - a) : 0.0, 0.0, 1.0);
}

void VoloProva::imposta_sole(int giorno_anno, double ore, double lat, double lon) {
    cielo_giorno_ = giorno_anno;
    cielo_ora0_ = ore, cielo_lat_ = lat, cielo_lon_ = lon;
    regime_termico_.clear();
    aggiorna_cielo(ore);
    scegli_lotti();   // 1.16.0: il giorno e l'ora del decollo
}

void VoloProva::luce_notte(double lux, double e_luna, Illuminazione& il) const {
    // la Luna fa ombre, le stelle no. Sul piano orizzontale la somma dà il livello
    const double livello = livello_per_lux(lux);
    const double sl = il.luna_su ? std::max(std::sin(luna_.el_gradi * G), 0.2) : 0.0, parte_luna = e_luna > 0.0 ? std::min(e_luna / lux, 0.8) : 0.0;
    il.ambiente = livello * (1.0 - parte_luna);
    il.diffusa = sl > 0.0 ? livello * parte_luna / sl : 0.0;
}

void VoloProva::aggiorna_cielo(double ore) {
    const int giorno_anno = cielo_giorno_;
    const double lat = cielo_lat_, lon = cielo_lon_;
    cielo_ora_ = ore;
    const PosizioneSole p = posizione_sole(giorno_anno, ore, lat, lon);
    luna_ = posizione_luna(giorno_anno, ore, lat, lon);
    sole_el_ = p.el_gradi;
    sole_az_ = p.az_gradi;
    // il tempo: da qui vengono le nubi, la luce che passa, la visibilità e le temperature. Il bilancio termico si rifà quando cambia il regime
    if (meteo_imposto_) {}   // le prove e le istantanee: quel tempo resta
    else if (regime_fisso_.empty()) meteo_ora_ = meteo_dati_.a(giorno_anno, ore, regole_.correzioni_0731);
    else if (meteo_dati_.ha_regime(regime_fisso_)) meteo_ora_ = regole_.correzioni_0731 ? meteo_dati_.fisso(regime_fisso_, giorno_anno, ore) : meteo_dati_.fisso(regime_fisso_);   // 0.73.1: col regime fisso il tempo passa, e i temporali ci sono
    if (!meteo_imposto_ && vento_076_ && regole_.aggancio_076 && !regime_fisso_.empty()) meteo_ora_.vento_medio = true;   // 0.76: «Porta aperta» col vento, che il consenso conosce misurato
    const double coperto = meteo_ora_.copertura(), passa = 1.0 - 0.75 * std::pow(coperto, 3.4);   // Kasten e Czeplak (dossier 07 §6.2)
    if (regime_termico_ != meteo_ora_.regime || regime_termico_.empty()) {
        regime_termico_ = meteo_ora_.regime.empty() ? "?" : meteo_ora_.regime;
        const auto& cl = pl_.clima[static_cast<std::size_t>(std::clamp((giorno_anno - 1) * 12 / 365, 0, 11))];
        // col meteo il vento è quello del regime; sul cielo fisso della tavola 5, quello del mese
        termico_.calcola(giorno_anno, lat, lon, ModelloTermico::Clima{cl[0], cl[1], cl[2], regime_fisso_.empty() ? meteo_ora_.vento_m_s : cl[3], coperto});
    }
    const auto verso = [](double az_g, double el_g) {
        const double az = az_g * G, el = el_g * G;
        return V3{std::sin(az) * std::cos(el), std::cos(az) * std::cos(el), std::sin(el)};
    };
    // l'eclissi del 17 ottobre 1986: solo quella sera, e il resto dei conti come sempre
    double ecl = 1.0;
    eclissi_ = false;
    if (giorno_anno == 290) {
        const double dt = std::abs(ore - 1.0 - pl_.ecl_massimo);
        if (dt < pl_.ecl_totale / 2.0) ecl = pl_.ecl_resta, eclissi_ = true;
        else if (dt < pl_.ecl_parziale / 2.0) ecl = pl_.ecl_resta + (1.0 - pl_.ecl_resta) * (dt - pl_.ecl_totale / 2.0) / ((pl_.ecl_parziale - pl_.ecl_totale) / 2.0), eclissi_ = ecl < 0.5;
    }
    const double e_luna = lux_luna(luna_.el_gradi, luna_.fase_gradi) * ecl * passa;
    e_luna_ = e_luna;
    // coperto senza Luna: 0,0001 lux invece di 0,0002 (dossier 07 §1)
    lux_ = lux_sole(sole_el_) * passa + e_luna + 0.0002 * (1.0 - 0.5 * coperto);
    sole_passa_ = passa;
    il_ = il_giorno_;
    il_.sole_vero = verso(p.az_gradi, p.el_gradi);
    il_.sole_disco = sole_el_ > -0.8;
    il_.rosso = 0.6 * std::clamp(1.0 - std::abs(sole_el_ + 0.5) / 5.5, 0.0, 1.0) * (1.0 - coperto * coperto);
    il_.nubi = meteo_ora_.strati;
    prepara_tempo();
    il_.sole = verso(p.az_gradi, p.el_gradi);
    il_.stelle = sole_el_ < -6.0;
    il_.luna_su = luna_.el_gradi > 0.0 && sole_el_ < 6.0;
    il_.luna = verso(luna_.az_gradi, luna_.el_gradi);
    il_.luna_fase = luna_.fase_gradi;
    il_.luna_eclissi = eclissi_;
    notte_ = sole_el_ < -6.0;
    if (sole_el_ >= 6.0) {
        cambia_luce(Luce::giorno);
    } else if (!notte_) {
        // il crepuscolo: dal giorno alla notte. Sopra l'orizzonte il Sole basso; sotto, solo la luce del cielo, finché la legge non la fa scendere
        cambia_luce(Luce::crepuscolo);
        const double f = std::clamp((sole_el_ + 6.0) / 12.0, 0.0, 1.0);
        il_.ambiente = std::min(il_giorno_.ambiente, livello_per_lux(lux_));
        il_.diffusa = std::max(0.0, sole_el_) / 6.0 * 19.0;
        il_.visibilita = 16000.0 + f * 29000.0;
        il_.livello_fumo = il_.ambiente + 2.0;
    } else {
        cambia_luce(Luce::notte);
        const double f = std::clamp((std::log10(lux_) - pl_.log_buio) / (pl_.log_chiaro - pl_.log_buio), 0.0, 1.0);
        if (il_.luna_su) il_.sole = il_.luna;
        luce_notte(lux_, e_luna, il_);
        il_.ambiente = std::min(il_giorno_.ambiente, il_.ambiente);
        il_.visibilita = pl_.vis_buio + f * (pl_.vis_chiaro - pl_.vis_buio);
        il_.livello_fumo = livello_per_lux(lux_);
    }
    // sotto il coperto la luce è diffusa: meno diretta, più di tutto il cielo. E la foschia del tempo, se è peggio di quella della luce; sopra le nubi l'aria è limpida
    if (coperto > 0.0 && sole_el_ >= 0.0) {
        il_.diffusa *= passa;
        il_.ambiente = std::min(il_.ambiente + 5.0 * coperto, 15.0);
    }
    {
        double cima = -1e9;
        for (const auto& n : meteo_ora_.strati) cima = std::max(cima, n.cima);
        if (aereo_.stato().z <= cima || meteo_ora_.strati.empty()) il_.visibilita = std::min(il_.visibilita, meteo_ora_.visibilita_m);
    }
    if (dentro_cella_) il_.visibilita = std::min(il_.visibilita, 600.0);   // nel nucleo non si vede niente: STIMA [B]
    // il cielo passa dal crepuscolo alla notte durante il crepuscolo nautico, e dal giorno al crepuscolo attorno ai 6°: senza scatti
    pal_ = luce_ora_ == Luce::notte ? pal_notte_ : luce_ora_ == Luce::crepuscolo ? pal_crepuscolo_ : pal_giorno_;
    if (sole_el_ > -9.0 && sole_el_ < -5.0) pal_ = Palette::mescola(pal_notte_, pal_crepuscolo_, (sole_el_ + 9.0) / 4.0);
    else if (sole_el_ >= 5.0 && sole_el_ < 7.0) pal_ = Palette::mescola(pal_crepuscolo_, pal_giorno_, (sole_el_ - 5.0) / 2.0);
    for (int i = 0; i < 256; ++i) {
        const auto c = pal_.rgb(i);
        luminanza_[static_cast<std::size_t>(i)] = (0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0;
    }
    // le ombre: col Sole, o con la Luna quando la luce è la sua. Il Sole sotto l'orizzonte non ne fa
    const double el_luce = sole_el_ >= 0.0 ? sole_el_ : il_.luna_su && notte_ ? luna_.el_gradi : -1.0;
    const double forza = (sole_el_ >= 0.0 ? 0.5 : il_.luna_su && notte_ && !eclissi_ ? 0.5 * std::min(e_luna / lux_, 1.0) : 0.0) * (1.0 - coperto);
    il_.ombre_rilievo = grafica_.ombre_rilievo && el_luce > 0.0 && el_luce < 35.0 && forza > 0.1;
    il_.nubi_piene = grafica_.nubi_piene;
    il_.ombre_modelli = grafica_.ombre_modelli ? forza : 0.0;
    // le temperature di adesso, per il canale termico
    {
        using MT = ModelloTermico;
        const auto gr = [&](MT::Materiale m) { return termico_.temperatura(m, ore); };
        const double aria = termico_.aria(ore);
        termica_ora_.aria = aria;
        termica_ora_.cielo = termico_.cielo(ore);
        termica_ora_.beta_m = pl_.ir_beta_km / 1000.0;
        termica_ora_.suolo = {0.5 * (gr(MT::erba) + gr(MT::suolo_secco)), gr(MT::erba), 0.5 * (gr(MT::erba) + aria), 0.5 * (gr(MT::erba) + aria), gr(MT::acqua), gr(MT::cemento) + 2.0, gr(MT::asfalto), gr(MT::suolo_secco)};
        // la pioggia bagna tutto: il contrasto quasi sparisce (dossier 07 §6.5); e assorbe, 0,3–1/km (dossier 06 §5.2)
        const double bagnato = std::min(meteo_ora_.pioggia_mm_h / 2.0, 0.9);
        for (double& q : termica_ora_.suolo) q += (aria - q) * bagnato;
        if (meteo_ora_.pioggia_mm_h > 0.0) termica_ora_.beta_m += std::min(0.3 + 0.1 * meteo_ora_.pioggia_mm_h, 1.0) / 1000.0;
    }
}

LatoColpo VoloProva::lato_colpo(double x, double y) {
    // da che parte del confine è scoppiata: la NATO libera le armi solo per le bombe di qua (0.73.1). Senza la carta, di qua, come prima
    if (!confine_) {
        const std::string f = dati_ + "/traffico_aereo/rete.toml";
        confine_ = std::filesystem::exists(f) ? ConfineInterno::carica(f, terreno_) : ConfineInterno{};
    }
    return {confine_->a_est(x, y), confine_->distanza(x, y)};
}

std::string VoloProva::testo_meteo() const {
    return cielo_giorno_ < 0 ? std::string{} : meteo_dati_.previsione(cielo_giorno_, cielo_ora_, meteo_ora_);
}

bool VoloProva::nube_fra(double ax, double ay, double az, double bx, double by, double bz) const {
    // la linea attraversa i piani di ogni strato: dove li taglia c'è la nube o no. Dentro uno strato conta anche il punto di partenza
    for (const StratoNube& n : meteo_ora_.strati) {
        if ((az < n.base && bz < n.base) || (az > n.cima && bz > n.cima)) continue;
        for (const double q : {n.base, n.cima}) {
            if ((az - q) * (bz - q) >= 0.0) continue;
            const double f = (q - az) / (bz - az);
            if (n.copre(ax + (bx - ax) * f, ay + (by - ay) * f)) return true;
        }
        if (az >= n.base && az <= n.cima && n.copre(ax, ay)) return true;
        if (bz >= n.base && bz <= n.cima && n.copre(bx, by)) return true;
    }
    if (!meteo_ora_.celle.empty())
        for (int k = 0; k <= 24; ++k) {
            const double f = k / 24.0;
            if (meteo_ora_.cella_a(ax + (bx - ax) * f, ay + (by - ay) * f, az + (bz - az) * f)) return true;
        }
    return false;
}

std::string VoloProva::testo_cielo() const {
    if (!notte_ && sole_el_ >= 0.0) return "SOLE " + numero(sole_el_, 0);
    if (eclissi_) return "LUNA IN ECLISSE";
    if (luna_.el_gradi <= 0.0) return "SENZA LUNA";
    const double i = luna_.fase_gradi;
    return std::string(i < 30.0 ? "LUNA PIENA " : i < 75.0 ? "GIBBOSA " : i < 105.0 ? "QUARTO " : "FALCE ") + numero(luna_.el_gradi, 0);
}

double VoloProva::fattore_canale_a(double lux) const {
    if (appannato_ > 0.0 && canale_ != Canale::ir) lux *= std::max(1.0 - 0.8 * appannato_, 0.05);   // la finestra della torretta appannata toglie luce (dossier 07 §7.5). STIMA
    if (canale_ == Canale::ir) {
        // il termico non guarda la luce: conta se è freddo. Oltre l'uso continuo il rumore cresce fino a coprire tutto
        if (!ir_pronto()) return 0.0;
        return 1.0 - std::clamp((ir_uso_s_ - pl_.ir_uso_max) / 60.0, 0.0, 1.0);
    }
    if (canale_ == Canale::tv) {
        if (lux >= pl_.tv_pieno) return 1.0;
        if (lux <= pl_.tv_cieco) return 0.0;
        return std::log(lux / pl_.tv_cieco) / std::log(pl_.tv_pieno / pl_.tv_cieco);
    }
    if (lux >= pl_.bl_troppa) return 0.0;   // di giorno l'intensificatore si acceca
    if (lux >= pl_.bl_pieno) return 1.0;
    const double f = std::clamp((std::log10(lux) - pl_.log_buio) / (std::log10(pl_.bl_pieno) - pl_.log_buio), 0.0, 1.0);
    return pl_.bl_minimo + (1.0 - pl_.bl_minimo) * f;
}

double VoloProva::lux_a(double x, double y, double z) const {
    // un bengala è una sorgente: candele sul quadrato della distanza, per il coseno sul suolo
    double e = lux_;
    for (const Bengala& b : bengala_) {
        const double dx = x - b.x, dy = y - b.y, dz = b.z - z, d2 = dx * dx + dy * dy + dz * dz;
        if (dz > 0.0) e += pl_.bengala_cd * dz / std::sqrt(d2) / d2;
    }
    return e;
}

double VoloProva::campo_vista() const {
    if (canale_ == Canale::ir) return pl_.ir_campo;
    const double c = torretta_.campo_deg();
    return canale_ == Canale::tv ? c : c >= pl_.bl_largo ? pl_.bl_largo : pl_.bl_stretto;
}

double VoloProva::righe_canale() const {
    return canale_ == Canale::ir ? pl_.ir_righe : 400.0;
}

std::string VoloProva::avviso_termico() const {
    if (ir_guasto_) return "GUASTO";
    if (!ir_acceso_ && ir_freddo_s_ <= 0.0) return ir_bombola_s_ <= 0.0 ? "BOMBOLA VUOTA" : "SPENTO";
    if (ir_bombola_s_ <= 0.0) return "BOMBOLA VUOTA";
    if (ir_freddo_s_ < pl_.ir_raffreddamento) {
        const int s = static_cast<int>(pl_.ir_raffreddamento - ir_freddo_s_);
        return (ir_acceso_ ? "RAFFR " : "SI SCALDA ") + std::to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + std::to_string(s % 60);
    }
    if (ir_uso_s_ > pl_.ir_uso_max) return "CALDO";
    if (ir_bombola_s_ < 120.0) return "RISERVA";
    return "";
}

void VoloProva::cambia_luce_cabina() {
    luce_rossa_ = (luce_rossa_ + 1) % 4;
    if (luce_rossa_ == 0) lampada_spenta_passo_ = passi_;
}

void VoloProva::allarme_bengala(double x, double y) {
    // Di notte, chi è stato colpito tira su i bengala, dopo un po'. Solo se lì c'è qualcuno
    if (sole_el_ > -3.0) return;
    bool qualcuno = false;
    const auto vicino = [&](const std::vector<Istanza>& v) {
        for (const Istanza& i : v)
            if (std::hypot(i.x - x, i.y - y) < pl_.bengala_raggio) return true;
        return false;
    };
    if (difesa_) qualcuno = vicino(difesa_->istanze());
    if (!qualcuno && colonne_) qualcuno = vicino(colonne_->istanze());
    if (!qualcuno) return;
    for (const AllarmeBengala& a : allarmi_bengala_)
        if (std::hypot(a.x - x, a.y - y) < pl_.bengala_raggio) return;
    allarmi_bengala_.push_back({x, y, static_cast<double>(passi_) / 60.0 + pl_.bengala_ritardo, pl_.bengala_quanti});
}

void VoloProva::passo_notte(double dt) {
    // il cielo va avanti col volo; ogni dieci secondi basta: il Sole fa un quarto di grado al minuto
    if (cielo_giorno_ >= 0 && passi_ % 600 == 0) aggiorna_cielo(cielo_ora0_ + static_cast<double>(passi_) / 216000.0);
    // la nube sulla linea di mira: la torretta perde il punto come dietro le baie, e il laser non ci arriva
    if (passi_ % 6 == 0) {
        const auto& q = aereo_.stato();
        nube_mira_ = punto_ && (!meteo_ora_.strati.empty() || !meteo_ora_.celle.empty()) && nube_fra(q.x, q.y, q.z - 2.0, (*punto_)[0], (*punto_)[1], (*punto_)[2]);
        // la foschia sul laser: andata e ritorno verso il cercatore; sotto il 2% non basta. La soglia del cercatore non si conosce: STIMA [B] (dossier 07 §7.1)
        foschia_laser_ = punto_ && std::exp(-estinzione_laser_km(meteo_ora_.visibilita_m / 1000.0) * 2.0 * std::hypot(q.x - (*punto_)[0], q.y - (*punto_)[1], q.z - (*punto_)[2]) / 1000.0) < 0.02;
    }
    // il mondo del cielo coperto si misura anche qui: chi guarda dal suolo vede il Prizrak con la luce che c'è (dossier 07 §5.2)
    if (difesa_ && passi_ % 60 == 0) {
        const auto& q = aereo_.stato();
        double e = lux_;
        for (const Bengala& b : bengala_) {
            const double dx = q.x - b.x, dy = q.y - b.y, dz = q.z - b.z, d2 = dx * dx + dy * dy + dz * dz;
            e += pl_.bengala_cd / std::max(d2, 1.0);
        }
        difesa_->osserva(static_cast<double>(passi_) / 60.0, 1.0, bersaglio(), e, meteo_ora_.visibilita_m, volo_.postbruciatore, notte_, [this](double ax, double ay, double az, double bx, double by, double bz) { return nube_fra(ax, ay, az, bx, by, bz); });
    }
    // 0.77: la fiamma e il fumo dei missili in volo, una volta al secondo
    if (difesa_ && regole_.guidate_077 && passi_ % 60 == 15)
        for (const Ordigno& b : bombe_) {
            if (b.d->tipo != TipoArma::missile) continue;
            double motore = 0.0;
            for (const auto& f : b.d->fasi) motore += f.durata;
            const double acceso = b.t - b.d->ritardo_accensione;
            if (acceso < 0.0 || acceso > motore + 10.0) continue;   // finito il motore, la scia resta una decina di secondi (STIMA)
            difesa_->osserva_missile(static_cast<double>(passi_) / 60.0, 1.0, b.x, b.y, b.z, acceso < motore, lux_, meteo_ora_.visibilita_m, notte_,
                                     [this](double ax, double ay, double az, double bx, double by, double bz) { return nube_fra(ax, ay, az, bx, by, bz); });
        }
    if (difesa_ && colonne_ && passi_ % 60 == 30) {
        // le colonne NATO, una volta al secondo: la testa di chi marcia e non è distrutta
        const double t_ora = static_cast<double>(passi_) / 60.0;
        std::vector<DifesaAerea::OcchiColonna> chi;
        const auto& cc = colonne_->colonne();
        for (int i = 0; i < static_cast<int>(cc.size()); ++i) {
            const auto& c = cc[static_cast<std::size_t>(i)];
            if (c.fazione != "nato" || c.quanti <= 0 || colonne_->mezzi()[static_cast<std::size_t>(c.primo)].distrutto) continue;
            const auto q = colonne_->testa(i, t_ora);
            chi.push_back({"COLONNA " + c.nome, q[0], q[1], terreno_.quota(q[0], q[1])});
        }
        difesa_->osserva_colonne(t_ora, 1.0, chi, bersaglio(), lux_, meteo_ora_.visibilita_m, volo_.postbruciatore, notte_, [this](double ax, double ay, double az, double bx, double by, double bz) { return nube_fra(ax, ay, az, bx, by, bz); });
    }
    const double ora = static_cast<double>(passi_) / 60.0;
    // i bengala: scendono col paracadute e si spengono
    std::erase_if(bengala_, [&](const Bengala& b) { return b.fine_s < ora; });
    for (Bengala& b : bengala_) b.z -= pl_.bengala_discesa * dt;
    for (AllarmeBengala& a : allarmi_bengala_) {
        if (a.rimasti <= 0 || ora < a.prossimo_s) continue;
        std::uint64_t h = (static_cast<std::uint64_t>(passi_) + 1) * 0x9E3779B97F4A7C15ull;
        h = (h ^ (h >> 29)) * 0xBF58476D1CE4E5B9ull;
        const double x = a.x + (static_cast<double>(h & 0xFFFF) / 65535.0 - 0.5) * 1200.0, y = a.y + (static_cast<double>((h >> 16) & 0xFFFF) / 65535.0 - 0.5) * 1200.0;
        bengala_.push_back({x, y, terreno_.quota(x, y) + pl_.bengala_quota, ora + pl_.bengala_s});
        a.prossimo_s = ora + pl_.bengala_ritmo;
        --a.rimasti;
    }
    // il termico: il gas raffredda finché c'è, e chi non raffredda si scalda
    const bool freddo = ir_acceso_ && !ir_guasto_ && ir_bombola_s_ > 0.0 && avionica_.bus();
    if (freddo) {
        ir_bombola_s_ = std::max(ir_bombola_s_ - dt, 0.0);
        ir_freddo_s_ = std::min(ir_freddo_s_ + dt, pl_.ir_raffreddamento);
        if (ir_bombola_s_ <= 0.0) annota("TERMICO: BOMBOLA VUOTA");
    } else {
        ir_freddo_s_ = std::max(ir_freddo_s_ - dt, 0.0);
    }
    if (canale_ == Canale::ir && ir_pronto() && torretta_fuori()) ir_uso_s_ += dt;
    else ir_uso_s_ = std::max(ir_uso_s_ - dt * pl_.ir_uso_max / pl_.ir_pausa, 0.0);
    // il guasto: il 10% per sortita, se il termico ha lavorato per tutta la bombola; più sotto carico. Un'estrazione ogni 10 s, solo da acceso: chi non lo usa non cambia niente
    if (freddo && passi_ % 600 == 0) {
        std::uint64_t h = (static_cast<std::uint64_t>(passi_) ^ 0x5851F42D4C957F2Dull) * 0x9E3779B97F4A7C15ull;
        h = (h ^ (h >> 31)) * 0xBF58476D1CE4E5B9ull;
        const double p = -std::log(1.0 - pl_.ir_guasto_sortita) * 10.0 / pl_.ir_bombola * std::max(std::abs(aereo_.nz()) / 2.0, 1.0);
        if (static_cast<double>(h >> 40) / 16777216.0 < p) {
            ir_guasto_ = true;
            annota("TERMICO GUASTO");
        }
    }
}

void VoloProva::prepara_luci() {
    // Le luci di una città: gialle e bianche, fitte al centro. Punti fissi, dal nome. Campo aperto niente: è una resa, non un censimento
    if (!luci_gruppi_.empty()) return;
    const auto& cat = luoghi_->tutti();
    const auto casuale = [](std::uint64_t h) {
        h = (h * 0x9E3779B97F4A7C15ull);
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
        return h ^ (h >> 27);
    };
    for (int k = 0; k < static_cast<int>(cat.size()); ++k) {
        const Luogo& l = cat[static_cast<std::size_t>(k)];
        GruppoLuci g;
        g.luogo = k, g.x = l.x, g.y = l.y;
        if (l.tipo == Luogo::Tipo::citta) {
            const int n = l.rango <= 1 ? 500 : l.rango == 2 ? 160 : 40;
            g.raggio = l.rango <= 1 ? 6000.0 : l.rango == 2 ? 2500.0 : 900.0;
            for (int i = 0; i < n; ++i) {
                const std::uint64_t h = casuale(static_cast<std::uint64_t>(k) * 7919u + static_cast<std::uint64_t>(i));
                const double a = static_cast<double>(h & 0xFFFF) / 65535.0 * 2.0 * std::numbers::pi, r = g.raggio * std::pow(static_cast<double>((h >> 16) & 0xFFFF) / 65535.0, 0.8);
                const double x = l.x + std::sin(a) * r, y = l.y + std::cos(a) * r;
                g.punti.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(terreno_.quota(x, y) + 12.0), static_cast<std::uint8_t>((h >> 32) % 5 == 0 ? blocco::SISTEMA + 15 : blocco::SPIE + 6)});
            }
        } else if (l.tipo == Luogo::Tipo::aeroporto && l.pista_m > 0.0) {
            // La pista: due file bianche ai bordi, ogni 60 m; la soglia di qua verde e quella di là rossa; davanti a ogni soglia 900 m di luci d'avvicinamento, con le barre a 300 e 600 m
            // (dossier 15 §17: forma sovietica «Luch», STIMA per il resto). In guerra si spengono all'allarme. La Sosna non esiste: si accende solo per chi rientra
            g.militare = true;
            g.sosna = l.nome.find("Sosna") != std::string::npos;
            g.raggio = l.pista_m + 1800.0;
            const double ux = std::sin(l.pista_prua * G), uy = std::cos(l.pista_prua * G);
            g.ux = ux, g.uy = uy;
            const auto luce = [&](double u, double lato, std::uint8_t colore, double su) {
                const double x = l.x + ux * u + uy * lato, y = l.y + uy * u - ux * lato;
                return LucePunto{static_cast<float>(x), static_cast<float>(y), static_cast<float>(terreno_.quota(x, y) + su), colore};
            };
            const auto bianca = static_cast<std::uint8_t>(blocco::SISTEMA + 15);
            for (double u = -l.pista_m / 2.0; u <= l.pista_m / 2.0; u += 60.0)
                for (const double lato : {-25.0, 25.0}) g.punti.push_back(luce(u, lato, bianca, 3.0));
            for (int t = 0; t < 2; ++t) {
                const double verso = t == 0 ? -1.0 : 1.0, soglia = verso * l.pista_m / 2.0;
                for (double lato = -24.0; lato <= 24.0; lato += 6.0) g.testata[t].push_back(luce(soglia, lato, bianca, 1.5));
                for (double oltre = 60.0; oltre <= 900.0; oltre += 60.0) g.punti.push_back(luce(soglia + verso * oltre, 0.0, bianca, 2.0 + oltre * 0.01));
                for (const double oltre : {300.0, 600.0})
                    for (double lato = -24.0; lato <= 24.0; lato += 6.0) g.punti.push_back(luce(soglia + verso * oltre, lato, bianca, 2.0 + oltre * 0.01));
            }
        } else if (l.tipo == Luogo::Tipo::base || l.tipo == Luogo::Tipo::sam || l.tipo == Luogo::Tipo::radar) {
            // il perimetro di un sito: otto lampioni gialli, STIMA
            if (l.pianta_presente) {
                g.militare = true;
                g.raggio = 300.0;
                for (int i = 0; i < 8; ++i) {
                    const double a = i * std::numbers::pi / 4.0, x = l.x + std::sin(a) * 280.0, y = l.y + std::cos(a) * 280.0;
                    g.punti.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(terreno_.quota(x, y) + 6.0), static_cast<std::uint8_t>(blocco::SPIE + 6)});
                }
            }
        }
        if (!g.punti.empty()) luci_gruppi_.push_back(std::move(g));
    }
}

void VoloProva::lampo(double x, double y, double z, double raggio, double livello, double durata) {
    {
        // lo scoppio negli occhi: più è grande e vicino, più si perde il buio. Solo disegno
        const auto& st = aereo_.stato();
        adatt_ *= 1.0 - std::clamp(raggio * 20.0 / std::max(std::hypot(st.x - x, st.y - y), 100.0), 0.0, 1.0) * 0.8;
    }
    if (notte_ || sole_el_ < 6.0) lampi_.push_back({x, y, z, static_cast<double>(passi_) / 60.0 + durata, raggio, livello});
}

void VoloProva::luci_della_scena() {
    // Di giorno niente: la resa resta quella di sempre
    il_.dinamiche.clear();
    luci_ora_.clear();
    if (sole_el_ >= 0.0) return;
    const double ora = static_cast<double>(passi_) / 60.0;
    const auto& s = aereo_.stato();
    constexpr double LONTANO_M = 40000.0;
    const auto vicino = [&](double x, double y) { return std::hypot(x - s.x, y - s.y) < LONTANO_M; };
    const auto aggiungi = [&](double x, double y, double z, double r, double l) { il_.dinamiche.push_back({{x, y, z}, r, l}); };
    // gli scoppi: un lampo, che si spegne
    std::erase_if(lampi_, [&](const Lampo& q) { return q.fine_s < ora; });
    for (const Lampo& q : lampi_)
        if (vicino(q.x, q.y)) aggiungi(q.x, q.y, q.z, q.raggio, q.livello);
    // quel che brucia, tremando; i serbatoi più di un mezzo (dossier 16 §7.13)
    for (const Fuoco& f : fuochi_)
        if (vicino(f.x, f.y)) {
            const double trema = 0.85 + 0.15 * std::sin(ora * 9.0 + f.x);
            aggiungi(f.x, f.y, f.z + 5.0, f.fine_s - ora > riparazioni_.relitto_s ? 1200.0 : 350.0, (f.fine_s - ora > riparazioni_.relitto_s ? 12.0 : 7.0) * trema);
        }
    // i motori dei missili finché bruciano, e il nostro postbruciatore a bassa quota
    if (difesa_)
        for (const auto& m : difesa_->missili())
            if (m.o.t < 25.0) aggiungi(m.o.x, m.o.y, m.o.z, 900.0, 10.0);
    if (volo_.postbruciatore) aggiungi(s.x, s.y, s.z, 500.0, 9.0);
    // 0.83 (solo disegno): i bengala di contromisura finché bruciano: una luce che illuminano attorno, e un punto che si vede da lontano
    if (cm_attive())
        for (const BengalaCM& b : cm_.bengala())
            if (vicino(b.x, b.y)) {
                aggiungi(b.x, b.y, b.z, 700.0, 9.0 * std::min(cm_.intensita(b) / 2000.0, 1.5));
                luci_ora_.push_back({static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.z), static_cast<std::uint8_t>(blocco::SISTEMA + 15), 3});
            }
    // i bengala: il livello che dà la legge sotto di loro, che si spegne allontanandosi
    for (const Bengala& b : bengala_) {
        if (!vicino(b.x, b.y)) continue;
        const double h = std::max(b.z - terreno_.quota(b.x, b.y), 50.0);
        const double piu = livello_per_lux(lux_ + pl_.bengala_cd / (h * h)) - livello_per_lux(lux_);
        aggiungi(b.x, b.y, b.z, 1600.0, piu / std::max(1.0 - h * h / (1600.0 * 1600.0), 0.2));
    }
    // le luci a terra: dalla seconda sortita oscurate, e quelle senza corrente spente
    prepara_luci();
    const bool in_guerra = stato_.guerra_aperta;
    for (const Bengala& b : bengala_)
        if (std::hypot(b.x - s.x, b.y - s.y) < LONTANO_M * 2.0) luci_ora_.push_back({static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.z), static_cast<std::uint8_t>(blocco::SISTEMA + 15), 3});
    for (const auto& g : luci_gruppi_) {
        if (std::hypot(g.x - s.x, g.y - s.y) > LONTANO_M + g.raggio) continue;
        if (g.sosna) {
            // Si accende per chi la chiede con la guida, da vicino, e per chi deve partire. Anche in guerra: è casa nostra
            // 0.84.1 (S11): e per chi è passato sulla pista dondolando le ali, senza radio
            if (!((guida_.accesa() || torre_vista_) && std::hypot(g.x - s.x, g.y - s.y) < 40000.0) && decollato_) continue;
        } else if (g.militare && in_guerra) {
            continue;
        }
        if (!g.militare && std::binary_search(al_buio_.begin(), al_buio_.end(), g.luogo)) continue;
        for (std::size_t i = 0; i < g.punti.size(); ++i) {
            if (in_guerra && !g.militare && static_cast<int>(i) % pl_.citta_resta != 0) continue;
            luci_ora_.push_back(g.punti[i]);
        }
        if (g.ux != 0.0 || g.uy != 0.0) {
            // la testata più vicina a chi guarda è verde, quella in fondo rossa
            const double lungo = (s.x - g.x) * g.ux + (s.y - g.y) * g.uy;
            for (int e = 0; e < 2; ++e) {
                const bool vicina = (e == 0) == (lungo < 0.0);
                for (LucePunto p : g.testata[e]) {
                    p.colore = static_cast<std::uint8_t>(blocco::SPIE + (vicina ? 10 : 2));
                    luci_ora_.push_back(p);
                }
            }
        }
    }
    // le luci del Prizrak: rosso a sinistra, verde a destra, bianco in coda; quelle di formazione, fioche, sul dorso
    if (luci_nav_ > 0 || luci_formazione_) {
        const auto& q = aereo_.stato();
        const auto punto = [&](double avanti, double destra, double su, std::uint8_t colore, std::uint8_t lato) {
            const auto v = aereo_.verso_mondo({avanti, destra, -su});
            luci_ora_.push_back({static_cast<float>(q.x + v[0]), static_cast<float>(q.y + v[1]), static_cast<float>(q.z + v[2]), colore, lato});
        };
        const auto lato = static_cast<std::uint8_t>(luci_nav_ > 1 ? 2 : 1);
        if (luci_nav_ > 0) {
            punto(-3.0, -6.5, 0.0, static_cast<std::uint8_t>(blocco::SPIE + 2), lato);
            punto(-3.0, 6.5, 0.0, static_cast<std::uint8_t>(blocco::SPIE + 10), lato);
            punto(-9.0, 0.0, 1.0, static_cast<std::uint8_t>(blocco::SPIE + 14), lato);
        }
        if (luci_formazione_) punto(-2.0, 0.0, 1.0, static_cast<std::uint8_t>(blocco::SPIE + 9), 1);
    }
    // 0.90: il faro della sonda, bianco e fioco sulla testa, quando la sonda è fuori (la testa sta a 11,9 m davanti al baricentro, 1,5 a
    // sinistra, mezzo metro sopra: dal modello, STIMA l'altezza del baricentro). Solo disegno
    if (regole_.rifornimento_090 && faro_sonda_ && sonda_.braccio() > 0.5) {
        const auto& q = aereo_.stato();
        const auto v = aereo_.verso_mondo({11.9, -1.5, -0.5});
        luci_ora_.push_back({static_cast<float>(q.x + v[0]), static_cast<float>(q.y + v[1]), static_cast<float>(q.z + v[2]), static_cast<std::uint8_t>(blocco::SPIE + 13), 1});
    }
    // 0.90.1 (solo disegno; docs/11 §6.6, R4-A): le tre luci attorno alla finestra di coda del contenitore, rossa sopra, gialla a sinistra,
    // verde a destra. Il verde «pronto» lampeggia; le altre fisse
    if (cestello_attivo()) {
        const Cestello::Luce l = cestello_.luce(static_cast<double>(passi_) / 60.0);
        Cestello::PosaCisterna c;
        // 0.91: una luce del contenitore spenta di notte (guasto del giorno): quella non si accende
        const int rotta = cestello_.luce_spenta();
        const bool spenta = (rotta == 0 && l == Cestello::Luce::verde) || (rotta == 1 && l == Cestello::Luce::gialla) || (rotta == 2 && l == Cestello::Luce::rossa);
        if (l != Cestello::Luce::spente && !spenta && posa_cisterna(c)) {
            const auto& o = cestello_.uscita();
            const auto punto = [&](double destra, double su, int colore) {
                luci_ora_.push_back({static_cast<float>(o[0] + c.destra[0] * destra - c.giu[0] * su), static_cast<float>(o[1] + c.destra[1] * destra - c.giu[1] * su),
                                     static_cast<float>(o[2] + c.destra[2] * destra - c.giu[2] * su), static_cast<std::uint8_t>(blocco::SPIE + colore), 2});
            };
            if (l == Cestello::Luce::rossa) punto(0.0, 0.32, 2);
            if (l == Cestello::Luce::gialla) punto(-0.32, 0.0, 6);
            if (l == Cestello::Luce::verde) punto(0.32, 0.0, 10);
        }
    }
    // 0.84.1 (solo disegno): i caccia che ti stanno accanto di notte hanno le luci di navigazione, che nella serie 1 lampeggiano a intervalli
    // irregolari; e un faro, quando ti cercano col solo radar o ti indicano la pista
    if (reazione_ && reazione_->segnali())
        for (const auto& c : reazione_->caccia()) {
            if ((!c->luci && !c->faro) || !vicino(c->x, c->y)) continue;
            const double pr = c->prua * G, ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
            const double inclinato = (c->rollio + c->rollio_gesto) * G;
            const double mezza = calendario_ ? calendario_->tipi()[static_cast<std::size_t>(c->tipo)].apertura_m * 0.4 : 5.0;
            const double ala = mezza * std::cos(inclinato), su = std::sin(inclinato) * mezza;   // l'ala che scende e quella che sale: è da qui che di notte si legge il dondolio
            const auto punto = [&](double avanti, double destra, double alto, std::uint8_t colore, std::uint8_t lato) {
                luci_ora_.push_back({static_cast<float>(c->x + ax * avanti + dx * destra), static_cast<float>(c->y + ay * avanti + dy * destra), static_cast<float>(c->z + alto), colore, lato});
            };
            if (c->luci) {
                punto(-2.0, -ala, su, static_cast<std::uint8_t>(blocco::SPIE + 2), 2);
                punto(-2.0, ala, -su, static_cast<std::uint8_t>(blocco::SPIE + 10), 2);
                punto(-7.0, 0.0, 1.5, static_cast<std::uint8_t>(blocco::SPIE + 14), 2);
            }
            if (c->faro) punto(5.0, 0.0, -1.0, static_cast<std::uint8_t>(blocco::SISTEMA + 15), 4);
        }
    // i mezzi in marcia: le luci da colonna, due punti rossi fiochi a ogni mezzo
    if (colonne_)
        for (std::size_t k = 0; k < colonne_->mezzi().size(); ++k) {
            const Istanza& i = colonne_->istanze()[k];
            if (!colonne_->mezzi()[k].distrutto && vicino(i.x, i.y)) luci_ora_.push_back({static_cast<float>(i.x), static_cast<float>(i.y), static_cast<float>(i.z + 2.0), static_cast<std::uint8_t>(blocco::SPIE + 1)});
        }
}

void VoloProva::applica_stato() {
    using G = StatoTeatro::Genere;
    fuochi_.clear();
    fuori_prima_.clear();
    // la macchina di questa sortita: un rappezzo vecchio si porta dietro
    macchina_ = 0;
    if (const int m = stato_.macchina_pronta(); m >= 0) {
        const auto& q = stato_.flotta[static_cast<std::size_t>(m)];
        macchina_ = q.numero;
        struttura_fatica_ = q.fatica;
        struttura_eredita_ = q.struttura;
        sistemi_.imposta_sigma_residua(q.sigma_fino_h > stato_.ora_h ? q.sigma : 1.0);
    }
    if (colonne_) {
        colonne_->imposta_ritardo(stato_.ora_h * 3600.0);
        const auto& cc = colonne_->colonne();
        for (int i = 0; i < static_cast<int>(cc.size()); ++i)
            if (const auto it = stato_.ritardi_h.find(cc[static_cast<std::size_t>(i)].nome); it != stato_.ritardi_h.end()) colonne_->ritarda(i, it->second * 3600.0);
        colonne_->aggiorna(0.0);
    }
    for (const auto& p : stato_.perdite) {
        const double acceso_s = (p.ora_h - stato_.ora_h) * 3600.0;   // da quanto brucia: negativo
        if (p.genere == G::elemento && difesa_) {
            difesa_->segna_distrutto(p.chiave);
            for (const auto& e : difesa_->elementi())
                if (e.nome == p.chiave) fuori_prima_.push_back({difesa_->istanze()[e.istanza].x, difesa_->istanze()[e.istanza].y});
        } else if (p.genere == G::struttura) {
            const int origine = std::atoi(p.chiave.c_str());
            const auto it = std::lower_bound(luoghi_origine_.begin(), luoghi_origine_.end(), origine);
            if (it == luoghi_origine_.end() || *it != origine) continue;   // sta sotto a un sito acceso
            Istanza& i = luoghi_vivi_[static_cast<std::size_t>(it - luoghi_origine_.begin())];
            i.relitto = true;
            fuori_prima_.push_back({i.x, i.y});
            if (p.ruolo == "serbatoio" && riparazioni_.serbatoio_s + acceso_s > 0.0) accendi_fuoco(i.x, i.y, i.z, riparazioni_.serbatoio_s + acceso_s);
        } else if (p.genere == G::mezzo && colonne_) {
            const int k = std::atoi(p.chiave.c_str());
            if (k < 0 || k >= static_cast<int>(colonne_->mezzi().size())) continue;
            colonne_->segna_distrutto(k);
            const Istanza& i = colonne_->istanze()[static_cast<std::size_t>(k)];
            fuori_prima_.push_back({i.x, i.y});
        }
    }
    // dove si sta riparando c'è una squadra, col suo camion di fianco al relitto
    squadre_vive_.clear();
    squadre_chiavi_.clear();
    if (modello_squadra_)
        for (const auto& p : stato_.perdite) {
            if (!p.in_lavoro || p.genere == G::mezzo) continue;
            double qx = 0.0, qy = 0.0;
            bool c_e = false;
            if (p.genere == G::elemento && difesa_) {
                for (const auto& e : difesa_->elementi())
                    if (e.nome == p.chiave) qx = difesa_->istanze()[e.istanza].x, qy = difesa_->istanze()[e.istanza].y, c_e = true;
            } else if (p.genere == G::struttura) {
                const auto it = std::lower_bound(luoghi_origine_.begin(), luoghi_origine_.end(), std::atoi(p.chiave.c_str()));
                if (it != luoghi_origine_.end() && *it == std::atoi(p.chiave.c_str())) {
                    const Istanza& i = luoghi_vivi_[static_cast<std::size_t>(it - luoghi_origine_.begin())];
                    qx = i.x, qy = i.y, c_e = true;
                }
            }
            if (!c_e) continue;
            Istanza i;
            i.modello = modello_squadra_.get();
            i.x = qx + 22.0, i.y = qy + 14.0, i.z = terreno_.quota(i.x, i.y);
            i.angoli.assign(i.modello->parti.size(), 0.0);
            squadre_vive_.push_back(std::move(i));
            squadre_chiavi_.push_back(p.chiave);
        }
    // la carta e la lista sanno di una batteria quel che sapevano: per ogni radar, quanto sta lontano da lì
    scarto_radar_.clear();
    hanno_sparato_.clear();
    if (difesa_) {
        scarto_radar_.assign(difesa_->radar().size(), {0.0, 0.0});
        for (const auto& e : difesa_->elementi())
            if (e.radar >= 0) scarto_radar_[static_cast<std::size_t>(e.radar)] = scarto_noto(e.posto, e.batteria);
    }
    // un ponte interrotto ferma chi non l'ha ancora passato
    if (colonne_)
        for (const auto& p : stato_.perdite)
            if (p.genere == G::struttura && p.ruolo == "ponte") {
                const auto it = std::lower_bound(luoghi_origine_.begin(), luoghi_origine_.end(), std::atoi(p.chiave.c_str()));
                if (it != luoghi_origine_.end() && *it == std::atoi(p.chiave.c_str())) colonne_->blocca(luoghi_vivi_[static_cast<std::size_t>(it - luoghi_origine_.begin())].x, luoghi_vivi_[static_cast<std::size_t>(it - luoghi_origine_.begin())].y);
            }
    // un deposito fuori uso lascia ferme le colonne che ci si rifornivano
    if (colonne_) {
        const auto depositi = depositi_fuori_uso();
        for (int i = 0; i < static_cast<int>(colonne_->colonne().size()); ++i)
            if (senza_carburante(colonne_->colonne()[static_cast<std::size_t>(i)], depositi)) colonne_->ferma(i);
    }
    aggiorna_rete();
}

void VoloProva::aggiorna_rete() {
    al_buio_.clear();
    const auto& catalogo = luoghi_->tutti();
    const auto& nodi = luoghi_->nodi_rete();
    if (nodi.empty()) return;
    const auto& proprieta = luoghi_->proprieta();
    // quel che è fuori uso, per voce del catalogo: le sale macchine e i trasformatori
    std::vector<int> sale(catalogo.size(), 0), trasformatori(catalogo.size(), 0);
    for (std::size_t k = 0; k < luoghi_vivi_.size(); ++k) {
        if (!luoghi_vivi_[k].relitto) continue;
        const auto& p = proprieta[static_cast<std::size_t>(luoghi_origine_[k])];
        if (p.luogo < 0) continue;
        if (p.modello == "sala_macchine") ++sale[static_cast<std::size_t>(p.luogo)];
        if (p.modello == "trasformatore") ++trasformatori[static_cast<std::size_t>(p.luogo)];
    }
    if (std::all_of(sale.begin(), sale.end(), [](int n) { return n == 0; }) && std::all_of(trasformatori.begin(), trasformatori.end(), [](int n) { return n == 0; })) return;
    const auto luogo_nodo = [&](std::size_t n) -> const Luogo& { return catalogo[static_cast<std::size_t>(nodi[n].luogo)]; };
    std::vector<char> vivo(nodi.size(), 0), servito(nodi.size(), 0);
    std::vector<int> pila;
    for (std::size_t n = 0; n < nodi.size(); ++n)
        vivo[n] = trasformatori[static_cast<std::size_t>(nodi[n].luogo)] < riparazioni_.trasformatori_persi;
    // le fonti: una centrale in piedi lì vicino; oltre il bordo del teatro la rete continua
    for (std::size_t n = 0; n < nodi.size(); ++n) {
        if (!vivo[n]) continue;
        const Luogo& q = luogo_nodo(n);
        bool fonte = q.x < terreno_.ovest() + riparazioni_.bordo_m || q.x > terreno_.est() - riparazioni_.bordo_m || q.y < terreno_.sud() + riparazioni_.bordo_m || q.y > terreno_.nord() - riparazioni_.bordo_m;
        for (std::size_t k = 0; k < catalogo.size() && !fonte; ++k)
            if (catalogo[k].tipo == Luogo::Tipo::centrale && catalogo[k].segno != "sottostazione" && sale[k] == 0 && std::hypot(catalogo[k].x - q.x, catalogo[k].y - q.y) < riparazioni_.raggio_centrale_m) fonte = true;
        if (fonte) servito[n] = 1, pila.push_back(static_cast<int>(n));
    }
    while (!pila.empty()) {
        const int u = pila.back();
        pila.pop_back();
        for (const int v : nodi[static_cast<std::size_t>(u)].vicini)
            if (vivo[static_cast<std::size_t>(v)] && !servito[static_cast<std::size_t>(v)]) servito[static_cast<std::size_t>(v)] = 1, pila.push_back(v);
    }
    // una città prende dalle sottostazioni nel raggio, o dalla più vicina: al buio se nessuna è servita
    for (int i = 0; i < static_cast<int>(catalogo.size()); ++i) {
        const Luogo& c = catalogo[static_cast<std::size_t>(i)];
        if (c.tipo != Luogo::Tipo::citta) continue;
        bool luce = false, nel_raggio = false;
        double meglio = 1e18;
        std::size_t vicina = 0;
        for (std::size_t n = 0; n < nodi.size(); ++n) {
            const double d = std::hypot(luogo_nodo(n).x - c.x, luogo_nodo(n).y - c.y);
            if (d < meglio) meglio = d, vicina = n;
            if (d < riparazioni_.raggio_citta_m) nel_raggio = true, luce = luce || servito[n];
        }
        if (!nel_raggio) luce = servito[vicina];
        if (!luce) al_buio_.push_back(i);
    }
}

std::array<double, 2> VoloProva::scarto_noto(const std::string& posto, int batteria) const {
    if (batteria < 0) return {0.0, 0.0};
    std::array<double, 2> r{0.0, 0.0};
    const std::string chiave = posto.empty() ? std::string("missione") : posto;
    if (const auto* q = stato_.spostamento(chiave)) r = {q->dx - q->noto_dx, q->dy - q->noto_dy};
    // 0.97 (regola avversario_097): in crisi il comando sa la batteria dov'era all'ora della sua informazione
    if (const auto v = avv_.batterie_vere.find(chiave); v != avv_.batterie_vere.end())
        if (const auto n = avv_.batterie_note.find(chiave); n != avv_.batterie_note.end()) r[0] += v->second[0] - n->second[0], r[1] += v->second[1] - n->second[1];
    return r;
}

std::optional<std::array<double, 2>> VoloProva::posto_piano(double x, double y, double da_m, double a_m, double verso_gradi, double apertura_gradi, std::uint64_t seme) const {
    // una batteria vuole terreno piano, lontano dalle città grandi, dentro il teatro
    for (int k = 0; k < 40; ++k) {
        std::uint64_t h = (seme + static_cast<std::uint64_t>(k) + 1) * 0x9E3779B97F4A7C15ull;
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
        h ^= h >> 27;
        const double u = static_cast<double>(h & 0xFFFF) / 65535.0, w = static_cast<double>((h >> 16) & 0xFFFF) / 65535.0;
        const double ang = (verso_gradi + (u - 0.5) * apertura_gradi) * G, dist = da_m + (a_m - da_m) * w;
        const double qx = x + std::sin(ang) * dist, qy = y + std::cos(ang) * dist;
        if (qx < terreno_.ovest() + 5000.0 || qx > terreno_.est() - 5000.0 || qy < terreno_.sud() + 5000.0 || qy > terreno_.nord() - 5000.0) continue;
        const double q0 = terreno_.quota(qx, qy);
        bool piano = true;
        for (const double a : {-200.0, 200.0})
            for (const double b : {-200.0, 200.0}) piano = piano && std::abs(terreno_.quota(qx + a, qy + b) - q0) < 15.0;
        if (!piano) continue;
        const bool in_citta = std::any_of(luoghi_->tutti().begin(), luoghi_->tutti().end(), [&](const Luogo& l) { return l.tipo == Luogo::Tipo::citta && l.rango <= 2 && std::hypot(l.x - qx, l.y - qy) < 4000.0; });
        if (!in_citta) return std::array<double, 2>{qx - x, qy - y};
    }
    return std::nullopt;
}

std::vector<std::array<double, 2>> VoloProva::depositi_fuori_uso() const {
    std::vector<std::array<double, 2>> r;
    for (const Luogo& l : luoghi_->tutti())
        if (l.segno == "deposito" && stato_.strutture_perse(l.nome) >= riparazioni_.serbatoi_persi) r.push_back({l.x, l.y});
    return r;
}

bool VoloProva::senza_carburante(const Colonne::Colonna& c, const std::vector<std::array<double, 2>>& depositi) const {
    if (c.fazione != "nato") return false;
    return std::any_of(depositi.begin(), depositi.end(), [&](const auto& q) { return std::hypot(c.punti[0][0] - q[0], c.punti[0][1] - q[1]) < riparazioni_.raggio_deposito_m; });
}

StatoTeatro VoloProva::chiudi_sortita(double durata_s) const {
    using G = StatoTeatro::Genere;
    StatoTeatro s = stato_;
    const double volo_h = durata_s / 3600.0, ora = s.ora_h + volo_h;
    // quel che resta dalle prove: la tensione sale, i punti si sommano. Le notizie arrivano col comando
    {
        const EsitoProve e = esito_prove();
        // 0.86 (regola voto_086, docs/10 §3.6): in crisi la tensione aggiunta pesa una volta e mezza
        s.tensione += e.tensione * (regole_.voto_086 && gradino_ ? peso_tensione(*gradino_) : 1.0);
        s.serie += e.serie;
        s.notizie.clear();
        // la guerra: o ci si è partiti, o la tensione ci ha portati. Quella è l'unica notizia
        if (!s.guerra_aperta && !guerra_aperta_ && s.tensione >= TENSIONE_GUERRA) s.notizie.push_back("Mosca e Washington: la crisi è precipitata, è guerra");
        s.guerra_aperta = s.guerra_aperta || guerra_aperta_ || s.tensione >= TENSIONE_GUERRA;
        for (const Conseguenza& q : e.dopo)
            if (!q.chi.empty() && s.notizie.size() < 2) s.notizie.push_back(q.chi + ": " + q.testo);
        // chi cerca il rottame: si vede per due giorni, e il comando lo sa
        // 0.95 (T2): un aereo civile colpito in questo volo: i giorni dopo il traffico cambia (prepara_calendario)
        if (regole_.errore_095 && !civili_colpiti_.empty()) s.civile_h = ora, s.civile_nesso = caso_civile(civili_colpiti_) >= CasoCivile::reagiva_a_noi;
        const EsitoRicerca r = esito_ricerca();
        if (!r.notizia.empty()) {
            s.notizie.insert(s.notizie.begin(), r.notizia);
            if (s.notizie.size() > 2) s.notizie.resize(2);
            const auto& q = eiezione_.partita() ? eiezione_.posizione() : std::array<double, 3>{aereo_.stato().x, aereo_.stato().y, 0.0};
            s.ricerche.push_back({static_cast<float>(q[0]), static_cast<float>(q[1]), static_cast<float>(ora), !(calendario_ && calendario_->a_est(q[0], q[1]))});
        }
    }
    const auto metti = [&](G g, std::string chiave, std::string posto, std::string ruolo, const std::string& per_riparare) {
        s.aggiungi({g, std::move(chiave), std::move(posto), std::move(ruolo), ora, riparazioni_.di(per_riparare)});
    };
    if (difesa_)
        for (const auto& e : difesa_->elementi())
            if (e.distrutto) metti(G::elemento, e.nome, e.posto, e.ruolo, e.ruolo);
    s.crateri = crateri_;
    // 0.79: i proietti del cannone rimasti a terra in questo volo si aggiungono a quelli di prima
    for (const auto& q : proietti_a_terra_) s.proietti.push_back(q);
    // 0.81: i rottami degli aerei abbattuti e i resti dei missili restano dove sono caduti, e chi li trova ha una prova
    for (const auto& q : rottami_aerei_) s.rottami.push_back(q);
    for (const auto& q : missili_a_terra_) s.missili.push_back(q);
    for (const auto& [chiave, x] : celle_arse_) {
        (void)x;
        const int co = static_cast<int>(chiave >> 16), ro = static_cast<int>(chiave & 0xFFFFu);
        s.crateri.push_back({static_cast<float>(terreno_.x(co)), static_cast<float>(terreno_.y(ro)), -55.0f});
    }
    const auto& proprieta = luoghi_->proprieta();
    const auto& catalogo = luoghi_->tutti();
    for (std::size_t k = 0; k < luoghi_vivi_.size(); ++k)
        if (luoghi_vivi_[k].relitto) {
            const auto& p = proprieta[static_cast<std::size_t>(luoghi_origine_[k])];
            const std::string genere = genere_struttura(p.modello);
            metti(G::struttura, std::to_string(luoghi_origine_[k]), p.luogo >= 0 ? catalogo[static_cast<std::size_t>(p.luogo)].nome : std::string{}, genere, genere);
        }
    for (const auto& [blocco, corpi] : danni_mondo_)
        for (const auto& [indice, stato] : corpi)
            if (stato >= 2) s.corpi[static_cast<std::uint64_t>(blocco) << 32 | indice] = stato;
    if (colonne_) {
        const auto& mm = colonne_->mezzi();
        const auto& cc = colonne_->colonne();
        for (std::size_t k = 0; k < mm.size(); ++k)
            if (mm[k].distrutto) metti(G::mezzo, std::to_string(k), cc[static_cast<std::size_t>(mm[k].colonna)].nome, mm[k].ruolo == "camion" ? "camion_colonna" : mm[k].ruolo, "mezzo");
        const double fra = volo_h + riparazioni_.fra_sortite_h, t_volo = static_cast<double>(passi_) / 60.0;
        const auto depositi = depositi_fuori_uso();
        for (int i = 0; i < static_cast<int>(cc.size()); ++i) {
            const auto& c = cc[static_cast<std::size_t>(i)];
            const double perse = colonne_->ore_perse(i, t_volo);
            if (senza_carburante(c, depositi) || colonne_->bloccata(i, t_volo)) s.ritardi_h[c.nome] += perse + fra;   // ferma fino alla prossima, e quel che aveva già perso
            else if (c.ferma_a_m >= 0.0) s.ritardi_h[c.nome] += perse + riparazioni_.colonna_ferma_h;
        }
    }
    // la prima sortita: squadre e magazzino
    if (s.sortite == 0) s.squadre = riparazioni_.squadre, s.ricambi = riparazioni_.ricambi;
    // le squadre colpite: un camion in meno, e quel lavoro aspetta un'altra squadra
    for (std::size_t k = 0; k < squadre_vive_.size(); ++k)
        if (squadre_vive_[k].relitto) {
            s.squadre = std::max(s.squadre - 1, 0);
            for (auto& p : s.perdite)
                if (p.chiave == squadre_chiavi_[k] && p.genere != G::mezzo) p.in_lavoro = false;
        }
    // le batterie: l'intelligence ora sa dov'erano; chi ha sparato cambia posto, e la più vicina a una persa si avvicina
    for (auto& q : s.spostati) q.noto_dx = q.dx, q.noto_dy = q.dy;
    if (difesa_) {
        struct Batt {
            std::string chiave;
            double x = 0.0, y = 0.0;
            int n = 0, hpi = 0, hpi_persi = 0, persi = 0;
        };
        std::map<int, Batt> batterie;
        for (const auto& e : difesa_->elementi()) {
            if (e.batteria < 0) continue;
            Batt& b = batterie[e.batteria];
            b.chiave = e.posto.empty() ? "missione" : e.posto;
            b.x += difesa_->istanze()[e.istanza].x, b.y += difesa_->istanze()[e.istanza].y, ++b.n;
            if (e.ruolo == "hpi") ++b.hpi, b.hpi_persi += e.distrutto;
            b.persi += e.distrutto;
        }
        for (auto& [_, b] : batterie) b.x /= std::max(b.n, 1), b.y /= std::max(b.n, 1);
        const auto seme = [&](const std::string& nome) {
            std::uint64_t h = static_cast<std::uint64_t>(s.sortite) * 1000003u + 1986u;
            for (const char ch : nome) h = (h ^ static_cast<unsigned char>(ch)) * 1099511628211ull;
            return h;
        };
        const auto sposta = [&](const Batt& b, const std::array<double, 2>& d) {
            for (auto& q : s.spostati)
                if (q.posto == b.chiave) {
                    q.dx += d[0], q.dy += d[1];
                    return;
                }
            s.spostati.push_back({b.chiave, d[0], d[1], 0.0, 0.0});
        };
        std::vector<std::string> mosse;
        for (const auto& [_, b] : batterie)
            if (b.persi == 0 && std::find(hanno_sparato_.begin(), hanno_sparato_.end(), b.chiave) != hanno_sparato_.end())
                if (const auto d = posto_piano(b.x, b.y, riparazioni_.tiro_min_m, riparazioni_.tiro_max_m, 0.0, 360.0, seme(b.chiave))) sposta(b, *d), mosse.push_back(b.chiave);
        for (const auto& [_, buco] : batterie) {
            if (buco.hpi == 0 || buco.hpi_persi < buco.hpi) continue;
            const Batt* meglio = nullptr;
            double dm = riparazioni_.raggio_buco_m;
            for (const auto& [_2, b] : batterie) {
                const double d = std::hypot(b.x - buco.x, b.y - buco.y);
                if (&b != &buco && b.persi == 0 && d < dm && std::find(mosse.begin(), mosse.end(), b.chiave) == mosse.end()) dm = d, meglio = &b;
            }
            if (!meglio) continue;
            const double verso = std::atan2(buco.x - meglio->x, buco.y - meglio->y) * 180.0 / std::numbers::pi;
            if (const auto d = posto_piano(meglio->x, meglio->y, riparazioni_.buco_m * 0.7, riparazioni_.buco_m, verso, 50.0, seme(meglio->chiave))) sposta(*meglio, *d), mosse.push_back(meglio->chiave);
        }
    }
    // la macchina: persa, o in officina per quanto serve al guasto peggiore. Il rivestimento rappezzato resta peggiore, anche dopo il rappezzo
    if (s.sortite == 0) s.inizio_h = ora_partenza_ / 3600.0;
    // 0.97 (regola avversario_097; concept 05 §6.4): in guerra fredda e in crisi, se la NATO ha una nostra prova dal grado della reazione in su,
    // ci ha scoperti: l'ora del teatro alla fine del volo. I voli dei giorni dopo la vedono (calcola_avversario)
    if (regole_.avversario_097 && regole_.conflitto_085 && gradino_ && (*gradino_ == Gradino::guerra_fredda || *gradino_ == Gradino::crisi) && !s.guerra_aperta) {
        const int soglia = avv_letti_ ? dati_avv_.scoperti_grado : DatiAvversario{}.scoperti_grado;
        if (std::any_of(prove_.indizi().begin(), prove_.indizi().end(), [&](const Indizio& i) { return i.chi == ParteProva::nato && i.grado >= soglia; })) s.scoperti_h = s.inizio_h + ora;
    }
    if (s.flotta.empty())
        for (int i = 0; i < riparazioni_.macchine; ++i) s.flotta.push_back({i + 1, false, 0.0, 1.0, 0.0});
    if (const int m = s.macchina_pronta(); m >= 0) {
        auto& q = s.flotta[static_cast<std::size_t>(m)];
        q.fatica = struttura_.fatica();
        if (abbattuto_ || schianto_) {
            q.persa = true;
        } else {
            double ore = 0.0;
            for (int i = 0; i < 2; ++i) {
                const auto& mo = sistemi_.motore(i);
                if (mo.bruciato) ore = std::max(ore, riparazioni_.motore_bruciato_h);
                else if (mo.danneggiato) ore = std::max(ore, riparazioni_.motore_h);
                if (sistemi_.idraulica_toccata(i)) ore = std::max(ore, riparazioni_.idraulica_h);
            }
            if (sistemi_.c_e_perdita()) ore = std::max(ore, riparazioni_.carburante_h);
            if (sistemi_.torretta_guasta()) ore = std::max(ore, riparazioni_.torretta_h);
            if (sistemi_.baia_bloccata()) ore = std::max(ore, riparazioni_.baia_h);
            for (int a = 0; a < Avionica::N; ++a)
                if (avionica_.stato(static_cast<Avionica::Apparato>(a)) != Avionica::Stato::sano) ore = std::max(ore, riparazioni_.avionica_h);
            if (sistemi_.sigma_di_questo_volo() > 1.0) {
                ore = std::max(ore, riparazioni_.rivestimento_h);
                q.sigma = std::max(q.sigma, std::pow(sistemi_.moltiplica_sigma(), riparazioni_.residuo));
                q.sigma_fino_h = ora + riparazioni_.officina_h;
            }
            // la struttura: quel che l'ispezione trova si ripara; una cricca su cinque le sfugge e resta lì
            ore = std::max(ore, struttura_.ore_riparazione());
            q.pronta_h = ora + ore;
            const std::uint64_t z = ((difesa_ ? difesa_->seme() : 1986) ^ (static_cast<std::uint64_t>(q.numero) << 16) ^ static_cast<std::uint64_t>(s.sortite)) * 0x9E3779B97F4A7C15ull;
            q.struttura = struttura_.dopo_il_volo(static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24);
            if (struttura_.perduta()) q.persa = true;
        }
    }
    ++s.sortite;
    s.avanza(volo_h + riparazioni_.fra_sortite_h);
    // si riparte col Sole alto e con una macchina pronta: intanto il tempo passa e si ripara
    const auto di_giorno = [&] {
        const double o = s.orologio_h();
        return posizione_sole(290 + static_cast<int>(std::floor(o / 24.0)), std::fmod(o, 24.0), 50.5, 10.0).el_gradi >= riparazioni_.sole_minimo_gradi;
    };
    for (int i = 0; i < 24 * 4 * 60 && (!di_giorno() || (s.macchina_pronta() < 0 && !s.senza_macchine())); ++i) s.avanza(0.25);
    return s;
}

std::vector<std::array<double, 2>> VoloProva::punti_fuori_uso(bool anche_di_questo_volo) const {
    if (!anche_di_questo_volo) return fuori_prima_;
    std::vector<std::array<double, 2>> r;
    if (difesa_)
        for (const auto& e : difesa_->elementi())
            if (e.distrutto) r.push_back({difesa_->istanze()[e.istanza].x, difesa_->istanze()[e.istanza].y});
    for (const auto& i : luoghi_vivi_)
        if (i.relitto) r.push_back({i.x, i.y});
    if (colonne_)
        for (std::size_t k = 0; k < colonne_->mezzi().size(); ++k)
            if (colonne_->mezzi()[k].distrutto) r.push_back({colonne_->istanze()[k].x, colonne_->istanze()[k].y});
    return r;
}

std::vector<std::string> VoloProva::dal_comando() const {
    std::vector<std::string> r;
    if (stato_.vuoto()) return r;
    using G = StatoTeatro::Genere;
    int radar = 0, antenne = 0, bunker = 0;
    for (const auto& p : stato_.perdite)
        if (p.genere == G::elemento) {
            if (p.ruolo == "par" || p.ruolo == "cwar" || p.ruolo == "hpi" || p.ruolo == "tps43e") ++radar;
            if (p.ruolo == "mcc_antenne") ++antenne;
            if (p.ruolo == "mcc_bunker") ++bunker;
        }
    if (const int m = stato_.macchina_pronta(); m >= 0 && stato_.flotta[static_cast<std::size_t>(m)].sigma_fino_h > stato_.ora_h && stato_.flotta[static_cast<std::size_t>(m)].sigma > 1.0)
        r.push_back("PRIZRAK " + std::to_string(macchina_) + ": RAM RAPPEZZATO");
    if (bunker > 0 || (difesa_ && antenne > 0 && !difesa_->ha_centro())) r.push_back("CENTRO MUTO: BATTERIE DA SOLE");
    if (radar > 0) r.push_back("RADAR NEMICI FUORI USO: " + std::to_string(radar));
    {
        int mosse = 0;
        for (const auto& q : stato_.spostati) mosse += q.dx != q.noto_dx || q.dy != q.noto_dy;
        if (mosse > 0) r.push_back("BATTERIE MOSSE: CARTA VECCHIA");
        int ponti = 0;
        for (const auto& p : stato_.perdite) ponti += p.genere == G::struttura && p.ruolo == "ponte";
        if (ponti > 0) r.push_back("PONTI INTERROTTI: " + std::to_string(ponti));
        if (!stato_.corpi.empty()) r.push_back("EDIFICI COLPITI DA INIZIO GUERRA: " + std::to_string(stato_.corpi.size()));
        if (!stato_.strade_interrotte.empty()) r.push_back("STRADE INTERROTTE: " + std::to_string(stato_.strade_interrotte.size()));
    }
    if (!al_buio_.empty()) {
        const std::string riga = "AL BUIO: " + luoghi_->tutti()[static_cast<std::size_t>(al_buio_[0])].nome + (al_buio_.size() > 1 ? " E ALTRE " + std::to_string(al_buio_.size() - 1) : "");
        r.push_back(b7_.misura(riga) <= 158 ? riga : "CENTRI AL BUIO: " + std::to_string(al_buio_.size()));
    }
    if (!depositi_fuori_uso().empty()) r.push_back("COLONNE NATO SENZA CARBURANTE");
    for (const std::string& n : stato_.notizie) {
        std::string m;
        for (const char c : n) m += c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c;
        // una riga di telescrivente: quel che ci sta
        while (b7_.misura(m) > 158 && m.size() > 8) m.pop_back();
        r.insert(r.begin(), m);
    }
    if (r.empty()) r.push_back("NIENTE DI NUOVO DAL TEATRO");
    if (r.size() > 3) r.resize(3);
    return r;
}

void VoloProva::scegli_lotti() {
    if (passi_ > 0) return;   // si decide al decollo
    ContestoLotti c;
    c.accesi = regole_.lotti_122;
    static const VersioneMondo motore = versione_mondo(PRIZRAK_VERSIONE);
    c.versione = regole_.lotti_fino[0] > 0 ? regole_.lotti_fino : motore;
    // senza gradino (il volo libero, le istantanee): quello che dice la guerra
    c.gradino = static_cast<int>(gradino_.value_or(guerra_aperta_ || stato_.guerra_aperta ? Gradino::guerra_convenzionale : Gradino::guerra_fredda));
    c.giorno = cielo_giorno_;
    c.ora_h = cielo_giorno_ >= 0 ? std::fmod(std::fmod(cielo_ora0_, 24.0) + 24.0, 24.0) : 12.0;   // senza Sole impostato è il giorno di serie
    c.seme = difesa_ ? difesa_->seme() : 1986u;   // del teatro. Non quello della sortita: due sortite dello stesso giorno vedrebbero mezzi diversi
    c.distrutto = [this](std::uint64_t id) {
        const auto it = stato_.corpi.find(id);
        return it != stato_.corpi.end() && it->second >= 2;
    };
    mondo_.scegli(c);
}

void VoloProva::prepara_strutture() {
    scegli_lotti();   // prima dei danni: chi è rotto da prima deve già esserci
    // il mondo: nuovo a ogni partenza, salvo quel che è rotto da prima
    azzera_danni();
    danni_mondo_.clear();
    componenti_mondo_.clear();   // 1.9.0: con loro, i danni pezzo per pezzo
    morti_traffico_.clear();
    relitti_traffico_.clear();
    parti_mondo_.clear();
    abbattuti_.clear();
    colpi_mondo_ = 0;
    conteggio_mondo_ = {};
    carica_danni_ = true;
    for (const auto& [id, stato] : stato_.corpi) segna_corpo(static_cast<std::uint32_t>(id >> 32), static_cast<std::uint32_t>(id), stato);
    carica_danni_ = false;
    // le strutture di questo volo: a ogni partenza nuove, poi `applica_stato` rimette quel che è rotto da prima. Accesi gli altri siti, i modelli del catalogo su quei siti lasciano il posto a quelli della difesa
    luoghi_vivi_.clear();
    luoghi_origine_.clear();
    colpi_strutture_ = 0;
    impronta_strutture_ = 0;
    const auto& tutte = luoghi_->istanze();
    for (std::size_t k = 0; k < tutte.size(); ++k) {
        const Istanza& i = tutte[k];
        const bool del_sito = altri_siti_ && difesa_ && std::any_of(difesa_->elementi().begin(), difesa_->elementi().end(), [&](const auto& e) {
            if (e.posto.empty()) return false;
            const Istanza& q = difesa_->istanze()[e.istanza];
            return std::hypot(q.x - i.x, q.y - i.y) < 450.0;
        }) || std::any_of(difesa_->centri_catalogo().begin(), difesa_->centri_catalogo().end(), [&](const auto& q) { return std::hypot(q[0] - i.x, q[1] - i.y) < 450.0; });
        if (!del_sito) {
            luoghi_vivi_.push_back(i);
            luoghi_origine_.push_back(static_cast<int>(k));
        }
    }
}

void VoloProva::colpo_strutture(double x, double y, double z, const std::string& testata) {
    ++colpi_strutture_;
    const auto& proprieta = luoghi_->proprieta();
    bool cambiata = false;
    for (std::size_t k = 0; k < luoghi_vivi_.size(); ++k) {
        Istanza& i = luoghi_vivi_[k];
        if (i.relitto) continue;
        const double d = std::sqrt((i.x - x) * (i.x - x) + (i.y - y) * (i.y - y) + (i.z - z) * (i.z - z));
        if (d > 300.0) continue;
        const Vulnerabilita* v = danni_strutture_.contro(genere_struttura(proprieta[static_cast<std::size_t>(luoghi_origine_[k])].modello), testata);
        if (!v) continue;
        // deterministico: dal colpo e dalla struttura
        std::uint64_t h = (static_cast<std::uint64_t>(colpi_strutture_) * 0x9E3779B97F4A7C15ull) ^ (static_cast<std::uint64_t>(luoghi_origine_[k]) * 0xC2B2AE3D27D4EB4Full);
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
        h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
        const double u = static_cast<double>((h ^ (h >> 31)) >> 11) * 0x1.0p-53;
        if (u < v->p_distruzione(d)) {
            i.relitto = true;
            impronta_strutture_ = (impronta_strutture_ ^ (k + 1)) * 0x9E3779B97F4A7C15ull;
            effetti_.esplosione(i.x, i.y, i.z, 8.0, false);
            annota("FUORI USO: " + (i.modello ? i.modello->nome : std::string("struttura")));
            const std::string genere = genere_struttura(proprieta[static_cast<std::size_t>(luoghi_origine_[k])].modello);
            accendi_fuoco(i.x, i.y, i.z, genere == "serbatoio" ? riparazioni_.serbatoio_s : riparazioni_.relitto_s);
            if (genere == "ponte" && colonne_) colonne_->blocca(i.x, i.y);
            cambiata = true;
        }
    }
    // le squadre di riparazione: un camion come un altro
    if (const Vulnerabilita* v = danni_mezzi_.contro("camion", testata))
        for (std::size_t k = 0; k < squadre_vive_.size(); ++k) {
            Istanza& i = squadre_vive_[k];
            if (i.relitto) continue;
            const double d = std::sqrt((i.x - x) * (i.x - x) + (i.y - y) * (i.y - y) + (i.z - z) * (i.z - z));
            std::uint64_t h = (static_cast<std::uint64_t>(colpi_strutture_) * 0x9E3779B97F4A7C15ull) ^ ((k + 1000000u) * 0xC2B2AE3D27D4EB4Full);
            h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
            h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
            if (static_cast<double>((h ^ (h >> 31)) >> 11) * 0x1.0p-53 < v->p_distruzione(d)) {
                i.relitto = true;
                impronta_strutture_ = (impronta_strutture_ ^ (k + 7777u)) * 0x9E3779B97F4A7C15ull;
                effetti_.esplosione(i.x, i.y, i.z, 6.0, false);
                accendi_fuoco(i.x, i.y, i.z, riparazioni_.relitto_s);
                annota("FUORI USO: SQUADRA DI RIPARAZIONE");
            }
        }
    if (cambiata) aggiorna_rete();
}

namespace {
// Di chi è un corpo del mondo, dal file del modello: le voci militari del censimento hanno i loro numeri; i modelli generali sono quelli dei siti.
// Il censimento (tools/modelli/unita/voci.json): 1–310 NATO, 311–438 URSS e Patto, 439–648 civili, 649–655 neutrali; 2000–2999 le strutture
// militari aggiunte. Fino alla 0.102 contavano come militari solo le strutture (276–310, 432–438) e le 2000–2999: aerei, elicotteri e mezzi
// fermi nelle basi valevano edifici civili. Dalla 0.104 (regola sickels_104, `mezzi`) tutte le voci militari
bool corpo_militare(const std::string& file, bool mezzi) {
    if (file.rfind("unita/u", 0) != 0) return true;
    const int id = std::atoi(file.c_str() + 7);
    if (mezzi && id >= 1 && id <= 438) return true;
    return (id >= 276 && id <= 310) || (id >= 432 && id <= 438) || (id >= 2000 && id < 3000);
}
// I siti protetti (dossier 15 §17.12): sanità, culto, scuole, beni culturali. Dighe e centrali nucleari non si rompono con una bomba, o hanno le loro regole
bool corpo_protetto(const std::string& nome) {
    for (const char* n : {"Chiesa", "Duomo", "Ospedale", "Scuola", "Asilo", "Convento", "San ", "Moschea", "Castello", "Rovina di castello", "Monumento"})
        if (nome.find(n) != std::string::npos) return true;
    return false;
}
}  // namespace

Popolamento::Traffico VoloProva::traffico_ora() const {
    Popolamento::Traffico tr;
    tr.t_s = static_cast<double>(passi_) / 60.0;
    tr.morti = &morti_traffico_;
    tr.interruzioni = &interruzioni_;
    tr.fattore *= regole_.traffico, tr.fattore_treni *= regole_.traffico;
    if (cielo_giorno_ < 0) return tr;
    // L'andamento feriale del dossier 14 §2.4, in frazione della punta: STIMA [B]. La domenica la metà, e senza camion: qui non si distinguono
    const double ora = std::fmod(cielo_ora_ + 24.0, 24.0);
    const double giorno = ora < 5.0 ? 0.1 : ora < 6.0 ? 0.3 : ora < 10.0 ? 1.0 : ora < 16.0 ? 0.65 : ora < 20.0 ? 1.0 : 0.3;
    const int settimana = (cielo_giorno_ + 2) % 7;   // il 1° gennaio 1986, giorno 1, è mercoledì; 0 è domenica
    const double festa = settimana == 0 ? 0.55 : settimana == 6 ? 0.7 : 1.0;
    // La situazione (§2.7). In pace, e alla prima sortita di una guerra, la gente è ancora per strada; in guerra aperta le strade si svuotano e i treni si fermano
    const bool guerra = stato_.guerra_aperta;
    tr.fattore = giorno * festa * (guerra ? 0.25 : 0.7) * regole_.traffico;
    tr.fattore_treni = (guerra ? 0.15 : 0.7) * regole_.traffico;
    tr.luci = notte_;   // l'oscuramento: fanali schermati, visibili solo da vicino
    return tr;
}

void VoloProva::segna_corpo(std::uint32_t blocco, std::uint32_t indice, int stato) {
    auto& v = danni_mondo_[blocco][indice];
    const bool nuovo_crollo = stato >= 3 && v < 3;
    v = static_cast<std::uint8_t>(std::max<int>(v, stato));
    if (stato < 3 || !mondo_) return;
    if (nuovo_crollo) {
        Popolamento::CorpoVicino c;
        if (mondo_->corpo(blocco, indice, c)) {
            if (carica_danni_) {
                aggiungi_macerie(c);   // viene dalla sortita prima: è già giù
            } else {
                // Il crollo si vede: la caduta libera di un'altezza e un po' di più per il tempo che il resto ci mette a cedere (dossier 16 §5.1)
                const double durata = std::clamp(1.5 * std::sqrt(2.0 * c.alto / 9.81), 0.8, 10.0);
                const std::uint64_t id = static_cast<std::uint64_t>(blocco) << 32 | indice;
                in_caduta_.push_back({id, static_cast<double>(passi_) / 60.0, durata});
                cadute_[id] = 0.0f;
            }
            // le macerie di chi è grande e sta sulla strada la chiudono, finché il genio non le toglie
            if (c.modello->massa_kg >= 50000.0 && c.alto < 80.0f && mondo_->strada_vicina(c.x, c.y, c.largo + 3.0f) > 0.0f) interrompi_strada(c.x, c.y, stato_.orologio_h());
        }
    }
    // Quel che è crollato non si urta più. Il Relyef lo vede ancora: il radar non sa che è caduto finché non lo sorvola, ed è il lato prudente
    Popolamento::CorpoVicino c;
    if (mondo_->corpo(blocco, indice, c) && c.alto >= 25.0f)
        if (const Ostacolo* o = luoghi_->urta(c.x, c.y, static_cast<double>(terreno_.quota(c.x, c.y)) + c.alto * 0.5); o && std::find(abbattuti_.begin(), abbattuti_.end(), o) == abbattuti_.end()) abbattuti_.push_back(o);
}

void VoloProva::colpo_mondo(double x, double y, double z, double W_kg) { colpo_mondo(x, y, z, W_kg, nullptr); }

void VoloProva::colpo_mondo(double x, double y, double z, double W_kg, const Scoppio074* s) {
    if (!mondo_ || danni_corpi_.vuoto() || W_kg <= 0.0) return;
    ++colpi_mondo_;
    {
        // Il cratere, dal terreno sotto (dossier 16 §6.1). In acqua niente: una colonna d'acqua
        const int co = static_cast<int>((x - terreno_.x(0)) / terreno_.lato() + 0.5), ro = static_cast<int>((terreno_.y(0) - y) / terreno_.lato() + 0.5);
        const Suolo su = co >= 0 && ro >= 0 && co < terreno_.colonne() && ro < terreno_.righe() ? terreno_.suolo_cella(co, ro) : Suolo::campi;
        const bool a_terra = z - terreno_.quota(x, y) < 3.0;   // scoppiata su un tetto non scava
        if (s && s->proietto) {
            // un proietto da 30 mm (0.79): non scava e non interrompe strade. L'OFZ è anche incendiario: di rado accende l'erba secca (STIMA)
            if (a_terra && (su == Suolo::latifoglie || su == Suolo::conifere || su == Suolo::prati || su == Suolo::campi) && meteo_ora_.pioggia_mm_h <= 0.0 &&
                uniforme_danni(static_cast<std::uint64_t>(colpi_mondo_), 93u) < cannone_.dati().p_fuoco_ofz)
                accendi_cella(co, ro);
        } else if (su == Suolo::acqua) {
            effetti_.esplosione(x, y, z, 10.0, false);
        } else if (a_terra) {
            const double fterr = su == Suolo::roccia ? 0.5 : meteo_ora_.pioggia_mm_h > 0.0 ? 1.2 : 1.0;
            // dal nodo 74 dal W del cratere e dalla profondità dello scoppio (16 §6.1): oltre la profondità del camouflet niente conca
            const double dc = s ? DanniCorpi::diametro_cratere_profondo(s->schegge.testata.w_cratere, s->profondita, fterr) : DanniCorpi::diametro_cratere(W_kg, fterr);
            if (dc > 0.0) aggiungi_cratere(x, y, dc);
            // nel bosco e nei campi secchi può partire un fronte di fuoco (dossier 16 §5.9)
            if ((su == Suolo::latifoglie || su == Suolo::conifere || su == Suolo::prati || su == Suolo::campi) && meteo_ora_.pioggia_mm_h <= 0.0 &&
                uniforme_danni(static_cast<std::uint64_t>(colpi_mondo_), 91u) < (su == Suolo::conifere ? 0.5 : 0.25))
                accendi_cella(co, ro);
            // una buca su una strada la interrompe, finché il genio non la riempie
            if (mondo_->strada_vicina(x, y, 5.0) > 0.0f) interrompi_strada(x, y, stato_.orologio_h());
        }
    }
    raccogli_schermi(x, y, 40.0 * std::cbrt(W_kg));
    // A 40 m per ogni radice cubica di kg di TNT si è sotto i 3 kPa, e nessuna classe si muove (dossier 16 §2.4)
    const double raggio = std::min(40.0 * std::cbrt(W_kg), 1500.0);
    mondo_->corpi_vicini(x, y, raggio, vicini_mondo_);
    struct Caduto {
        double massa = 0.0;
        const Popolamento::CorpoVicino* c = nullptr;
    };
    std::vector<Caduto> caduti;
    int crollati = 0, gravi = 0, civili = 0, protetti = 0;
    for (const auto& c : vicini_mondo_) {
        const CorpoFisico f{c.modello->nome, c.modello->categoria, c.modello->massa_kg, c.modello->volume_m3, c.alto, c.largo};
        const ClasseCorpo* k = danni_corpi_.classe(f);
        if (!k) continue;
        const std::uint64_t id = static_cast<std::uint64_t>(c.blocco) << 32 | c.indice;
        // deterministico: dal colpo e dal corpo
        std::uint64_t h = (static_cast<std::uint64_t>(colpi_mondo_) * 0x9E3779B97F4A7C15ull) ^ (id * 0xC2B2AE3D27D4EB4Full);
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
        h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
        const double u = static_cast<double>((h ^ (h >> 31)) >> 11) * 0x1.0p-53;
        const double dist_c = std::sqrt((c.x - x) * (c.x - x) + (c.y - y) * (c.y - y) + (c.z - z) * (c.z - z));
        // dietro un muro la pressione è la metà, e le schegge passano solo per sbaglio (dossier 16 §2.5)
        const bool riparo = schermato(schermi_, x, y, z + 1.0, c.x, c.y, c.z + std::min(c.alto * 0.5f, 3.0f));
        EsitoCorpo e;
        bool fuoco_componenti = false;
        if (s) {
            // Dal nodo 74: soffio e schegge della testata sulla sagoma della classe. Scoppiata dentro un corpo (Young l'ha fatta passare), lo scoppio è
            // confinato: le soglie di quel corpo valgono un terzo (STIMA [B], 16 §3.4: «pressione e impulso molto più alti»), e agli altri le schegge non escono
            const bool qui_dentro = s->dentro && dist_c <= c.largo + 1.0;
            const double var = (0.8 + 0.4 * u) * (riparo ? 2.0 : 1.0) * (qui_dentro ? 0.3 : 1.0);
            std::vector<StatoComponente> stati;
            if (const auto it = componenti_mondo_.find(id); it != componenti_mondo_.end()) stati = it->second;
            const EsitoColpo ec = DanniCorpi::valuta(s->schegge, *k, f, c.x, c.y, c.z + std::min(c.alto * 0.5f, 3.0f), var, riparo || (s->dentro && !qui_dentro), sagome_,
                                                     k->schegge ? sagome_.di_ruolo(k->nome) : nullptr, stati, seme_danni(), id, static_cast<std::uint64_t>(colpi_mondo_));
            e = ec.soffio;
            if ((ec.componenti.distrutto || ec.componenti.fuori_uso) && e.stato != StatoCorpo::crollato) e.stato = StatoCorpo::grave;
            else if (ec.componenti.danneggiato && e.stato == StatoCorpo::integro) e.stato = StatoCorpo::lieve;
            fuoco_componenti = ec.componenti.fuoco;
            if (std::any_of(stati.begin(), stati.end(), [](StatoComponente q) { return q != StatoComponente::sano; })) componenti_mondo_[id] = stati;
        } else {
            e = DanniCorpi::esito(*k, f, W_kg, dist_c, (0.8 + 0.4 * u) * (riparo ? 2.0 : 1.0));
            // le schegge arrivano più lontano del soffio, e bastano a chi è leggero
            if (k->schegge && e.stato != StatoCorpo::crollato && e.stato != StatoCorpo::grave && uniforme_danni(id, static_cast<std::uint64_t>(colpi_mondo_) + 7u) < DanniCorpi::p_schegge(W_kg, dist_c, sagoma_di(f)) * (riparo ? 0.1 : 1.0)) e.stato = StatoCorpo::grave;
        }
        // un penetrante passato dentro l'hangar scoppia dentro (16 §5.2), qualunque sia la carica
        if (k->nome == "rinforzato") danno_hangar(c, s && s->dentro && dist_c <= c.largo + 1.0 ? std::max(W_kg, 90.0) : W_kg, dist_c);
        if (e.stato == StatoCorpo::integro) continue;
        const int prima = [&] {
            const auto ib = danni_mondo_.find(c.blocco);
            if (ib == danni_mondo_.end()) return 0;
            const auto ic = ib->second.find(c.indice);
            return ic == ib->second.end() ? 0 : static_cast<int>(ic->second);
        }();
        // i colpi si sommano: un corpo grande viene giù a pezzi
        double& parte = parti_mondo_[id];
        parte = std::min(parte + e.parte, 1.0);
        int stato = std::max(static_cast<int>(e.stato), prima);
        if (parte >= 0.5) stato = 3;
        if (stato == prima) continue;
        segna_corpo(c.blocco, c.indice, stato);
        impronta_strutture_ = (impronta_strutture_ ^ id ^ static_cast<std::uint64_t>(stato)) * 0x9E3779B97F4A7C15ull;
        if (stato == 1) {
            ++conteggio_mondo_.lievi;
            continue;
        }
        if (stato == 3) {
            ++crollati;
            conteggio_mondo_.massa_kg += c.modello->massa_kg;
            caduti.push_back({c.modello->massa_kg, &c});
        } else {
            ++gravi;
        }
        // chi prende fuoco, e chi ha dentro qualcosa che scoppia
        if ((k->brucia && (stato == 3 || uniforme_danni(id, 31u) < 0.3)) || fuoco_componenti) accendi_corpo(c, 180.0 + 240.0 * uniforme_danni(id, 32u));
        if (const CotturaCorpo* cott = danni_corpi_.cottura(c.modello->nome); cott && cott->scoppi > 0 && secondari_.size() < 40) {
            // dal nodo 74 il processo unico: un deposito di munizioni scoppia «a rosario» al 12% al minuto (16 §5.9: 5–20%), un serbatoio dopo
            // 10 min di mediana e poi al 10% al minuto (STIMA [B]). Il genere lo dice la carica di ogni scoppio della cottura: dai 100 kg in su, munizioni
            if (s) aggiungi_secondario(cott->kg >= 100.0 ? GenereSecondario::deposito : GenereSecondario::serbatoio, id, c.x, c.y, c.z, cott->kg, cott->scoppi, cott->kg >= 100.0 ? 0.12 : 0.1);
            else secondari_.push_back({static_cast<double>(passi_) / 60.0 + 2.0 + 8.0 * uniforme_danni(id, 33u), c.x, c.y, c.z, cott->kg, cott->ritmo_s, cott->scoppi});
        }
        if (prima < 2) {
            const bool civile = c.parte < 0 ? !corpo_militare(*c.file, regole_.sickels_104) : c.parte == 1, protetto = corpo_protetto(c.modello->nome);
            civili += civile;
            protetti += protetto;
        }
    }
    // chi passava di lì: un corpo che si muove, e che resta dov'è
    const Popolamento::Traffico tr = traffico_ora();
    mondo_->veicoli_vicini(x, y, raggio, tr, veicoli_mondo_);
    for (const auto& q : veicoli_mondo_) {
        const CorpoFisico f{q.modello->nome, q.modello->categoria, q.modello->massa_kg, q.modello->volume_m3, q.alto, q.largo};
        const ClasseCorpo* k = danni_corpi_.classe(f);
        if (!k) continue;
        const EsitoCorpo e = DanniCorpi::esito(*k, f, W_kg, std::sqrt((q.x - x) * (q.x - x) + (q.y - y) * (q.y - y) + (q.z - z) * (q.z - z)), 1.0);
        bool fuori = e.stato == StatoCorpo::grave || e.stato == StatoCorpo::crollato;
        if (s && !fuori && k->schegge)
            if (const Sagoma* g = sagome_.di_ruolo(k->nome)) {
                // dal nodo 74 anche le schegge: chi passa non resta, i suoi componenti non si tengono
                std::vector<StatoComponente> st;
                fuori = DanniCorpi::valuta(s->schegge, *k, f, q.x, q.y, q.z + 1.0, 1.0, false, sagome_, g, st, seme_danni(), q.id ^ 0x7AF0000000000000ull, static_cast<std::uint64_t>(colpi_mondo_)).fuori_uso();
            }
        if (!fuori) continue;
        morti_traffico_.insert(q.id);
        impronta_strutture_ = (impronta_strutture_ ^ q.id) * 0x9E3779B97F4A7C15ull;
        Istanza i;
        i.modello = q.modello;
        i.x = q.x, i.y = q.y, i.z = q.z, i.prua = q.prua;
        i.relitto = true;
        relitti_traffico_.push_back(i);
        ++gravi;
        if (!corpo_militare(*q.file, regole_.sickels_104)) ++civili;
        if (relitti_traffico_.size() % 3 == 1) accendi_fuoco(q.x, q.y, q.z, riparazioni_.relitto_s);
    }
    conteggio_mondo_.crollati += crollati, conteggio_mondo_.gravi += gravi, conteggio_mondo_.civili += civili, conteggio_mondo_.protetti += protetti;
    // Polvere e fuochi: i più pesanti, che bruciano più a lungo, e non più di una dozzina per colpo
    std::sort(caduti.begin(), caduti.end(), [](const Caduto& a, const Caduto& b) { return a.massa != b.massa ? a.massa > b.massa : a.c->indice < b.c->indice; });
    for (std::size_t i = 0; i < caduti.size() && i < 12; ++i) {
        const auto& c = *caduti[i].c;
        effetti_.esplosione(c.x, c.y, c.z, std::clamp(std::cbrt(caduti[i].massa / 1000.0) * 1.2, 3.0, 14.0), false);
        accendi_fuoco(c.x, c.y, c.z, riparazioni_.relitto_s * std::clamp(std::cbrt(caduti[i].massa / 100000.0), 0.3, 3.0));
    }
    // I soccorsi: dopo qualche minuto arrivano ambulanza e pompieri, dal dossier 14 §2.6. Sono protetti anche loro
    if (civili > 0 && soccorsi_chiamati_.size() < 8) {
        bool gia = false;
        for (const Soccorso& q : soccorsi_chiamati_) gia = gia || std::hypot(q.x - x, q.y - y) < 800.0;
        if (!gia) soccorsi_chiamati_.push_back({x + 25.0, y + 15.0, z, static_cast<double>(passi_) / 60.0 + 180.0 + 120.0 * uniforme_danni(static_cast<std::uint64_t>(colpi_mondo_), 41u), false});
    }
    // e se sono già lì, li prende anche loro
    for (std::size_t q = soccorsi_vivi_.size(); q-- > 0;) {
        const Istanza& so = soccorsi_vivi_[q];
        const double d = std::hypot(so.x - x, so.y - y);
        if (d < 40.0 && !so.relitto) {
            soccorsi_vivi_[q].relitto = true;
            ++protetti;
        }
    }
    if (crollati + gravi > 0) {
        std::string riga = "NEL MONDO: " + std::to_string(crollati) + " CROLLATI, " + std::to_string(gravi) + " GRAVI";
        if (civili > 0) riga += ", " + std::to_string(civili) + " CIVILI";
        if (protetti > 0) riga += ", " + std::to_string(protetti) + " SITI PROTETTI";
        annota(riga);
    }
}

int VoloProva::strutture_fuori_uso(const std::string& luogo) const {
    const auto& proprieta = luoghi_->proprieta();
    const auto& catalogo = luoghi_->tutti();
    int n = 0;
    for (std::size_t k = 0; k < luoghi_vivi_.size(); ++k) {
        const auto& p = proprieta[static_cast<std::size_t>(luoghi_origine_[k])];
        // quelle già fuori uso da prima non sono merito di questo volo
        if (luoghi_vivi_[k].relitto && p.luogo >= 0 && catalogo[static_cast<std::size_t>(p.luogo)].nome == luogo && genere_struttura(p.modello) != "leggero" &&
            !stato_.perso(StatoTeatro::Genere::struttura, std::to_string(luoghi_origine_[k])))
            ++n;
    }
    return n;
}

int VoloProva::velivoli_fuori_uso(double x, double y, double raggio) const {
    if (!mondo_) return 0;
    int n = 0;
    Popolamento::CorpoVicino c;
    for (const auto& [blocco, corpi] : danni_mondo_)
        for (const auto& [indice, stato] : corpi) {
            if (stato < 2) continue;
            const std::uint64_t id = static_cast<std::uint64_t>(blocco) << 32 | indice;
            // già fuori uso da una sortita di prima: non è merito di questo volo
            if (const auto it = stato_.corpi.find(id); it != stato_.corpi.end() && it->second >= 2) continue;
            if (!mondo_->corpo(blocco, indice, c) || !c.modello || c.modello->categoria != "velivolo") continue;
            if (std::hypot(c.x - x, c.y - y) <= raggio) ++n;
        }
    return n;
}

int VoloProva::bersagli_colpiti(double x, double y) const {
    int n = 0;
    if (difesa_)
        for (const ElementoSito& e : difesa_->elementi()) n += e.distrutto ? 2 : e.danneggiato;
    if (colonne_)
        for (const Colonne::Mezzo& m : colonne_->mezzi())   // sui nostri non è «a segno»
            if (colonne_->colonne()[static_cast<std::size_t>(m.colonna)].fazione != "patto") n += m.distrutto ? 2 : m.danneggiato || m.immobilizzato;
    const auto& proprieta = luoghi_->proprieta();
    const auto& catalogo = luoghi_->tutti();
    for (std::size_t k = 0; k < luoghi_vivi_.size(); ++k) {
        if (!luoghi_vivi_[k].relitto) continue;
        const auto& p = proprieta[static_cast<std::size_t>(luoghi_origine_[k])];
        if (p.luogo < 0) continue;
        const Luogo::Tipo t = catalogo[static_cast<std::size_t>(p.luogo)].tipo;
        n += t == Luogo::Tipo::base || t == Luogo::Tipo::radar || t == Luogo::Tipo::sam ? 2 : 0;
    }
    return n + 2 * velivoli_fuori_uso(x, y, 500.0);
}

VoloProva::ScriviImpatto::ScriviImpatto(VoloProva& v, const std::string& arma, double x, double y)
    : v_(v), indice_(v.impatti_armi_.size()), x_(x), y_(y), prima_(v.bersagli_colpiti(x, y)) {
    v.impatti_armi_.push_back({arma, static_cast<double>(v.passi_) / 60.0, false});
}

VoloProva::ScriviImpatto::~ScriviImpatto() { v_.impatti_armi_[indice_].a_segno = v_.bersagli_colpiti(x_, y_) > prima_; }

void VoloProva::riparti() {
    // 1.9.0: il volo è un oggetto solo per tutta la partita, e qui riparte quel che un volo lasciava al volo dopo. Un nastro non se ne accorge: si
    // rivede sempre in una scena nuova, dove questi valori sono già quelli di partenza (prove_correzioni_117.cpp, «la seconda sortita della stessa partita»)
    bombe_lanciate_ = 0;                // il numero di ogni arma, che è anche il suo seme; prima di fkp_riparti() e fasc_riparti(), che lo copiano
    nato_missili_al_lancio_.clear();    // per numero dell'arma
    acqua_classe_ = -1, galleggia_s_ = 0.0, affondato_ = pilota_in_acqua_ = false;   // l'ammaraggio di prima
    insegue_ = Insegue::nessuno, oggetto_.reset(), banco_fermo_ = nube_mira_ = false;   // l'aggancio della torretta, e i suoi due tocchi
    t_ultimo_agg_ = -1e9, memoria_s_ = deriva_m_s_ = deriva_rotta_ = 0.0;
    filtro_lista_ = FILTRO_TUTTI;       // il filtro della lista dei bersagli
    punto_preso_ = -1, punto_mosso_ = false;
    patto_abbattuti_ = 0, patto_esiti_ = 0;   // il secondo è il contatore del caso delle difese del Patto
    auth_righe_ = 0;                    // numera le righe del collegamento dati, e fa da seme al dondolio
    grilletto_arma_tenuto_ = false;
    lungo_libera_ = 1e9, caduta_s_ = aggancio_hud_s_ = 0.0;
    suolo_analogica_ = -1.0, suolo_dura_ = suolo_automatico_prima_ = false;
    fix_fatti_ = 0;
    limite_vicino_ = false;
    ghiaccio_mm_ = scia_s_ = 0.0;
    in_scia_ = foschia_laser_ = dentro_cella_ = tempo_pronto_ = false;
    appannato_ = 0.0, pelle_c_ = 1e9;
    luci_nav_ = 0, luci_formazione_ = false, uv_ = 2;
    gesti_.azzera(), verbale_note_.clear(), osservati_.clear();
    torre_vista_ = false, terra_sa_ = true, terra_sa_fatto_ = false, piste_date_ = false;
    segnale_dato_ = radio_soccorso_ = radio_dette_ = 0, serie1_date_.clear();
    accanto_prima_ = false;
    prossimo_lampo_s_ = 0.0;
    rm_modo_ = RmModo::gotov, rm_scala_ = 1, rm_verso_ = 1, rm_tilt_ = 2.0, rm_az_ = 0.0, rm_stretto_ = false;
    for (auto& r : rm_eco_) r.fill(0);
    aereo_.vento(0.0, 0.0);
    // a ovest di Fulda verso la Wasserkuppe, 500 m sul terreno, 850 km/h; al centro sul terreno procedurale
    double x = 0.0, y = 0.0, prua = 0.0;
    if (terreno_.origine() != "procedurale") {
        terreno_.metri(partenza_[0], partenza_[1], x, y);
        prua = partenza_[3];
    }
    // il carico montato a terra (0.75): prima di inizia(), che cerca l'equilibrio con la massa vera
    massa_uscita_kg_ = 0.0, colpi_consumati_ = 0;   // il cannone riparte con la cassetta intera (0.79)
    if (regole_.carico_075 && baie_dati_) {
        for (std::size_t i = 0; i < 4; ++i) {
            const CaricoBaia& b = carico_montato_.baie[i];
            vive_[i] = b.serbatoio || b.arma.empty() ? 0 : b.quante;
            serbatoi_baia_[i] = b.serbatoio ? baie_.carburante : 0.0;
        }
        applica_carico();
    } else if (aereo_.carico_missione().attivo) {
        vive_ = {}, serbatoi_baia_ = {}, dx_cg_carico_ = dy_cg_carico_ = 0.0;
        aereo_.carico_missione({});
    }
    gettati_.clear(), da_gettare_.clear();
    getto_in_corso_ = false, getto_armato_s_ = -10.0, getto_prossimo_s_ = 0.0, gettati_a_terra_ = 0;
    if (parte_a_terra_) aereo_.inizia_a_terra(x, y, suolo_ruote(x, y), prua, carburante_terra_, gamba_m() - 0.25);
    else aereo_.inizia(x, y, terreno_.quota(x, y) + partenza_[2], prua, 236.0, 4650.0);
    partenza_xy_[0] = x, partenza_xy_[1] = y;
    if (regole_.carico_075 && baie_dati_) applica_carico();   // il baricentro con la massa dell'aereo appena partito
    selezionato_ = -1;
    sistemi_.azzera(aereo_);
    // Il seme dell'avionica: da dove si parte, a che ora, quale sortita e quale macchina. Fino alla 0.72.5 era fisso, e la deriva andava sempre dalla stessa parte
    if (regole_.correzioni_072) {
        std::uint64_t z = (difesa_ ? difesa_->seme() : 1986u) ^ 0xA71C'0726ull;
        const auto mischia = [&z](std::uint64_t v) { z = (z ^ v) * 0x9E3779B97F4A7C15ull, z ^= z >> 29; };
        mischia(static_cast<std::uint64_t>(std::llround(partenza_[0] * 1e5)));
        mischia(static_cast<std::uint64_t>(std::llround(partenza_[1] * 1e5)));
        mischia(static_cast<std::uint64_t>(std::llround(ora_partenza_)));
        mischia(static_cast<std::uint64_t>(stato_.sortite));
        const int m = stato_.macchina_pronta();
        mischia(static_cast<std::uint64_t>(m >= 0 ? stato_.flotta[static_cast<std::size_t>(m)].numero : 0));
        avionica_.semina(z);
        seme_sortita_ = z;
    } else {
        avionica_.semina(1986);
        seme_sortita_ = 1986;
    }
    vento_mis_.semina(seme_sortita_ ^ 0x0760'A66Cull);   // l'errore di Doppler e inerziale di questa sortita (0.76)
    avionica_.azzera();
    passi_ = 0;   // il tempo del volo (registro, difesa) riparte da zero
    if (cielo_giorno_ >= 0) aggiorna_cielo(cielo_ora0_);
    bengala_.clear();
    allarmi_bengala_.clear();
    sportello_modo_ = 0;
    sportello_ = 0.0;
    {
        // 0.90 (regola rifornimento_090): la sonda dentro, il faro spento; l'usura che la tiene dentro, rara, dal seme della sortita
        const std::uint64_t z = (seme_sortita_ ^ 0x50DA0090ull) * 0x9E3779B97F4A7C15ull;
        sonda_.azzera(regole_.rifornimento_090 && regole_.guasti_avionica && static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 < sonda_.dati().p_usura);
        faro_sonda_ = false;
        // 0.90.1: il cestello riparte con la sortita (le sue estrazioni e la sua turbolenza alla prima cisterna)
        cestello_azzerato_ = false;
        cestello_ = Cestello(cestello_.dati());
        // 0.91: le frasi, il vetro, gli ordini dell'appuntamento da fissare
        app_fissati_ = false, frasi_rif_ = tasti_emessi_ = cis_parlato_ = 0, cherosene_vetro_s_ = 0.0, t_aggancio_ = t_distacco_ = -1.0, parabrezza_incrinato_ = false, cis_stato_prima_ = 0;
        frasi_dette_.clear();
    }
    ir_acceso_ = ir_guasto_ = false;
    luce_rossa_ = 0;
    ir_freddo_s_ = ir_uso_s_ = 0.0;
    ir_bombola_s_ = pl_.ir_bombola;
    lampada_spenta_passo_ = -1000000;
    bruciature_.clear();
    abbaglio_fine_s_ = -1.0;
    volo_ = {};
    volo_.manetta = aereo_.manetta_equilibrio();
    cloche_kx_ = cloche_ky_ = pedale_k_ = 0.0;
    schianto_ = false;
    urto_ = FineUrto::nessuno, urto_nome_.clear();
    torretta_ = Torretta{};
    torretta_.punta(0.0, -20.0);
    precedente_ = torretta_;
    punto_.reset();
    comandava_ = stabilizzata_ = guarda_avanti_ = false;
    posa_ = {aereo_.stato().x, aereo_.stato().y, aereo_.stato().z, aereo_.prua(), aereo_.beccheggio(), aereo_.rollio()};
    posa_prec_ = posa_;
    torretta_fuori_ = false;
    torretta_moto_ = 0.0;
    azzera_comandi();
    a_terra_prima_ = parte_a_terra_;
    freno_stazionamento_ = parte_a_terra_;
    torre_verde_ = senza_verde_ = coda_toccata_ = ala_a_terra_ = false;
    // 0.88: gli ordini di questa sortita ripartono da capo (chi li ha dati li ridà al decollo dopo)
    for (OrdineVolo& o : ordini_) {
        OrdineVolo pulito;
        pulito.forma = o.forma, pulito.t_s = o.t_s, pulito.autentico = o.autentico, pulito.senza_autentica = o.senza_autentica, pulito.durata_s = o.durata_s, pulito.testo = o.testo;
        o = pulito;
    }
    t_lampada_annullata_ = fermo_da_ = t_stacco_annullata_ = -1.0;
    annullata_ferma_ = false;
    copertura_.clear();
    copertura_a_terra_ = parte_a_terra_;
    visiera_giu_ = viso_ = false;
    visiera_pos_ = abbaglio_ = 0.0;
    eiezione_ = {};
    eiezione_armata_s_ = strada_s_ = -10.0, fuori_h_ = 0.0, fuori_soglia_ = 1.0;
    pancia_classe_ = -1;
    fuoco_pancia_ = pilota_ferito_ = scarico_ = scafo_prima_ = su_strada_ = ala_colpita_ = false;
    guida_.spegni();
    guida_scelta_ = -1, parac_stato_ = 0;
    parac_t_ = parac_f_ = contatto_ms_ = contatto_m_ = 0.0;
    auth_guida_s_ = -1.0;
    freno_t_.fill(15.0), cerchio_t_.fill(15.0), gomma_oltre_s_.fill(0.0), gomma_giu_.fill(false);
    decollato_ = !parte_a_terra_, rientro_detto_ = marker_prima_ = fermo_detto_ = false, marker_ = 0;
    suoni_in_viaggio_.clear();
    mondo_jet_ = mondo_rotore_ = mondo_cingoli_ = mondo_sirena_ = 0.0;
    mach_prima_ = false;
    corpo_.azzera();
    o2_bar_ = 120.0, adatt_ = 1.0, nebbia_visiera_ = 0.0, cloche_lx_ = cloche_ly_ = pedale_l_ = 0.0;
    cabina_z_ = 0.0;
    testa_pronta_ = false;
    if (parte_a_terra_) {
        conf_.tutto_giu();
        carrello_giu_ = true;
        aereo_.contributo(conf_.contributo());
    }
    scia_.clear();
    // armi: due KAB-500L nelle baie (missione «Porta aperta»), laser freddo. Dalla 0.75 quelle del carico montato
    kab_rimaste_ = !kab_ ? 0 : regole_.carico_075 && baie_dati_ ? kab_in_carico() : 2;
    bombe_.clear();
    baie_aperte_ = sgancio_chiesto_ = laser_ = raffredda_ = false;
    baie_moto_ = calore_s_ = 0.0;
    chiudi_baie_tra_ = -1.0;
    macchia_.reset();
    impatto_.reset();
    consenso_ = {};
    // aggancio e puntamento (0.76)
    cursore_.centra();
    al_cursore_ = false;
    voce_cursore_ = -1;
    designato_hud_.reset();
    aggancio_hud_ = 0;
    vpu_ = aria_ = griglia_ = grilletto_ = primo_scatto_ = false;
    vpu_s_ = sportello_auto_s_ = 0.0;
    modo_cannone_ = modo_sgancio_ = 0;
    ritardata_ = inerte_ = false;
    pr_ = otv_ = consenso_libera_ = false;
    voce_.azzera();
    voce_sentita_ = 0;
    stato_torretta_prima_ = StatoTraccia::perso;
    serie_ = {};
    // guidate aria-superficie (0.77)
    cercatore_ = {};
    codice_laser_ = CODICE_DI_SERIE;
    emettitore_ = -1;
    pr_guidata_ = false;
    guide_.clear();
    sgancio_laser_ = nullptr;
    lancio_chiesto_ = {};
    cielo_di_missili_ = false;
    localizzatore_.imposta(dati_loc_, seme_sortita_ ^ 0x0770'10CAull);   // l'errore di direzione di ogni radar per questa sortita
    prepara_cannone();   // 0.79: il cannone col seme della sortita, i colpi e il nastro del carico
    // sensori passivi aria-aria (0.78)
    irst_.imposta(dati_irst_, firme_ir_, seme_sortita_ ^ 0x0780'1257ull);   // i falsi bersagli e l'errore d'angolo di questa sortita
    // radar aria-aria (0.80): spento, col seme della sortita
    if (radar_dati_) radar_bordo_.imposta(dati_rb_, seme_sortita_ ^ 0x0800'5CA2ull);
    rb_modo_ = ModoRadar::obz, rb_settore_ = dati_rb_.settore_di_serie, rb_barre_ = dati_rb_.barre_di_serie, vozd_menu_ = 0;
    rb_salute_ = SaluteRadar::sano, rb_schegge_ = rb_minuti_ = 0;
    rb_emesso_s_ = rb_aggancio_s_ = rb_minuto_s_ = pericolo_s_ = 0.0;
    rb_agganciati_.clear(), rb_beryoza_.clear(), rb_bersagli_.clear();
    rb_emetteva_ = false, rb_dopo_irst_ = {}, rb_passa_a_irst_s_ = -1.0, rb_classe_s_ = 0.0;
    azzera_aria_aria();   // 0.81
    anello_ = {};
    modo_vicino_ = ModoVicino::nessuno;
    vista_casco_.clear();
    al_casco_ = irst_sposta_ = false;
    irst_finestra_ = 0;
    irst_centro_az_ = irst_centro_el_ = 0.0;
    filtro_aria_ = ARIA_TUTTI, aria_scelta_ = 0;
    sorgenti_ir_.clear(), sorgenti_parol_.clear(), note_aria_.clear(), tracce_terra_.clear();
    terra_tra_s_ = 0.0;
    iff_interrogazioni_ = iff_risposte_ = 0, iff_fino_ = 0;
    cielo_c_e_ = false;
    sgancio_libero_chiesto_ = false;
    ambiente_misurato_ = {};
    effetti_.svuota();
    relitti_.clear();
    abbattuto_ = false;
    danni_ = 0;
    ekran_.clear();
    avviso_.clear();
    registro_.clear();
    impatti_.clear();
    impatti_armi_.clear();
    armi_sganciate_.clear();
    guidate_.clear();
    t_ultimo_impatto_ = -1e9;
    prossimo_ = 0;
    ippodromo_.attivo = false;
    suolo_attivo_ = suolo_cabrata_ = false;
    aereo_.sau_traiettoria_via();
    carta_sposta_ = piano_mosso_ = false;
    carta_off_ = {0.0, 0.0};
    asservito_.reset();
    identificazione_ = Identificazione{};
    bersaglio_scelto_ = -1;
    rotta_diritta_ = rotta_abbandona_ = false;
    rotta_rientro_ = 0;
    rotta_rientro_id_ = -1;
    armamento_ = true;
    registrazione_ = {};
    laser_auto_ = laser_da_auto_ = false;
    t_impatto_.reset();
    nastro_acceso_ = true;
    nastro_s_ = 0.0;
    segni_.clear();
    spo_uditi_.clear();
    spo_tono_passo_ = 0;
    passati_.assign(rotta_.size(), -1.0);
    ingr_ = {};
    crea_difesa();
    fkp_riparti();   // 1.1.0: la pellicola nuova
    rakurs_riparti();   // 1.2.0: le cariche del «Rakurs» nuove, finestrelle chiuse, niente scelto
    fasc_riparti();     // 1.3.0: spunte e dichiarazioni da capo; il fascicolo resta quello preparato
}

void VoloProva::annota(const std::string& riga) {
    registro_.push_back({static_cast<double>(passi_) / 60.0, mostra(riga)});   // 0.94: coi nomi inventati (regola civili_094)
    // Che cosa si sente: da quel che succede. Non si annota niente senza che sia successo
    const auto ha = [&riga](const char* q) { return riga.find(q) != std::string::npos; };
    if (ha("SCRICCHIOLA")) suono("klunk", 0.25, 0.55);
    else if (ha("COLPO SECCO") || ha("DEFORMATA")) suono("klunk", 0.9, 0.7);
    else if (ha("CEDUTA") || ha("PERSA") || ha("STRAPPAT") || ha("SE NE VA")) suono("esplosione", 0.5, 1.4);
    else if (ha("POMPAGGIO")) suono("esplosione", 0.45, 1.8);
    else if (ha("GRIPPATO") || ha("ESPLOSO")) suono("esplosione_grande", 0.8);
    else if (ha("SCHEGGE") || ha("COLPITI")) suono("colpo_metallo", 0.9);
    else if (ha("IMPATTO") || ha("SCOPPIO")) suono("esplosione", 0.8);
    else if (ha("AUTENTIC") || ha("DAL COMANDO") || ha("POLIGONO: ")) suono("squelch", 0.5);
    else if (ha("LANCIO") && !ha("LANCIO NEGATO")) suono("lancio", 0.3);   // un lancio negato non fa rumore (0.77)
    avviso_ = riga;
    avviso_s_ = 4.0;
    avviso_breve_.clear();
}

void VoloProva::annota(const std::string& riga, std::vector<std::string> breve) {
    annota(riga);
    avviso_breve_ = std::move(breve);
}

void VoloProva::imposta_rotta(std::vector<Punto> rotta, double raggio_m) {
    rotta_ = std::move(rotta);
    for (std::size_t i = 0; i < rotta_.size(); ++i)
        if (rotta_[i].id == 0) rotta_[i].id = static_cast<int>(i) + 1;
    raggio_punto_ = raggio_m;
    prossimo_ = 0;
    ippodromo_.attivo = false;
    suolo_attivo_ = suolo_cabrata_ = false;
    aereo_.sau_traiettoria_via();
    carta_sposta_ = piano_mosso_ = false;
    carta_off_ = {0.0, 0.0};
    asservito_.reset();
    identificazione_ = Identificazione{};
    bersaglio_scelto_ = -1;
    rotta_diritta_ = rotta_abbandona_ = false;
    rotta_rientro_ = 0;
    rotta_rientro_id_ = -1;
    armamento_ = true;
    selezionato_ = -1;
    passati_.assign(rotta_.size(), -1.0);
}

bool VoloProva::mascherata() const {
    // con le baie aperte (o in moto) gli angoli in avanti fino a −35° entro ±20° d'azimut sono coperti (concept 02 §2)
    return (baie_aperte_ || baie_moto_ > 0.0) && std::abs(torretta_.az()) <= 20.0 && torretta_.el() >= -35.0 && torretta_.el() <= 0.0;
}

std::optional<double> VoloProva::scarto_sgancio() const {
    // impatto previsto meno bersaglio, lungo la rotta al suolo: positivo = la bomba cadrebbe oltre il bersaglio
    if (!impatto_ || !punto_ || !torretta_fuori()) return std::nullopt;
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(v[0], v[1]);
    if (vh < 1.0) return std::nullopt;
    return ((*impatto_)[0] - (*punto_)[0]) * v[0] / vh + ((*impatto_)[1] - (*punto_)[1]) * v[1] / vh;
}

void VoloProva::passo_armi(const ComandiBanco& c, double dt) {
    const auto& s = aereo_.stato();
    const auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    const auto giu = aereo_.verso_mondo({0, 0, 1});
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    avviso_s_ = std::max(0.0, avviso_s_ - dt);

    // baie: B apre o chiude (2,5 s, concept 02 §5); lo sgancio con le baie chiuse le apre e le richiude dopo
    // una baia colpita resta aperta: resistenza, firma, e le bombe che escono comunque
    if (sistemi_.baia_bloccata() && !baie_aperte_) {
        baie_aperte_ = true;
        baie_moto_ = BAIE_S;
        chiudi_baie_tra_ = -1.0;
        aereo_.aggiungi_resistenza(0.01);
    }
    if (c.baie && sistemi_.baia_bloccata()) annota("BAIA BLOCCATA");
    else if (c.baie && baie_moto_ <= 0.0) {
        baie_aperte_ = !baie_aperte_;
        baie_moto_ = BAIE_S;
        chiudi_baie_tra_ = -1.0;
    }
    baie_moto_ = std::max(0.0, baie_moto_ - dt);
    // il secondo si conta dallo sgancio: mentre le baie si aprono la bomba non è ancora partita
    if (chiudi_baie_tra_ >= 0.0 && !sgancio_chiesto_ && (chiudi_baie_tra_ -= dt) < 0.0 && baie_aperte_ && baie_moto_ <= 0.0) {
        baie_aperte_ = false;
        baie_moto_ = BAIE_S;
    }

    // laser: si accende e si spegne a comando; il calore sale di 1 s/s acceso e scende di 40/60 s/s spento: a 40 s si
    // spegne da solo e resta bloccato finché non si è raffreddato del tutto (40 s accesi, 60 s per smaltirli)
    if (c.laser) {
        laser_da_auto_ = false;
        if (laser_) {
            laser_ = laser_auto_ = false;   // spento a mano: anche AUTO si disinserisce, o lo riaccenderebbe
        } else if (raffredda_) annota("LASER IN RAFFREDDAMENTO");
        else if (sistemi_.torretta_guasta()) annota("LASER: TORRETTA GUASTA");
        else if (!torretta_fuori()) annota("LASER: TORRETTA RIENTRATA");
        else laser_ = true;
    }
    // il tempo all'impatto: la stima balistica, dieci volte al secondo, per la bomba più vicina a terra
    if (bombe_.empty()) {
        t_impatto_.reset();
    } else if (passi_ % 6 == 0 || !t_impatto_) {
        t_impatto_ = 1e9;
        for (const auto& b : bombe_) {
            double caduta = 0.0;
            if (b.fermo) caduta = std::max(0.0, b.t_scoppio - b.t);   // a terra, aspetta la spoletta
            else if (regole_.balistica_073) Balistica::impatto_balistico(*b.d, {b.x, b.y, b.z}, {b.vx, b.vy, b.vz}, ambito_armi(false, false), &caduta);
            else Balistica::impatto_balistico(*b.d, {b.x, b.y, b.z}, {b.vx, b.vy, b.vz}, terreno_, &caduta);
            t_impatto_ = std::min(*t_impatto_, caduta);
        }
    } else {
        *t_impatto_ = std::max(0.0, *t_impatto_ - dt);
    }
    // AUTO (concept 02 §4.3): si accende a T−12 s e si spegne quando le bombe sono cadute
    if (laser_auto_ && !laser_ && !raffredda_ && !schianto_ && torretta_fuori() && t_impatto_ && *t_impatto_ <= LASER_AUTO_S)
        laser_ = laser_da_auto_ = true;
    if (laser_ && laser_da_auto_ && bombe_.empty()) laser_ = laser_da_auto_ = false;
    if (!torretta_fuori() || sistemi_.torretta_guasta()) laser_ = false;
    if (laser_) {
        calore_s_ += dt;
        if (calore_s_ >= LASER_MAX_S) {
            calore_s_ = LASER_MAX_S;
            laser_ = false;
            raffredda_ = true;
            annota("LASER SPENTO: RAFFREDDAMENTO 60 S");
        }
    } else {
        calore_s_ = std::max(0.0, calore_s_ - dt * LASER_MAX_S / LASER_RAFFREDDA_S);
        if (calore_s_ <= 0.0) raffredda_ = false;
    }
    macchia_.reset();
    if (laser_ && !mascherata() && !nube_mira_ && !foschia_laser_) macchia_ = punto_guardato();

    // sgancio: serve un'arma, la quota minima della KAB e le baie aperte (se chiuse si aprono e lo sgancio aspetta)
    // 0.76: decide la stazione scelta. La KAB-500L come prima; le bombe libere e frenate con la loro serie; le altre arrivano coi nodi 77 e 81
    bool sgancio_kab = c.sgancio && kab_;
    if (c.sgancio && regole_.aggancio_076 && regole_.carico_075 && baie_dati_ && !kab_scelta()) {
        sgancio_kab = false;
        const ArmaScelta a = arma_scelta();
        if (a.cannone) annota("SGANCIO: LA STAZIONE SCELTA È IL CANNONE");
        else if (!a.v) annota("NESSUNA ARMA");
        else if (a.v->d.tipo == TipoArma::bomba || a.v->d.tipo == TipoArma::frenata) sgancio_libero(a);
        else if (regole_.guidate_077 && famiglia(a.v->d) != Famiglia::nessuna) lancio_guidata(a);   // 0.77: TV, laser coi missili, antiradar
        else if (aria_aria_c_e() && dati_aa_.trova(a.v->id) && famiglia_aa(a.v->d) != FamigliaAA::nessuna) lancio_aria(a);   // 0.81: i missili aria-aria
        else annota("SGANCIO: " + a.v->d.nome + " NON ANCORA COLLEGATA");
    }
    if (sgancio_kab) {
        const DatiArma* kb = bomba_laser();   // la KAB-500L di sempre; dalla 0.77 anche la KAB-1500L della stazione
        if (laser_rimaste() <= 0) annota(regole_.carico_075 && std::any_of(vive_.begin(), vive_.end(), [](int n) { return n > 0; }) ? "SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI NON SONO COLLEGATE" : "NESSUNA ARMA");
        else if (!armamento_) annota("SGANCIO NEGATO: ARMAMENTO DISINSERITO");
        else if (regole_.aggancio_076 && aereo_.a_terra()) annota("SGANCIO NEGATO: CARRELLO COMPRESSO");
        else if (sul_terreno < kb->quota_min) annota("SGANCIO NEGATO: QUOTA SOTTO " + numero(kb->quota_min, 0) + " M");
        else if (sul_terreno > kb->quota_max) annota("SGANCIO NEGATO: QUOTA SOPRA " + numero(kb->quota_max, 0) + " M");
        else {
            sgancio_chiesto_ = true;
            sgancio_laser_ = kb;
            if (!baie_aperte_) {
                baie_aperte_ = true;
                baie_moto_ = BAIE_S;
                chiudi_baie_tra_ = 1.0;
            }
        }
    }
    if (sgancio_chiesto_ && baie_aperte() && !schianto_) {
        sgancio_chiesto_ = false;
        const DatiArma* kb = regole_.guidate_077 && sgancio_laser_ ? sgancio_laser_ : kab_;
        const std::string id_kb = kb == kab_ ? "kab500l" : "kab1500l";
        Ordigno b;
        b.d = kb;
        b.id = ++bombe_lanciate_;
        armi_sganciate_.push_back(kb->nome);   // 1.9.0
        b.seme = static_cast<std::uint64_t>(b.id);
        b.massa = kb->massa;
        b.x = s.x + giu[0] * BAIA_M;
        b.y = s.y + giu[1] * BAIA_M;
        b.z = s.z + giu[2] * BAIA_M;
        b.vx = vel[0] + giu[0] * eiettore_m_s(*kb);
        b.vy = vel[1] + giu[1] * eiettore_m_s(*kb);
        b.vz = vel[2] + giu[2] * eiettore_m_s(*kb);
        // dalla 0.76 la bomba parte con la velocità al suolo dell'aereo: fino alla 0.75 quella nell'aria, e col vento le mancava il vento
        if (regole_.aggancio_076) b.vx += aereo_.vento()[0], b.vy += aereo_.vento()[1];
        bombe_.push_back(b);
        if (kb == kab_) --kab_rimaste_;
        // dalla 0.75 parte dalla prima baia che ne ha una, B1 poi B2, e l'aereo si alleggerisce da quel lato
        int da_baia = -1;
        if (regole_.carico_075 && baie_dati_)
            for (std::size_t i = 0; i < 4; ++i)
                if (carico_montato_.baie[i].arma == id_kb && vive_[i] > 0) {
                    --vive_[i];
                    da_baia = static_cast<int>(i);
                    applica_carico();
                    break;
                }
        // 0.77: il codice laser che il cercatore aspetta, quello scelto al carico per la sua baia
        if (regole_.guidate_077) guide_.push_back({b.id, Famiglia::laser_dopo, codice_baia(da_baia)});
        if (chiudi_baie_tra_ >= 0.0) chiudi_baie_tra_ = 1.0;
        const auto sc = scarto_sgancio();
        annota("SGANCIO " + std::string(kb == kab_ ? "KAB-500L" : kb->nome) + " N. " + std::to_string(b.id) + " · QUOTA " + numero(sul_terreno, 0) + " M" +
               (sc ? " · SCARTO " + numero(*sc, 0, true) + " M" : ""));
        segna("SGANCIO");
    }

    // bombe in volo: guidate sulla macchia finché il laser la illumina e il cercatore la vede nel suo cono
    Riferimento rif;
    if (macchia_) rif = {true, (*macchia_)[0], (*macchia_)[1], (*macchia_)[2], 0.0, 0.0, 0.0};
    const Riferimento nessuno;
    if (regole_.guidate_077) passo_guidate(dt);   // 0.77: cercatori, localizzatore, ПР delle guidate
    if (regole_.aria_aria_081) aerei_aa_aggiorna();   // 0.81: gli aerei del mondo per i cercatori e le spolette dei missili aria-aria
    for (auto& b : bombe_) {
        if (regole_.balistica_073) {
            // dalla 0.73 il contatto lo trova la balistica, sul segmento del sotto-passo: il tetto o la parete, il suolo, l'acqua
            // dalla 0.77 ogni arma ha il suo riferimento: la macchia col suo codice, il punto del cercatore TV, il radar o la sua memoria
            Riferimento bers = nessuno;
            const Riferimento r = regole_.guidate_077 ? riferimento_guida(b, bers, dt) : rif;
            Balistica::avanza(b, dt, r, bers, ambito_armi(true, true));
        } else {
            Balistica::avanza(b, dt, rif, nessuno, terreno_);
            // La bomba scoppia su ciò che incontra: un tetto, un muro. La traiettoria non cambia: è il mondo che si accorge che è entrata
            if (b.esito == EsitoOrdigno::in_volo && mondo_ && b.z - terreno_.quota(b.x, b.y) < 250.0 && mondo_->dentro_un_corpo(b.x, b.y, b.z, &danni_mondo_)) {
                b.esito = EsitoOrdigno::esploso_impatto;
                b.ex = b.x, b.ey = b.y, b.ez = b.z;
            }
        }
        if (b.guidato && std::find(guidate_.begin(), guidate_.end(), b.id) == guidate_.end()) guidate_.push_back(b.id);
        // 0.81: un missile aria-aria arrivato in fondo scrive da sé il suo esito (l'aereo, i resti a terra); solo lo scoppio al suolo passa oltre
        if (b.esito != EsitoOrdigno::in_volo && aria_aria_c_e() && fine_missile_aria(b)) continue;
        if (b.esito == EsitoOrdigno::esploso_prossimita && regole_.guidate_077) b.esito = EsitoOrdigno::esploso_impatto;   // la Kh-58: la prossimità scoppia come l'urto
        if (b.esito == EsitoOrdigno::perso && regole_.guidate_077) annota(b.d->nome + " N. " + std::to_string(b.id) + ": BATTERIA FINITA, SI PERDE");
        if (b.esito == EsitoOrdigno::inerte && regole_.aggancio_076 && b.d != kab_) annota("IMPATTO " + b.d->nome + " N. " + std::to_string(b.id) + " INERTE: SPOLETTA NON ARMATA");
        else if (b.esito == EsitoOrdigno::inerte) annota("IMPATTO KAB N. " + std::to_string(b.id) + " INERTE: SPOLETTA NON ARMATA");   // dalla 0.73: ha toccato prima di armarsi
        if (b.esito == EsitoOrdigno::esploso_impatto && regole_.effetti_074) {
            scoppio_ordigno(b);   // dal nodo 74 (volo_effetti.cpp)
        } else if (b.esito == EsitoOrdigno::esploso_impatto) {
            effetti_.esplosione(b.ex, b.ey, b.ez, 18.0, true);
            suono_a("esplosione_grande", b.ex, b.ey, b.ez, 2500.0, 1.0);
            lampo(b.ex, b.ey, b.ez, 2500.0, 20.0, 0.4);
            impatti_.push_back({b.ex, b.ey, b.ez});
            const ScriviImpatto diario(*this, b.d->nome, b.ex, b.ey);   // 1.9.0
            t_ultimo_impatto_ = static_cast<double>(passi_) / 60.0;
            std::string dove;
            if (punto_) dove = " · A " + numero(std::hypot(b.ex - (*punto_)[0], b.ey - (*punto_)[1]), 0) + " M DAL PUNTO";
            const bool guidata = std::find(guidate_.begin(), guidate_.end(), b.id) != guidate_.end();
            annota("IMPATTO KAB N. " + std::to_string(b.id) + (guidata ? " GUIDATA" : " BALISTICA") + dove);
            segna("IMPATTO");
            raccogli_schermi(b.ex, b.ey, 40.0 * std::cbrt(b.d->esplosivo));
            if (difesa_) difesa_->colpo(b.ex, b.ey, b.ez, b.d->testata, b.d->esplosivo, danni_corpi_, schermi_, lato_colpo(b.ex, b.ey));
            if (regole_.nato_082 && difesa_) nato_colpo(b.ex, b.ey, b.ez, b.d->esplosivo);
            allarme_bengala(b.ex, b.ey);
            colpo_strutture(b.ex, b.ey, b.ez, b.d->testata);
            colpo_mondo(b.ex, b.ey, b.ez, b.d->esplosivo);
            if (colonne_)
                for (const auto& e : colonne_->colpo(b.ex, b.ey, b.ez, b.d->testata, b.d->esplosivo, danni_corpi_, schermi_)) {
                    const auto& m = colonne_->mezzi()[static_cast<std::size_t>(e.mezzo)];
                    const auto& col = colonne_->colonne()[static_cast<std::size_t>(m.colonna)];
                    annota(std::string(e.distrutto ? "FUORI USO: " : "DANNEGGIATO: ") + m.nome + (col.fazione == "patto" ? " · FUOCO AMICO" : ""));
                    const Istanza& i = colonne_->istanze()[static_cast<std::size_t>(e.mezzo)];
                    if (e.distrutto) {
                        effetti_.esplosione(i.x, i.y, i.z, 6.0, false);
                        accendi_fuoco(i.x, i.y, i.z, riparazioni_.relitto_s);
                        // Un corazzato che brucia cuoce le sue munizioni: lampi isolati nel fumo (dossier 16 §3.2 e §5.9). Un camion no
                        if (m.dimensione_m >= 6.0 && m.ruolo != "camion" && secondari_.size() < 40)
                            secondari_.push_back({static_cast<double>(passi_) / 60.0 + 4.0 + 20.0 * uniforme_danni(static_cast<std::uint64_t>(e.mezzo), 51u), i.x, i.y, i.z, 3.0, 12.0, 3});
                    } else {
                        accendi_fuoco(i.x, i.y, i.z, 45.0);   // danneggiato: fuma per un po'
                    }
                }
        }
    }
    std::erase_if(bombe_, [](const Ordigno& b) { return b.esito != EsitoOrdigno::in_volo; });
    std::erase_if(guide_, [this](const GuidaOrdigno& g) { return std::none_of(bombe_.begin(), bombe_.end(), [&g](const Ordigno& b) { return b.id == g.id; }); });
    if (regole_.carico_075 && baie_dati_) getto_passo(c, dt, vel, giu);
    if (regole_.aggancio_076 && regole_.carico_075 && baie_dati_) serie_passo({vel[0] + aereo_.vento()[0], vel[1] + aereo_.vento()[1], vel[2]}, giu);
    if (regole_.guidate_077 && regole_.carico_075 && baie_dati_) lancio_passo({vel[0] + aereo_.vento()[0], vel[1] + aereo_.vento()[1], vel[2]}, giu);
    if (aria_aria_c_e()) passo_aria_aria(dt, {vel[0] + aereo_.vento()[0], vel[1] + aereo_.vento()[1], vel[2]}, giu);   // 0.81

    // indice di sgancio: dove cadrebbe ora una KAB lasciata senza guida, con l'eiettore: senza, il cerchio sta 100–130 m oltre la bomba vera
    // (10 volte al secondo, a ogni passo quando si sgancia: in cabrata cambia in fretta)
    if (!avionica_.funziona(Avionica::calcolatore)) {
        impatto_.reset();   // senza calcolatore niente indice di sgancio: la bomba cade lo stesso
    } else if (const DatiArma* di = arma_indice(); di && !schianto_ && (passi_ % 6 == 0 || baie_aperte_ || baie_moto_ > 0.0)) {   // con le baie aperte a ogni passo
        const std::array<double, 3> p0{s.x + giu[0] * BAIA_M, s.y + giu[1] * BAIA_M, s.z + giu[2] * BAIA_M};
        std::array<double, 3> v0{vel[0] + giu[0] * eiettore_m_s(*di), vel[1] + giu[1] * eiettore_m_s(*di), vel[2] + giu[2] * eiettore_m_s(*di)};
        if (regole_.aggancio_076) {
            // 0.76: la bomba scelta, nell'aria del calcolatore: col vento che misurano Doppler e inerziale, sulla velocità al suolo che crede
            const auto w = vento_mis_.vento();
            v0[0] += w[0], v0[1] += w[1];
            impatto_ = Balistica::impatto_balistico(*di, p0, v0, ambito_misurato(), &caduta_s_);
        } else {
            impatto_ = regole_.balistica_073 ? Balistica::impatto_balistico(*kab_, p0, v0, ambito_armi(false, false), &caduta_s_)
                                             : Balistica::impatto_balistico(*kab_, p0, v0, terreno_, &caduta_s_);
        }
    } else if (!arma_indice()) {
        impatto_.reset();
    }
    if (passi_ % 6 == 0 || !consenso_.valido) calcola_consenso();
    if (regole_.aggancio_076) {
        // ПР: il consenso della KAB, o quello della bomba libera; ОТВ: sotto la quota di sicurezza dalle schegge della propria bomba
        if (passi_ % 6 == 0 || std::abs(lungo_libera_) < 300.0) calcola_consenso_libera();   // vicino al momento a ogni passo: a 250 m/s sono 4 m
        const bool prima = pr_;
        const bool guidata = regole_.guidate_077 && !kab_scelta() && famiglia_scelta() != Famiglia::nessuna;
        pr_ = armamento_ && !aereo_.a_terra() && (kab_scelta() ? situazione_attacco().sgancio == SituazioneAttacco::Sgancio::pronto : guidata ? pr_guidata_ : consenso_libera_);
        if (pr_ && !prima) voce_.chiedi(Frase::lancio_consentito, static_cast<double>(passi_) / 60.0);
        otv_ = false;
        const DatiArma* di = arma_indice();
        double tnt = 0.0;
        for (const auto& b : bombe_)
            if (b.d->tipo == TipoArma::bomba) tnt = std::max(tnt, b.d->esplosivo);
        if (di && di->tipo == TipoArma::bomba && impatto_) {
            // prima dello sgancio: si cadrebbe sotto la quota di sicurezza sul punto d'impatto
            const double h = s.z - (*impatto_)[2];
            otv_ = h < quota_sicurezza_m(di->esplosivo) && std::hypot((*impatto_)[0] - s.x, (*impatto_)[1] - s.y) < 4000.0;
        }
        for (const auto& b : bombe_)
            if (b.d->tipo == TipoArma::bomba && !otv_) {
                // dopo: la bomba cade e l'aereo è basso e vicino al punto
                const double h = s.z - terreno_.quota(b.x, b.y);
                otv_ = h < quota_sicurezza_m(tnt) && std::hypot(b.x - s.x, b.y - s.y) < quota_sicurezza_m(tnt) * 1.5;
            }
        // 0.79: quando si punta il cannone, ПР e ОТВ sono i suoi (calcola_mira_cannone)
        if (cannone_attivo() && mira_.attiva) pr_ = mira_.pr, otv_ = mira_.otv;
        // 0.81: col missile aria-aria scelto, ПР e ОТВ sono i suoi (passo_aria_aria)
        else if (famiglia_aa_scelta() != FamigliaAA::nessuna) {
            pr_ = pr_aa_, otv_ = otv_aa_;
            if (pr_ && !prima) voce_.chiedi(Frase::lancio_consentito, static_cast<double>(passi_) / 60.0);
        }
    }
}

// Un tetto o una parete sul segmento del sotto-passo (0.73): le scatole del mondo, come per dentro_un_corpo. Gli strati sono STIMA [B] per una casa
// dell'epoca: tetto di 0,2 m fra tegole, travi e solaio, con S di Young 1,5; parete di 0,3 m di mattoni o calcestruzzo, S 1,2 (dossier 16 §2.9: S 0,9
// per il calcestruzzo spesso, più alta per i materiali deboli). Sopra i 250 m dal suolo non c'è niente da toccare
bool VoloProva::OstacoliMondo::primo(const std::array<double, 3>& a, const std::array<double, 3>& b, Urto& u) const {
    if (!v_.mondo_ || std::min(a[2], b[2]) - v_.terreno_.quota(b[0], b[1]) > 250.0) return false;
    Popolamento::UrtoCorpo c;
    if (!v_.mondo_->urto_corpo(a, b, &v_.danni_mondo_, c)) return false;
    u.f = c.f;
    u.x = a[0] + (b[0] - a[0]) * c.f, u.y = a[1] + (b[1] - a[1]) * c.f, u.z = a[2] + (b[2] - a[2]) * c.f;
    u.superficie = c.tetto ? Superficie::tetto : Superficie::parete;
    u.spessore = c.tetto ? 0.2 : 0.3;
    u.s_young = c.tetto ? 1.5 : 1.2;
    u.pavimento = c.base;
    return true;
}

void VoloProva::esiti_difesa() {
    if (!difesa_) return;
    for (const auto& e : difesa_->eventi()) {
        switch (e.tipo) {
            case TipoEvento::lancio:
                for (int i = 0; i < 4; ++i) effetti_.scia(e.x + i * 1.5, e.y, e.z + 1.0);
                suono_a("esplosione_grande", e.x, e.y, e.z, 2000.0, 1.0);
                lampo(e.x, e.y, e.z, 1500.0, 14.0, 1.0);
                if (e.altro != 0) {   // 0.102: non su di noi
                    annota("LANCIO MIM-23B DA " + difesa_->elementi()[static_cast<std::size_t>(e.elemento)].nome + " SU UN ALTRO AEREO");
                    break;
                }
                annota("LANCIO MIM-23B DA " + difesa_->elementi()[static_cast<std::size_t>(e.elemento)].nome);
                if (const std::string chi = difesa_->elementi()[static_cast<std::size_t>(e.elemento)].posto.empty() ? "missione" : difesa_->elementi()[static_cast<std::size_t>(e.elemento)].posto;
                    std::find(hanno_sparato_.begin(), hanno_sparato_.end(), chi) == hanno_sparato_.end())
                    hanno_sparato_.push_back(chi);
                break;
            case TipoEvento::scoppio:
                effetti_.esplosione(e.x, e.y, e.z, 7.0, false);
                suono_a("esplosione", e.x, e.y, e.z, 2000.0, 1.0);
                lampo(e.x, e.y, e.z, 1500.0, 12.0, 0.25);
                if (e.distanza < 1000.0) annota("SCOPPIO MIM-23B A " + numero(e.distanza, 0) + " M");
                if (FuocoNato* f = ultimo_hawk_su_di_noi(); f && e.distanza < 1e8) f->esito = "scoppio a " + numero(e.distanza, 0) + " m";   // 0.82: per il debriefing
                break;
            case TipoEvento::abbattuto:
                if (regole_.danni >= 1) {
                    annota("TI AVREBBERO ABBATTUTO");
                    break;
                }
                abbattuto_ = schianto_ = true;   // lo scoppio c'è già; l'aereo che cade si vedrà dalla vista esterna
                ekran_ = "ABBATTUTO";
                annota("ABBATTUTO DA UN MIM-23B");
                segna("ABBATTUTO");
                if (FuocoNato* f = ultimo_hawk_su_di_noi()) f->esito = "abbattuto";
                break;
            case TipoEvento::danneggiato:
                if (regole_.danni >= 2) break;
                ++danni_;
                if (FuocoNato* f = ultimo_hawk_su_di_noi()) f->esito += ", schegge sui sistemi", ++f->a_segno;
                {
                    const int prima = sistemi_.colpi();
                    if (difesa_ && e.elemento >= 0 && static_cast<std::size_t>(e.elemento) < difesa_->colpi_prizrak().size())
                        colpi_prizrak(difesa_->colpi_prizrak()[static_cast<std::size_t>(e.elemento)]);   // dal nodo 74: i colpi per componente
                    else
                        sistemi_.scoppio(e.distanza, aereo_);
                    if (regole_.guasti_avionica) avionica_.colpi(sistemi_.colpi() - prima);
                    if (regole_.guasti_avionica) radio_colpi(sistemi_.colpi() - prima);
                    if (regole_.guasti_avionica && radar_c_e()) radar_colpi(sistemi_.colpi() - prima);   // 0.80: il radar nel muso, con la sua estrazione
                    if (regole_.guasti_avionica) configurazione_colpi(sistemi_.colpi() - prima);
                    struttura_colpi(sistemi_.colpi() - prima);
                }
                break;
            case TipoEvento::distrutto_elemento: {
                const auto& el = difesa_->elementi()[static_cast<std::size_t>(e.elemento)];
                if (el.ruolo == "generatore" || el.ruolo == "lanciatore" || el.ruolo == "camion")
                    effetti_.esplosione(e.x, e.y, e.z, 9.0, true);   // gasolio e motori dei missili
                relitti_.push_back({e.x, e.y, e.z});
                accendi_fuoco(e.x, e.y, e.z, riparazioni_.relitto_s);
                annota("FUORI USO: " + el.nome + " (" + numero(e.distanza, 0) + " M)");
                break;
            }
            case TipoEvento::danneggiato_elemento:
                annota("DANNEGGIATO: " + difesa_->elementi()[static_cast<std::size_t>(e.elemento)].nome);
                break;
            case TipoEvento::colpito_altro: {
                // 0.82 (B10): il MIM-23B guidato sull'eco sbagliata è scoppiato vicino a un altro aereo. Un'arma colpisce ciò che incontra; regole,
                // conseguenze e identificazione degli errori sui civili arrivano dopo (catalogo, E5 e F18): qui il fatto fisico e la riga
                const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
                std::string chi = "un altro aereo";
                const bool vicino = e.distanza <= 8.0;   // STIMA: dentro metà del raggio della spoletta cade, se no è danneggiato
                if (e.elemento >= 1000 && calendario_) {
                    for (const auto& vc : calendario_->voli())
                        if (1000 + vc.coda == e.elemento && vc.attivo(t_s)) {
                            chi = vc.nominativo;
                            if (vicino) calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
                            else calendario_->danneggiato(vc.nominativo, t_s, true);
                            calendario_toccato_ = true;
                            break;
                        }
                } else {
                    bool caduto = false;
                    nato_aereo_colpito(e.elemento, vicino, chi, caduto);
                }
                annota("MIM-23B SULL'ECO SBAGLIATA: " + std::string(vicino ? "ABBATTUTO " : "DANNEGGIATO ") + chi);
                // 0.95 (regola errore_095, porta 1): il missile era partito contro di noi. C'è nesso; solo il nostro comando lo sa
                registra_civile(e.elemento, ChiSpara::difesa_nato, 1, vicino, "MIM-23B", "Batteria I-HAWK", true, "l'illuminatore teneva la nostra traccia e ha preso l'eco più grossa vicino a lei");
                fatti_cielo_.push_back({FattoCielo::Tipo::incontro, static_cast<double>(passi_) / 60.0, "Batteria I-HAWK", "l'illuminatore ha preso l'eco di " + chi + " al posto della traccia: il missile è scoppiato a " + numero(e.distanza, 0) + " m da lui", 1});
                break;
            }
            case TipoEvento::colpito_ingaggiato: {
                // 0.102 (regola rete_102): la batteria ha ingaggiato un aereo che non era identificato come amico (WEAPONS FREE nella sua zona,
                // di solito senza il collegamento col centro). Non c'entriamo: nessun nesso
                const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
                std::string chi = "un altro aereo";
                const bool vicino = e.distanza <= 8.0;   // come per l'eco sbagliata: dentro metà del raggio della spoletta cade, se no è danneggiato
                if (e.elemento >= 1000 && calendario_) {
                    for (const auto& vc : calendario_->voli())
                        if (1000 + vc.coda == e.elemento && vc.attivo(t_s)) {
                            chi = vc.nominativo;
                            if (vicino) calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
                            else calendario_->danneggiato(vc.nominativo, t_s, true);
                            calendario_toccato_ = true;
                            break;
                        }
                } else {
                    bool caduto = false;
                    nato_aereo_colpito(e.elemento, vicino, chi, caduto);
                    for (MutoProva& q : muti_prova_)   // l'aereo d'una prova: colpito, esce dal cielo
                        if (q.id == e.elemento) q.colpito = true, chi = q.nome;
                }
                annota("MIM-23B SU UN ALTRO AEREO: " + std::string(vicino ? "ABBATTUTO " : "DANNEGGIATO ") + mostra(chi));
                registra_civile(e.elemento, ChiSpara::difesa_nato, 2, vicino, "MIM-23B", "Batteria I-HAWK", false, "per la batteria non era identificato come amico: non rispondeva al suo IFF e l'identità del centro non le era arrivata");
                fatti_cielo_.push_back({FattoCielo::Tipo::incontro, static_cast<double>(passi_) / 60.0, "Batteria I-HAWK", "ha ingaggiato " + mostra(chi) + ", che per lei non era identificato come amico: il missile è scoppiato a " + numero(e.distanza, 0) + " m da lui", 1});
                nato_fatti_.push_back({tempo(), "una batteria I-HAWK ha colpito " + mostra(chi) + ": per lei non era identificato come amico"});
                break;
            }
        }
    }
    difesa_->consuma_eventi();
    // 0.102 (regola rete_102): ciò che succede sul collegamento fra il centro e le batterie è un fatto della NATO: il pilota lo legge nel debriefing
    for (const FattoRete& f : difesa_->fatti_rete()) {
        const std::string posto = difesa_->nome_batteria(f.batteria);
        const std::string chi = posto == "batteria della missione" ? std::string("la batteria I-HAWK della missione") : "la batteria I-HAWK di " + posto;
        switch (f.tipo) {
            case FattoRete::Tipo::perso: nato_fatti_.push_back({f.t, chi + " perde il collegamento col centro (" + f.perche + "): va in autonomo, vede solo il proprio IFF e decide da sé"}); break;
            case FattoRete::Tipo::ritrovato: nato_fatti_.push_back({f.t, chi + " ritrova il collegamento col centro"}); break;
            case FattoRete::Tipo::lancio_su_altro: nato_fatti_.push_back({f.t, chi + " lancia un MIM-23B contro un altro aereo: " + f.perche}); break;
            case FattoRete::Tipo::cessato: nato_fatti_.push_back({f.t, chi + " molla la traccia d'un altro aereo: " + f.perche}); break;
        }
    }
    difesa_->fatti_rete().clear();
    // scie dei missili in volo finché il motore brucia, fiamma all'ugello
    for (const auto& m : difesa_->missili()) {
        double combustione = 0.0;
        for (const auto& f : m.o.d->fasi) combustione += f.durata;
        if (m.o.t < combustione) {
            effetti_.fiamma(m.o.x, m.o.y, m.o.z);
            if (passi_ % 2 == 0) effetti_.scia(m.o.x, m.o.y, m.o.z);
        }
    }
}

std::optional<std::array<double, 3>> VoloProva::punto_a_terra(const std::array<double, 3>& da,
                                                             const std::array<double, 3>& dir) const {
    auto sotto = [&](double t) {
        const double x = da[0] + dir[0] * t, y = da[1] + dir[1] * t, z = da[2] + dir[2] * t;
        return z <= terreno_.quota(x, y);
    };
    double t0 = 0.0;
    for (double t = 25.0; t <= 40000.0; t += 25.0) {
        if (sotto(t)) {
            double a = t0, b = t;
            for (int i = 0; i < 20; ++i) (sotto((a + b) / 2) ? b : a) = (a + b) / 2;
            return std::array<double, 3>{da[0] + dir[0] * b, da[1] + dir[1] * b, da[2] + dir[2] * b};
        }
        t0 = t;
    }
    return std::nullopt;
}

void VoloProva::comando_aggancio() {
    if (!torretta_fuori()) return;
    guarda_avanti_ = false;
    stabilizzata_ = false;
    const double ora = tempo();
    const bool doppio = ora - t_ultimo_agg_ < 0.5;
    t_ultimo_agg_ = ora;
    if (punto_ && !asservito_) {
        if (doppio) {
            // due tocchi: sganciata resta dove guarda adesso
            punto_.reset();
            oggetto_.reset();
            identificazione_ = Identificazione{};
            torretta_.punta(torretta_.az(), torretta_.el());
            annota("TORRETTA LIBERA");
        } else if (insegue_ == Insegue::punto) {
            insegue_ = Insegue::area;
            oggetto_.reset();
            identificazione_ = Identificazione{};
            annota("INSEGUIMENTO AREA");
        } else {
            prova_punto();
        }
        return;
    }
    // asservita o libera, ci si aggancia a dove guarda davvero: l'errore della lista resta da correggere col brandeggio, prima o dopo
    asservito_.reset();
    const auto& s = aereo_.stato();
    punto_ = punto_a_terra({s.x, s.y, s.z - 2.0}, aereo_.verso_mondo(verso_torretta(torretta_.az(), torretta_.el())));
    insegue_ = Insegue::area;
    oggetto_.reset();
    memoria_s_ = 0.0;
    banco_fermo_ = false;
    annota(punto_ ? "INSEGUIMENTO AREA" : "AGGANCIO: LA LINEA DI MIRA NON TOCCA TERRA");
}

void VoloProva::stabilizza_torretta(bool comando, double dt) {
    const auto& s = aereo_.stato();
    // Comandata, si sgancia e va dove la si manda. Lasciato il comando resta ferma lì rispetto all'aereo: sul terreno si stabilizza solo se la si aggancia (comando_aggancio)
    if (comando) {
        punto_.reset();
        asservito_.reset();
        identificazione_ = Identificazione{};
    }
    if (!comando && (punto_ || asservito_)) {
        // la linea di mira resta sul punto: angoli negli assi dell'aereo verso il punto
        const auto& p = punto_ ? *punto_ : *asservito_;
        const double dx = p[0] - s.x, dy = p[1] - s.y, dz = p[2] - (s.z - 2.0);
        const double n = std::sqrt(dx * dx + dy * dy + dz * dz);
        const auto b = aereo_.verso_corpo({dx / n, dy / n, dz / n});
        // l'inversa di verso_torretta: azimut di lato, elevazione nel piano di simmetria (continua da avanti a dietro)
        const double az = std::asin(std::clamp(b[1], -1.0, 1.0)) / G;
        double el = -std::atan2(b[2], b[0]) / G;
        // Il punto fuori dal brandeggio: la torretta si ferma al limite e aspetta che rientri. L'elevazione resta dov'è, perché con il punto di lato è il rapporto fra due
        // componenti quasi nulle: seguirla farebbe percorrere alla linea di mira tutta la sua corsa, senza inquadrare niente
        const LimitiTorretta& l = torretta_.limiti();
        if (az < l.az_min || az > l.az_max || el < l.el_min || el > l.el_max) el = torretta_.el_obiettivo();
        if (comandava_ || !stabilizzata_) torretta_.punta(az, el);   // appena agganciato: senza anticipo
        else torretta_.stabilizza(az, el, dt);
    }
    stabilizzata_ = !comando && (punto_ || asservito_);
    comandava_ = comando;
}

void VoloProva::passo(const ComandiBanco& ingresso, double dt) {
    precedente_ = torretta_;
    posa_prec_ = posa_;
    ++passi_;
    // clic e tasti degli MFD: un tasto può diventare un comando (laser, baie, campo)
    ComandiBanco c = ingresso;
    // 0.79 (B3): il grilletto unico di joystick e gamepad arriva qui solo quando il volo è la scena stessa (il volo di prova, senza nastro):
    // in missione lo ha già risolto ScenaMissione, prima del nastro, e qui il segno è spento
    if (c.grilletto_arma || grilletto_arma_tenuto_) RegistroComandi::risolvi_grilletto_arma(c, vpu_, grilletto_arma_tenuto_);
    detriti_passo(dt);   // quel che si è staccato fa la sua strada, comunque vada all'aereo
    comandi_interfaccia(c);
    eiezione_passo(c, dt);
    if ((regole_.fisiologia == 0 && corpo_.svenuto()) || eiezione_.partita()) {
        // non c'è nessuno ai comandi: la manetta resta dov'è, le mani no
        ComandiBanco nessuno;
        nessuno.volo.riparti = c.volo.riparti;
        c = nessuno;
    }
    if (c.volo.riparti) {
        riparti();
        return;
    }
    if (c.punta) punta_torretta_su((*c.punta)[0], (*c.punta)[1], (*c.punta)[2]);
    ultimo_brandeggio_ = {};
    if (nastro_acceso_) {
        nastro_s_ = std::min(nastro_s_ + dt, NASTRO_MAX_S);
        if (nastro_s_ >= NASTRO_MAX_S) nastro_acceso_ = false;   // nastro finito
    }
    if (schianto_) {
        // a terra o abbattuto: le bombe già sganciate finiscono la caduta, il fumo continua
        laser_ = false;
        passo_armi({}, dt);
        esiti_difesa();
        effetti_.passo(dt);
        if (calendario_ && calendario_toccato_ && passi_ % 60 == 0) caduti_passo();
        return;
    }

    corpo_passo(dt);
    // cloche e pedaliera: gli assi analogici più i tasti, che salgono a 3/s e tornano al centro a 5/s
    auto rampa = [dt](double& k, int dir) {
        if (dir != 0) k = std::clamp(k + dir * 3.0 * dt, -1.0, 1.0);
        else k = k > 0 ? std::max(0.0, k - 5.0 * dt) : std::min(0.0, k + 5.0 * dt);
    };
    rampa(cloche_kx_, c.volo.dir_x);
    rampa(cloche_ky_, c.volo.dir_y);
    rampa(pedale_k_, c.volo.pedale);
    volo_.cloche_x = std::clamp(c.volo.cloche_x + cloche_kx_, -1.0, 1.0);
    volo_.cloche_y = std::clamp(c.volo.cloche_y + cloche_ky_, -1.0, 1.0);
    volo_.pedaliera = std::clamp(c.volo.pedaliera + pedale_k_, -1.0, 1.0);
    // l'ipossia rallenta le mani: fino a un secondo e mezzo. Senza, passa dritto
    if (regole_.fisiologia == 0 && corpo_.ipossia() > 0.0) {
        const double f = 1.0 - std::exp(-dt / (0.05 + 1.5 * corpo_.ipossia()));
        cloche_lx_ += (volo_.cloche_x - cloche_lx_) * f, cloche_ly_ += (volo_.cloche_y - cloche_ly_) * f, pedale_l_ += (volo_.pedaliera - pedale_l_) * f;
        volo_.cloche_x = cloche_lx_, volo_.cloche_y = cloche_ly_, volo_.pedaliera = pedale_l_;
    } else {
        cloche_lx_ = volo_.cloche_x, cloche_ly_ = volo_.cloche_y, pedale_l_ = volo_.pedaliera;
    }
    if (c.volo.manetta_analogica) volo_.manetta = std::clamp(c.volo.manetta, 0.0, 1.0);
    else volo_.manetta = std::clamp(volo_.manetta + c.volo.manetta_dir * 0.5 * dt, 0.0, 1.0);
    if (c.volo.postbruciatore) volo_.postbruciatore = !volo_.postbruciatore;
    if (c.circuito) comando_circuito();
    passo_tempo(dt);
    passo_radar_meteo(dt);
    passo_danni(dt);
    aggiorna_rotta_sau();
    aggiorna_suolo(c, dt);
    if (aereo_.turbolenza().attiva()) aereo_.altezza_suolo(aereo_.stato().z - terreno_.quota(aereo_.stato().x, aereo_.stato().y));
    if (c.sau_fuori) aereo_.sau(ModoSau::spento);
    if (c.volo.orizzonte) aereo_.sau(aereo_.modo_sau() == ModoSau::orizzonte ? ModoSau::spento : ModoSau::orizzonte);
    if (c.volo.quota) aereo_.sau(aereo_.modo_sau() == ModoSau::quota ? ModoSau::spento : ModoSau::quota);
    avionica_.passo(aereo_, dt);
    effetti_avionica();
    passo_configurazione(c, dt);
    struttura_passo(dt);
    suoni_passo();
    if (c.autentica) auth_lampo(static_cast<double>(passi_) / 60.0);
    guida_passo(c);
    paracadute_passo(c, dt);
    scarico_passo(c, dt);
    ruote_passo(c, dt);
    if (avionica_.comandi_vivi()) {
        aereo_.passo(volo_, dt);
    } else {
        // finita anche la batteria le superfici stanno ferme: restano la manetta e i motori
        ComandiVolo fermi = volo_;
        fermi.cloche_x = fermi.cloche_y = fermi.pedaliera = 0.0;
        aereo_.passo(fermi, dt);
    }
    const auto& s = aereo_.stato();
    const Ostacolo* contro = luoghi_->urta(s.x, s.y, s.z);
    if (contro && std::find(abbattuti_.begin(), abbattuti_.end(), contro) != abbattuti_.end()) contro = nullptr;
    ruote_dopo();
    if (!regole_.schianto) {
        if (s.z < terreno_.quota(s.x, s.y) + 1.0) aereo_.appoggia(terreno_.quota(s.x, s.y) + 1.0);
    } else if (s.z < terreno_.quota(s.x, s.y) + (regole_.ruote ? 0.2 : 1.0) || contro || ala_a_terra_) {
        schianto_ = true;
        effetti_.esplosione(s.x, s.y, terreno_.quota(s.x, s.y), 20.0, true);
        // 0.88.2 (regola correzione_0882): il registro dice contro che cosa. Il suolo vince quando ci sono tutti e due (sotto il suolo, o
        // l'ala che tocca); un ostacolo col nome del suo modello e l'altezza sul suolo al centro. Fino alla 0.88.1 il registro taceva
        if (regole_.correzione_0882) {
            if (contro && !ala_a_terra_ && s.z >= terreno_.quota(s.x, s.y) + (regole_.ruote ? 0.2 : 1.0)) {
                urto_ = FineUrto::ostacolo;
                urto_nome_ = luoghi_->nome_ostacolo(*contro);
                std::string riga = "URTO CONTRO UN OSTACOLO";
                if (!urto_nome_.empty()) {
                    char b[48];
                    std::snprintf(b, sizeof b, ", ALTO %.0f M", contro->cima - terreno_.quota(contro->x, contro->y));
                    riga += ": " + urto_nome_ + b;
                }
                annota(riga);
            } else {
                urto_ = FineUrto::suolo;
                annota("URTO COL SUOLO");
            }
        }
    }

    if (colonne_) colonne_->aggiorna(static_cast<double>(passi_) / 60.0);
    if (c.canale) cambia_canale();
    if (c.sportello) sportello_modo_ = (sportello_modo_ + 1) % 3;
    // senza corrente lo sportello resta dov'è
    if (regole_.aggancio_076) passo_puntamento(c, dt);
    // dalla 0.76 l'AUTO si apre al primo scatto del grilletto e si richiude 2 s dopo (decisione 5 del progetto 08); prima restava chiuso
    const bool sportello_aperto = sportello_modo_ == 2 || (regole_.aggancio_076 && sportello_modo_ == 1 && sportello_auto_s_ > 0.0);
    if (cannone_attivo()) {
        // 0.79: lo sportello coi suoi guasti, il ghiaccio e la resistenza; poi il cannone, che spara solo a sportello aperto
        passo_sportello(sportello_aperto, dt);
        passo_cannone(c, dt);
    } else if (avionica_.bus()) {
        sportello_ = std::clamp(sportello_ + (sportello_aperto ? dt : -dt) / SPORTELLO_S, 0.0, 1.0);
    }
    passo_sonda(c, dt);   // 0.90: la sonda del rifornimento in volo (regola rifornimento_090; a regola spenta non fa niente)
    passo_notte(dt);
    // quel che brucia fa fumo per un pezzo: si vede da lontano, ma non nasconde niente alla torretta
    if (passi_ % 120 == 0 && !fuochi_.empty()) {
        const double ora = static_cast<double>(passi_) / 60.0;
        std::erase_if(fuochi_, [&](const Fuoco& f) { return f.fine_s < ora; });
        for (const Fuoco& f : fuochi_)
            if (std::hypot(f.x - s.x, f.y - s.y) < riparazioni_.raggio_fumo_m) effetti_.colonna(f.x, f.y, f.z);
    }
    // torretta: fuori o dentro (4 s, concept 02 §2), campo, asservimento, brandeggio e stabilizzazione sul terreno
    if (c.torretta && torretta_moto_ <= 0.0) {
        torretta_fuori_ = !torretta_fuori_;
        torretta_moto_ = 4.0;
        if (torretta_fuori_) metti_avanti();
    }
    torretta_moto_ = std::max(0.0, torretta_moto_ - dt);
    if (c.campo_stretto) torretta_.campo_stretto();
    if (c.campo_largo) torretta_.campo_largo();
    if (c.campo_ciclo) torretta_.campo_ciclo();
    if (c.asservire) metti_avanti();
    if (regole_.aggancio_076) {
        // la voce sotto il cursore dell'HUD: la FOTO va sull'MFD destro, senza togliere la TV se la torretta è agganciata (08 §5.1)
        const int prima = voce_cursore_;
        voce_cursore_ = cursore_attivo() ? voce_sotto_cursore(voci_hud(), cursore_) : -1;
        if (voce_cursore_ >= 0 && voce_cursore_ != prima && modo_hud() != ModoHud::prg && modo_hud() != ModoHud::att_voz) {   // in ПРГ la voce è un radar, in ATT-VOZ una traccia d'aria: non una voce della lista
            bersaglio_scelto_ = voce_cursore_;
            if (!(pagina_[1] == TV && punto_)) pagina_[1] = FOTO;
        }
    }
    if (c.aggancio) {
        // 0.78: in ATT-VOZ il tasto è dei sensori d'aria (IRST, casco), mai della torretta: non si passa da aria a terra (08 §3.5)
        if (regole_.sensori_078 && sensori_dati_ && regole_.aggancio_076 && modo_hud() == ModoHud::att_voz) comando_aggancio_aria();
        else if (regole_.aggancio_076 && cursore_attivo()) comando_aggancio_hud();
        else comando_aggancio();
    }
    if (c.bersaglio != 0) scorri_lista(c.bersaglio);
    if (c.bersaglio_vai) asservi_a_scelto();
    if (c.segna_punto) segna_punto();
    if (passi_ % 30 == 0) aggiorna_identificazione();
    const ComandoBrandeggio cq = c.brandeggio_finale ? *c.brandeggio_finale : Brandeggio::quantizza(brandeggio_.aggiorna(c.brandeggio, dt));
    ultimo_brandeggio_ = cq;
    // 0.76: in ATT-ZEM nel cockpit frontale i tasti, il cappello e la levetta muovono il cursore dell'HUD, il mouse la torretta. Dal nastro lo dice il bit 55
    al_cursore_ = regole_.aggancio_076 && (c.brandeggio_finale ? c.cursore_hud : (cursore_attivo() || casco_attivo()) && da_tasti_brandeggio(c.brandeggio));
    // 0.78: in ШЛЕМ il brandeggio dei tasti muove l'anello del casco dentro la vista fissa, a 20°/s e nei limiti veri. Dal nastro è lo stesso bit 55:
    // a chi va lo dice il modo, che il nastro rifà
    al_casco_ = al_cursore_ && casco_attivo();
    if (al_casco_) {
        const auto q = centro_vista_casco();
        anello_.muovi(cq, dt, q[0], q[1], dati_irst_);
    } else if (al_cursore_) cursore_.muovi(cq, dt, regole_.correzioni_0771 ? CursoreHud::EL_MIN_VETRO : CursoreHud::EL_MIN);   // 0.77.1: non scende sotto il vetro
    const ComandoBrandeggio cb = al_cursore_ ? ComandoBrandeggio{} : cq;
    const bool comando = cb.vel_x != 0.0 || cb.vel_y != 0.0 || cb.passo_x != 0.0 || cb.passo_y != 0.0;
    if (comando) guarda_avanti_ = false;
    // inseguendo, il comando non sposta la torretta: corregge il punto inseguito, a un quarto della velocità (concept 02 §4.5)
    const bool correzione = comando && punto_ && !guarda_avanti_;
    if (guarda_avanti_) torretta_.punta(0.0, torretta_.limiti().el_riposo);
    else stabilizza_torretta(comando && !correzione, dt);
    if (correzione) {
        ComandoBrandeggio piano = cb;
        piano.vel_x *= 0.25, piano.vel_y *= 0.25, piano.passo_x *= 0.25, piano.passo_y *= 0.25;
        torretta_.aggiorna(piano, dt);
        corregge_punto();
    } else {
        torretta_.aggiorna(cb, dt);
    }
    aggiorna_inseguimento(dt);
    posa_ = {s.x, s.y, s.z, aereo_.prua(), aereo_.beccheggio(), aereo_.rollio()};
    if (passi_ % 60 == 0 && scia_.size() < 7200) scia_.push_back({s.x, s.y});
    // il punto di rotta si passa entrando nel suo raggio
    if (prossimo_ < static_cast<int>(rotta_.size()) &&
        std::hypot(rotta_[static_cast<std::size_t>(prossimo_)].x - s.x - avionica_.errore_nav_x(), rotta_[static_cast<std::size_t>(prossimo_)].y - s.y - avionica_.errore_nav_y()) < raggio_punto_) {
        passati_[static_cast<std::size_t>(prossimo_)] = tempo();
        segna("PR " + rotta_[static_cast<std::size_t>(prossimo_)].nome);
        ++prossimo_;
    }

    // la difesa aerea guarda il Prizrak: posizione, velocità, assi del corpo e configurazione (torretta fuori)
    if (difesa_) difesa_->relyef(suolo_attivo_);
    if (difesa_) difesa_->radioaltimetro(avionica_.funziona(Avionica::radioaltimetro));
    if (difesa_) difesa_->doppler(avionica_.funziona(Avionica::doppler));
    if (difesa_) difesa_->rsbn(avionica_.funziona(Avionica::rsbn) && fonte_fix_ == FIX_RSBN);
    // 0.83: le contromisure prima che il cielo di questo passo si componga: le nubi di chaff sono echi come gli altri
    dati_aa_.v_guida_min_mach = cm_attive() ? cm_dati_valori_.v_guida_min_mach : 0.0;   // D56: anche nella zona di lancio promessa
    if (cm_attive()) passo_contromisure(c, dt);
    const bool nel_cielo = cielo_passo();
    if (regole_.fronte_101) disturbo_passo_101();   // 0.101: i Mi-8PPA che emettono, sui radar di scoperta. A regola spenta niente
    awacs_passo(static_cast<double>(passi_) / 60.0, dt, nel_cielo);
    // 0.78: i sensori passivi aria-aria guardano il cielo di questo passo; l'interrogazione IFF in corso è un'emissione per chi ascolta
    cielo_c_e_ = nel_cielo;
    if (regole_.errore_095) civili_cielo_aggiorna();   // 0.95: i voli civili in aria, per le porte
    if (regole_.sensori_078 && sensori_dati_) passo_sensori(c, dt);
    if (difesa_) difesa_->iff(regole_.sensori_078 && iff_emette());
    // 0.80: il radar di bordo in emissione, col lobo dove guarda: chi ascolta lo sente come il Relyef, e di più
    if (difesa_) {
        if (radar_bordo_emette()) {
            const PosaIrst pr = posa_irst();
            EmissioneBordo e;
            e.f_ghz = dati_rb_.eq.f_ghz, e.potenza_w = dati_rb_.eq.potenza_picco_kw * 1000.0 * (radar_bordo_ridotto() ? dati_rb_.potenza_ridotta : 1.0), e.perdite_db = dati_rb_.perdite_db;
            e.aggancio = radar_bordo_.stato() == StatoRadar::rnp;
            e.guadagno_dbi = [this, pr](double x, double y, double z) { return radar_bordo_.guadagno_verso(pr, x, y, z); };
            difesa_->radar_bordo(std::move(e));
        } else {
            difesa_->radar_bordo(std::nullopt);
        }
    }
    if (iff_pericolo()) pericolo_s_ += dt;
    if (difesa_) difesa_->armi_ferme(armi_ferme_);
    // 0.102 (regola rete_102): l'identità dalla rete NATO alla batteria. La zona d'ingaggio per chi non è il Prizrak sta a ovest del confine interno
    // (di là «non è un problema», come sempre); un aereo è un volo del calendario o un caccia della reazione
    if (difesa_) {
        difesa_->rete_102(regole_.rete_102);
        if (regole_.rete_102 && !difesa_->rete_con_aerei()) {
            difesa_->rete_aerei([this](int id) { return id >= 1000 || (reazione_ && reazione_->trova(id) != nullptr) || (id >= ID_MUTI_PROVA && id < ID_MUTI_PROVA + static_cast<int>(muti_prova_.size())); });
            difesa_->rete_zona([this](double x, double y) { return !calendario_ || !calendario_->a_est(x, y); });
        }
    }
    if (difesa_) difesa_->balistica(regole_.balistica_073 ? std::optional<Ambito>(ambito_armi(true, false)) : std::nullopt);
    if (difesa_) difesa_->correzioni_0731(regole_.correzioni_0731);
    if (difesa_) difesa_->d93_01041(regole_.d93_01041);   // 0.104.1: il generatore fermo spegne i radar che alimenta
    if (difesa_) difesa_->effetti_074(regole_.effetti_074 && !sagome_.vuoto() ? &sagome_ : nullptr);
    // 0.77: senza il cielo del calendario (guerra aperta, traffico spento) un missile del Prizrak in volo è lo stesso un'eco per i radar della difesa
    const bool con_missili = !nel_cielo && ((regole_.guidate_077 && std::any_of(bombe_.begin(), bombe_.end(), [](const Ordigno& b) { return b.d->tipo == TipoArma::missile; })) ||
                                            (cm_attive() && !cm_.nubi().empty()));
    if (con_missili) {
        bersagli_cielo_.clear();
        bersagli_cielo_.push_back(bersaglio());
        if (regole_.guidate_077) missili_nel_cielo();
        if (cm_attive()) nubi_nel_cielo();
    } else if (cielo_di_missili_ && !nel_cielo) {
        bersagli_cielo_.clear();   // finiti i missili, non resta niente da disegnare
    }
    cielo_di_missili_ = con_missili;
    if (difesa_) difesa_->passo(static_cast<double>(passi_) / 60.0, dt, bersaglio(), firma_, aereo_.prua(), aereo_.rollio(), nel_cielo || con_missili ? &bersagli_cielo_ : nullptr);
    if (nel_cielo) {
        quadri_passo(static_cast<double>(passi_) / 60.0, dt);
        reazione_passo(static_cast<double>(passi_) / 60.0, dt);
        cielo_incontri(dt);
        if (passi_ % 60 == 0) caduti_passo();
        if (passi_ % 12 == 0) radio_ascolta((cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0);
    }
    // 0.90.1 (regola rifornimento_0901): il tubo, il cestello, il contatto e il travaso. Senza la cisterna di un foglio col rifornimento non fa niente
    if (nel_cielo) passo_cestello(dt);
    // 0.82: i reparti e le armi della NATO che il motore non aveva, sotto lo schema d'ingaggio
    if (regole_.nato_082 && difesa_) passo_nato(dt, nel_cielo || con_missili);
    // 0.101: le difese NATO contro le ondate del Patto, col cielo di guerra. A regola spenta niente
    if (regole_.fronte_101 && regole_.nato_082 && difesa_) nato_ondate_passo_101(dt, nel_cielo || con_missili);
    // 0.84: le difese del Patto con le armi vere, sotto la loro catena
    if (regole_.patto_084 && regole_.nato_082 && difesa_) passo_patto(dt, nel_cielo || con_missili);
    // 0.98: le scorte in comune fra i due motori del Patto, l'incursione sulla Sosna. A regola spenta niente
    if (regole_.avversario_098) guerra_passo_098();
    // 0.89: la prova della firma, chi ha visto il Prizrak, le fasi del piano spento e il tempo degli ordini dell'aereo smarrito
    if (regole_.firma_089) firma_passo(static_cast<double>(passi_) / 60.0);
    // 0.88: gli ordini in volo del comando, la lampada che annulla, la finestra di copertura. Non toccano il volo: registro, radio e fatti
    if (ordini_attivi()) ordini_passo(static_cast<double>(passi_) / 60.0);
    // armi del Prizrak (i colpi sul sito si aggiungono agli eventi della difesa), poi gli esiti e gli effetti
    passo_armi(c, dt);
    esiti_difesa();
    if (cm_attive()) contromisure_dopo(dt);
    if (regole_.carico_075 && baie_dati_) carico_carburante();   // prima dei sistemi, che contano quel che i motori hanno bruciato
    // i sistemi: fuoco, perdite, riaccensioni; quel che succede va nel registro e sull'Ekran
    if (sistemi_.passo(aereo_, dt) && regole_.danni == 0) {
        abbattuto_ = schianto_ = true;
        ekran_ = "ABBATTUTO";
        effetti_.esplosione(s.x, s.y, s.z, 12.0, false);
        segna("ABBATTUTO");
    }
    for (const auto& m : sistemi_.messaggi()) annota(m);
    if (!abbattuto_) {
        ekran_ = sistemi_.ekran(aereo_);
        if (ekran_.empty()) ekran_ = avionica_.ekran();
        // 0.90: i guasti della sonda, dopo quelli dei sistemi e dell'avionica
        if (ekran_.empty() && regole_.rifornimento_090) ekran_ = sonda_.deformato() ? "SPORTELLO SONDA" : sonda_.bloccata() && sonda_.voluta() ? "SONDA BLOCCATA" : "";
        // 0.91 (regola rifornimento_091): i contatti sbagliati che restano, il cestello sulla sonda e la punta spezzata
        if (ekran_.empty() && regole_.rifornimento_091) ekran_ = sonda_.cestello_sopra() ? "CESTELLO SONDA" : sonda_.punta_spezzata() ? "PUNTA SONDA" : "";
    }
    avvisi_limite();
    // il motore che brucia si vede da fuori: fiamma e fumo a poppa; il carburante che esce lascia una scia
    if (sistemi_.fuoco() && passi_ % 3 == 0) {
        const auto dietro = aereo_.verso_mondo({-9.0, 0.0, 0.0});
        effetti_.fiamma(s.x + dietro[0], s.y + dietro[1], s.z + dietro[2]);
        effetti_.scia(s.x + dietro[0], s.y + dietro[1], s.z + dietro[2]);
    } else if (sistemi_.c_e_perdita() && passi_ % 6 == 0) {
        effetti_.scia(s.x, s.y, s.z);
    }
    if (passi_ % 30 == 0)
        for (const auto& r : relitti_) effetti_.colonna(r[0], r[1], r[2]);
    effetti_.passo(dt);
    // 1.1.0 (regola fkp_105): il ФКП, a passo finito, con la posa e la torretta di questo passo. Non tocca il volo
    if (regole_.fkp_105) fkp_passo(c);
    // 1.2.0 (regola rakurs_106): il «Rakurs», se è nel carico. Le finestrelle entrano nella firma dal passo dopo; il resto non tocca il volo
    if (rakurs_a_bordo()) rakurs_passo();
    // 1.3.0 (regola fascicolo_107): i colpi partiti, con le regole d'ingaggio del gradino. Solo registrati: il volo non lo legge
    if (regole_.fascicolo_107) fasc_passo();
}

void VoloProva::metti_avanti() {
    guarda_avanti_ = true;
    punto_.reset();
    asservito_.reset();
    comandava_ = stabilizzata_ = false;
}

BersaglioRadar VoloProva::bersaglio() const {
    const auto& s = aereo_.stato();
    BersaglioRadar b;
    b.id = 1;
    b.x = s.x;
    b.y = s.y;
    b.z = s.z;
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const auto vento = aereo_.vento();
    b.vx = v[0] + vento[0];
    b.vy = v[1] + vento[1];
    b.vz = v[2];
    b.pioggia = &campo_pioggia_;
    b.avanti = aereo_.verso_mondo({1, 0, 0});
    b.destra = aereo_.verso_mondo({0, 1, 0});
    b.giu = aereo_.verso_mondo({0, 0, 1});
    const int k = firma_.indice_configurazione("torretta_fuori");
    if (k >= 0 && (torretta_fuori_ || torretta_moto_ > 0.0)) b.configurazioni |= 1u << k;
    if (const int ks = firma_.indice_configurazione("sportello_cannone"); ks >= 0 && sportello_ > 0.0) b.configurazioni |= 1u << ks;
    b.configurazioni |= firma_configurazione();
    const int kb = firma_.indice_configurazione("baie_aperte");
    if (kb >= 0 && (baie_aperte_ || baie_moto_ > 0.0)) b.configurazioni |= 1u << kb;
    // 0.81: la porta d'una baia laterale aperta, col trapezio e il missile nel flusso
    if (const int kl = firma_.indice_configurazione("porta_laterale"); kl >= 0 && regole_.aria_aria_081 && trapezio_aperto()) b.configurazioni |= 1u << kl;
    b.moltiplica_sigma = sistemi_.moltiplica_sigma() * regole_.firma;
    // il Parol': acceso, risponde agli interrogatori dei nostri. Agli altri no. Dossier 13 §8.2, §8.5
    // 0.80: col PERICOLO risponde come aereo in emergenza, qualunque codice abbia (02 §6.2; che valga senza il codice del giorno è PROPOSTA DI GIOCO)
    b.codice_est = iff_acceso() ? CODICE_PAROL + (iff_pericolo() ? IFF_GIUSTO : iff_codice_) : -1;
    b.ssr_in_portata = ssr_in_portata();   // 0.102.1 (portata_01012): il Parol' risponde solo all'interrogatore che lo raggiunge
    b.portata_strumentale = portata_strumentale();   // 0.102.1: e nessuno schermo lo mostra oltre la sua portata strumentale
    return b;
}

void VoloProva::azzera_interfaccia(const InterfacciaDecollo& in) {
    gon_modo_ = in.goniometro;
    // quel che si è toccato in un volo non resta in quello dopo: un nastro riparte sempre dallo stesso banco
    canale_ = Canale::tv;
    sportello_modo_ = 0;
    sportello_ = 0.0;
    ir_acceso_ = ir_guasto_ = ir_nero_caldo_ = false;
    luce_rossa_ = 0;
    ir_freddo_s_ = ir_uso_s_ = 0.0;
    ir_bombola_s_ = pl_.ir_bombola;
    lampada_spenta_passo_ = -1000000;
    bruciature_.clear();
    abbaglio_fine_s_ = -1.0;
    bengala_.clear();
    allarmi_bengala_.clear();
    stat_avionica_ = avi_lancette_ = nav_radio_ = false;
    avi_scelto_ = radio_campo_ = 0;
    fonte_fix_ = FIX_VISTA;
    ark_khz_ = 614;
    rsbn_canale_ = 17;
    ark_primo_.reset();
    vista_ = in.vista;
    inquadratura_ = 0;
    pagina_[0] = in.pagina_s;
    pagina_[1] = in.pagina_d;
    mfd_attivo_ = in.mfd_attivo;
    cerchio_regola_ = CERCHIO_RAGGIO;
    stat_sagoma_ = true;
    carta_km_ = in.carta_km;
    carta_minacce_ = in.minacce;
    piano_elenco_ = false;
    piano_zoom_ = 0;
    carta_ = carta_intera();
    carta_640_ = VistaCarta(terreno_.ovest(), terreno_.sud(), terreno_.est(), terreno_.nord(), geometria_nastro_640().zona("carta", "carta"));
    carta_segue_ = false;
    selezionato_ = -1;
    ingr_ = {};
    avviso_s_ = 0.0;
}

void VoloProva::disegna_osservando(Tela& t, double alfa, const Diagnostica& d, const std::string& vista, int inquadratura) {
    const std::string v = vista_;
    const int q = inquadratura_;
    const Ingrandimento z = ingr_;
    const VistaCarta c = carta_;
    vista_ = vista;
    inquadratura_ = inquadratura;
    ingr_ = {};
    carta_ = carta_intera();
    disegna(t, alfa, d);
    vista_ = v;
    inquadratura_ = q;
    ingr_ = z;
    carta_ = c;
}

std::optional<std::array<double, 3>> VoloProva::punto_guardato() const {
    const auto& s = aereo_.stato();
    return punto_a_terra({s.x, s.y, s.z - 2.0}, aereo_.verso_mondo(verso_torretta(torretta_.az(), torretta_.el())));
}

std::uint64_t VoloProva::impronta() const {
    std::uint64_t h = aereo_.impronta() ^ torretta_.impronta() ^ passi_ ^ (difesa_ ? difesa_->impronta() : 0u) ^ (colonne_ ? colonne_->impronta() : 0u) ^ impronta_strutture_ ^ avionica_.impronta();
    h ^= impronta_nato();   // 0.82: zero finché la NATO del nodo 82 non ha sparato
    h ^= impronta_patto();  // 0.84: zero finché le difese del Patto non hanno sparato né ricevuto un ordine
    h ^= impronta_cm();     // 0.83: zero finché nessuno lancia contromisure e il disturbatore tace
    h ^= impronta_rifornimento();   // 0.90.1: zero senza la cisterna di un foglio col rifornimento (regola rifornimento_0901)
    for (const auto& b : bombe_) h = (h ^ std::bit_cast<std::uint64_t>(b.x + b.y + b.z)) * 1099511628211ull;
    for (const auto& p : rotta_) h = (h ^ std::bit_cast<std::uint64_t>(p.x + p.y)) * 1099511628211ull;   // il piano cambiato si vede
    h = (h ^ static_cast<std::uint64_t>(prossimo_)) * 1099511628211ull;
    for (const auto& r : radar_civili_) h = (h ^ r->impronta()) * 1099511628211ull;
    for (const auto& c : centri_) h = (h ^ c->quadro.impronta() ^ (c->controllore.impronta() << 1)) * 1099511628211ull;
    h ^= sistemi_.impronta();
    h ^= conf_.impronta();
    h ^= auth_.impronta();
    h ^= struttura_.impronta();
    if (regole_.carico_075 && baie_dati_) {
        for (std::size_t i = 0; i < 4; ++i) h = (h ^ static_cast<std::uint64_t>(vive_[i]) ^ std::bit_cast<std::uint64_t>(serbatoi_baia_[i])) * 1099511628211ull;
        for (const auto& b : gettati_) h = (h ^ std::bit_cast<std::uint64_t>(b.x + b.y + b.z)) * 1099511628211ull;
    }
    return h ^ (static_cast<std::uint64_t>(kab_rimaste_) << 48) ^ (static_cast<std::uint64_t>(danni_) << 52);
}

// --- il carico di missione (nodo 75) ---

MasseCarico VoloProva::masse_a_bordo() const {
    // 0.79: le cartucce rimaste, più i bossoli e le maglie di quelle sparate, che restano a bordo (decisione 6); è uscito il proietto con la carica
    if (colpi_consumati_ > 0)
        return masse_carico(carico_montato_, vive_, serbatoi_baia_, carico_montato_.colpi - colpi_consumati_, armeria_, baie_, colpi_consumati_ * baie_.cartuccia - massa_uscita_kg_);
    return masse_carico(carico_montato_, vive_, serbatoi_baia_, carico_montato_.colpi, armeria_, baie_);
}

int VoloProva::kab_in_carico() const {
    int n = 0;
    for (std::size_t i = 0; i < 4; ++i)
        if (carico_montato_.baie[i].arma == "kab500l") n += vive_[i];
    return n;
}

void VoloProva::applica_carico() {
    const MasseCarico m = masse_a_bordo();
    CaricoAereo a;
    a.attivo = true;
    a.massa = m.massa, a.riferimento = riferimento_.massa;
    a.dixx = m.ixx - riferimento_.ixx, a.diyy = m.iyy - riferimento_.iyy, a.dizz = m.izz - riferimento_.izz, a.dixz = m.ixz - riferimento_.ixz;
    aereo_.carico_missione(a);
    // il baricentro si sposta di quanto il carico è diverso da quello di riferimento: col consigliato pieno, niente
    dx_cg_carico_ = (m.sx - riferimento_.sx) / aereo_.massa();
    dy_cg_carico_ = (m.sy - riferimento_.sy) / aereo_.massa();
}

void VoloProva::carico_carburante() {
    double nei = 0.0;
    for (const double k : serbatoi_baia_) nei += k;
    if (nei <= 0.0) return;
    // il serbatoio di baia si consuma per primo (21 §10.2): quel che i motori hanno preso dai serbatoi aperti lo rimette, finché ne ha.
    // Con due serbatoi, da tutti e due in proporzione. Le perdite e lo scarico tolgono dai serbatoi dell'aereo: lì non si rimette niente
    double aperti = 0.0;
    for (int i = 0; i < 5; ++i)
        if (!sistemi_.serbatoio_isolato(i)) aperti += sistemi_.serbatoio_kg(i);
    const double manca = std::min(aperti - aereo_.carburante(), nei);
    if (manca <= 0.0) return;
    for (double& k : serbatoi_baia_) {
        const double dato = manca * k / nei;
        k = std::max(0.0, k - dato);
        aereo_.riprendi_carburante(dato);
    }
    applica_carico();
}

void VoloProva::getto_passo(const ComandiBanco& c, double dt, const std::array<double, 3>& vel, const std::array<double, 3>& giu) {
    const double t = static_cast<double>(passi_) / 60.0;
    // il getto d'emergenza a strisce, sotto coperchio (29 §14.2): due volte in 2 s, come l'eiezione. Sempre «на невзрыв»: le porte si aprono,
    // le armi delle baie partono una alla volta senza spoletta armata, le porte si chiudono. Il serbatoio di baia resta, non si sgancia
    if (c.getto && !getto_in_corso_ && !schianto_) {
        const bool qualcosa = std::any_of(vive_.begin(), vive_.end(), [](int n) { return n > 0; });
        if (!qualcosa) annota("GETTO: BAIE VUOTE");
        else if (aereo_.a_terra()) annota("GETTO NEGATO: RUOTE A TERRA");   // come i circuiti d'arma col carrello compresso (29 §14.1)
        else if (t - getto_armato_s_ > 2.0) {
            getto_armato_s_ = t;
            annota("GETTO: COPERCHIO ALZATO, ANCORA UNA VOLTA ENTRO 2 S");
        } else {
            getto_armato_s_ = -10.0;
            getto_in_corso_ = true;
            sgancio_chiesto_ = false;
            // a coppie, una per lato: prima le principali, poi le laterali, perché l'aereo resti in equilibrio
            da_gettare_.clear();
            int n = 0;
            for (const auto& [a, b] : {std::pair{0, 1}, std::pair{2, 3}})
                for (int k = 0; k < std::max(vive_[static_cast<std::size_t>(a)], vive_[static_cast<std::size_t>(b)]); ++k) {
                    if (k < vive_[static_cast<std::size_t>(a)]) da_gettare_.push_back({a, 1}), ++n;
                    if (k < vive_[static_cast<std::size_t>(b)]) da_gettare_.push_back({b, 1}), ++n;
                }
            if (!baie_aperte_) {
                baie_aperte_ = true;
                baie_moto_ = BAIE_S;
            }
            chiudi_baie_tra_ = -1.0;
            getto_prossimo_s_ = 0.0;
            annota("GETTO D'EMERGENZA: " + std::to_string(n) + (n == 1 ? " ARMA" : " ARMI") + ", NON ARMATE");
            segna("GETTO");
        }
    }
    if (getto_in_corso_ && baie_aperte() && !schianto_) {
        getto_prossimo_s_ -= dt;
        while (getto_prossimo_s_ <= 0.0 && !da_gettare_.empty()) {
            const auto i = static_cast<std::size_t>(da_gettare_.front().first);
            da_gettare_.erase(da_gettare_.begin());
            if (vive_[i] <= 0) continue;
            --vive_[i];
            const std::string& id = carico_montato_.baie[i].arma;
            if (id == "kab500l" && kab_rimaste_ > 0) --kab_rimaste_;
            Ordigno b;
            b.d = inerti_.at(id).get();
            if (const auto it = inerti_076_.find(id); !regole_.guidate_077 && it != inerti_076_.end()) b.d = it->second.get();
            b.id = 1000 + static_cast<int>(gettati_.size()) + gettati_a_terra_;
            b.seme = static_cast<std::uint64_t>(b.id);
            b.massa = b.d->massa;
            const auto& s = aereo_.stato();
            b.x = s.x + giu[0] * BAIA_M, b.y = s.y + giu[1] * BAIA_M, b.z = s.z + giu[2] * BAIA_M;
            b.vx = vel[0] + giu[0] * eiettore_m_s(*b.d), b.vy = vel[1] + giu[1] * eiettore_m_s(*b.d), b.vz = vel[2] + giu[2] * eiettore_m_s(*b.d);
            gettati_.push_back(b);
            getto_prossimo_s_ += GETTO_INTERVALLO_S;
            annota("GETTATA " + b.d->nome + " DALLA " + baie_.baie[i].nome);
            applica_carico();
        }
        if (da_gettare_.empty()) {
            getto_in_corso_ = false;
            chiudi_baie_tra_ = 1.0;   // come lo sgancio automatico: un secondo dopo l'ultima
        }
    }
    const Riferimento nessuno;
    for (auto& b : gettati_) {
        Balistica::avanza(b, dt, nessuno, nessuno, ambito_armi(true, true));
        if (b.esito != EsitoOrdigno::in_volo) {
            ++gettati_a_terra_;
            annota("A TERRA, INERTE: " + b.d->nome + (b.superficie == Superficie::acqua ? " IN ACQUA" : ""));
        }
    }
    std::erase_if(gettati_, [](const Ordigno& b) { return b.esito != EsitoOrdigno::in_volo; });
}

Camera VoloProva::camera_corpo(const Posa& a, const Rettangolo& r, double destra, double giu) const {
    // l'asse del corpo girato di `destra` attorno all'asse verticale del corpo e abbassato di `giu`; il rollio è quello
    // dell'aereo. Gli angoli di Eulero della camera si ricavano dagli assi nel mondo.
    // il sintomo: chi è seduto sente la struttura. Mezzo grado per g di tremore: STIMA. Solo disegno
    if (const double vib = std::max(struttura_.vibrazione_g(), sistemi_.vibrazione_motori_g()); vib > 0.0)
        giu += 0.5 * vib * 10.0 * std::sin(2.0 * 3.14159265358979 * (struttura_.vibrazione_g() > 0.0 ? struttura_.vibrazione_hz() : 25.0) * static_cast<double>(passi_) / 60.0);
    const double cd = std::cos(destra * G), sd = std::sin(destra * G), cg = std::cos(giu * G), sg = std::sin(giu * G);
    const auto av = corpo_a_mondo(a.prua, a.becc, a.rollio, {cd * cg, sd * cg, sg});
    const auto dx = corpo_a_mondo(a.prua, a.becc, a.rollio, {-sd, cd, 0.0});
    const double prua = std::atan2(av[0], av[1]) / G, becc = std::asin(std::clamp(av[2], -1.0, 1.0)) / G;
    const V3 destra0{std::cos(prua * G), -std::sin(prua * G), 0.0};
    const V3 avanti{av[0], av[1], av[2]};
    const V3 su0 = vettoriale(destra0, avanti);
    const V3 d{dx[0], dx[1], dx[2]};
    const double rollio = std::atan2(-punto(d, su0), punto(d, destra0)) / G;
    return Camera({a.x, a.y, a.z}, prua, becc, rollio, r, Focale{FOCALE_MONDO});
}

void VoloProva::mondo_sul_suolo(Tela& t, const Camera& cam, double visibilita, double temperatura) {
    if (!mondo_) return;
    const Popolamento::Traffico tr = traffico_ora();
    mondo_->raccogli(cam, visibilita, temperatura, &danni_mondo_, &tr, &cadute_, scena_mondo_);
    resa_->disegna_strade(t, cam, scena_mondo_.strade, temperatura);
    if (!segni_suolo_.empty()) resa_->disegna_segni(t, cam, segni_suolo_, temperatura + 8.0);
    if (!conche_.empty()) resa_->disegna_conche(t, cam, conche_, static_cast<std::uint8_t>(indice_rampa("sabbia", 5)), temperatura + 8.0);
}

void VoloProva::mondo_modelli(Tela& t, const Camera& cam, double temperatura) {
    if (!mondo_) return;
    resa_->disegna_istanze(t, cam, scena_mondo_.modelli, static_cast<double>(passi_) / 60.0);
    resa_->disegna_puntini(t, cam, scena_mondo_.puntini, temperatura);
    if (!relitti_traffico_.empty()) resa_->disegna_istanze(t, cam, relitti_traffico_, 0.0);
    if (!macerie_.empty()) resa_->disegna_istanze(t, cam, macerie_, 0.0);
    // il labbro solo quando si vede: da lontano la maglia è più grossa, e lì bastano i segni
    labbri_visti_.clear();
    for (std::size_t k = 0; k < labbri_.size(); ++k) {
        const double d = norma(V3{labbri_[k].x, labbri_[k].y, labbri_[k].z} - cam.pos());
        if (cam.focale() * terreno_.timbri()[k].diametro / std::max(d, 1.0) >= 4.0) labbri_visti_.push_back(labbri_[k]);
    }
    if (!labbri_visti_.empty()) resa_->disegna_istanze(t, cam, labbri_visti_, 0.0);
    if (!soccorsi_vivi_.empty()) resa_->disegna_istanze(t, cam, soccorsi_vivi_, 0.0);
    if (!scena_mondo_.luci.empty()) resa_->disegna_luci(t, cam, scena_mondo_.luci);
    voli_nel_cielo(cam, temperatura);
    if (!foto_io_.empty()) resa_->disegna_istanze(t, cam, foto_io_, 0.0);
    if (!detriti_.empty()) {
        if (!mod_detrito_ && std::filesystem::exists(dati_ + "/modelli/detrito.toml")) mod_detrito_ = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/detrito.toml"));
        if (mod_detrito_) {
            std::vector<Istanza> pezzi;
            for (const Detrito& d : detriti_) {
                Istanza i;
                i.modello = mod_detrito_.get();
                i.x = d.x, i.y = d.y, i.z = d.z;
                i.prua = d.numero * 73.0 + static_cast<double>(passi_) * (d.a_terra ? 0.0 : 3.0);
                i.rollio = d.numero * 41.0 + static_cast<double>(passi_) * (d.a_terra ? 0.0 : 5.0);
                pezzi.push_back(std::move(i));
            }
            resa_->disegna_istanze(t, cam, pezzi, 0.0);
        }
    }
    // Chi cerca un rottame di una sortita fa, nei due giorni dopo: un elicottero che gira sul posto, alla sua quota. Solo da vedere, e se ne sente il rotore
    if (!stato_.ricerche.empty()) {
        std::vector<Istanza> cerca;
        const double ora_s = static_cast<double>(passi_) / 60.0;
        for (const auto& r : stato_.ricerche) {
            if (stato_.ora_h - r.ora_h > 48.0 || std::hypot(r.x - aereo_.stato().x, r.y - aereo_.stato().y) > 40000.0) continue;
            const std::string f = dati_ + (r.ovest ? "/modelli/unita/u090_uh_1h_uh_1d.toml" : "/modelli/unita/u342_mi_8t_mi_8mt.toml");
            auto& mod = mod_ricerca_[r.ovest ? 1 : 0];
            if (!mod && std::filesystem::exists(f)) mod = std::make_unique<Modello>(Modello::carica(f));
            if (!mod) continue;
            Istanza i;
            i.modello = mod.get();
            const double a = ora_s * 0.05;
            i.x = r.x + 1500.0 * std::sin(a), i.y = r.y + 1500.0 * std::cos(a);
            i.z = terreno_.quota(i.x, i.y) + 150.0;
            cerca.push_back(std::move(i));
        }
        if (!cerca.empty()) resa_->disegna_istanze(t, cam, cerca, 0.0);
    }
    if (eiezione_.partita()) {
        if (!mod_sedile_ && std::filesystem::exists(dati_ + "/modelli/sedile_eiettabile.toml")) mod_sedile_ = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/sedile_eiettabile.toml"));
        if (!mod_vela_ && std::filesystem::exists(dati_ + "/modelli/vela_eiezione.toml")) mod_vela_ = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/vela_eiezione.toml"));
        std::vector<Istanza> uomo;
        const auto& q = eiezione_.posizione();
        const auto metti = [&](const Modello* m) {
            if (!m) return;
            Istanza i;
            i.modello = m;
            i.x = q[0], i.y = q[1], i.z = q[2];
            uomo.push_back(std::move(i));
        };
        metti(mod_sedile_.get());
        if (eiezione_.vela() > 0.0 && !eiezione_.a_terra()) metti(mod_vela_.get());
        resa_->disegna_istanze(t, cam, uomo, 0.0);
    }
    if (!voli_piazzali_.empty()) resa_->disegna_istanze(t, cam, voli_piazzali_, 0.0);
    if (!voli_puntini_.empty()) resa_->disegna_puntini(t, cam, voli_puntini_, temperatura);
    if (!voli_istanze_.empty()) resa_->disegna_istanze(t, cam, voli_istanze_, 0.0);
    if (!voli_luci_.empty()) resa_->disegna_luci(t, cam, voli_luci_);
}

bool VoloProva::prepara_calendario() {
    // è la guerra aperta che chiude il cielo, non una sortita. 0.98 (regola avversario_098): col teatro in guerra aperta il cielo di pace resta
    // chiuso, ma ci vola la guerra (le missioni d'evento «guerra» e nient'altro)
    if (cielo_giorno_ < 0 || (stato_.guerra_aperta && !cielo_di_guerra()) || regole_.traffico_aereo <= 0.0) return false;
    if (!calendario_provato_) {
        calendario_provato_ = true;
        if (const std::string f = dati_ + "/traffico_aereo/rete.toml"; std::filesystem::exists(f)) calendario_ = std::make_unique<CalendarioAereo>(CalendarioAereo::carica(f, terreno_));
    }
    if (!calendario_) return false;
    const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986;
    // anche il cielo da cui si legge chi è sotto i minimi: dopo una missione col regime fissato, una col tempo del teatro ha un altro calendario (0.71: prima teneva quello di prima, e il nastro non tornava)
    // 0.84.2: con la regola accesa le basi militari stanno dov'è la pista disegnata (Köthen); coi nastri di prima dov'erano
    // 0.88 (regola eventi_088): il reparto di copertura della Sosna coi suoi turni (P20) e, se è il giorno, l'alba dell'allarme generale (P13).
    // A regola spenta niente, e il calendario è quello di prima volo per volo. In guerra convenzionale il reparto non fa i suoi turni di pace
    // (che cosa vola in guerra è del nodo 98)
    EventiCalendario ev;
    if (eventi_accesi_) {
        ev.copertura = !(gradino_ && *gradino_ == Gradino::guerra_convenzionale) && !eventi_.senza_copertura;
        ev.allarme_generale = eventi_.allarme_generale;
        ev.allarme_ora_s = eventi_.allarme_generale ? eventi_.allarme_ora_s : 0.0;
        // 0.89 (regola firma_089): l'aereo smarrito, se è il giorno, coi due elicotteri di Nohra
        if (regole_.firma_089 && eventi_.smarrito && !dati_eventi_.smarrito_ingressi.empty()) {
            const auto& q = dati_eventi_.smarrito_ingressi[static_cast<std::size_t>(std::clamp(eventi_.smarrito_ingresso, 0, static_cast<int>(dati_eventi_.smarrito_ingressi.size()) - 1))];
            ev.smarrito = true, ev.smarrito_ora_s = eventi_.smarrito_ora_s, ev.smarrito_lat = q[0], ev.smarrito_lon = q[1], ev.smarrito_u = eventi_.smarrito_u;
            ev.smarrito_decollo_s = dati_eventi_.smarrito_decollo_s, ev.smarrito_quota_m = dati_eventi_.smarrito_quota_m;
        }
    }
    // 0.90 (regola rifornimento_090): il foglio col rifornimento fa volare la cisterna e riserva la zona
    if (regole_.rifornimento_090 && rif_si_) ev.rifornimento = true, ev.rif_ora_s = rif_ora_s_, ev.rif_quota_m = rif_quota_m_, ev.rif_kmh = rif_kmh_;
    // 0.91 (regola rifornimento_091): la cisterna che non parte o rientra (eventi della sortita, genere 5), le sue luci, la finestra della variante di guerra
    if (regole_.rifornimento_090 && rif_si_ && cisterna_091()) {
        const EventiCisterna& c = eventi_.cisterna;
        ev.rif_non_parte = c.c_e && c.guasto == GuastoCisterna::non_parte;
        ev.rif_rientra = c.c_e && c.guasto == GuastoCisterna::rientra ? c.frazione : -1.0;
        ev.rif_finestra_s = cis_finestra_s_, ev.rif_luci = cis_luci_;
    }
    // 0.93 (regola zona_093; docs/10 §4.3): il cielo civile del gradino. In crisi le aerovie vicino al confine alzate o chiuse e meno charter;
    // in guerra limitata chiuso sopra la zona. In guerra fredda e in guerra convenzionale il cielo di prima
    if (regole_.zona_093 && regole_.conflitto_085 && gradino_) {
        if (*gradino_ == Gradino::crisi) ev.cielo = 1;
        else if (*gradino_ == Gradino::guerra_limitata) ev.cielo = 2, ev.zona = zona_;
    }
    // 0.95 (regola errore_095, T2): nei giorni dopo un aereo civile colpito il traffico cambia: le aerovie a ridosso del confine alzate o chiuse,
    // come in crisi. Solo se lo stato del teatro lo dice: senza, il calendario è quello di prima
    // 0.96 (regola fascicolo_096): i voli dichiarati dal foglio (T11, T13). Senza un foglio che li dichiari la lista è vuota e niente cambia
    if (regole_.fascicolo_096) ev.dichiarati = dichiarati_;
    // 0.97 (regola avversario_097; docs/10 §3.5): in crisi le missioni dell'avversario e meno addestramento. In guerra fredda il calendario di prima
    if (regole_.avversario_097 && regole_.conflitto_085 && gradino_ && *gradino_ == Gradino::crisi) ev.avversario = 1;
    // 0.98 (regola avversario_098; docs/10 §3.5): in guerra limitata le missioni di guerra della zona, dopo tutti gli altri voli. Col teatro in
    // guerra aperta solo le missioni di guerra: il cielo di pace è chiuso e il resto degli eventi non c'è. La sortita che apre la guerra (il
    // teatro non è ancora in guerra aperta: «Porta aperta») vola col cielo di prima
    if (avversario_098_acceso() && *gradino_ == Gradino::guerra_limitata) ev.avversario = 2;
    if (cielo_di_guerra()) ev = EventiCalendario{}, ev.avversario = 3;
    // 0.101 (regola fronte_101): il cielo di guerra della 0.101, coi Mi-8PPA da Cochstedt alla quota con fonte. Gli altri voli identici
    if (fronte_101_acceso()) ev.avversario = 4;
    if (regole_.errore_095 && regole_.zona_093 && ev.cielo == 0 && stato_.civile_h >= 0.0 && stato_.orologio_h() - stato_.civile_h < 24.0 * errore_.giorni_cielo) ev.cielo = 1;
    if (calendario_->giorno() != cielo_giorno_ || calendario_->seme() != seme || calendario_->scala() != regole_.traffico_aereo || calendario_->imprevisti() != regole_.imprevisti || calendario_->militari() != regole_.traffico_militare || regime_calendario_ != regime_fisso_ ||
        calendario_->basi_corrette() != regole_.segnali_0842 || !(calendario_->eventi() == ev)) {
        calendario_->eventi(ev);
        calendario_->correggi_basi(regole_.segnali_0842);
        regime_calendario_ = regime_fisso_;
        // sotto i minimi: col meteo del giorno, per chi sta dentro il teatro. RVR 550 m, cat. I: dossier 23 §1.2
        const auto sotto_minimi = [this](int aeroporto, double t) {
            if (calendario_->aeroporti()[static_cast<std::size_t>(aeroporto)].lontano) return false;
            const int giorno = cielo_giorno_ + static_cast<int>(std::floor(t / 86400.0));
            const double ora = std::fmod(t + 864000.0, 86400.0) / 3600.0;
            const StatoMeteo m = regime_fisso_.empty() ? meteo_dati_.a(giorno, ora) : meteo_dati_.fisso(regime_fisso_);
            const AeroportoRete& q = calendario_->aeroporti()[static_cast<std::size_t>(aeroporto)];
            return m.nebbia ? nebbia_locale(giorno, q.x, q.y, q.z) : m.visibilita_m < 550.0;
        };
        calendario_->genera(cielo_giorno_, seme, regole_.traffico_aereo, regole_.imprevisti, sotto_minimi, regole_.traffico_militare);
        fuori_corridoio_applica();   // 0.95 (T8): a regola spenta niente
    }
    return true;
}

PosaVolo VoloProva::posa_volo(int i, double t, bool liscia) const {
    PosaVolo p;
    if (voli_vivi_ && voli_vivi_->posa(i, p)) return p;
    const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(i)];
    return liscia ? v.posa_liscia(t) : v.posa(t);
}

bool VoloProva::cielo_passo() {
    if (!difesa_ || !prepara_calendario()) return false;
    if (firme_voli_.empty())
        for (const TipoAereo& k : calendario_->tipi()) firme_voli_.push_back(FirmaRadar::costante(k.sigma_m2));
    bersagli_cielo_.clear();
    piani_cielo_.clear();
    bersagli_cielo_.push_back(bersaglio());
    // col codice del giorno è un «proprio»: dossier 13 §8.5, 4a. Con quello sbagliato, resta un bersaglio
    if (iff_acceso() && (iff_codice_ == IFF_GIUSTO || iff_pericolo())) piani_cielo_.push_back({CODICE_PAROL + IFF_GIUSTO, &nome_proprio_, aereo_.stato().x, aereo_.stato().y, false, true, aereo_.stato().z, true});
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    // chi è vicino vola da sé: virate vere, e può reagire. Se poi il calendario si rifà, si riparte da capo
    if (!voli_vivi_) voli_vivi_ = std::make_unique<VoliVivi>(*calendario_, DatiAereo::carica(dati_ + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(dati_ + "/aerei/prizrak/comandi_volo.toml"));
    voli_vivi_->passo(t_s, 1.0 / 60.0, aereo_.stato().x, aereo_.stato().y, aereo_.stato().z);
    constexpr int ID_VOLI = 1000;   // sotto ci sono il Prizrak e chi verrà
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size(); ++n) {
        const VoloCalendario& v = voli[n];
        if (!v.attivo(t_s)) continue;
        const PosaVolo p = posa_volo(static_cast<int>(n), t_s, true);
        const auto& tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)];
        // 0.95 (T8): il piano del volo fuori corridoio resta quello depositato: chi correla lo cerca nel corridoio, non dov'è
        const PosaVolo pp = static_cast<int>(n) == fuori_corridoio_ ? fuori_piano_.posa(t_s) : p;
        piani_cielo_.push_back({v.transponder_guasto ? v.codice_ssr : v.codice_a(t_s), &v.nominativo, pp.x, pp.y, v.transponder_guasto, v.noto_est, pp.z, true,
                                // 0.102.1 (regola controllore_01021): un volo in aria che all'ovest deve rispondere
                                regole_.controllore_01021 && !v.patto && !v.transponder_guasto && !p.a_terra});
        if (p.a_terra) continue;   // sulla pista non lo vede nessuno che conti
        BersaglioRadar b;
        b.id = ID_VOLI + v.coda;
        b.x = p.x, b.y = p.y, b.z = p.z;
        const double pr = p.prua * G, vo = std::sqrt(std::max(p.velocita * p.velocita - p.vz * p.vz, 0.0));
        b.vx = std::sin(pr) * vo, b.vy = std::cos(pr) * vo, b.vz = p.vz;
        b.avanti = {std::sin(pr), std::cos(pr), 0.0};
        b.destra = {std::cos(pr), -std::sin(pr), 0.0};
        b.pioggia = &campo_pioggia_;
        b.firma = &firme_voli_[static_cast<std::size_t>(v.tipo)];
        // chi è del Patto risponde solo ai suoi; e per la batteria occidentale, di là dal confine, non è un problema
        b.codice = v.patto ? -1 : v.codice_a(t_s);
        b.codice_est = !v.transponder_guasto && tipo.risponde_est ? v.codice_ssr : -1;
        // 0.102 (regola rete_102): il guasto annunciato lo sa il centro, che correla col piano, non la batteria: a lei lo dice il collegamento
        // (DifesaAerea::identita_dal_centro). Chi è del Patto resta fuori dalla catena della I-HAWK, come sempre
        b.annunciato = (!regole_.rete_102 && v.transponder_guasto) || v.patto;
        b.modo_c = !v.transponder_guasto && tipo.modo_c;
        b.modo_c_a_tutti = !regole_.modo_c_0982;   // 0.98.2: all'est la quota del modo C solo da chi risponde al loro interrogatore
        b.ssr_in_portata = ssr_in_portata();   // 0.102.1 (portata_01012): il codice solo entro la portata dell'interrogatore
        b.portata_strumentale = portata_strumentale();   // 0.102.1: l'eco solo entro lo schermo
        b.modo_c_da_chi_risponde = modo_c_da_chi_risponde();   // 0.101.1: e la quota del modo C solo a chi interroga, anche a ovest
        b.con_storia = false;
        bersagli_cielo_.push_back(b);
    }
    // i caccia in aria: anche loro stanno sui quadri, con il loro piano
    if (reazione_)
        for (const auto& c : reazione_->caccia()) {
            if (c->fase == ReazioneAerea::Fase::in_attesa) continue;
            const auto& tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)];
            BersaglioRadar b;
            b.id = c->id;
            b.x = c->x, b.y = c->y, b.z = c->z;
            const double pr = c->prua * G;
            b.vx = std::sin(pr) * c->v, b.vy = std::cos(pr) * c->v, b.vz = c->vz;
            b.avanti = {std::sin(pr), std::cos(pr), 0.0};
            b.destra = {std::cos(pr), -std::sin(pr), 0.0};
            b.pioggia = &campo_pioggia_;
            b.firma = &firme_voli_[static_cast<std::size_t>(c->tipo)];
            const int codice = (c->patto ? 6000 : 7400) + c->id % 64;
            b.codice = c->patto ? -1 : codice;
            b.codice_est = c->patto && tipo.risponde_est ? codice : -1;
            b.annunciato = c->patto;
            b.modo_c = true;
            b.modo_c_a_tutti = !regole_.modo_c_0982;
            b.ssr_in_portata = ssr_in_portata();
            b.portata_strumentale = portata_strumentale();
            b.modo_c_da_chi_risponde = modo_c_da_chi_risponde();
            b.con_storia = false;
            bersagli_cielo_.push_back(b);
            piani_cielo_.push_back({codice, &c->nominativo, c->x, c->y, false, c->patto, c->z, true});
        }
    // 0.84: gli aerei NATO messi dalle prove oltre il confine (niente, nel gioco)
    for (const IntrusoProva& q : intrusi_prova_) {
        BersaglioRadar b;
        b.id = q.id;
        b.x = q.x, b.y = q.y, b.z = q.z, b.vx = q.vx, b.vy = q.vy;
        const double vq = std::max(std::hypot(q.vx, q.vy), 1.0);
        b.avanti = {q.vx / vq, q.vy / vq, 0.0};
        b.destra = {q.vy / vq, -q.vx / vq, 0.0};
        b.firma = &firma_intruso_;
        b.portata_strumentale = portata_strumentale();   // 0.102.1 (portata_01012)
        b.con_storia = false;
        bersagli_cielo_.push_back(b);
    }
    // 0.102: gli aerei NATO col risponditore guasto messi dalle prove (niente, nel gioco). Col piano depositato sono un guasto annunciato
    for (const MutoProva& q : muti_prova_) {
        if (q.colpito) continue;
        const double dt = static_cast<double>(passi_ - q.passo0) / 60.0;
        BersaglioRadar b;
        b.id = q.id;
        b.x = q.x0 + q.vx * dt, b.y = q.y0 + q.vy * dt, b.z = q.z, b.vx = q.vx, b.vy = q.vy;
        const double vq = std::max(std::hypot(q.vx, q.vy), 1.0);
        b.avanti = {q.vx / vq, q.vy / vq, 0.0};
        b.destra = {q.vy / vq, -q.vx / vq, 0.0};
        b.firma = &firma_intruso_;
        b.annunciato = !regole_.rete_102 && q.piano;
        b.portata_strumentale = portata_strumentale();   // 0.102.1 (portata_01012)
        b.con_storia = false;
        bersagli_cielo_.push_back(b);
        if (q.piano) piani_cielo_.push_back({2777, &q.nome, b.x, b.y, true, false, b.z, true});
    }
    if (regole_.guidate_077) missili_nel_cielo();   // 0.77: i missili in volo, un'eco per i radar
    if (cm_attive()) nubi_nel_cielo();              // 0.83: le nubi di chaff, un'eco anche loro
    return true;
}

void VoloProva::prove_passo(double t) {
    // Quel che è successo in cielo: ognuno ha la sua. Una volta al secondo
    for (; prove_letti_ < fatti_cielo_.size(); ++prove_letti_) {
        const FattoCielo& f = fatti_cielo_[prove_letti_];
        if (f.id_vero != 1) continue;
        bool est = false, militare = false;
        for (const auto& c : centri_)
            if (c->quadro.nome() == f.chi) est = c->est, militare = c->quadro.militare();
        const ParteProva chi = est ? ParteProva::patto : militare ? ParteProva::nato : ParteProva::civili;
        const std::string pre = est ? "est_" : "";
        const std::string testo = mostra(f.testo);   // 0.94: coi nomi inventati (regola civili_094)
        // 0.94 (regola civili_094; T4): il Prizrak è qui, adesso. Quel che è un segno di lui serve a dire se un rapporto coincide
        const auto& qui = aereo_.stato();
        switch (f.tipo) {
            case FattoCielo::Tipo::notata:
                prove_.aggiungi(2, chi, f.t, pre + "traccia:" + f.chi, mostra(f.chi) + " " + testo);
                if (regole_.civili_094) coincidenze_.segno(f.t, qui.x, qui.y, f.chi + ": un'eco notata");
                break;
            case FattoCielo::Tipo::appello:
                prove_.aggiungi(3, chi, f.t, pre + "traccia:appello", "una chiamata su 121,5, sul nastro");
                if (regole_.civili_094) coincidenze_.segno(f.t, qui.x, qui.y, f.chi + ": una chiamata su 121,5");
                break;
            case FattoCielo::Tipo::rapporto:
                // 0.94 (regola civili_094; T4): un rapporto da solo è una riga di routine fra le tante dell'anno, e non entra fra le prove (il
                // debriefing lo conta a parte). Diventa prova (grado 5) solo se coincide con una traccia o un allarme, sotto
                if (regole_.civili_094) {
                    coincidenze_.rapporto(f.t, qui.x, qui.y, f.chi, testo);
                } else {
                    prove_.aggiungi(5, ParteProva::civili, f.t, "teste:" + f.chi, testo);
                }
                break;
            case FattoCielo::Tipo::tasto: prove_.aggiungi(4, ParteProva::civili, f.t, "radio:tasto", mostra(f.chi) + " " + testo); break;
            case FattoCielo::Tipo::incontro:
                if (f.chi == "Collisione") prove_.aggiungi(8, ParteProva::civili, f.t, "rottami:collisione", testo);
                break;
            case FattoCielo::Tipo::caccia:
                if (regole_.civili_094) coincidenze_.segno(f.t, qui.x, qui.y, f.chi + ": i caccia");
                break;
            default: break;
        }
    }
    // 0.94 (regola civili_094; T4): le tracce ignote del Prizrak sui quadri sono segni di lui; un rapporto che cade vicino nel tempo e nello spazio
    // a uno di essi diventa prova di grado 5 (testimoni terzi), con la chiave dei testimoni di sempre
    if (regole_.civili_094) {
        for (const auto& c : centri_)
            for (const TracciaQuadro& k : c->quadro.tracce())
                if (k.id_vero == 1 && k.stato == Correlazione::sconosciuta) coincidenze_.segno(t, k.x, k.y, c->quadro.nome() + ": una traccia ignota");
        for (const CoincidenzaRapporti::Rapporto& r : coincidenze_.nuovi_coincidenti()) prove_.aggiungi(5, ParteProva::civili, r.t, "teste:" + r.chi, r.testo + "; coincide con " + r.con);
    }
    // Una traccia ignota che dura è sul nastro, e il nastro si conserva
    constexpr double NASTRO_S = 60.0;
    for (const auto& c : centri_)
        if (c->quadro.militare() && c->quadro.prizrak_sconosciuto_s() > NASTRO_S)
            prove_.aggiungi(3, c->est ? ParteProva::patto : ParteProva::nato, t, std::string(c->est ? "est_" : "") + "traccia:nastro", c->quadro.nome() + ": traccia ignota sul nastro");
    if (difesa_) {
        for (const auto& a : difesa_->ascoltatori())
            if (a.identificato) prove_.aggiungi(4, ParteProva::nato, t, "elint:" + a.nome, a.nome + " ha sentito " + (a.cosa.empty() ? std::string("il Relyef") : a.cosa));
        // 0.80: un radar da caccia in banda X, di tipo sovietico o sconosciuto, sopra la RFT è una prova per conto suo (33 §4.2); di più se ha agganciato
        for (const auto& a : difesa_->ascoltatori())
            if (a.radar_identificato) prove_.aggiungi(a.radar_aggancio_s >= a.identifica_s ? 6 : 5, ParteProva::nato, t, "elint_radar:" + a.nome, a.nome + " ha sentito un radar da caccia in banda X" + (a.radar_aggancio_s >= a.identifica_s ? ", in aggancio" : ""));
        // 0.80.1 (D42, regola correzioni_0801): la prova c'è dal momento in cui l'ascoltatore identifica, e una chiave vale una volta sola. Così il grado 6
        // non arrivava quasi mai: i secondi in aggancio sono sempre meno di quelli d'ascolto (c'è la presa, e spesso la scoperta prima). Ora la stessa
        // prova sale di grado quando i secondi in aggancio bastano
        if (regole_.correzioni_0801)
            for (const auto& a : difesa_->ascoltatori())
                if (a.radar_identificato && a.radar_aggancio_s >= a.identifica_s) prove_.alza("elint_radar:" + a.nome, 6, a.nome + " ha sentito un radar da caccia in banda X, in aggancio");
    }
    // 0.80: gli avvisatori degli aerei dei nostri che hanno sentito il radar, e il segnale di PERICOLO dell'IFF: a est qualcuno sa che c'era un aereo
    if (!rb_beryoza_.empty()) prove_.aggiungi(2, ParteProva::patto, t, "est_elint:avvisatore", "un avvisatore dei nostri ha sentito un radar che nessuno aveva in volo");
    if (pericolo_s_ > 0.0) {
        prove_.aggiungi(3, ParteProva::patto, t, "est_iff:pericolo", "un segnale di PERICOLO da un aereo che nessun reparto aveva in volo");
    }
}

RegistroProve VoloProva::prove() const {
    RegistroProve r = prove_;
    const double t = static_cast<double>(passi_) / 60.0;
    const auto a_est = [this](double x, double y) { return calendario_ && calendario_->a_est(x, y); };
    if (difesa_)
        for (const auto& e : difesa_->elementi())
            if (e.distrutto || e.danneggiato) r.aggiungi(2, ParteProva::nato, t, "attacco:" + e.posto, "scoppi a un sito");
    // chi cade lascia un pezzo; chi bombarda lascia frammenti. Dalla parte sua il pezzo è un altro problema
    for (const auto& q : impatti_) {
        if (a_est(q[0], q[1])) continue;
        r.aggiungi(2, ParteProva::nato, t, "attacco:bomba", "una bomba è esplosa");
        r.aggiungi(7, ParteProva::nato, t, "frammenti:bomba", "frammenti di bomba");
    }
    for (const Detrito& d : detriti_)
        if (!d.a_terra) r.aggiungi(7, a_est(d.x, d.y) ? ParteProva::patto : ParteProva::nato, t, std::string(a_est(d.x, d.y) ? "est_" : "") + "frammenti:pezzo" + std::to_string(d.numero), "UN PEZZO DELL'AEREO, CADE");
    if (schianto_ && collisione_con_.empty()) {
        const auto& s = aereo_.stato();
        const bool est = a_est(s.x, s.y);
        r.aggiungi(8, est ? ParteProva::patto : ParteProva::nato, t, std::string(est ? "est_" : "") + "rottami:aereo", "il rottame del Prizrak");
    }
    return r;
}

ContestoProve VoloProva::contesto_prove() const {
    ContestoProve c;
    c.seme = difesa_ ? difesa_->seme() : 1986;
    c.tensione = stato_.tensione;
    c.serie = stato_.serie;
    c.civili = conteggio_mondo_.civili;
    c.protetti = conteggio_mondo_.protetti;
    c.ore_caccia = caccia_s_ / 3600.0;
    return c;
}

EsitoProve VoloProva::esito_prove() const {
    EsitoProve e = prove().giudica(contesto_prove());
    // 0.95 (regola errore_095, T2): un aereo civile colpito in questo volo. La scala del dopo: ore, giorni, settimane, chi viene creduto. Aggiunge
    // tensione, e da sola non porta alla guerra
    if (regole_.errore_095 && !civili_colpiti_.empty()) {
        const DopoCivile d = scala_del_dopo(errore_, civili_colpiti_, static_cast<Gradino>(std::clamp(gradino_errore(), 0, N_GRADINI - 1)), stato_.tensione + e.tensione, difesa_ ? difesa_->seme() : 1986);
        for (const Conseguenza& q : d.dopo) e.dopo.push_back(q);
        std::stable_sort(e.dopo.begin(), e.dopo.end(), [](const Conseguenza& a, const Conseguenza& b) { return a.giorno < b.giorno; });
        e.tensione += d.tensione;
    }
    if (regole_.errore_095 && attribuzione_fuori_.c_e)
        e.dopo.push_back({1.5, "ZGS", attribuzione_fuori_.complice ? "una traccia ignota accanto al volo fuori corridoio " + attribuzione_fuori_.volo + ": si cerca un complice"
                                                                     : "la traccia ignota di quei minuti era il volo fuori corridoio " + attribuzione_fuori_.volo,
                          {}, "fatto del volo: il volo fuori corridoio " + attribuzione_fuori_.volo + " e una nostra traccia vicina"});   // 0.96: la fonte, per il fascicolo
    return e;
}

bool VoloProva::a_est_del_confine(double x, double y) const {
    if (confine_) return confine_->a_est(x, y);
    const std::string f = dati_ + "/traffico_aereo/rete.toml";
    return std::filesystem::exists(f) && ConfineInterno::carica(f, terreno_).a_est(x, y);
}

void VoloProva::prova_bomba_a(double x, double y) {
    Ordigno b;
    b.d = kab_;
    b.id = ++bombe_lanciate_;
    armi_sganciate_.push_back(kab_->nome);   // 1.9.0
    b.massa = kab_->massa;
    b.x = b.ex = x, b.y = b.ey = y, b.z = b.ez = terreno_.quota(x, y);
    b.vz = -200.0;
    b.esito = EsitoOrdigno::esploso_impatto;
    b.superficie = Superficie::suolo;
    scoppio_ordigno(b);
}

void VoloProva::reazione_sospetti(double t) {
    if (!calendario_) return;
    auth_passo(t);
    // Un militare col guasto accende il CRC sul settore proprio mentre passi (§8.2): sta all'erta, senza sapere di te
    {
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        constexpr double SETTORE_M = 150000.0;
        for (const VoloCalendario& v : calendario_->voli())
            if (v.genere == GenereVolo::militare && !v.patto && v.imprevisto == Imprevisto::rientro && t_s >= v.t_imprevisto && t_s < v.t_imprevisto + 1.0) {
                const PosaVolo p = v.posa(t_s);
                if (std::hypot(p.x - aereo_.stato().x, p.y - aereo_.stato().y) < SETTORE_M) difesa_->allerta_da_fuori(t);
            }
    }
    if (!regole_.caccia) return;
    if (!reazione_provata_) {
        reazione_provata_ = true;
        if (const std::string f = dati_ + "/traffico_aereo/militari.toml"; std::filesystem::exists(f))
            reazione_ = std::make_unique<ReazioneAerea>(ReazioneAerea::carica(f, dati_ + "/radar", terreno_, *calendario_, difesa_->seme(), regole_.correzioni_072));
        if (reazione_) reazione_->tensione(stato_.tensione + tensione_incidente_);   // 0.96: dopo un incidente con allerta, di più (0 senza)
        if (reazione_) reazione_->pace_tre_potenze(regole_.zona_093 && livello_nato() == LivelloNato::pace);   // 0.93: le Alarmrotten in pace
        if (reazione_) reazione_->correzioni_0821(regole_.correzioni_0821);
        if (reazione_) reazione_->caccia_0850(regole_.caccia_0850);
        if (reazione_) reazione_->allarme_01022(regole_.allarme_01022);   // 0.102.2 (D91)
        if (reazione_) reazione_->qualita(parte_qualita(false).ritardi, parte_qualita(true).ritardi);   // 0.92
        if (reazione_) reazione_->gci_patto(parte_qualita(true).gci_s);   // 0.99 (regola forbici_099): la guida da terra del Patto
    }
    if (!reazione_) return;
    const auto riempi = [](const QuadroRadar& q, std::vector<Sospetto>& f) {
        for (const TracciaQuadro& k : q.tracce())
            if (k.stato == Correlazione::sconosciuta) f.push_back({k.numero, k.id_vero, k.x, k.y, k.z, k.vx, k.vy, k.t_prima, k.ha_quota, k.t_nata});
    };
    std::vector<Sospetto> ovest, est;
    if (const QuadroRadar* q = quadro_militare()) riempi(*q, ovest);
    for (auto& c : centri_)
        if (c->est && c->quadro.militare()) riempi(c->quadro, est);
    // I nostri sanno che c'è una sortita: per loro è un problema solo se non risponde (dossier 26). Oppure se la missione ha già fatto saltare tutto
    // 0.84: e dentro il piano della sortita, o riconosciuto, non lo è nemmeno in guerra (32 §8.2): i caccia non si alzano per un oggetto pianificato
    if ((!auth_.respinto() && !guerra_aperta_) || (patto_ && protezione_patto().protetto())) est.erase(std::remove_if(est.begin(), est.end(), [](const Sospetto& q) { return q.id_vero == 1; }), est.end());
    // 0.89 (regola firma_089): l'aereo smarrito lo vanno a prendere gli elicotteri dell'evento, che sono voli del calendario: la reazione non
    // manda una seconda coppia per la stessa traccia
    if (regole_.firma_089 && calendario_->code_smarrito()[0] >= 0) {
        const int id = 1000 + calendario_->code_smarrito()[0];
        est.erase(std::remove_if(est.begin(), est.end(), [id](const Sospetto& q) { return q.id_vero == id; }), est.end());
    }
    // 0.95 (regola errore_095): le porte 2 e 3 sanno dei civili in aria e del gradino; il volo fuori corridoio del giorno
    if (regole_.errore_095) {
        reazione_->errore_095(&errore_, gradino_errore(), civili_cielo_);
        reazione_->fuori_corridoio(fuori_corridoio_ >= 0 ? 1000 + calendario_->voli()[static_cast<std::size_t>(fuori_corridoio_)].coda : 0);
    }
    reazione_->sospetti(t, ovest, est, sole_el_ <= 0.0);
}

void VoloProva::reazione_passo(double t, double dt) {
    if (!reazione_) return;
    reazione_->guerra(guerra_aperta_);
    reazione_->patto_084(patto_ != nullptr);   // 0.84: i SAM astratti tacciono e i caccia hanno armi vere, se le difese del Patto ci sono
    segnali_passo(t);                          // 0.84.1: i gesti del pilota, e che cosa sa la terra
    if (regole_.nato_082) nato_prepara_caccia();   // 0.82: l'avvisatore dei caccia NATO e i missili che vedono arrivare
    reazione_->passo(t, dt, bersagli_cielo_, firma_, visibilita_prova_m_ >= 0.0 ? visibilita_prova_m_ : meteo_ora_.visibilita_m, sole_el_ <= 0.0, luci_formazione_ || luci_nav_ > 0);
    difesa_->radar_mobili(reazione_->radar_accesi());
    for (const auto& c : reazione_->caccia())
        if (c->fase != ReazioneAerea::Fase::in_attesa && c->pratica >= 0 && reazione_->per_il_prizrak(c->pratica)) caccia_s_ += dt;
    for (const FattoCaccia& f : reazione_->fatti()) {
        fatti_cielo_.push_back({FattoCielo::Tipo::caccia, f.t, f.chi, f.testo, f.id_vero});
        // 0.95: le porte 2 e 3, per il debriefing del comando
        if (f.tipo == FattoCaccia::Tipo::traccia_creduta || f.tipo == FattoCaccia::Tipo::messaggio_perso || f.tipo == FattoCaccia::Tipo::messaggio_arrivato) {
            std::string chi;
            if (calendario_)
                for (const VoloCalendario& v : calendario_->voli())
                    if (1000 + v.coda == f.id_vero) chi = mostra(v.nominativo);
            const char* porta = f.tipo == FattoCaccia::Tipo::traccia_creduta ? "Porta 2" : f.tipo == FattoCaccia::Tipo::messaggio_perso ? "Porta 3" : "Porta 3 chiusa";
            porte_viste_.push_back(std::string(porta) + " (" + d_ora(f.t) + "): " + f.chi + ", " + (chi.empty() ? std::string("un volo civile") : chi) + ": " + f.testo + ".");
        }
        if (f.id_vero != 1) continue;
        // 0.89: chi l'ha visto da vicino, chi gli ha sparato (la prova della difesa e il compito «non essere visto»)
        if (regole_.firma_089) {
            const bool vede = f.tipo == FattoCaccia::Tipo::in_vista || f.tipo == FattoCaccia::Tipo::identificato || f.tipo == FattoCaccia::Tipo::tipo_notte || f.tipo == FattoCaccia::Tipo::foto_sotto;
            bool elicottero = false;
            for (const auto& c : reazione_->caccia())
                if (c->nominativo == f.chi && calendario_) elicottero = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].elicottero;
            // vedere non è identificare: lo è stargli accanto e fotografarlo (l'identificazione del nodo 53, la foto del ventre, la sagoma di notte)
            const bool identifica = f.tipo == FattoCaccia::Tipo::identificato || f.tipo == FattoCaccia::Tipo::tipo_notte || f.tipo == FattoCaccia::Tipo::foto_sotto;
            if (vede) firma_avvistamento(f.t, f.chi, elicottero ? 1 : 2, f.tipo == FattoCaccia::Tipo::in_vista ? "a vista, " + f.testo : "da vicino, " + f.testo, 0.0);
            if (identifica && reazione_->del_patto(f.chi)) firma_identificato(f.t, f.chi, elicottero ? "l'elicottero" : "il caccia");
            if ((f.tipo == FattoCaccia::Tipo::fuoco || f.tipo == FattoCaccia::Tipo::colpito) && reazione_->del_patto(f.chi)) firma_sparato(f.t, f.chi);
        }
        // chi l'ha fatto ha una prova: la sua. Dossier 23 §4.8
        {
            const bool patto = reazione_->del_patto(f.chi);
            const ParteProva chi = patto ? ParteProva::patto : ParteProva::nato;
            const std::string pre = patto ? "est_" : "";
            switch (f.tipo) {
                case FattoCaccia::Tipo::ordine: prove_.aggiungi(2, chi, f.t, pre + "caccia:ordine", f.testo); break;
                case FattoCaccia::Tipo::radar: prove_.aggiungi(3, chi, f.t, pre + "caccia:radar", f.testo); break;
                case FattoCaccia::Tipo::in_vista: prove_.aggiungi(1, chi, f.t, pre + "occhi:caccia", f.chi + " " + f.testo); break;
                case FattoCaccia::Tipo::identificato:
                    prove_.aggiungi(6, chi, f.t, pre + "foto:caccia", f.chi + " " + f.testo);
                    prove_.aggiungi(7, chi, f.t, pre + "sagoma:caccia", "una forma da vicino");
                    break;
                case FattoCaccia::Tipo::razzi: case FattoCaccia::Tipo::raffica: case FattoCaccia::Tipo::fuoco: case FattoCaccia::Tipo::colpito: case FattoCaccia::Tipo::sam_lancio:
                    prove_.aggiungi(6, ParteProva::patto, f.t, "spari:gun camera", "il film di chi ha sparato");
                    break;
                case FattoCaccia::Tipo::sam_radar: prove_.aggiungi(3, ParteProva::patto, f.t, "est_caccia:sam", f.chi + " " + f.testo); break;
                // 0.84.1 (S10): di notte solo una sagoma, ed è poco; la fotografia del ventre; le luci accese per rispondere; il verbale nel fascicolo
                case FattoCaccia::Tipo::tipo_notte: prove_.aggiungi(3, chi, f.t, pre + "occhi:caccia:notte", f.chi + ": di notte, una sagoma e delle luci"); break;
                case FattoCaccia::Tipo::foto_sotto: prove_.aggiungi(6, chi, f.t, pre + "foto:caccia:ventre", f.chi + " " + f.testo); break;
                case FattoCaccia::Tipo::risposta_luci: prove_.aggiungi(patto ? 2 : 4, chi, f.t, pre + "segnali:luci", f.chi + " " + f.testo); break;
                // 0.84.2: la voce sul canale di soccorso, sentita dal caccia della NATO che gli sta accanto (PROPOSTA DI GIOCO: come le luci)
                case FattoCaccia::Tipo::risposta_radio: prove_.aggiungi(4, chi, f.t, pre + "segnali:radio", f.chi + " " + f.testo); break;
                case FattoCaccia::Tipo::a_terra:
                    if (patto) prove_.aggiungi(4, ParteProva::patto, f.t, "est_segnali:verbale", "il verbale dell'intercettazione nel fascicolo: chi ha visto che cosa, e su quale campo");
                    break;
                default: break;
            }
        }
        // quel che si vede dalla cabina
        const auto& s = aereo_.stato();
        const auto avanti = aereo_.verso_mondo({1, 0, 0});
        // 0.84.1: quel che dalla cabina non si vede non si annota (un caccia nel lato cieco; una raffica di notte senza traccianti)
        if (f.tipo == FattoCaccia::Tipo::segnale && f.visibile && !f.cabina.empty()) annota(f.cabina);
        if (f.tipo == FattoCaccia::Tipo::richiamo) auth_.riconosciuto_a_vista(t);   // la terra ha trovato chi sa: per mezz'ora è dei nostri, anche per i SAM
        if ((f.tipo == FattoCaccia::Tipo::razzi || f.tipo == FattoCaccia::Tipo::raffica) && f.visibile) {
            annota(f.tipo == FattoCaccia::Tipo::razzi ? "RAZZI DAVANTI A NOI" : "TRACCIANTI DAVANTI A NOI");
            effetti_.esplosione(s.x + avanti[0] * 250.0, s.y + avanti[1] * 250.0, s.z + avanti[2] * 250.0, 1.5, false);
        }
        // 0.84.2: solo se il pilota può saperlo, cioè se quel caccia lui lo vede (prima compariva sempre, anche col caccia a 5 km dietro le spalle)
        if (f.tipo == FattoCaccia::Tipo::in_vista && (!regole_.segnali_0842 || !segnali_attivi() || f.visibile)) annota("UN CACCIA CI HA VISTO");
        if (f.tipo == FattoCaccia::Tipo::sam_lancio) annota("LANCIO DI MISSILE");
        if (f.tipo == FattoCaccia::Tipo::sam_mancato || f.tipo == FattoCaccia::Tipo::sam_colpito) {
            const double scarto = f.tipo == FattoCaccia::Tipo::sam_colpito ? 30.0 : 150.0;
            effetti_.esplosione(s.x + scarto, s.y - scarto / 2.0, s.z + scarto / 3.0, 4.0, false);
        }
    }
    reazione_->fatti().clear();
    // Colpito: nessuna balistica, un esito, e i danni sono quelli di sempre
    if (const int n = reazione_->colpi(); n > 0 && regole_.danni < 2)
        for (int i = 0; i < n; ++i) {
            ++danni_;
            const int prima = sistemi_.colpi();
            constexpr double SCOPPIO_EQUIVALENTE_M = 50.0;   // STIMA: quanti colpi arrivano ai sistemi
            sistemi_.scoppio(SCOPPIO_EQUIVALENTE_M, aereo_);
            if (regole_.guasti_avionica) {
                avionica_.colpi(sistemi_.colpi() - prima);
                radio_colpi(sistemi_.colpi() - prima);
                if (radar_c_e()) radar_colpi(sistemi_.colpi() - prima);
                configurazione_colpi(sistemi_.colpi() - prima);
            }
            struttura_colpi(sistemi_.colpi() - prima);
            annota("COLPITI DAL CANNONE");
        }
    etere_prepara();
    if (etere_) {
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        for (const FraseCaccia& f : reazione_->frasi()) etere_->parla(f.canale, f.da_terra, t_s, f.x, f.y, f.z, f.testo, f.evento);
    }
    reazione_->frasi().clear();
    // l'urto: anche con loro. Nessun dado
    if (regole_.schianto && !schianto_) {
        const auto& s = aereo_.stato();
        for (const auto& c : reazione_->caccia()) {
            if (c->fase == ReazioneAerea::Fase::in_attesa) continue;
            if (std::hypot(std::hypot(c->x - s.x, c->y - s.y), c->z - s.z) < 12.0) {
                schianto_ = true;
                collisione_con_ = c->nominativo;
                effetti_.esplosione(s.x, s.y, s.z, 20.0, false);
                annota("COLLISIONE CON " + c->nominativo);
                fatti_cielo_.push_back({FattoCielo::Tipo::incontro, t, "Collisione", "con " + c->nominativo + ": non si può più negare niente", 1});
                break;
            }
        }
    }
}

void VoloProva::quadri_passo(double t, double dt) {
    if (centri_.empty()) {
        // i centri e i loro radar nascono col volo: stessi numeri a ogni ripartenza. Il primo è quello NATO, con i radar della difesa
        const std::uint64_t seme = difesa_->seme();
        const auto nostro_ovest = [this](double x, double y) { return !calendario_->a_est(x, y); };
        const auto nostro_est = [this](double x, double y) { return calendario_->a_est(x, y); };
        const std::string nome_nato = difesa_->ha_centro() ? difesa_->nome_centro() : std::string("CRC");
        centri_.push_back(std::make_unique<CentroCielo>(CentroCielo{QuadroRadar(nome_nato, true, seme + 1, false, nostro_ovest), {}, Controllore(nome_nato, true, seme + 1), false}));
        for (const auto& e : difesa_->elementi())
            if (e.radar >= 0 && (e.ruolo == "par" || e.ruolo == "cwar" || e.ruolo == "tps43e")) centri_.front()->radar.push_back(difesa_->radar()[static_cast<std::size_t>(e.radar)].get());
        difesa_->falsi_radar(true);
        std::uint64_t quale = 2;
        for (const CentroRete& c : calendario_->centri()) {
            centri_.push_back(std::make_unique<CentroCielo>(CentroCielo{QuadroRadar(c.nome, c.militare, seme + quale, c.est, c.est ? std::function<bool(double, double)>(nostro_est) : std::function<bool(double, double)>(nostro_ovest)), {}, Controllore(c.nome, c.militare, seme + quale), c.est}));
            // 0.94 (regola civili_094): i segni con cui l'est spiega un'eco che non risponde
            if (c.est) centri_.back()->quadro.segni_patto(regole_.civili_094, segni_civili_.patto_quota_m, segni_civili_.un_piano_un_eco);
            // 0.102.1 (regola controllore_01021): il centro civile dell'ovest riconosce il volo noto che ha perso la risposta
            if (!c.est && !c.militare) centri_.back()->quadro.noti_senza_risposta(regole_.controllore_01021);
            ++quale;
            for (const RadarCivile& r : calendario_->radar_civili())
                if (r.centro == c.nome) {
                    DatiRadar d = DatiRadar::carica(dati_ + "/radar/" + r.file + ".toml");
                    // 0.101.1 (regola radar_01011, D85): l'interrogatore della stazione, se la rete lo dice (Cottbus: il secondario sovietico)
                    if (regole_.radar_01011 && (parti_01011_ & 1) && !r.interrogatore.empty()) d.interrogatore_sovietico = r.interrogatore == "sovietico";
                    radar_civili_.push_back(std::make_unique<Radar>(std::move(d), 9000 + static_cast<int>(radar_civili_.size()), r.x, r.y, r.z));
                    radar_civili_.back()->falsi(true);
                    centri_.back()->radar.push_back(radar_civili_.back().get());
                }
        }
        applica_qualita();   // 0.92: la qualità di ciascuna parte ai quadri e ai controllori (di linea a regola spenta)
    }
    for (auto& r : radar_civili_) r->passo(t, dt, bersagli_cielo_, firma_, terreno_, difesa_->seme());
    if (passi_ % 60 != 0) return;
    // una volta al secondo: i quadri, e chi li guarda. Le deviazioni tornano nel calendario, così il volo è dove dice il disegno
    const double ora = std::fmod(cielo_ora0_ + static_cast<double>(passi_) / 216000.0, 24.0);
    const int settimana = ((cielo_giorno_ + 2) % 7 + 7) % 7;
    const bool in_sala = settimana != 0 && settimana != 6 && ora >= 6.75 && sole_el_ > 0.0;   // dossier 23 §1.8: 06:45Z–SS+30, solo feriali, 1972
    for (auto& c : centri_) {
        if (&c == &centri_.front() && !awacs_.empty()) {
            // il quadro NATO ha anche l'E-3: Link 11 (dossier 04 §3.1)
            std::vector<const Radar*> tutti = c->radar;
            for (const Radar* r : radar_awacs_accesi()) tutti.push_back(r);
            c->quadro.aggiorna(t, tutti, piani_cielo_);
        } else {
            c->quadro.aggiorna(t, c->radar, piani_cielo_);
        }
        c->controllore.passo(t, 1.0, c->quadro, in_sala);
        for (FattoCielo& f : c->controllore.fatti()) fatti_cielo_.push_back(std::move(f));
        c->controllore.fatti().clear();
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        for (const Deviazione& d : c->controllore.deviazioni())
        {
            // l'ordine va per radio: il volo vira quando l'ha ripetuto. Chi non è su una frequenza nostra vira da solo
            etere_prepara();
            if (!etere_ || !etere_->deviazione(d.nominativo, t_s, d.verso_gradi, d.durata_s, d.ignoto, d.eco_x, d.eco_y, d.per_chi))
                if (calendario_->devia(d.nominativo, t_s, d.verso_gradi, d.durata_s)) calendario_toccato_ = true;
        }
        c->controllore.deviazioni().clear();
        // la chiamata ai militari: all'ovest allerta la difesa. All'est, per ora, resta un fatto
        if (c->controllore.chiamata_arrivata(t) && !c->est) {
            difesa_->allerta_da_fuori(t);
            appello_previsto(t);
        }
    }
    // 0.102 (regola rete_102): l'identità che il centro NATO dà a ogni sua traccia scende alle batterie. Amico: correlata con un piano o con una
    // risposta (anche un VFR che risponde). Le tracce che il centro trova nel primo minuto del volo le conosceva già: il mondo c'era prima
    if (regole_.rete_102 && !centri_.empty()) {
        constexpr double GIA_NOTE_S = 60.0;   // STIMA: il tempo perché i radar del centro aprano le tracce di chi è già in aria
        const QuadroRadar& q = centri_.front()->quadro;
        std::vector<IdentitaCentro> identita;
        identita.reserve(q.tracce().size());
        for (const TracciaQuadro& k : q.tracce()) {
            const bool nota = k.stato == Correlazione::in_corso && k.t_prima <= GIA_NOTE_S && q.ha_un_piano(k, piani_cielo_);
            identita.push_back({k.id_vero, k.stato == Correlazione::correlata || k.stato == Correlazione::vfr || nota, k.t_prima <= GIA_NOTE_S});
        }
        difesa_->identita_dal_centro(t, identita);
    }
    etere_passo((cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0, t);
    reazione_sospetti(t);
    prove_passo(t);
    if (regole_.errore_095) errore_passo(t);   // 0.95
    if (regole_.fascicolo_096) fascicolo_passo(t);   // 0.96: a regola spenta niente
}

void VoloProva::caduti_passo() {
    // Chi è caduto arriva al suolo: lo scoppio, il fuoco, e il mondo lo sente. STIMA: l'energia del carburante rimasto, una tonnellata e mezza di tritolo
    constexpr double SCOPPIO_KG = 1500.0, FUOCO_S = 3600.0;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const auto& voli = calendario_->voli();
    for (std::size_t i = 0; i < voli.size(); ++i) {
        const VoloCalendario& v = voli[i];
        if (!v.colpito || v.t_arrivo <= v.t_colpito || t_s < v.t_arrivo || !caduti_visti_.insert(static_cast<int>(i)).second) continue;
        const auto& q = v.punti.back();
        effetti_.esplosione(q.x, q.y, q.z, 30.0, false);
        accendi_fuoco(q.x, q.y, q.z, FUOCO_S);
        colpo_mondo(q.x, q.y, q.z, SCOPPIO_KG);
        fatti_cielo_.push_back({FattoCielo::Tipo::incontro, static_cast<double>(passi_) / 60.0, "Relitto", v.nominativo + " al suolo", 1});
    }
}

void VoloProva::cielo_incontri(double) {
    const auto& s = aereo_.stato();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0, t = static_cast<double>(passi_) / 60.0;
    const auto avanti = aereo_.verso_mondo({1, 0, 0}), destra = aereo_.verso_mondo({0, 1, 0}), giu = aereo_.verso_mondo({0, 0, 1});
    double aria_x = 0.0, aria_y = 0.0, aria_z = 0.0, diff_ali = 0.0;
    constexpr double SEMIAPERTURA_PRIZRAK = 7.0, ALTO_M = 10.0, QUASI_M = 300.0, VICINO_SCIA_M = 60000.0, SCIA_VITA_S = 170.0, SCIA_SCENDE_MS = 2.0, SCIA_FERMA_M = 275.0, SCIA_RAGGIO_M = 300.0, VISTA_GIORNO_M = 1500.0, VISTA_NOTTE_M = 300.0;
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size(); ++n) {
        const VoloCalendario& v = voli[n];
        if (!v.attivo(t_s)) continue;
        const PosaVolo p = posa_volo(static_cast<int>(n), t_s, false);
        if (p.a_terra || v.colpito) continue;
        const TipoAereo& tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)];
        const double oriz = std::hypot(p.x - s.x, p.y - s.y), su = p.z - s.z;
        if (oriz > VICINO_SCIA_M) continue;
        // 0.90 (regola rifornimento_090; docs/11 §6.3): la cisterna ti aspetta. Per lei l'urto è per volumi, e niente quasi incontro, niente
        // «chi vola può vederti» (né scansa né lo riferisce), niente scia sentita dentro i 300 m. Per tutti gli altri voli resta tutto com'era
        const bool cisterna = regole_.rifornimento_090 && v.missione == "RIFORNIMENTO" && v.coda == calendario_->cisterna().coda;
        // L'urto: nessun dado (dossier 23 §8.4)
        if (regole_.schianto && !schianto_ && (cisterna ? oriz < 60.0 && std::abs(su) < 30.0 && urto_cisterna(p) : oriz < tipo.apertura_m / 2.0 + SEMIAPERTURA_PRIZRAK && std::abs(su) < ALTO_M)) {
            schianto_ = true;
            collisione_con_ = v.nominativo;
            effetti_.esplosione(s.x, s.y, s.z, 20.0, false);
            annota("COLLISIONE CON " + v.nominativo);
            segna("COLLISIONE");
            fatti_cielo_.push_back({FattoCielo::Tipo::incontro, t, "Collisione", "con " + v.nominativo + ": non si può più negare niente", 1});
            calendario_->colpito(std::string(v.nominativo), t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
            calendario_toccato_ = true;
            break;
        }
        if (cisterna && std::hypot(oriz, su) < QUASI_M) continue;
        // Il quasi incontro: te lo segna il debriefing. Dossier 23 §6.8
        if (std::hypot(oriz, su) < QUASI_M && incontri_visti_.insert(v.coda).second)
            fatti_cielo_.push_back({FattoCielo::Tipo::incontro, t, "Vicino", "a " + std::to_string(static_cast<int>(std::hypot(oriz, su))) + " m da " + v.nominativo, 1});
        // Chi vola può vederti: di giorno da lontano, di notte a luci spente da pochissimo, e solo se ti stai avvicinando. Allora scansa, dopo il tempo di capire, e lo dice al controllore. Dossier 23 §6.8, §6.10, STIMA
        if (!cisterna) {
            // Le luci di navigazione si vedono più di quelle di formazione, fioche: forti come di giorno, deboli come la formazione (STIMA). Fino alla 0.72.5 contava solo la formazione
            const bool nav = regole_.correzioni_072 && luci_nav_ > 0;
            const bool si_vede = sole_el_ > 0.0 || luci_formazione_ || nav;
            const double pr = p.prua * G, avanti_x = std::sin(pr), avanti_y = std::cos(pr);
            const double rx = s.x - p.x, ry = s.y - p.y, chiude = rx * (avanti_x * p.velocita - s.u * avanti[0]) + ry * (avanti_y * p.velocita - s.u * avanti[1]);
            if (std::hypot(oriz, su) < (si_vede ? VISTA_GIORNO_M : VISTA_NOTTE_M) && chiude > 0.0 && avvistati_.insert(v.coda).second) {
                const double vede = sole_el_ > 0.0 || (nav && luci_nav_ == 2) ? 0.7 : luci_formazione_ || nav ? 0.5 : 0.1;
                const std::uint64_t z = (difesa_->seme() ^ (static_cast<std::uint64_t>(v.coda) << 16)) * 0x9E3779B97F4A7C15ull;
                if (static_cast<double>((z ^ (z >> 29)) >> 40) * 0x1.0p-24 < vede) {
                    // 0.89: per il compito «non essere visto», chi e come (nessuna estrazione nuova: è quella di sempre)
                    if (regole_.firma_089)
                        firma_avvistamento(t, v.nominativo, tipo.elicottero ? 1 : v.genere == GenereVolo::militare ? 2 : 0, sole_el_ > 0.0 ? "a vista, di giorno" : nav || luci_formazione_ ? "a vista, le luci" : "a vista, da vicino",
                                           std::hypot(oriz, su));
                    const double capisce = 5.0 + 7.0 * static_cast<double>((z ^ (z >> 13)) & 0xFFFF) / 65536.0;   // FAA, AC 90-48: fino a 12,5 s
                    // dalla parte opposta a dove ti ha visto
                    if (voli_vivi_) voli_vivi_->evita(static_cast<int>(n), avanti_x * ry - avanti_y * rx > 0.0 ? 1.0 : -1.0, t_s + capisce, t_s + capisce + 20.0);
                    for (auto& c : centri_)
                        if (!c->quadro.nome().empty() && c->est == calendario_->a_est(p.x, p.y) && &c != &centri_.front()) {
                            c->controllore.rapporto(t, v.nominativo, 1);
                            etere_prepara();
                            if (etere_) etere_->rapporto(v.nominativo, t_s, s.x - p.x, s.y - p.y, s.z - p.z, sole_el_ <= 0.0 && !luci_formazione_ && !nav);
                            break;
                        }
                }
            }
        }
        // La scia: due vortici che scendono dietro di lui. Γ = W/(ρV·π/4·b), sentita a ogni istante da chi ci entra: dossier 23 §6.11
        if (su < -100.0) continue;
        const double massa_n = tipo.massa_kg * 9.80665, rho = 1.225 * std::exp(-p.z / 8500.0), h0 = std::numbers::pi / 8.0 * tipo.apertura_m;
        for (double tau = 5.0; tau < SCIA_VITA_S; tau += 5.0) {
            if (t_s - tau < v.t_stacco) break;
            const PosaVolo q = v.posa(t_s - tau);
            if (q.a_terra) break;
            const double pr = q.prua * G, ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
            const double rx = s.x - q.x, ry = s.y - q.y;
            if (std::abs(rx * ax + ry * ay) > q.velocita * 2.5 + 20.0) continue;
            const double lato = rx * dx + ry * dy, sopra = s.z - (q.z - std::min(SCIA_SCENDE_MS * tau, SCIA_FERMA_M));
            if (std::hypot(lato, sopra) > SCIA_RAGGIO_M) continue;
            const double gamma = massa_n / (rho * std::max(q.velocita, 50.0) * std::numbers::pi / 4.0 * tipo.apertura_m) * (1.0 - tau / SCIA_VITA_S);
            // la velocità di un punto: i due vortici, col nucleo di 2 m. In mezzo l'aria scende
            const auto campo = [&](double y, double z, double& uy, double& uz) {
                const double r_d = std::max((y - h0) * (y - h0) + z * z, 4.0), r_s = std::max((y + h0) * (y + h0) + z * z, 4.0), k = gamma / (2.0 * std::numbers::pi);
                uz = k * ((y - h0) / r_d - (y + h0) / r_s);
                uy = k * (z / r_s - z / r_d);
            };
            double uy = 0.0, uz = 0.0;
            campo(lato, sopra, uy, uz);
            aria_x += dx * uy, aria_y += dy * uy, aria_z += uz;
            // una semiala e l'altra: lungo l'asse a destra dell'aereo, a un quarto d'apertura
            const double quarto = SEMIAPERTURA_PRIZRAK / 2.0, de = destra[0] * dx + destra[1] * dy, dz = destra[2];
            double uy_d = 0.0, uz_d = 0.0, uy_s = 0.0, uz_s = 0.0;
            campo(lato + de * quarto, sopra + dz * quarto, uy_d, uz_d);
            campo(lato - de * quarto, sopra - dz * quarto, uy_s, uz_s);
            diff_ali += uz_d - uz_s;
            if (std::hypot(uy, uz) > 5.0 && scie_sentite_.insert(v.coda).second) fatti_cielo_.push_back({FattoCielo::Tipo::incontro, t, "Scia", "di " + v.nominativo, 1});
            break;
        }
    }
    aereo_.scia(aria_x * avanti[0] + aria_y * avanti[1] + aria_z * avanti[2], aria_x * destra[0] + aria_y * destra[1] + aria_z * destra[2], aria_x * giu[0] + aria_y * giu[1] + aria_z * giu[2], diff_ali);
}

void VoloProva::voli_nel_cielo(const Camera& cam, double temperatura) {
    voli_istanze_.clear();
    voli_puntini_.clear();
    voli_luci_.clear();
    if (!prepara_calendario()) return;
    if (modelli_voli_.empty()) modelli_voli_.resize(calendario_->tipi().size());
    // i piazzali: una volta, e si disegnano solo quelli a portata
    if (!piazzali_pronti_) {
        piazzali_pronti_ = true;
        modello_piazzale_ = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/piazzale_tratto.toml"));
        modello_raccordo_ = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/raccordo_tratto.toml"));
        for (int a = 0; a < static_cast<int>(calendario_->aeroporti().size()); ++a)
            for (const auto& k : calendario_->tratti_piazzale(a)) {
                Istanza i;
                i.modello = k.raccordo ? modello_raccordo_.get() : modello_piazzale_.get();
                i.x = k.x, i.y = k.y, i.z = k.z - 0.8, i.prua = k.prua;
                tutti_piazzali_.push_back(std::move(i));
            }
    }
    voli_piazzali_.clear();
    for (const Istanza& i : tutti_piazzali_)
        if (norma(V3{i.x, i.y, i.z} - cam.pos()) < il_.visibilita) voli_piazzali_.push_back(i);
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const bool termica = temperatura != 0.0, notte = sole_el_ < 3.0;   // col buio e col crepuscolo le luci si vedono
    const V3 occhio = cam.pos();
    constexpr double PX_MODELLO = 3.0;
    constexpr auto ROSSO = static_cast<std::uint8_t>(blocco::SPIE + 2), VERDE = static_cast<std::uint8_t>(blocco::SPIE + 10), BIANCO = static_cast<std::uint8_t>(blocco::SPIE + 14);
    const auto colore_lontano = static_cast<std::uint8_t>(blocco::NERI + 5);
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size(); ++n) {
        const VoloCalendario& v = voli[n];
        // fra un volo e l'altro resta alla sua piazzola, spento
        const bool fermo = !v.colpito && v.atterra && t_s >= v.t_arrivo && t_s < v.fermo_fino;
        if (!v.attivo(t_s) && !fermo) continue;
        const PosaVolo p = fermo ? v.posa(v.t_arrivo) : posa_volo(static_cast<int>(n), t_s, true);
        const double d = norma(V3{p.x, p.y, p.z} - occhio);
        if (d > il_.visibilita * 2.0) continue;
        auto& m = modelli_voli_[static_cast<std::size_t>(v.tipo)];
        if (!m) m = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/" + calendario_->tipi()[static_cast<std::size_t>(v.tipo)].modello + ".toml"));
        const double raggio = m->raggio;
        if (d < il_.visibilita || termica) {
            if (cam.focale() * raggio * 2.0 / std::max(d, 1.0) >= PX_MODELLO) {
                Istanza i;
                i.modello = m.get();
                i.x = p.x, i.y = p.y, i.z = p.z;
                i.prua = p.prua, i.beccheggio = p.beccheggio, i.rollio = p.rollio;
                // STIME: l'aria fredda in quota, e i motori (dossier 07 §6.4)
                if (termica) i.temperatura = temperatura - 0.0065 * p.z, i.caldo = 40.0;
                voli_istanze_.push_back(std::move(i));
            } else if (!notte || termica) {
                PuntinoMondo q;
                q.x = p.x, q.y = p.y, q.z = p.z;
                q.alto = static_cast<float>(raggio * 0.25), q.largo = static_cast<float>(raggio * 1.2);
                q.colore = colore_lontano;
                voli_puntini_.push_back(q);
            }
        }
        if (!notte || termica || fermo) continue;
        // Le luci: rossa a sinistra, verde a destra, bianca in coda, il lampeggiante rosso e gli strobo, e il faro sotto i 10 000 piedi. Ciascun aereo col suo ritmo
        const double pr = p.prua * G, ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
        const auto luce = [&](double av, double de, double su, std::uint8_t colore, int lato) {
            voli_luci_.push_back({static_cast<float>(p.x + ax * av + dx * de), static_cast<float>(p.y + ay * av + dy * de), static_cast<float>(p.z + su), colore, static_cast<std::uint8_t>(lato)});
        };
        // 0.91 (regola rifornimento_091; docs/11 §7.1, §7.4): la cisterna a luci minime ha il fanale bianco di coda e basta (il contenitore lo
        // disegna il cestello); nella variante di guerra solo il contenitore
        if (static_cast<int>(n) == calendario_->indice_cisterna() && luci_cisterna() > 0) {
            if (luci_cisterna() == 1) luce(-raggio, 0.0, 2.0, BIANCO, 1);
            continue;
        }
        const double apertura = raggio * 0.85, fase = static_cast<double>(v.coda) * 0.37;
        luce(0.0, -apertura, 0.0, ROSSO, 1);
        luce(0.0, apertura, 0.0, VERDE, 1);
        luce(-raggio, 0.0, 2.0, BIANCO, 1);
        const int vicino = d < 8000.0 ? 2 : 1;
        if (std::fmod(t_s + fase, 1.1) < 0.18) luce(0.0, 0.0, raggio * 0.2, ROSSO, vicino);
        if (!p.a_terra && std::fmod(t_s + fase * 1.7, 1.4) < 0.08) {
            luce(0.0, -apertura, 0.0, BIANCO, vicino);
            luce(0.0, apertura, 0.0, BIANCO, vicino);
        }
        if (p.faro) luce(raggio, 0.0, -1.0, BIANCO, d < 15000.0 ? 2 : 1);
    }
    // i SAM d'armata, sul posto
    if (reazione_ && !patto_) {   // 0.84: con le difese del Patto vere i pezzi li disegna chi li ha (i Krug di Gotha, per il 1986, non ci sono più)
        for (const SitoSam& s : reazione_->sam()) {
            if (norma(V3{s.x, s.y, s.z} - occhio) > il_.visibilita) continue;
            double scosta = 0.0;
            for (const std::string& nome : s.modelli) {
                auto& m = modelli_sam_[nome];
                if (!m) m = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/" + nome + ".toml"));
                Istanza i;
                i.modello = m.get();
                i.x = s.x + scosta, i.y = s.y, i.z = terreno_.quota(s.x + scosta, s.y);
                if (termica) i.temperatura = temperatura, i.caldo = 15.0;
                voli_istanze_.push_back(std::move(i));
                scosta += 60.0;
            }
        }
    }
    // i caccia d'allarme: dalla pista a quando rientrano
    if (reazione_)
        for (const auto& c : reazione_->caccia()) {
            const double d = norma(V3{c->x, c->y, c->z} - occhio);
            if (d > il_.visibilita) continue;
            auto& m = modelli_voli_[static_cast<std::size_t>(c->tipo)];
            if (!m) m = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/" + calendario_->tipi()[static_cast<std::size_t>(c->tipo)].modello + ".toml"));
            Istanza i;
            i.modello = m.get();
            i.x = c->x, i.y = c->y, i.z = c->z;
            i.prua = c->prua, i.beccheggio = c->beccheggio, i.rollio = c->rollio + c->rollio_gesto;   // 0.84.1: il dondolio della serie 1 (solo disegno)
            if (termica) i.temperatura = temperatura - 0.0065 * c->z, i.caldo = 60.0;
            voli_istanze_.push_back(std::move(i));
            if (c->carrello) {
                // 0.84.1, serie 3: il carrello giù. I modelli degli aerei del mondo non l'hanno: tre gambe con le ruote, uguali per tutti (solo disegno)
                if (!modello_carrello_) modello_carrello_ = std::make_unique<Modello>(Modello::carica(dati_ + "/modelli/carrello_caccia.toml"));
                Istanza g = voli_istanze_.back();
                g.modello = modello_carrello_.get();
                voli_istanze_.push_back(std::move(g));
            }
        }
}

void VoloProva::disegna_mondo(Tela& t, const Camera& cam) {
    luci_della_scena();
    resa_->disegna(t, cam, il_);
    mondo_sul_suolo(t, cam, il_.visibilita, 0.0);
    if (il_.ombre_modelli > 0.0) {
        if (difesa_) resa_->disegna_ombre(t, cam, difesa_->istanze());
        if (!esche_istanze_.empty()) resa_->disegna_ombre(t, cam, esche_istanze_);   // 0.97
        if (colonne_) resa_->disegna_ombre(t, cam, colonne_->istanze());
        resa_->disegna_ombre(t, cam, istanze_luoghi());
        if (!squadre_vive_.empty()) resa_->disegna_ombre(t, cam, squadre_vive_);
        resa_->disegna_ombre(t, cam, scena_mondo_.vicini);
    }
    mondo_modelli(t, cam, 0.0);
    if (!istanze_celle_.empty()) resa_->disegna_istanze(t, cam, istanze_celle_, 0.0);
    if (difesa_) resa_->disegna_istanze(t, cam, difesa_->istanze(), static_cast<double>(passi_) / 60.0);
    if (!esche_istanze_.empty()) resa_->disegna_istanze(t, cam, esche_istanze_, 0.0);   // 0.97: le esche, ferme
    if (colonne_) resa_->disegna_istanze(t, cam, colonne_->istanze(), static_cast<double>(passi_) / 60.0);
    if (nato_ && !nato_->istanze().empty()) resa_->disegna_istanze(t, cam, nato_->istanze(), static_cast<double>(passi_) / 60.0);   // 0.82
    if (patto_ && !patto_->armi().istanze().empty()) resa_->disegna_istanze(t, cam, patto_->armi().istanze(), static_cast<double>(passi_) / 60.0);   // 0.84
    resa_->disegna_istanze(t, cam, istanze_luoghi(), static_cast<double>(passi_) / 60.0);
    if (!squadre_vive_.empty()) resa_->disegna_istanze(t, cam, squadre_vive_, static_cast<double>(passi_) / 60.0);
    disegna_sonda_dalla_cabina(t, cam);   // 0.90
    disegna_cestello(t, cam);             // 0.90.1
    if (!luci_ora_.empty()) resa_->disegna_luci(t, cam, luci_ora_);
    resa_->disegna_particelle(t, cam, effetti_.particelle());
}

void VoloProva::disegna_mondo_dietro_vetro(Tela& t, const Camera& cam) {
    // il film del tettuccio: di notte l'occhio non ha luce da perdere. Di giorno si adatta, e non si tocca
    if (!notte_) {
        disegna_mondo(t, cam);
        return;
    }
    // La lampada rossa accesa, o spenta da poco, costa l'occhio: un quarto della luce, e torna in due minuti. STIMA: il dossier 07 §5.3 dice che l'adattamento pieno vuole 20–30 min, e che è la luce bianca ad azzerarlo
    const double spenta = static_cast<double>(passi_ - lampada_spenta_passo_) / 60.0;
    static constexpr double COSTO[4] = {0.25, 0.6, 0.4, 0.25};   // quanto lascia ogni posizione della manopola ROSSA
    static constexpr double COSTO_UV[4] = {1.0, 1.0, 0.9, 0.75};   // l'ultravioletto al massimo: un po' di bagliore dalle scale. STIMA [B]
    const double occhio = (luce_rossa_ > 0 ? COSTO[luce_rossa_] : 0.25 + 0.75 * std::clamp(spenta / 120.0, 0.0, 1.0)) * COSTO_UV[uv_];
    const Illuminazione pieno = il_;
    luce_notte(lux_ * pl_.canopy * occhio, e_luna_ * pl_.canopy * occhio, il_);
    disegna_mondo(t, cam);
    il_ = pieno;
}

void VoloProva::riflessi_tettuccio(Tela& t, const Rettangolo& mondo) {
    // Di notte il vetro davanti riflette quel che è acceso sul pannello: gli MFD compaiono rovesciati e fiochi, sopra il loro posto. Sul buio si vedono, su un terreno chiaro no. Con la lampada, un velo rosso
    if (!notte_ || mondo.w <= 0 || (vista_ != "frontale" && vista_ != "basso")) return;
    const auto fantasma = [&](const Rettangolo& q, std::uint8_t colore, int densita) {
        const int alto = mondo.y + mondo.h;
        for (int y = std::max(alto - q.h * 3 / 4, mondo.y); y < alto; ++y) {
            std::uint8_t* riga = t.riga(y);
            for (int x = std::max(q.x + q.w / 8, mondo.x); x < std::min(q.x + q.w - q.w / 8, mondo.x + mondo.w); ++x)
                if (BAYER4[y & 3][x & 3] < densita && luminanza_[riga[x]] < 0.18) riga[x] = colore;
        }
    };
    if (avionica_.funziona(Avionica::mfd_sinistro)) fantasma(cockpit_.interno(vista_, "mfd_s"), static_cast<std::uint8_t>(blocco::HUD + 2), 2);
    if (avionica_.funziona(Avionica::mfd_destro)) fantasma(cockpit_.interno(vista_, "mfd_d"), static_cast<std::uint8_t>(blocco::AMBRA + 2), 2);
    if (luce_rossa_ > 0)
        for (int y = mondo.y; y < mondo.y + mondo.h; ++y) {
            std::uint8_t* riga = t.riga(y);
            for (int x = mondo.x; x < mondo.x + mondo.w; ++x)
                if (BAYER4[y & 3][x & 3] < 2 && luminanza_[riga[x]] < 0.12) riga[x] = static_cast<std::uint8_t>(blocco::RISERVATI + 1);
        }
}

void VoloProva::pioggia_sul_vetro(Tela& t, const Rettangolo& mondo) const {
    // Righe corte in diagonale, che cambiano a ogni passo; quante, dai mm/h. Sopra le nubi non piove
    if (meteo_ora_.pioggia_mm_h <= 0.0 || mondo.w <= 0) return;
    double cima = -1e9;
    for (const auto& n : meteo_ora_.strati) cima = std::max(cima, n.base);
    if (aereo_.stato().z > cima) return;
    const int quante = std::min(static_cast<int>(40.0 + 40.0 * meteo_ora_.pioggia_mm_h), 400);
    const auto colore = static_cast<std::uint8_t>(blocco::CEMENTO + (notte_ ? 2 : 6));
    for (int i = 0; i < quante; ++i) {
        std::uint64_t h = (static_cast<std::uint64_t>(i) * 2654435761u) ^ (static_cast<std::uint64_t>(passi_ / 2) * 83492791u);
        h = (h ^ (h >> 13)) * 0x9E3779B97F4A7C15ull;
        const int x = mondo.x + static_cast<int>((h >> 16) % static_cast<std::uint64_t>(mondo.w)), y = mondo.y + static_cast<int>((h >> 40) % static_cast<std::uint64_t>(mondo.h));
        for (int k = 0; k < 5; ++k)
            if (y + k * 2 < mondo.y + mondo.h && x - k >= mondo.x) {
                t.riga(y + k * 2)[x - k] = colore;
                if (y + k * 2 + 1 < mondo.y + mondo.h) t.riga(y + k * 2 + 1)[x - k] = colore;
            }
    }
}

void VoloProva::vetro_appannato(Tela& t, const Rettangolo& mondo) const {
    if (appannato_ <= 0.02 || mondo.w <= 0) return;
    const auto colore = static_cast<std::uint8_t>(blocco::CEMENTO + (notte_ ? 1 : 7));
    const int soglia = static_cast<int>(appannato_ * 12.0);   // di bayer: anche del tutto appannato, qualcosa filtra
    for (int y = mondo.y; y < mondo.y + mondo.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = mondo.x; x < mondo.x + mondo.w; ++x)
            if (BAYER4[y & 3][x & 3] < soglia) riga[x] = colore;
    }
}

void VoloProva::carta_al_buio(Tela& t, const Rettangolo& r) const {
    // La carta è di carta, e di notte è la cabina a illuminarla. L'ultravioletto fa brillare le scale, non il foglio: senza lampada si indovina appena. Con la lampada rossa si legge,
    // ma quel che è stampato in rosso sbiadisce sul foglio: i colori si leggono dal giorno, per il canale rosso quasi solo (STIMA)
    static constexpr double FORZA[4] = {0.3, 0.5, 0.75, 1.0};
    const double forza = FORZA[luce_rossa_];
    std::array<double, 256> v{};
    for (int i = 0; i < 256; ++i) {
        const auto c = pal_giorno_.rgb(i);
        v[static_cast<std::size_t>(i)] = (0.7 * c[0] + 0.15 * c[1] + 0.15 * c[2]) / 255.0 * forza;
    }
    const double cx = r.x + r.w * 0.5, cy = r.y + r.h * 0.45, raggio = std::hypot(r.w * 0.5, r.h * 0.55);
    for (int y = r.y; y < r.y + r.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = r.x; x < r.x + r.w; ++x) {
            // la lampada non illumina uguale: un po' meno verso i bordi
            const double q = v[riga[x]] * (1.0 - 0.45 * std::hypot(x - cx, y - cy) / raggio) * 7.0;
            int g = static_cast<int>(q);
            if ((q - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
            riga[x] = static_cast<std::uint8_t>(blocco::RISERVATI + std::min(g, 7));
        }
    }
}

double VoloProva::caldo_del_sito(const Istanza& i) {
    // Quel che gira scalda: i generatori, e i radar accesi (STIME, dossier 07 §6.4). Terrapieni, bunker, lanciatori e autocarri fermi prendono la temperatura dell'aria e del Sole
    if (!i.modello) return 0.0;
    if (i.relitto) return 10.0;
    const std::string& n = i.modello->nome;
    if (n.find("elettrogeno") != std::string::npos) return 30.0;
    if (n.rfind("AN/", 0) == 0) return 15.0;
    return 0.0;
}

std::vector<Istanza> VoloProva::scaldate(const std::vector<Istanza>& v, ModelloTermico::Materiale m, double caldo, double caldo_relitto) const {
    std::vector<Istanza> o = v;
    const double t = termico_.temperatura(m, cielo_ora_);
    for (Istanza& i : o) {
        i.temperatura = t;
        i.caldo = caldo < 0.0 ? caldo_del_sito(i) : i.relitto ? caldo_relitto : caldo;
    }
    return o;
}

void VoloProva::disegna_termico(Tela& t, const Rettangolo& r, const Camera& cam) {
    // La scena con la temperatura al posto del colore (dossier 10 §2.9), poi 96×64 punti: guadagno automatico media ± 2σ (dossier 07 §6.7), strisce del rivelatore, rumore
    Illuminazione il = il_;
    il.termico = &termica_ora_;
    il.visibilita = 30000.0;
    il.dinamiche.clear();
    il.stelle = il.luna_su = il.sole_disco = il.ombre_rilievo = false;
    il.ombre_modelli = il.rosso = 0.0;
    il.nubi = meteo_ora_.strati;
    resa_->disegna(t, cam, il);
    const double tempo = static_cast<double>(passi_) / 60.0;
    using MT = ModelloTermico;
    const double t_mondo = termico_.temperatura(MT::cemento, cielo_ora_);
    mondo_sul_suolo(t, cam, il.visibilita, t_mondo);
    mondo_modelli(t, cam, t_mondo);
    if (!istanze_celle_.empty()) resa_->disegna_istanze(t, cam, istanze_celle_, 0.0);
    // STIME: un mezzo in marcia 40 K dietro (dossier 07 §6.4), un relitto che ha bruciato 10 K
    if (difesa_) resa_->disegna_istanze(t, cam, scaldate(difesa_->istanze(), MT::lamiera, -1.0, 10.0), tempo);
    if (!esche_istanze_.empty()) resa_->disegna_istanze(t, cam, scaldate(esche_istanze_, MT::lamiera, 0.0, 0.0), 0.0);   // 0.97: fredde, niente generatori (05 §5.4)
    if (colonne_) {
        std::vector<Istanza> mezzi = scaldate(colonne_->istanze(), MT::corazza, 40.0, 10.0);
        resa_->disegna_istanze(t, cam, mezzi, tempo);
    }
    resa_->disegna_istanze(t, cam, scaldate(istanze_luoghi(), MT::cemento, 3.0, 10.0), tempo);
    if (!squadre_vive_.empty()) resa_->disegna_istanze(t, cam, scaldate(squadre_vive_, MT::lamiera, 15.0, 5.0), tempo);
    resa_->disegna_particelle(t, cam, effetti_.particelle());
    constexpr int NX = 96, NY = 64;
    std::array<double, NX * NY> cella{};
    std::array<int, NX * NY> conta{};
    for (int y = r.y; y < r.y + r.h; ++y) {
        const std::uint8_t* riga = t.riga(y);
        const int cy = std::min((y - r.y) * NY / r.h, NY - 1);
        for (int x = r.x; x < r.x + r.w; ++x) {
            const int k = cy * NX + std::min((x - r.x) * NX / r.w, NX - 1);
            cella[static_cast<std::size_t>(k)] += ResaTermica::gradi(riga[x]);
            ++conta[static_cast<std::size_t>(k)];
        }
    }
    const double oltre = std::clamp((ir_uso_s_ - pl_.ir_uso_max) / 60.0, 0.0, 1.0);
    double somma = 0.0, somma2 = 0.0;
    int n = 0;
    for (int k = 0; k < NX * NY; ++k) {
        if (!conta[static_cast<std::size_t>(k)]) continue;
        const std::uint64_t cieca = (static_cast<std::uint64_t>(k) * 2654435761u) ^ (static_cast<std::uint64_t>(passi_ / 2) * 83492791u);
        const std::uint64_t h = (cieca ^ (cieca >> 13)) * 0x9E3779B97F4A7C15ull;
        const std::uint64_t st = (static_cast<std::uint64_t>(k / NX) + 7) * 0x9E3779B97F4A7C15ull;
        // le strisce sono per riga del rivelatore, fisse; il rumore cambia, e col rivelatore caldo copre tutto
        const double q = cella[static_cast<std::size_t>(k)] / conta[static_cast<std::size_t>(k)] + (static_cast<double>((st >> 40) & 0xFF) / 255.0 - 0.5) * pl_.ir_netd_k + (static_cast<double>((h >> 40) & 0xFF) / 255.0 - 0.5) * (pl_.ir_netd_k + oltre * 25.0);
        cella[static_cast<std::size_t>(k)] = q;
        somma += q, somma2 += q * q, ++n;
    }
    const double media = n ? somma / n : 0.0, sigma = n ? std::sqrt(std::max(somma2 / n - media * media, 0.0)) : 1.0;
    // il guadagno non scende sotto una finestra di 4 K: sotto, l'immagine sarebbe solo il rumore
    const double basso = media - 2.0 * std::max(sigma, 1.0), largo = 4.0 * std::max(sigma, 1.0);
    for (int y = r.y; y < r.y + r.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        const int cy = std::min((y - r.y) * NY / r.h, NY - 1);
        for (int x = r.x; x < r.x + r.w; ++x) {
            double chiaro_q = std::clamp((cella[static_cast<std::size_t>(cy * NX + std::min((x - r.x) * NX / r.w, NX - 1))] - basso) / largo, 0.0, 1.0);
            if (ir_nero_caldo_) chiaro_q = 1.0 - chiaro_q;
            const double q = chiaro_q * 7.0;
            int g = static_cast<int>(q);
            if ((q - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
            riga[x] = static_cast<std::uint8_t>(blocco::AMBRA + std::min(g, 7));
        }
    }
}

void VoloProva::disegna_torretta(Tela& t, const Rettangolo& r, const Posa& a, double az, double el) {
    torretta_disegnata_ = true;
    if (!avionica_.funziona(Avionica::mfd_destro)) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI);
        return;
    }
    // 0.77: dopo AGG. ARMA la pagina TV mostra l'immagine del cercatore TV dell'arma, finché non lo si spegne (08 §3.7.1)
    if (pagina_cercatore()) {
        disegna_cercatore(t, r, a);
        return;
    }
    // l'immagine della torretta nel rettangolo r (l'interno dell'MFD destro o la vista sensore): linea di mira dagli
    // assi dell'aereo al mondo, immagine raddrizzata (niente rollio), vidicon ambra a 8 livelli col retino; simboli come
    // la tavola 3 (campo in alto a sinistra, distanza a destra, laser in basso a sinistra, stato a destra)
    const auto d = corpo_a_mondo(a.prua, a.becc, a.rollio, verso_torretta(az, el));
    const auto chiaro = static_cast<std::uint8_t>(blocco::AMBRA + 7), scuro = static_cast<std::uint8_t>(blocco::AMBRA);
    const bool grande = r.w >= 320;
    const Carattere& f = grande ? b10_ : fosforo_;
    const int riga_h = grande ? 14 : 9, m = grande ? 6 : 2;
    if (sistemi_.torretta_guasta()) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::AMBRA);
        (r.w >= 320 ? b10_ : fosforo_).disegna(t, r.x + r.w / 2, r.y + r.h / 2 - 4, "TORRETTA GUASTA", blocco::AMBRA + 6, Allinea::centro);
        return;
    }
    if (!torretta_fuori()) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, scuro);
        const char* testo = torretta_moto_ > 0.0 ? (torretta_fuori_ ? "IN USCITA" : "IN RIENTRO") : "RIENTRATA (T)";
        f.disegna(t, r.x + r.w / 2, r.y + r.h / 2 - riga_h / 2, testo, static_cast<std::uint8_t>(blocco::AMBRA + 5), Allinea::centro);
        return;
    }
    const Camera cam({a.x, a.y, a.z - 2.0}, std::atan2(d[0], d[1]) / G, std::asin(std::clamp(d[2], -1.0, 1.0)) / G, 0.0, r,
                     campo_vista());
    // la TV vede quel che c'è; il canale BL guadagna: più buio, più scintille (dossier 10 §2.9). Il termico è un'altra resa, se è freddo
    const Illuminazione pieno = il_;
    double guadagno = 1.0, soglia = 0.08, scintille = 0.0;
    const bool bl = canale_ == Canale::bl, abbagliato = bl && lux_ >= pl_.bl_troppa;
    if (bl && !abbagliato) {
        il_.ambiente = 6.0 + std::min(4.0, il_.ambiente), il_.diffusa = 10.0;
        if (!il_.luna_su) il_.sole = {0.0, 0.0, 1.0}, il_.ombre_rilievo = false;
        double massima = 0.0;
        for (const double q : luminanza_) massima = std::max(massima, q);
        guadagno = 0.85 / std::max(massima, 0.05), soglia = 0.0;
        scintille = 0.06 + 0.25 * (1.0 - fattore_canale());
    }
    // la luce nel punto guardato: conta il bengala, se c'è. Con poca luce la TV alza il guadagno (STIMA): sotto 50 lux, fino a tre volte
    double lux_qui = lux_;
    if (!bengala_.empty())
        if (const auto q = punto_a_terra({a.x, a.y, a.z - 2.0}, d)) lux_qui = lux_a((*q)[0], (*q)[1], (*q)[2]);
    if (canale_ == Canale::tv) guadagno = 1.0 / (0.33 + 0.67 * fattore_canale_a(lux_qui));
    if (canale_ == Canale::ir) {
        if (ir_pronto()) disegna_termico(t, r, cam);
        else t.rettangolo_pieno(r.x, r.y, r.w, r.h, scuro);
    } else {
    disegna_mondo(t, cam);
    il_ = pieno;
    for (int y = r.y; y < r.y + r.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = r.x; x < r.x + r.w; ++x) {
            double v = (luminanza_[riga[x]] - soglia) * guadagno;
            if (scintille > 0.0) {
                std::uint64_t h = (static_cast<std::uint64_t>(x) * 73856093u) ^ (static_cast<std::uint64_t>(y) * 19349663u) ^ (static_cast<std::uint64_t>(passi_) * 83492791u);
                h = (h ^ (h >> 13)) * 0x9E3779B97F4A7C15ull;
                v += (static_cast<double>((h >> 40) & 0xFF) / 255.0 - 0.5) * scintille * 2.0;
            }
            if (abbagliato) v = 1.0;
            const double q = std::clamp(v / 0.85, 0.0, 1.0) * 7.0;
            int g = static_cast<int>(q);
            if ((q - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
            riga[x] = static_cast<std::uint8_t>(blocco::AMBRA + std::min(g, 7));
        }
    }
    // la bassa luminosità sui lampi: un bengala nel campo fa un disco bianco e lascia il segno, un lampo acceca tutto per un attimo e lascia il segno. Il segno resta dove è sullo
    // schermo, non dove è nel mondo: è il tubo (dossier 02 §1.6, concept 02 §6; durate STIMA). Solo immagine: la simulazione non lo legge
    if (bl) {
        const double ora = static_cast<double>(passi_) / 60.0;
        const auto segna_tubo = [&](double x, double y, double z, double durata_s, double ra, bool disco) {
            const V3 q = cam.in_camera({x, y, z});
            if (q.z <= 0.0) return false;
            const double sx = cam.cx() + cam.focale() * q.x / q.z, sy = cam.cy() - cam.focale() * q.y / q.z;
            if (sx < r.x || sy < r.y || sx >= r.x + r.w || sy >= r.y + r.h) return false;
            const double u = (sx - r.x) / r.w, v = (sy - r.y) / r.h;
            bool c_e = false;
            for (Bruciatura& b : bruciature_)
                if (std::hypot(b.u - u, b.v - v) < 0.03) b.fine_s = std::max(b.fine_s, ora + durata_s), c_e = true;
            if (!c_e && bruciature_.size() < 24) bruciature_.push_back({u, v, ora + durata_s});
            if (disco)
                for (int y2 = std::max(static_cast<int>(sy - ra), r.y); y2 < std::min(static_cast<int>(sy + ra), r.y + r.h); ++y2)
                    for (int x2 = std::max(static_cast<int>(sx - ra), r.x); x2 < std::min(static_cast<int>(sx + ra), r.x + r.w); ++x2)
                        if (std::hypot(x2 - sx, y2 - sy) <= ra) t.riga(y2)[x2] = chiaro;
            return true;
        };
        for (const Bengala& b : bengala_) segna_tubo(b.x, b.y, b.z, 6.0, r.h * 0.12, true);
        for (const Lampo& q : lampi_)
            if (q.fine_s >= ora && segna_tubo(q.x, q.y, q.z, 15.0, 0.0, false)) abbaglio_fine_s_ = std::max(abbaglio_fine_s_, ora + 0.5);
        if (ora < abbaglio_fine_s_)
            for (int y = r.y; y < r.y + r.h; ++y) std::fill_n(t.riga(y) + r.x, r.w, chiaro);
        std::erase_if(bruciature_, [&](const Bruciatura& b) { return b.fine_s < ora; });
        for (const Bruciatura& b : bruciature_) {
            const double resta = std::clamp((b.fine_s - ora) / 15.0, 0.0, 1.0), ra = r.h * 0.05, sx = r.x + b.u * r.w, sy = r.y + b.v * r.h;
            for (int y2 = std::max(static_cast<int>(sy - ra), r.y); y2 < std::min(static_cast<int>(sy + ra), r.y + r.h); ++y2)
                for (int x2 = std::max(static_cast<int>(sx - ra), r.x); x2 < std::min(static_cast<int>(sx + ra), r.x + r.w); ++x2)
                    if (std::hypot(x2 - sx, y2 - sy) <= ra && (1.0 - std::hypot(x2 - sx, y2 - sy) / ra) * resta * 32.0 > BAYER4[y2 & 3][x2 & 3] + 0.5) t.riga(y2)[x2] = chiaro;
        }
    }
    }
    t.imposta_ritaglio(r);
    // il canale, e che cosa gli manca: LUCE, troppo poca; SOLE, troppa (concept 02 §4); per il termico il suo stato
    {
        const double fc = fattore_canale_a(lux_qui);
        const std::string avviso = nube_mira_ ? std::string("NUBE") : foschia_laser_ && laser_ ? std::string("FOSCHIA") : canale_ == Canale::ir ? avviso_termico() : abbagliato ? "SOLE" : fc <= 0.0 ? "LUCE" : fc < 0.5 ? "POCA LUCE" : "";
        avviso_canale_ = avviso;
        f.disegna(t, r.x + r.w / 2, r.y + m, std::string(canale_ == Canale::ir ? "IR" : bl ? "BL" : "TV") + (avviso.empty() ? "" : " " + avviso), chiaro, Allinea::centro, scuro);
    }
    // reticolo: quattro bracci e il riquadro dell'area agganciata
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2, k = grande ? 2 : 1;
    for (const int s : {-1, 1}) {
        t.linea_orizzontale(cx + s * 8 * k, cx + s * 30 * k, cy, chiaro);
        t.linea_verticale(cx, cy + s * 8 * k, cy + s * 24 * k, chiaro);
    }
    // la finestra d'inseguimento: quadrato l'area, rombo il punto; in memoria lampeggia
    if (punto_ && !(memoria_s_ > 0.0 && (passi_ / 6) % 2 == 0)) {
        if (insegue_ == Insegue::punto) {
            const int q = 8 * k;
            t.linea(cx - q, cy, cx, cy - q, chiaro);
            t.linea(cx, cy - q, cx + q, cy, chiaro);
            t.linea(cx + q, cy, cx, cy + q, chiaro);
            t.linea(cx, cy + q, cx - q, cy, chiaro);
        } else {
            t.cornice(cx - 7 * k, cy - 6 * k, 14 * k + 1, 12 * k + 1, chiaro);
        }
    }
    if (laser_ && macchia_ && (passi_ / 10) % 2 == 0) t.rettangolo_pieno(cx - k, cy - k, 2 * k + 1, 2 * k + 1, chiaro);
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    f.disegna(t, r.x + m, r.y + m, ZOOM[torretta_.campo()], chiaro, Allinea::sinistra, scuro);
    // i secondi all'impatto (concept 02 §4.4): il laser deve essere acceso almeno negli ultimi 12
    if (t_impatto_) f.disegna(t, r.x + m, r.y + m + riga_h, "T-" + numero(*t_impatto_, 0), chiaro, Allinea::sinistra, scuro);
    if (punto_) {
        const double dx = (*punto_)[0] - a.x, dy = (*punto_)[1] - a.y, dz = (*punto_)[2] - a.z;
        f.disegna(t, r.x + r.w - m, r.y + m, "D " + numero(std::sqrt(dx * dx + dy * dy + dz * dz) / 1000.0, 2), chiaro,
                  Allinea::destra, scuro);
    }
    // bombe in volo: secondi dallo sgancio, G se il cercatore vede la macchia
    for (std::size_t i = 0; i < bombe_.size(); ++i)
        f.disegna(t, r.x + r.w - m, r.y + m + riga_h * static_cast<int>(i + 1),
                  "KAB T+" + numero(bombe_[i].t, 0) + (bombe_[i].guidato ? " G" : ""), chiaro, Allinea::destra, scuro);
    // laser: stato in basso a sinistra, barra del calore lungo il bordo sinistro
    const std::string l = raffredda_ ? "RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0)
                          : laser_   ? "LASER " + numero(LASER_MAX_S - calore_s_, 0)
                                     : "LASER PRONTO";
    f.disegna(t, r.x + m, r.y + r.h - m - riga_h + 2, l, chiaro, Allinea::sinistra, scuro);
    const int bh = r.h / 3, by = r.y + r.h / 2 - bh / 2;
    t.cornice(r.x + m, by, 4, bh, chiaro);
    const int h = static_cast<int>(std::lround(calore_s_ / LASER_MAX_S * (bh - 2)));
    if (h > 0) t.rettangolo_pieno(r.x + m + 1, by + bh - 1 - h, 2, h, chiaro);
    // stato in basso a destra: avvisi in negativo (MASCHERATA, LIMITE), poi STAB o AREA
    const char* negativo = mascherata() ? "MASCHERATA" : torretta_.al_limite() ? "LIMITE" : nullptr;
    const std::string stato = negativo ? negativo : stato_torretta();
    const int w = f.misura(stato) + 4;
    if (negativo) t.rettangolo_pieno(r.x + r.w - m - w, r.y + r.h - m - riga_h, w, riga_h, chiaro);
    f.disegna(t, r.x + r.w - m - 2, r.y + r.h - m - riga_h + 2, stato, negativo ? scuro : chiaro, Allinea::destra,
              negativo ? blocco::AMBRA + 7 : scuro);
    // l'identificazione, sopra lo stato
    if (const std::string id = testo_identificazione(); !id.empty()) f.disegna(t, r.x + r.w - m - 2, r.y + r.h - m - 2 * riga_h + 2, id, chiaro, Allinea::destra, scuro);
    t.togli_ritaglio();
    // il registratore: l'ultima immagine con una bomba in volo o caduta da meno di un secondo. Con la leva REG. giù niente
    const double ora = static_cast<double>(passi_) / 60.0;
    if (registratore_acceso() && (!bombe_.empty() || ora - t_ultimo_impatto_ < 1.0)) {
        registrazione_.w = r.w;
        registrazione_.h = r.h;
        registrazione_.t = ora;
        registrazione_.pixel.resize(static_cast<std::size_t>(r.w) * r.h);
        for (int y = 0; y < r.h; ++y) std::copy_n(t.riga(r.y + y) + r.x, r.w, registrazione_.pixel.begin() + static_cast<std::ptrdiff_t>(y) * r.w);
    }
}

void VoloProva::disegna_spo15(Tela& t, const Rettangolo& r) {
    if (!avionica_.funziona(Avionica::spo15)) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI);
        return;
    }
    // l'indicatore dell'SPO-15 (dossier 02 §4.1, tavola 3): sagoma con le spie di settore (10°, 30°, 50°, 90°, 150° per
    // lato), il tipo d'emettitore con le sigle nostre, la scala di potenza, l'aggancio e l'onda continua. Le spie di
    // settore sono rosse: accese a ogni rilevazione, la principale con l'alone
    const auto spia = [](int colore, int stato) { return static_cast<std::uint8_t>(blocco::SPIE + colore * 4 + stato); };
    constexpr int ROSSO = 0, GIALLO = 1;
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI + 1);
    t.cornice(r.x, r.y, r.w, r.h, blocco::NERI + 3);
    b7_.disegna(t, r.x + 4, r.y + 3, "SPO-15", blocco::NERI + 6);
    const int cx = r.x + 62, cy = r.y + 38;
    t.linea_verticale(cx, cy - 10, cy + 10, blocco::NERI + 5);
    t.linea_orizzontale(cx - 9, cx + 9, cy + 1, blocco::NERI + 5);
    t.linea_orizzontale(cx - 4, cx + 4, cy + 9, blocco::NERI + 5);
    std::vector<Contatto> cont = difesa_ ? difesa_->beryoza() : std::vector<Contatto>{};
    // 0.94 (regola civili_094; E10, dossier 23 §6.13): i lampi del radar meteo degli aerei di linea. Un contatto di passaggio, solo per il
    // disegno: la spia del settore e la potenza, mai una lettera del tipo (l'apparato non ha i radar meteo in libreria), mai l'aggancio
    const std::size_t radar_veri = cont.size();
    for (const LampoMeteo& l : lampi_radar_meteo()) {
        Contatto c;
        c.radar = -2, c.rilevamento = l.rilevamento, c.livello_db = l.livello_db, c.tipo = 0;
        cont.push_back(c);
    }
    const Contatto* principale = nullptr;
    for (const auto& c : cont)
        if (!principale || (c.aggancio && !principale->aggancio) ||
            (c.aggancio == principale->aggancio && c.livello_db > principale->livello_db))
            principale = &c;
    const bool principale_meteo = principale && static_cast<std::size_t>(principale - cont.data()) >= radar_veri;
    static constexpr double SETTORI[10] = {-10, 10, -30, 30, -50, 50, -90, 90, -150, 150};
    auto settore = [](double rr) {
        int k = 0;
        for (int i = 1; i < 10; ++i)
            if (std::abs(std::remainder(rr - SETTORI[i], 360.0)) < std::abs(std::remainder(rr - SETTORI[k], 360.0))) k = i;
        return k;
    };
    auto disco = [&](int x, int y, int raggio, std::uint8_t c) {
        for (int dy = -raggio; dy <= raggio; ++dy)
            for (int dx = -raggio; dx <= raggio; ++dx)
                if (dx * dx + dy * dy <= raggio * raggio + raggio) t.pixel(x + dx, y + dy, c);
    };
    for (int i = 0; i < 10; ++i) {
        const double a = SETTORI[i] * G;
        const int lx = cx + static_cast<int>(std::lround(std::sin(a) * 24.0)), ly = cy - static_cast<int>(std::lround(std::cos(a) * 24.0));
        int stato = 0;
        bool alone = false;
        for (const auto& c : cont)
            if (settore(c.rilevamento) == i) {
                stato = 2;
                alone = alone || &c == principale;
            }
        if (alone) disco(lx, ly, 3, spia(ROSSO, 3));
        disco(lx, ly, 2, spia(ROSSO, stato));
    }
    // tipo dell'emettitore principale: MED l'illuminatore di un SAM a media portata, SCO un radar di scoperta
    std::string tipo;
    bool cw = false;
    if (principale && !principale_meteo) {   // dal contatto: un radar che si muove non è in radar() (0.72.7: prima si leggeva radar()[−1])
        tipo = sigla_spo15(*principale);
        cw = principale->tipo == 'X';
    }
    static constexpr const char* TIPI[6] = {"CAC", "LUN", "MED", "COR", "SCO", "ALT"};
    for (int i = 0; i < 6; ++i) {
        const int tx = r.x + 100 + (i % 2) * 24, ty = r.y + 6 + (i / 2) * 14;
        const bool acceso = tipo == TIPI[i];
        t.rettangolo_pieno(tx, ty, 21, 11, spia(GIALLO, acceso ? 2 : 0));
        b7_.disegna(t, tx + 11, ty + 2, TIPI[i], acceso ? blocco::NERI : blocco::NERI + 4, Allinea::centro);
    }
    // potenza: 10 spie, le prime 7 gialle, a passi di 3 dB
    const int livelli = principale ? static_cast<int>(principale->livello_db / 3.0) + 1 : 0;
    for (int i = 0; i < 10; ++i)
        t.rettangolo_pieno(r.x + 100 + i * 5, r.y + 50, 4, 6, spia(i < 7 ? GIALLO : ROSSO, i < livelli ? 2 : 0));
    const bool aggancio = principale && principale->aggancio;
    t.rettangolo_pieno(r.x + 100, r.y + 62, 21, 11, spia(ROSSO, aggancio && (passi_ / 8) % 2 == 0 ? 2 : 0));
    b7_.disegna(t, r.x + 111, r.y + 64, "AGG", aggancio ? blocco::NERI : blocco::NERI + 4, Allinea::centro);
    t.rettangolo_pieno(r.x + 124, r.y + 62, 21, 11, spia(ROSSO, cw ? 2 : 0));
    b7_.disegna(t, r.x + 135, r.y + 64, "CW", cw ? blocco::NERI : blocco::NERI + 4, Allinea::centro);
}

void VoloProva::disegna_firma(Tela& t, const Rettangolo& r, const Posa& a) {
    // indicatore di firma (dossier 10 §4.6, tavola 3): la σ in banda X per settore di 30° attorno all'aereo, in scala
    // logaritmica (0,01 m² al centro, ~40 m² al bordo), con le configurazioni di adesso; tacche sui radar noti; la σ
    // verso la minaccia principale; baie, torretta e spie
    const auto spia = [](int colore, int stato) { return static_cast<std::uint8_t>(blocco::SPIE + colore * 4 + stato); };
    constexpr int ROSSO = 0, GIALLO = 1, VERDE = 2;
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI + 1);
    t.cornice(r.x, r.y, r.w, r.h, blocco::NERI + 3);
    const int cx = r.x + 36, cy = r.y + 38, raggio = 30;
    for (int dy = -raggio; dy <= raggio; ++dy)
        for (int dx = -raggio; dx <= raggio; ++dx)
            if (dx * dx + dy * dy <= raggio * raggio) t.pixel(cx + dx, cy + dy, blocco::NERI);
    unsigned conf = 0;
    if (const int k = firma_.indice_configurazione("torretta_fuori"); k >= 0 && (torretta_fuori_ || torretta_moto_ > 0.0)) conf |= 1u << k;
    if (const int k = firma_.indice_configurazione("baie_aperte"); k >= 0 && (baie_aperte_ || baie_moto_ > 0.0)) conf |= 1u << k;
    if (const int k = firma_.indice_configurazione("porta_laterale"); k >= 0 && regole_.aria_aria_081 && trapezio_aperto()) conf |= 1u << k;
    if (const int k = firma_.indice_configurazione("sonda_fuori"); k >= 0 && regole_.rifornimento_090 && sonda_.aperta()) conf |= 1u << k;   // 0.90
    for (int i = 0; i < 12; ++i) {
        const double val = firma_.sigma(10.0, i * 30.0 > 180.0 ? i * 30.0 - 360.0 : i * 30.0, -5.0, conf) * sistemi_.moltiplica_sigma() * regole_.firma;
        const double lung = std::clamp((std::log10(std::max(val, 1e-3)) + 2.0) / 3.6, 0.05, 1.0) * (raggio - 3);
        const std::uint8_t c = spia(val < 0.1 ? VERDE : val < 2.0 ? GIALLO : ROSSO, 2);
        for (int k = -12; k <= 12; k += 3) {
            const double an = (i * 30 + k) * G;
            t.linea(cx, cy, cx + static_cast<int>(std::lround(std::sin(an) * lung)), cy - static_cast<int>(std::lround(std::cos(an) * lung)), c);
        }
    }
    for (int dy = -raggio; dy <= raggio; ++dy)
        for (int dx = -raggio; dx <= raggio; ++dx) {
            const int q = dx * dx + dy * dy;
            if (q <= raggio * raggio && q > (raggio - 1) * (raggio - 1)) t.pixel(cx + dx, cy + dy, blocco::NERI + 4);
        }
    // radar noti: tacche sul bordo nel loro rilevamento; la σ verso il più vicino che emette
    double sigma = -1.0, piu_vicino = 1e18;
    if (difesa_)
        for (const auto& rp : difesa_->radar()) {
            const Radar& rd = *rp;
            if (!rd.acceso()) continue;
            const double dx = rd.x() - a.x, dy = rd.y() - a.y, dist = std::hypot(dx, dy);
            const double ril = std::atan2(dx, dy) / G - a.prua;
            t.linea(cx + static_cast<int>(std::lround(std::sin(ril * G) * (raggio - 2))), cy - static_cast<int>(std::lround(std::cos(ril * G) * (raggio - 2))),
                    cx + static_cast<int>(std::lround(std::sin(ril * G) * (raggio + 3))), cy - static_cast<int>(std::lround(std::cos(ril * G) * (raggio + 3))),
                    blocco::NERI + 7);
            if (dist < piu_vicino) {
                piu_vicino = dist;
                const double el = std::atan2(rd.z() - a.z, dist) / G;
                sigma = firma_.sigma(rd.dati().f_ghz, std::remainder(ril, 360.0), el - a.becc, conf) * sistemi_.moltiplica_sigma() * regole_.firma;
            }
        }
    t.linea(cx, cy - 4, cx, cy + 4, blocco::NERI + 7);
    t.linea(cx - 4, cy, cx + 4, cy, blocco::NERI + 7);
    b7_.disegna(t, r.x + 74, r.y + 5, "FIRMA", blocco::NERI + 6);
    if (sigma >= 0.0)
        fosforo_.disegna(t, r.x + 74, r.y + 16, numero(sigma, sigma < 1.0 ? 2 : 1) + " M²",
                         spia(sigma < 0.1 ? VERDE : sigma < 2.0 ? GIALLO : ROSSO, 2));
    // 0.81: con le baie principali chiuse, la porta laterale aperta dal trapezio si legge qui (solo disegno)
    const bool porta_lat = regole_.aria_aria_081 && trapezio_aperto() && !baie_aperte_ && baie_moto_ <= 0.0;
    b7_.disegna(t, r.x + 74, r.y + 28, porta_lat ? "PORTA LATERALE" : baie_moto_ > 0.0 ? "BAIE IN MOTO" : baie_aperte_ ? "BAIE APERTE" : "BAIE CHIUSE",
                baie_aperte_ || baie_moto_ > 0.0 || porta_lat ? spia(GIALLO, 2) : blocco::NERI + 6);
    b7_.disegna(t, r.x + 74, r.y + 38, torretta_fuori_ || torretta_moto_ > 0.0 ? "TORRETTA FUORI" : conf_.carrello_fuori() ? "CARRELLO FUORI" : conf_.aerofreno() > 5.0 ? "AEROFRENO APERTO" : "CARRELLO SU",
                torretta_fuori_ || torretta_moto_ > 0.0 || conf_.carrello_fuori() || conf_.aerofreno() > 5.0 ? spia(GIALLO, 2) : blocco::NERI + 6);
    const bool spie[3] = {radar_meteo_emette(), laser_, aereo_.modo_sau() != ModoSau::spento};
    static constexpr const char* NOMI[3] = {"RAD", "LAS", "AP"};
    for (int i = 0; i < 3; ++i) {
        const int tx = r.x + 74 + i * 25;
        t.rettangolo_pieno(tx, r.y + 52, 22, 11, spia(i == 0 ? ROSSO : VERDE, spie[i] ? 2 : 0));
        b7_.disegna(t, tx + 11, r.y + 54, NOMI[i], spie[i] ? blocco::NERI : blocco::NERI + 4, Allinea::centro);
    }
}

void VoloProva::disegna_fondo_carta() {
    // il fondo della carta di controllo è lo stesso foglio del briefing, con le tinte più vicine di questa palette
    const double sc = carta_.scala(), curve = sc > 500.0 ? 500.0 : sc > 250.0 ? 200.0 : sc > 120.0 ? 100.0 : sc > 50.0 ? 50.0 : 20.0;
    foglio_.prepara(carta_, terreno_, *luoghi_, FoglioCarta::tinte_da(pal_giorno_), true, true, curve);
}

VistaCarta VoloProva::carta_intera() const {
    const Rettangolo r = cockpit_.zona("carta", "carta");
    return {terreno_.ovest(), terreno_.sud(), terreno_.est(), terreno_.nord(), {r.x, r.y, CARTA_TEATRO_W, r.h}, r};
}

Rettangolo VoloProva::tasto_segui() const {
    return geometria_.segui;
}

namespace {
// una scritta su più righe, larghe al più tanti punti: si va a capo fra due parole
std::vector<std::string> a_capo(const Carattere& f, const std::string& testo, int largo) {
    std::vector<std::string> righe{""};
    for (std::size_t i = 0; i < testo.size();) {
        const std::size_t j = std::min(testo.find(' ', i), testo.size());
        const std::string parola = testo.substr(i, j - i);
        if (!righe.back().empty() && f.misura(righe.back() + " " + parola) > largo) righe.push_back(parola);
        else righe.back() += (righe.back().empty() ? "" : " ") + parola;
        i = j + 1;
    }
    return righe;
}
}  // namespace

void VoloProva::disegna_margine_carta(Tela& t, const Rettangolo& m, const Posa& a) {
    // il margine del foglio: quel che serve a leggere la carta, che così resta tutta carta
    const auto inchiostro = static_cast<std::uint8_t>(blocco::CARTA + 6), timbro = static_cast<std::uint8_t>(blocco::CARTA + 7);
    t.rettangolo_pieno(m.x, m.y, m.w, m.h, blocco::CARTA);
    t.linea(m.x, m.y, m.x, m.y + m.h - 1, inchiostro);
    const int x = m.x + 8, x1 = destra(m) - 8;
    const auto scrivi = [&](int y, const std::string& testo, std::uint8_t colore) { scrivi_in(t, b7_, m, x, y, testo, colore); };
    scrivi_in(t, b10_, m, x, m.y + 5, "CARTA DI CONTROLLO", timbro);
    scrivi(m.y + 20, "F1 TORNA AL COCKPIT", inchiostro);
    // la scala: il numero, e una barra d'un numero tondo di chilometri lunga quanto è lunga sulla carta
    const double sc_m = carta_.scala();
    const int curve_m = sc_m > 500.0 ? 500 : sc_m > 250.0 ? 200 : sc_m > 120.0 ? 100 : sc_m > 50.0 ? 50 : 20;
    scrivi(m.y + 32, "×" + std::to_string(1 << carta_.livello()) + " · 1 PX = " + numero(sc_m, 0) + " M", inchiostro);
    {
        double km = 1.0;
        for (const double k : {2.0, 5.0, 10.0, 20.0, 50.0, 100.0})
            if (k * 1000.0 / sc_m <= 130.0) km = k;
        const int largo = static_cast<int>(std::lround(km * 1000.0 / sc_m)), y = m.y + 46;
        for (int k = 0; k < 4; ++k) {
            const int da = x + largo * k / 4, fino = x + largo * (k + 1) / 4;
            t.cornice(da, y, fino - da + 1, 4, inchiostro);
            if (k % 2 == 0) t.rettangolo_pieno(da, y, fino - da + 1, 4, inchiostro);
        }
        scrivi_in(t, b7_, m, x + largo + 8, y - 2, numero(km, 0) + " KM", inchiostro);
    }
    scrivi(m.y + 56, "CURVE " + std::to_string(curve_m) + " M · RETICOLO " + (sc_m > 400.0 ? "50" : "10") + " KM", inchiostro);
    scrivi(m.y + 67, "ROTELLA: ZOOM · DESTRO: SPOSTA", inchiostro);
    const Rettangolo tasto = tasto_segui();
    t.cornice(tasto.x, tasto.y, tasto.w, tasto.h, inchiostro);
    if (carta_segue_) t.rettangolo_pieno(tasto.x + 1, tasto.y + 1, tasto.w - 2, tasto.h - 2, inchiostro);
    b7_.disegna(t, mezzo_x(tasto), tasto.y + (tasto.h - 7) / 2, carta_segue_ ? "SEGUE L'AEREO" : "SEGUI L'AEREO", carta_segue_ ? static_cast<std::uint8_t>(blocco::CARTA) : inchiostro, Allinea::centro);
    // il limite della zona: quanto manca, e da che parte si rientra
    const double d = distanza_limite(a.x, a.y);
    const double xc = (terreno_.ovest() + terreno_.est()) / 2.0, yc = (terreno_.sud() + terreno_.nord()) / 2.0;
    const double prua_c = std::fmod(std::atan2(xc - a.x, yc - a.y) / G + 360.0, 360.0);
    scrivi(m.y + 104, "ZONA " + numero((terreno_.est() - terreno_.ovest()) / 1000.0, 0) + " × " + numero((terreno_.nord() - terreno_.sud()) / 1000.0, 0) + " KM", inchiostro);
    scrivi(m.y + 116, "AL LIMITE " + numero(std::max(d, 0.0) / 1000.0, 1) + " KM", limite_vicino_ ? timbro : inchiostro);
    if (limite_vicino_) scrivi(m.y + 128, "PER RIENTRARE, PRUA " + numero(prua_c, 0) + "°", timbro);
    t.linea_orizzontale(x, x1, m.y + 141, inchiostro);
    scrivi(m.y + 146, "LEGENDA", timbro);
    disegna_legenda_carta(t, b7_, x, m.y + 159, inchiostro, timbro, 12, 15);
    // il registro, dal basso: gli ultimi messaggi, interi, a capo sotto l'ora
    const int y0 = m.y + 334, righe = (fondo(m) - 6 - (y0 + 18)) / 10;
    t.linea_orizzontale(x, x1, y0, inchiostro);
    scrivi(y0 + 5, "REGISTRO", timbro);
    struct Riga {
        std::string ora, testo;
    };
    std::vector<Riga> r;   // dall'ultima in su
    for (std::size_t i = registro_.size(); i-- > 0 && static_cast<int>(r.size()) < righe;) {
        const std::vector<std::string> pezzi = a_capo(b7_, registro_[i].testo, x1 - x - 32);
        if (static_cast<int>(r.size() + pezzi.size()) > righe) break;
        for (std::size_t k = pezzi.size(); k-- > 0;) r.push_back({k == 0 ? numero(registro_[i].t, 0) : "", pezzi[k]});
    }
    for (std::size_t k = 0; k < r.size(); ++k) {
        const int y = y0 + 18 + static_cast<int>(r.size() - 1 - k) * 10;
        if (!r[k].ora.empty()) scrivi_in(t, b7_, m, x + 26, y, r[k].ora, inchiostro, Allinea::destra);
        scrivi_in(t, b7_, m, x + 32, y, r[k].testo, inchiostro);
    }
}

void VoloProva::disegna_carta(Tela& t, const Rettangolo& r, const Posa& a) {
    // carta di controllo (F3): tutto il teatro e nient'altro, con sopra i radar con la portata a Pd 0,5 contro il Prizrak nell'aspetto di
    // questo momento (senza terreno), la scia, i punti in cui è stato scoperto, i missili in volo e gli elementi del sito fuori uso
    disegna_fondo_carta();
    foglio_.disegna(t, carta_);
    const double SCALA = carta_.scala();
    auto schermo = [&](double x, double y, int& px, int& py) { carta_.schermo(x, y, px, py); };
    t.imposta_ritaglio(r);
    const auto inchiostro = static_cast<std::uint8_t>(blocco::CARTA + 6), timbro = static_cast<std::uint8_t>(blocco::CARTA + 7);
    const auto alone = static_cast<std::uint8_t>(blocco::CARTA);
    // i corridoi di questa sortita e le vie sicure, a tratteggio: dossier 26
    {
        const auto tratteggio = [&](const std::vector<std::array<double, 2>>& linea, int pieno, int vuoto) {
            for (std::size_t i = 0; i + 1 < linea.size(); ++i) {
                int ax, ay, bx, by;
                schermo(linea[i][0], linea[i][1], ax, ay);
                schermo(linea[i + 1][0], linea[i + 1][1], bx, by);
                const int n = std::max(static_cast<int>(std::hypot(bx - ax, by - ay)) / (pieno + vuoto), 1);
                for (int k = 0; k < n; ++k) {
                    const double u0 = static_cast<double>(k) / n, u1 = (k + static_cast<double>(pieno) / (pieno + vuoto)) / n;
                    t.linea(ax + static_cast<int>((bx - ax) * u0), ay + static_cast<int>((by - ay) * u0), ax + static_cast<int>((bx - ax) * u1), ay + static_cast<int>((by - ay) * u1), timbro);
                }
            }
        };
        for (const auto& l : corridoi_) tratteggio(l, 2, 3);
        for (const ViaSicura& v : vie_sicure_) tratteggio(v.punti, 6, 2);
        // le orbite dell'E-3 che il comando conosce (nodo 72): a tratti lunghi, col nome a metà
        const auto orbite = orbite_awacs();
        const auto nomi = nomi_orbite_awacs();
        for (std::size_t k = 0; k < orbite.size(); ++k) {
            tratteggio(orbite[k], 5, 3);
            double cx = 0.0, cy = 0.0;
            for (const auto& q : orbite[k]) cx += q[0], cy += q[1];
            int px, py;
            schermo(cx / static_cast<double>(orbite[k].size()), cy / static_cast<double>(orbite[k].size()), px, py);
            if (carta_.contiene(px, py)) scrivi_con_alone(t, b7_, px + 4, py - 3, nomi[k], timbro, alone);
        }
    }
    // il reticolo: 10 km farebbero un pixel su dodici a tutto il teatro
    {
        const double m = SCALA * r.w / 2.0, n = SCALA * r.h / 2.0, passo_ret = SCALA > 400.0 ? 50000.0 : 10000.0;
        for (double gx = std::ceil((carta_.cx() - m) / passo_ret) * passo_ret; gx < carta_.cx() + m; gx += passo_ret) {
            int px, py;
            schermo(gx, carta_.cy(), px, py);
            for (int y = r.y; y < r.y + r.h; y += 4) t.pixel(px, y, inchiostro);
        }
        for (double gy = std::ceil((carta_.cy() - n) / passo_ret) * passo_ret; gy < carta_.cy() + n; gy += passo_ret) {
            int px, py;
            schermo(carta_.cx(), gy, px, py);
            for (int x = r.x; x < r.x + r.w; x += 4) t.pixel(x, py, inchiostro);
        }
    }
    for (std::size_t i = 1; i < scia_.size(); ++i) {
        int ax, ay, bx, by;
        schermo(scia_[i - 1][0], scia_[i - 1][1], ax, ay);
        schermo(scia_[i][0], scia_[i][1], bx, by);
        t.linea(ax, ay, bx, by, inchiostro);
    }
    // la rotta della missione a matita rossa, coi punti. 0.88.1 (D68): le sigle non si coprono fra loro (posto_sigla, luoghi.hpp)
    NomiSullaCarta sigle;
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        int px, py;
        schermo(rotta_[i].x, rotta_[i].y, px, py);
        sigle.libero(px - 3, py - 3, 7, 7);
    }
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        int px, py;
        schermo(rotta_[i].x, rotta_[i].y, px, py);
        if (i > 0) {
            int qx, qy;
            schermo(rotta_[i - 1].x, rotta_[i - 1].y, qx, qy);
            t.linea(qx, qy, px, py, timbro);
        }
        t.cornice(px - 3, py - 3, 7, 7, timbro);
        const int w = b7_.misura(rotta_[i].nome) + 2;
        const auto q = posto_sigla(sigle, px, py, w, 9, std::array<std::array<int, 2>, 5>{{{6, -3}, {-w / 2, -13}, {-w / 2, 5}, {-6 - w, -3}, {6, -13}}});
        scrivi_con_alone(t, b7_, q[0], q[1], rotta_[i].nome, timbro, alone);
    }
    disegna_tracciato_sau(t, schermo, inchiostro);
    disegna_annotazioni_carta(t, schermo, timbro, alone);
    disegna_colonne(t, schermo, inchiostro, timbro, alone);
    // i luoghi del catalogo: un quadrato la città, una pista l'aeroporto, una ciminiera la centrale; i nomi secondo la scala
    NomiSullaCarta nomi;
    for (const Luogo& l : luoghi_->tutti()) {
        if (!Luoghi::si_vede(l, SCALA)) continue;
        int px, py;
        schermo(l.x, l.y, px, py);
        if (!carta_.contiene(px, py)) continue;
        const auto colore = l.fazione == "patto" ? timbro : inchiostro;
        if (std::binary_search(al_buio_.begin(), al_buio_.end(), static_cast<int>(&l - luoghi_->tutti().data()))) {
            t.rettangolo_pieno(px - 3, py - 3, 7, 7, inchiostro);
            t.cornice(px - 5, py - 5, 11, 11, inchiostro);
        }
        disegna_simbolo(t, l, px, py, l.tipo == Luogo::Tipo::citta ? inchiostro : colore, alone);
        if (nomi.libero(px + 8, py - 4, b7_.misura(l.nome), 9)) scrivi_con_alone(t, b7_, px + 8, py - 4, l.nome, colore, alone);
    }
    // quel che è fuori uso da prima del decollo: quel che si rompe in questo volo, lo si sa al debriefing
    for (const auto& q : fuori_prima_) {
        int px, py;
        schermo(q[0], q[1], px, py);
        if (carta_.contiene(px, py)) disegna_fuori_uso(t, px, py, inchiostro, alone);
    }
    if (difesa_) {
        const auto& s = aereo_.stato();
        const auto avanti = aereo_.verso_mondo({1, 0, 0}), destra = aereo_.verso_mondo({0, 1, 0}), giu = aereo_.verso_mondo({0, 0, 1});
        for (const auto& rp : difesa_->radar()) {
            const Radar& rd = *rp;
            int px, py;
            // dove la si crede: una batteria spostata l'intelligence la saprà alla prossima sortita
            const auto& sc = scarto_radar_[static_cast<std::size_t>(&rp - difesa_->radar().data())];
            schermo(rd.x() - sc[0], rd.y() - sc[1], px, py);
            if (rd.acceso()) {
                // portata a Pd 0,5 contro la σ che il Prizrak mostra ora a quel radar
                const double dx = s.x - rd.x(), dy = s.y - rd.y(), dz = s.z - rd.z(), dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                const double ux = -dx / dist, uy = -dy / dist, uz = -dz / dist;
                const double bxv = ux * avanti[0] + uy * avanti[1] + uz * avanti[2], byv = ux * destra[0] + uy * destra[1] + uz * destra[2];
                const double bzv = ux * giu[0] + uy * giu[1] + uz * giu[2];
                const double sigma = firma_.sigma(rd.dati().f_ghz, std::atan2(byv, bxv) / G, std::asin(std::clamp(-bzv, -1.0, 1.0)) / G) * sistemi_.moltiplica_sigma() * regole_.firma;
                const double r50 = std::pow(rd.dati().k_r() * sigma / snr_richiesto_sw1(0.5, rd.dati().pfa), 0.25) / SCALA;
                const int n = 72;
                for (int k = 0; k < n; k += 2) {
                    const double a0 = 2 * std::numbers::pi * k / n, a1 = 2 * std::numbers::pi * (k + 1) / n;
                    t.linea(px + static_cast<int>(r50 * std::sin(a0)), py - static_cast<int>(r50 * std::cos(a0)),
                            px + static_cast<int>(r50 * std::sin(a1)), py - static_cast<int>(r50 * std::cos(a1)), timbro);
                }
            }
            for (const auto& p : rd.storia(1))
                if (p.scoperto) {
                    int qx, qy;
                    schermo(p.x, p.y, qx, qy);
                    t.linea(qx - 2, qy - 2, qx + 2, qy + 2, timbro);
                    t.linea(qx - 2, qy + 2, qx + 2, qy - 2, timbro);
                }
            t.rettangolo_pieno(px - 2, py - 2, 5, 5, rd.traccia(1) ? timbro : inchiostro);
            const std::string nome = rd.acceso() ? rd.dati().nome : rd.dati().nome + " (SPENTO)";
            if (nomi.libero(px + 5, py - 3, b7_.misura(nome), 9)) scrivi_con_alone(t, b7_, px + 5, py - 3, nome, inchiostro, alone);
        }
        for (const auto& m : difesa_->missili()) {
            int px, py;
            schermo(m.o.x, m.o.y, px, py);
            t.rettangolo_pieno(px - 1, py - 1, 3, 3, timbro);
        }
    }
    for (const auto& b : bombe_) {
        int px, py;
        schermo(b.x, b.y, px, py);
        t.cornice(px - 2, py - 2, 5, 5, inchiostro);
    }
    // il Prizrak: una freccia nella direzione della prua. Fuori dalla carta ingrandita resta sul bordo, in un quadrato, dalla sua parte
    int ax0, ay0;
    schermo(a.x + avionica_.errore_nav_x(), a.y + avionica_.errore_nav_y(), ax0, ay0);
    const bool fuori = !carta_.contiene(ax0, ay0);
    ax0 = std::clamp(ax0, r.x + 6, r.x + r.w - 7), ay0 = std::clamp(ay0, r.y + 6, r.y + r.h - 7);
    const double p = a.prua * G;
    t.linea(ax0, ay0, ax0 + static_cast<int>(9 * std::sin(p)), ay0 - static_cast<int>(9 * std::cos(p)), inchiostro);
    t.rettangolo_pieno(ax0 - 1, ay0 - 1, 3, 3, inchiostro);
    if (fuori) t.cornice(ax0 - 5, ay0 - 5, 11, 11, inchiostro);
    t.togli_ritaglio();
    if (const Rettangolo tutta = cockpit_.zona("carta", "carta"); r.w < tutta.w) disegna_foglio_piano(t, {destra(r), r.y, destra(tutta) - destra(r), r.h}, a);
    disegna_margine_carta(t, cockpit_.zona("carta", "carta_lato"), a);
}

void VoloProva::disegna_mfd_carta(Tela& t, const Rettangolo& r, const Posa& vera) {
    if (!avionica_.funziona(Avionica::mfd_sinistro)) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI);
        return;
    }
    if (avionica_.nav_persa()) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::HUD);
        fosforo_.disegna(t, r.x + r.w / 2, r.y + r.h / 2, "NAV PERSA", static_cast<std::uint8_t>(blocco::HUD + 6), Allinea::centro);
        return;
    }
    // la carta sta dove l'inerziale crede di essere
    Posa a = vera;
    a.x += avionica_.errore_nav_x();
    a.y += avionica_.errore_nav_y();
    // la pagina CART dell'MFD sinistro, a fosforo verde col nord in alto: i radar con la portata a Pd 0,5 come
    // nella carta di controllo, la scia, i missili, la prua, il cono della linea di mira; 10–80 km di lato
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), tenue = static_cast<std::uint8_t>(blocco::HUD + 4);
    const double scala = carta_km_ * 1000.0 / r.w;
    // l'aereo sta poco sotto il centro, finché non si sposta la carta
    const double cx0 = r.x + r.w / 2.0, cy0 = r.y + r.h / 2.0 + 10.0;
    const double cx = cx0 - carta_off_[0] / scala, cy = cy0 + carta_off_[1] / scala;
    auto schermo = [&](double x, double y, int& px, int& py) {
        px = static_cast<int>(std::lround(cx + (x - a.x) / scala));
        py = static_cast<int>(std::lround(cy - (y - a.y) / scala));
    };
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::HUD);
    t.imposta_ritaglio(r);
    // 1.2.0 (regola rakurs_106): le strisce del «Rakurs», sotto la scia. Niente ELINT: l'ellisse esce dall'analisi al rientro (R11)
    if (rakurs_a_bordo()) disegna_strisce_rakurs(t, schermo, static_cast<std::uint8_t>(blocco::HUD + 2), tenue);
    for (std::size_t i = 1; i < scia_.size(); ++i) {
        int ax, ay, bx, by;
        schermo(scia_[i - 1][0], scia_[i - 1][1], ax, ay);
        schermo(scia_[i][0], scia_[i][1], bx, by);
        t.linea(ax, ay, bx, by, tenue);
    }
    // la rotta: segmenti e punti, il prossimo pieno. 0.88.1 (D68): le sigle non si coprono fra loro (posto_sigla, luoghi.hpp)
    NomiSullaCarta sigle;
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        int px, py;
        schermo(rotta_[i].x, rotta_[i].y, px, py);
        sigle.libero(px - 2, py - 2, 5, 5);
    }
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        int px, py;
        schermo(rotta_[i].x, rotta_[i].y, px, py);
        if (i > 0) {
            int qx, qy;
            schermo(rotta_[i - 1].x, rotta_[i - 1].y, qx, qy);
            t.linea(qx, qy, px, py, verde);
        }
        if (static_cast<int>(i) == prossimo_) t.rettangolo_pieno(px - 2, py - 2, 5, 5, verde);
        else t.cornice(px - 2, py - 2, 5, 5, verde);
        const int w = fosforo_.misura(rotta_[i].nome) + 1;
        const auto q = posto_sigla(sigle, px, py, w, 7, std::array<std::array<int, 2>, 5>{{{4, -3}, {-w / 2, -11}, {-w / 2, 4}, {-4 - w, -3}, {4, -11}}});
        fosforo_.disegna(t, q[0], q[1], rotta_[i].nome, verde);
    }
    disegna_tracciato_sau(t, schermo, verde);
    disegna_annotazioni(t, schermo, verde);
    if (difesa_) {
        const auto& s = aereo_.stato();
        const auto avanti = aereo_.verso_mondo({1, 0, 0}), destra = aereo_.verso_mondo({0, 1, 0}), giu = aereo_.verso_mondo({0, 0, 1});
        for (const auto& rp : difesa_->radar()) {
            const Radar& rd = *rp;
            int px, py;
            schermo(rd.x(), rd.y(), px, py);
            if (rd.acceso() && carta_minacce_) {
                const double dx = s.x - rd.x(), dy = s.y - rd.y(), dz = s.z - rd.z(), dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                const double ux = -dx / dist, uy = -dy / dist, uz = -dz / dist;
                const double bxv = ux * avanti[0] + uy * avanti[1] + uz * avanti[2], byv = ux * destra[0] + uy * destra[1] + uz * destra[2];
                const double bzv = ux * giu[0] + uy * giu[1] + uz * giu[2];
                const double sigma = firma_.sigma(rd.dati().f_ghz, std::atan2(byv, bxv) / G, std::asin(std::clamp(-bzv, -1.0, 1.0)) / G) * sistemi_.moltiplica_sigma() * regole_.firma;
                const double r50 = std::pow(rd.dati().k_r() * sigma / snr_richiesto_sw1(0.5, rd.dati().pfa), 0.25) / scala;
                for (int k = 0; k < 48; k += 2) {
                    const double a0 = 2 * std::numbers::pi * k / 48, a1 = 2 * std::numbers::pi * (k + 1) / 48;
                    t.linea(px + static_cast<int>(r50 * std::sin(a0)), py - static_cast<int>(r50 * std::cos(a0)),
                            px + static_cast<int>(r50 * std::sin(a1)), py - static_cast<int>(r50 * std::cos(a1)), tenue);
                }
            }
            if (rd.traccia(1)) t.rettangolo_pieno(px - 1, py - 1, 3, 3, verde);
            else t.cornice(px - 1, py - 1, 3, 3, verde);
        }
        for (const auto& m : difesa_->missili()) {
            int px, py;
            schermo(m.o.x, m.o.y, px, py);
            t.linea(px - 2, py, px + 2, py, verde);
            t.linea(px, py - 2, px, py + 2, verde);
        }
    }
    // il cono della linea di mira fino al punto guardato (concept 02 §4.3: dove sto guardando davvero?)
    if (torretta_fuori()) {
        if (const auto g = punto_guardato()) {
            const double ril = std::atan2((*g)[0] - a.x, (*g)[1] - a.y), dist = std::hypot((*g)[0] - a.x, (*g)[1] - a.y) / scala;
            const double mezzo = campo_vista() / 2.0 * G;
            for (const double d : {ril - mezzo, ril + mezzo})
                t.linea(static_cast<int>(cx), static_cast<int>(cy), static_cast<int>(cx + dist * std::sin(d)), static_cast<int>(cy - dist * std::cos(d)), tenue);
            int gx, gy;
            schermo((*g)[0], (*g)[1], gx, gy);
            t.linea(gx - 2, gy - 2, gx + 2, gy + 2, verde);
            t.linea(gx - 2, gy + 2, gx + 2, gy - 2, verde);
        }
    }
    const double p = a.prua * G;
    t.linea(static_cast<int>(cx), static_cast<int>(cy), static_cast<int>(cx + 7 * std::sin(p)), static_cast<int>(cy - 7 * std::cos(p)), verde);
    t.linea(static_cast<int>(cx) - 3, static_cast<int>(cy), static_cast<int>(cx) + 3, static_cast<int>(cy), verde);
    fosforo_.disegna(t, r.x + 2, r.y + 2, "N", verde);
    if (carta_off_[0] != 0.0 || carta_off_[1] != 0.0) fosforo_.disegna(t, r.x + r.w - 2, r.y + 2, "SPOSTATA", verde, Allinea::destra);
    fosforo_.disegna(t, r.x + r.w - 2, r.y + r.h - 9, numero(carta_km_, 0) + " KM", verde, Allinea::destra);
    if (difesa_) {
        // lo stato della batteria in breve, che non tocchi la scala
        static constexpr const char* BREVE[] = {"HAWK RIP", "HAWK SCOP", "HAWK VAL", "HAWK ACQ", "HAWK AGG", "HAWK LANC"};
        fosforo_.disegna(t, r.x + 2, r.y + r.h - 9, BREVE[static_cast<int>(difesa_->stato_batteria())], verde);
    }
    t.togli_ritaglio();
}

StrumentiVolo VoloProva::strumenti(const Posa& a) const {
    StrumentiVolo s;
    s.hud_griglia = griglia_, s.hud_registra = registratore_acceso() && nastro_acceso_;   // 0.80.1: i comandi sull'unità dell'HUD li leggono
    s.velocita_kmh = avionica_.velocita_letta(aereo_.velocita_indicata()) * 3.6;
    s.mach = avionica_.mach_letto(aereo_.mach(), aereo_.velocita_indicata());
    s.quota_m = avionica_.quota_letta(a.z);
    s.quota_radar_m = avionica_.funziona(Avionica::radioaltimetro) ? a.z - terreno_.quota(a.x, a.y) : 0.0;   // muto, l'ago sta a zero
    s.variometro_ms = avionica_.variometro_letto(aereo_.velocita_verticale());
    s.prua_deg = std::fmod(a.prua + 360.0, 360.0);
    s.beccheggio_deg = a.becc;
    s.rollio_deg = a.rollio;
    s.kpp_becc_deg = avionica_.kpp_beccheggio(a.becc);
    s.kpp_rollio_deg = avionica_.kpp_rollio(a.rollio);
    s.bussola_deg = std::fmod(avionica_.bussola_letta(a.prua) + 360.0, 360.0);
    s.nz = avionica_.g_letti(aereo_.nz());
    s.notte = notte_;
    s.luce_rossa = luce_rossa_;
    s.luci_nav = luci_nav_;
    s.luci_formazione = luci_formazione_;
    s.sonda_mostra = regole_.rifornimento_090;
    s.sonda_leva = sonda_.voluta(), s.sonda_fuori = sonda_.fuori(), s.faro_sonda = faro_sonda_;
    s.sczepka_mostra = regole_.rifornimento_0901 && regole_.rifornimento_090, s.sczepka = spia_sczepka(), s.travaso_kg = cestello_attivo() ? cestello_.kg_dati() : 0.0;
    s.uv = uv_;
    s.sportello_modo = sportello_modo_;
    s.alfa_deg = aereo_.alfa();
    // i due motori hanno lo stesso comando: stessi giri; temperatura dei gas STIMA dai giri e dal postbruciatore
    for (int i = 0; i < 2; ++i) {
        const double giri = aereo_.giri(i), pb = aereo_.postbruciatore(i);
        s.giri[i] = giri * 100.0;
        // la temperatura dei gas: STIMA dai giri e dal postbruciatore; spento si raffredda, in fiamme sale
        s.temperatura_gas[i] = aereo_.motore_acceso(i) ? 300.0 + 380.0 * giri * giri + 120.0 * pb : 300.0;
        if (sistemi_.motore(i).fuoco) s.temperatura_gas[i] = 880.0;
        s.postbruciatore[i] = pb > 0.02;
        s.manetta[i] = volo_.manetta;
        s.idraulica_bar[i] = sistemi_.idraulica_bar(i, aereo_);
        s.motore_fermo[i] = !aereo_.motore_acceso(i);
        s.fuoco_motore[i] = sistemi_.motore(i).fuoco;
        s.baie_aperte[i] = baie_aperte_ || baie_moto_ > 0.0;
    }
    s.carburante_kg = aereo_.carburante();
    for (int i = 0; i < 5; ++i) s.serbatoi_kg[i] = sistemi_.serbatoio_kg(i);
    s.torretta_fuori = torretta_fuori_ || torretta_moto_ > 0.0;
    // la prima KAB parte dalla baia 1
    s.armi_rimaste[0] = kab_rimaste_ >= 2 ? 1 : 0;
    s.armi_rimaste[1] = kab_rimaste_ >= 1 ? 1 : 0;
    s.arma_scelta = kab_rimaste_ >= 2 ? 0 : 1;
    s.arma_nome = kab_ ? "KAB-500L" : "";
    if (regole_.aggancio_076 && regole_.carico_075 && baie_dati_) {
        // 0.76: le armi rimaste per baia e quella della stazione scelta, per le strisce e il pannello
        for (std::size_t i = 0; i < 4; ++i) s.armi_rimaste[i] = vive_[i];
        const ArmaScelta as = arma_scelta();
        s.arma_scelta = as.baia >= 0 ? as.baia : 0;
        s.arma_nome = as.cannone ? "GSH-301" : as.v ? as.v->d.nome : "";
    }
    s.armamento_inserito = armamento_;
    s.baie_modo = baie_aperte_ && chiudi_baie_tra_ < 0.0 ? 1 : baie_chi_ && !baie_aperte_ ? 2 : 0;
    s.ekran = ekran_;
    riempi_comandi(s);
    // ora di bordo
    const double minuti = (ora_partenza_ + static_cast<double>(passi_) / 60.0) / 60.0;
    s.ore = std::fmod(std::floor(minuti / 60.0), 24.0);
    s.minuti = std::fmod(minuti, 60.0);
    s.mfd_acceso[0] = pagina_[0];
    s.mfd_acceso[1] = pagina_[1];
    s.tasti_mfd_validi = true;
    s.tasti_mfd[0] = tasti_mfd(0);
    s.tasti_mfd[1] = tasti_mfd(1);
    s.mfd_attivo = mfd_attivo_;
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    s.campo_torretta = ZOOM[torretta_.campo()];
    if (difesa_ && beryoza_funziona()) {   // 0.104.1 (regola d93_01041): spenta o guasta, niente striscia e niente aggancio per la spia
        const Contatto* principale = nullptr;
        for (const auto& c : difesa_->beryoza())
            if (!principale || (c.aggancio && !principale->aggancio) ||
                (c.aggancio == principale->aggancio && c.livello_db > principale->livello_db))
                principale = &c;
        if (principale) {
            s.spo_contatto = true;
            s.spo_aggancio = principale->aggancio;
            s.spo_rilevamento_deg = principale->rilevamento;
            s.spo_tipo = sigla_spo15(*principale);
        } else if (const auto lampi = lampi_radar_meteo(); !lampi.empty()) {
            // 0.94 (regola civili_094; E10): il lampo del radar meteo di un aereo di linea, senza lettera: l'SPO-15 non lo ha in libreria
            const LampoMeteo* piu = &lampi.front();
            for (const LampoMeteo& l : lampi)
                if (l.livello_db > piu->livello_db) piu = &l;
            s.spo_contatto = true;
            s.spo_rilevamento_deg = piu->rilevamento;
            s.spo_tipo.clear();
        }
    }
    s.spia_pericolo = abbattuto_ || sistemi_.grave(aereo_) || avionica_.grave() || s.spo_aggancio || avviso_lancio();   // 0.83: anche l'avvisatore di lancio
    s.spia_attenzione = sistemi_.attenzione(aereo_) || avionica_.attenzione() || raffredda_ || aereo_.limite_g() || aereo_.limite_alfa() || mascherata() || limite_vicino_;
    s.punto = indicatore_punto(s.punto_fuori_tempo);
    return s;
}

StrumentiVolo VoloProva::strumenti() const {
    return strumenti(posa_);
}

void VoloProva::scegli_vista(const std::string& id) {
    if (id == "esterna") {
        if (!mod_prizrak_) return;
        inquadratura_ = vista_ == "esterna" ? inquadratura_seguente(inquadratura_) : 0;
        vista_ = id;
        ingr_ = {};
        return;
    }
    for (const auto& v : cockpit_.viste())
        if (v == id) {
            vista_ = id;
            ingr_ = {};
            if (id == "sensore") pagina_[1] = TV;   // F6 è il sensore: l'immagine, qualunque pagina avesse l'MFD
        }
}

double VoloProva::distanza_limite(double x, double y) const {
    return std::min({x - terreno_.ovest(), terreno_.est() - x, y - terreno_.sud(), terreno_.nord() - y}) + LIMITE_OLTRE_DATI_M;
}

void VoloProva::avvisi_limite() {
    // Oltre il limite la missione finisce: a 10 km lo dicono il registro, l'Ekran e l'HUD, con la prua verso il centro del teatro. Si riavvisa
    // solo dopo essersi allontanati di un altro chilometro
    const double d = distanza_limite();
    if (!limite_vicino_ && d < LIMITE_AVVISO_M) {
        limite_vicino_ = true;
        annota("VICINI AL LIMITE DELLA ZONA");
    } else if (limite_vicino_ && d > LIMITE_AVVISO_M + 1000.0) {
        limite_vicino_ = false;
    }
    if (ekran_.empty() && !abbattuto_ && ghiaccio_mm_ >= 1.0) ekran_ = "GHIACCIO";
    if (!limite_vicino_ || abbattuto_ || !ekran_.empty()) return;   // un guasto vale di più
    const auto& s = aereo_.stato();
    const double xc = (terreno_.ovest() + terreno_.est()) / 2.0, yc = (terreno_.sud() + terreno_.nord()) / 2.0;
    const int prua = static_cast<int>(std::lround(std::fmod(std::atan2(xc - s.x, yc - s.y) / G + 360.0, 360.0))) % 360;
    char riga[32];
    std::snprintf(riga, sizeof riga, "LIMITE ZONA: PRUA %03d", prua);
    ekran_ = riga;
}

const Ordigno* VoloProva::arma_osservata() const {
    if (!bombe_.empty()) return &bombe_.front();
    if (difesa_ && !difesa_->missili().empty()) return &difesa_->missili().front().o;
    return nullptr;
}

int VoloProva::inquadratura_seguente(int attuale) const {
    // Senza armi in volo l'inquadratura dell'arma si salta: mostrerebbe l'inseguimento, e il tasto sembrerebbe non fare nulla. Se l'arma è
    // finita mentre la si guardava si sta già vedendo l'inseguimento: si passa alla destra.
    if (attuale >= INQUADRATURA_ARMA) return arma_osservata() ? 0 : 1;
    if (attuale + 1 == INQUADRATURA_ARMA && !arma_osservata()) return 0;
    return attuale + 1;
}

void VoloProva::angoli_prizrak(Istanza& io) const {
    io.angoli.assign(io.modello->parti.size(), 0.0);
    const double baie = std::clamp(baie_aperte_ ? 1.0 - baie_moto_ / BAIE_S : baie_moto_ / BAIE_S, 0.0, 1.0) * 90.0;
    const double torre = std::clamp(torretta_fuori_ ? 1.0 - torretta_moto_ / 4.0 : torretta_moto_ / 4.0, 0.0, 1.0) * 90.0;
    // chi è ancora lì: ad angolo esattamente zero una parte «nascosta» non si disegna. Quel che è ceduto se n'è andato
    const auto c_e = [](double angolo, bool ceduto) { return ceduto ? 0.0 : angolo == 0.0 ? 0.001 : angolo; };
    const auto andata = [this](ZonaStruttura z) { return struttura_.stadio(z) == Stadio::ceduta; };
    for (std::size_t k = 0; k < io.modello->parti.size(); ++k) {
        const std::string& n = io.modello->parti[k].nome;
        if (n.rfind("porta_baia", 0) == 0) io.angoli[k] = baie;
        else if (n == "torretta") io.angoli[k] = torre;
        else if (n == "sportello_cannone") io.angoli[k] = sportello_ * 90.0;
        else if (n == "elevone_sx") io.angoli[k] = c_e(aereo_.equilibratore(), andata(ZonaStruttura::ala_est_s) || andata(ZonaStruttura::ala_int_s));
        else if (n == "elevone_dx") io.angoli[k] = c_e(aereo_.equilibratore(), andata(ZonaStruttura::ala_est_d) || andata(ZonaStruttura::ala_int_d));
        else if (n == "ala_est_sx") io.angoli[k] = c_e(0.0, andata(ZonaStruttura::ala_est_s) || andata(ZonaStruttura::ala_int_s));
        else if (n == "ala_est_dx") io.angoli[k] = c_e(0.0, andata(ZonaStruttura::ala_est_d) || andata(ZonaStruttura::ala_int_d));
        else if (n == "ala_int_sx") io.angoli[k] = c_e(0.0, andata(ZonaStruttura::ala_int_s));
        else if (n == "ala_int_dx") io.angoli[k] = c_e(0.0, andata(ZonaStruttura::ala_int_d));
        else if (n == "deriva_sx" || n == "timone_sx") io.angoli[k] = c_e(0.0, andata(ZonaStruttura::deriva_s) || andata(ZonaStruttura::coda));
        else if (n == "deriva_dx" || n == "timone_dx") io.angoli[k] = c_e(0.0, andata(ZonaStruttura::deriva_d) || andata(ZonaStruttura::coda));
        else if (n.rfind("flap_", 0) == 0) io.angoli[k] = c_e(conf_.flap(n.ends_with("_sx") ? 0 : 1), conf_.flap_strappato(n.ends_with("_sx") ? 0 : 1) || andata(n.ends_with("_sx") ? ZonaStruttura::ala_int_s : ZonaStruttura::ala_int_d));
        else if (n == "aerofreno") io.angoli[k] = conf_.aerofreno();
        else if (n == "aerofreno_vano") io.angoli[k] = conf_.aerofreno() > 0.0 || conf_.aerofreno_strappato() ? 0.001 : 0.0;
        else if (n == "vano_ant") io.angoli[k] = conf_.gamba(0) > 0.0 || conf_.portello(0) > 0.0 || conf_.portello_perso(0) ? 0.001 : 0.0;
        else if (n == "vano_sx") io.angoli[k] = conf_.gamba(1) > 0.0 || conf_.portello(1) > 0.0 || conf_.portello_perso(1) ? 0.001 : 0.0;
        else if (n == "vano_dx") io.angoli[k] = conf_.gamba(2) > 0.0 || conf_.portello(2) > 0.0 || conf_.portello_perso(2) ? 0.001 : 0.0;
        else if (n == "gamba_anteriore") io.angoli[k] = conf_.gamba(0) * 90.0;
        else if (n == "gamba_sinistra") io.angoli[k] = conf_.gamba(1) * 90.0;
        else if (n == "gamba_destra") io.angoli[k] = conf_.gamba(2) * 90.0;
        else if (n.rfind("portello_ant", 0) == 0) io.angoli[k] = conf_.portello(0) * 90.0;
        else if (n == "portello_sx") io.angoli[k] = conf_.portello(1) * 90.0;
        else if (n == "portello_dx") io.angoli[k] = conf_.portello(2) * 90.0;
        // 0.90: la sonda e il suo sportello; il vano si vede quando lo sportello non è chiuso
        else if (n == "sportello_sonda") io.angoli[k] = sonda_.sportello() * SPORTELLO_SONDA_DEG;
        else if (n == "sonda") io.angoli[k] = sonda_.braccio() * SONDA_GIRO_DEG;
        else if (n == "sonda_vano") io.angoli[k] = sonda_.aperta() ? 0.001 : 0.0;
    }
    // Le gambe (0.70): la ruota disegnata sta dove la fisica ha la sua. Il modello le ha un poco più lunghe della gamba vera, e da ferme la molla
    // si schiaccia: lo stelo rientra di quel tanto, così la ruota poggia sul suolo e non ci affonda
    io.corse.assign(io.modello->parti.size(), 0.0);
    const auto& s = aereo_.stato();
    const double suolo = suolo_ruote(s.x, s.y);
    const double inclina = std::max(std::cos(io.beccheggio * G) * std::cos(io.rollio * G), 0.5);
    for (std::size_t k = 0; k < io.modello->parti.size(); ++k) {
        const std::string& n = io.modello->parti[k].nome;
        const int i = n == "gamba_anteriore" ? 0 : n == "gamba_sinistra" ? 1 : n == "gamba_destra" ? 2 : -1;
        if (i < 0 || conf_.gamba(i) <= 0.0) continue;
        const auto& g = conf_.dati().gambe[static_cast<std::size_t>(i)];
        const double ruota = s.z + corpo_a_mondo(io.prua, io.beccheggio, io.rollio, {g.x, g.y, gamba_m()})[2];   // la ruota della fisica, gamba tutta fuori
        const double schiaccia = conf_.gamba(i) >= 1.0 ? std::clamp(suolo - ruota, 0.0, 0.6) / inclina : 0.0;
        io.corse[k] = std::clamp((BARICENTRO_SUL_VENTRE_M + fondo_gamba(*io.modello, k) - gamba_m()) * conf_.gamba(i) + schiaccia, 0.0, 0.8);
    }
}

void VoloProva::disegna_esterna(Tela& t, const Posa& a) {
    // la vista esterna: il Prizrak col suo modello (baie, torretta ed elevoni nelle loro posizioni), le armi in volo,
    // la difesa e gli effetti, su tutto lo schermo. Inquadrature: i sei lati dell'aereo (l'orizzonte resta dritto: seguono
    // solo la prua) e l'ultima dietro l'arma in volo verso il suo bersaglio.
    const Rettangolo r{0, 0, LARGHEZZA_TELA, ALTEZZA_TELA};
    const double p = a.prua * G;
    const std::array<double, 3> avanti{std::sin(p), std::cos(p), 0.0}, destra{std::cos(p), -std::sin(p), 0.0};
    std::array<double, 3> da{}, verso{a.x, a.y, a.z};
    std::string nome;
    const Ordigno* arma = arma_osservata();
    if (inquadratura_ == INQUADRATURA_ARMA && arma) {
        const double v = std::max(std::sqrt(arma->vx * arma->vx + arma->vy * arma->vy + arma->vz * arma->vz), 1.0);
        da = {arma->x - arma->vx / v * 25.0, arma->y - arma->vy / v * 25.0, arma->z - arma->vz / v * 25.0 + 4.0};
        verso = arma->d->tipo == TipoArma::missile ? std::array<double, 3>{a.x, a.y, a.z}
                                                   : std::array<double, 3>{arma->x + arma->vx, arma->y + arma->vy, arma->z + arma->vz};
        if (arma->d->tipo != TipoArma::missile && punto_) verso = *punto_;
        nome = arma->d->tipo == TipoArma::missile ? "DIETRO IL MIM-23B" : "DIETRO LA KAB-500L";
    } else {
        // finita l'arma che si guardava: l'inseguimento
        const InquadraturaEsterna& q = INQUADRATURE[inquadratura_ < INQUADRATURA_ARMA ? inquadratura_ : 0];
        da = {a.x + avanti[0] * q.avanti + destra[0] * q.destra, a.y + avanti[1] * q.avanti + destra[1] * q.destra, a.z + q.su};
        nome = q.nome;
    }
    if (eiezione_.partita()) {
        // si guarda chi è uscito, con l'aereo che se ne va
        const auto& q = eiezione_.posizione();
        verso = {q[0], q[1], q[2]};
        da = {q[0] - 30.0 * avanti[0], q[1] - 30.0 * avanti[1], std::max(q[2] + 8.0, terreno_.quota(q[0] - 30.0 * avanti[0], q[1] - 30.0 * avanti[1]) + 4.0)};
        nome = eiezione_.a_terra() ? "A TERRA" : "IL PILOTA";
    }
    if (soggetto_m_ > 0.0) {
        // 0.82.1, la vista di prova: il soggetto in primo piano, il Prizrak oltre
        double ux = a.x - soggetto_[0], uy = a.y - soggetto_[1];
        const double n = std::max(std::hypot(ux, uy), 1.0);
        ux /= n, uy /= n;
        verso = soggetto_;
        da = {soggetto_[0] - ux * soggetto_m_ * 0.8 + uy * soggetto_m_ * 0.45, soggetto_[1] - uy * soggetto_m_ * 0.8 - ux * soggetto_m_ * 0.45, soggetto_[2] + soggetto_m_ * 0.35};
        nome = "VISTA DI PROVA";
    } else if (soggetto_m_ < 0.0) {
        da = camera_prova_, verso = soggetto_;
        nome = "VISTA DI PROVA";
    }
    da[2] = std::max(da[2], terreno_.quota(da[0], da[1]) + 2.0);
    const double dx = verso[0] - da[0], dy = verso[1] - da[1], dz = verso[2] - da[2];
    // Il campo verticale è quello di sempre: 60° su 4:3, 75,2° su 16:9. L'immagine più larga mostra più mondo ai lati e non taglia sopra e sotto
    const double campo = 2.0 * std::atan(std::tan(30.0 * G) * 0.75 * r.w / r.h) / G;
    const Camera cam({da[0], da[1], da[2]}, std::atan2(dx, dy) / G, std::atan2(dz, std::hypot(dx, dy)) / G, 0.0, r, campo);
    luci_della_scena();
    resa_->disegna(t, cam, il_);
    mondo_sul_suolo(t, cam, il_.visibilita, 0.0);
    if (il_.ombre_modelli > 0.0) {
        if (difesa_) resa_->disegna_ombre(t, cam, difesa_->istanze());
        resa_->disegna_ombre(t, cam, istanze_luoghi());
        resa_->disegna_ombre(t, cam, scena_mondo_.vicini);
    }
    mondo_modelli(t, cam, 0.0);
    if (!istanze_celle_.empty()) resa_->disegna_istanze(t, cam, istanze_celle_, 0.0);
    // il Prizrak e le armi come istanze: l'origine del modello è sotto il ventre al centro dell'ingombro, il baricentro
    // 1,4 m dietro (dossier 09 §5.3) e BARICENTRO_SUL_VENTRE_M sopra
    std::vector<Istanza> ist = difesa_ ? difesa_->istanze() : std::vector<Istanza>{};
    if (nato_) ist.insert(ist.end(), nato_->istanze().begin(), nato_->istanze().end());   // 0.82: i pezzi in posizione
    if (patto_) ist.insert(ist.end(), patto_->armi().istanze().begin(), patto_->armi().istanze().end());   // 0.84
    if (!schianto_ || abbattuto_) {
        Istanza io;
        io.modello = mod_prizrak_.get();
        const auto o = corpo_a_mondo(a.prua, a.becc, a.rollio, {1.4, 0.0, BARICENTRO_SUL_VENTRE_M});
        io.x = a.x + o[0];
        io.y = a.y + o[1];
        io.z = a.z + o[2];
        io.prua = a.prua;
        io.beccheggio = a.becc;
        io.rollio = a.rollio;
        io.relitto = abbattuto_;
        angoli_prizrak(io);
        ist.push_back(std::move(io));
    }
    auto arma_in_volo = [&](const Ordigno& o, const Modello* m) {
        if (!m) return;
        Istanza x;
        x.modello = m;
        const double vh = std::hypot(o.vx, o.vy);
        x.prua = std::atan2(o.vx, o.vy) / G;
        x.beccheggio = std::atan2(o.vz, vh) / G;
        // l'origine del modello è al suolo al centro: il punto materiale sta mezzo diametro più su
        x.x = o.x;
        x.y = o.y;
        x.z = o.z - 0.5 * o.d->diametro * std::cos(x.beccheggio * G);
        x.angoli.assign(m->parti.size(), 0.0);
        ist.push_back(std::move(x));
    };
    for (const auto& b : bombe_) arma_in_volo(b, mod_kab_.get());
    if (difesa_)
        for (const auto& mi : difesa_->missili()) arma_in_volo(mi.o, mod_mim_.get());
    if (nato_)   // 0.82: i missili NATO in volo, col modello che c'è (quello del MIM-23B: gli altri non hanno ancora il loro)
        for (const auto& mi : nato_->missili()) arma_in_volo(mi.o, mod_mim_.get());
    if (patto_)   // 0.84: e quelli del Patto, con lo stesso modello in attesa dei loro
        for (const auto& mi : patto_->armi().missili()) arma_in_volo(mi.o, mod_mim_.get());
    if (patto_nato_)
        for (const auto& mi : patto_nato_->armi().missili()) arma_in_volo(mi.o, mod_mim_.get());
    resa_->disegna_istanze(t, cam, ist, static_cast<double>(passi_) / 60.0);
    resa_->disegna_istanze(t, cam, istanze_luoghi(), static_cast<double>(passi_) / 60.0);
    if (!squadre_vive_.empty()) resa_->disegna_istanze(t, cam, squadre_vive_, static_cast<double>(passi_) / 60.0);
    if (!luci_ora_.empty()) resa_->disegna_luci(t, cam, luci_ora_);
    resa_->disegna_particelle(t, cam, effetti_.particelle());
    // didascalia e dati essenziali
    const auto ch = static_cast<std::uint8_t>(blocco::HUD + 6), om = static_cast<std::uint8_t>(blocco::HUD);
    b7_.disegna(t, 6, 5, "VISTA ESTERNA · " + nome + " · F5 CAMBIA · F1 COCKPIT", ch, Allinea::sinistra, om);
    b7_.disegna(t, 6, ALTEZZA_TELA - 14,
                "V " + numero(aereo_.velocita_indicata() * 3.6, 0) + "  H " + numero(a.z, 0) + "  R " +
                    numero(a.z - terreno_.quota(a.x, a.y), 0) + "  PRUA " + numero(std::fmod(a.prua + 360.0, 360.0), 0),
                ch, Allinea::sinistra, om);
    if (!ekran_.empty()) b7_.disegna(t, LARGHEZZA_TELA - 6, ALTEZZA_TELA - 14, "EKRAN: " + ekran_, ch, Allinea::destra, om);
}

void VoloProva::fotografia(Tela& t, const Rettangolo& r, const std::array<double, 3>& da, const std::array<double, 3>& verso,
                           double campo) {
    const double dx = verso[0] - da[0], dy = verso[1] - da[1], dz = verso[2] - da[2];
    const Camera cam({da[0], da[1], da[2]}, std::atan2(dx, dy) / G, std::atan2(dz, std::hypot(dx, dy)) / G, 0.0, r, campo);
    // di giorno: palette e foschia del giorno, qualunque sia l'ora del volo
    const Illuminazione salvata = il_;
    const Luce prima = luce_ora_;
    il_ = il_giorno_;
    cambia_luce(Luce::giorno);
    const double el = sole_el_;
    sole_el_ = 30.0;
    disegna_mondo(t, cam);
    sole_el_ = el;
    il_ = salvata;
    cambia_luce(prima);
}

void VoloProva::fotografia_aereo(Tela& t, const Rettangolo& r, double x, double y, double z, double prua, double becc, double rollio) {
    // da dietro e di lato, un po' più in alto. STIMA: quel che ci sta in un riquadro
    constexpr double DIETRO_M = 34.0, LATO_M = 20.0, SOPRA_M = 9.0;
    const double p = prua * G, ax = std::sin(p), ay = std::cos(p), dx = std::cos(p), dy = -std::sin(p);
    if (mod_prizrak_) {
        Istanza io;
        io.modello = mod_prizrak_.get();
        io.x = x, io.y = y, io.z = z - BARICENTRO_SUL_VENTRE_M;
        io.prua = prua, io.beccheggio = becc, io.rollio = rollio;
        angoli_prizrak(io);
        foto_io_ = {io};
    }
    fotografia(t, r, {x - ax * DIETRO_M + dx * LATO_M, y - ay * DIETRO_M + dy * LATO_M, z + SOPRA_M}, {x, y, z}, 34.0);
    foto_io_.clear();
}

Rettangolo VoloProva::area_torretta() const {
    if (pagina_[1] != TV) return {0, 0, 0, 0};
    if (ingr_.livello == 3) {
        if (mfd_pieno(1)) return PIENO_IMMAGINE;
        const Rettangolo& q = geometria_.mfd.schermo;   // nell'altro MFD, accanto, a due volte
        return {PIENO_ALTRO.x + q.x * 2, PIENO_ALTRO.y + q.y * 2, q.w * 2, q.h * 2};
    }
    if (vista_ == "sensore") return cockpit_.interno("sensore", "immagine");
    if (vista_ != "frontale" && vista_ != "basso") return {0, 0, 0, 0};
    const Rettangolo r = cockpit_.interno(vista_, "mfd_d");
    if (ingr_.livello == 2) {
        const Rettangolo& so = ingr_.sorgente;
        const Rettangolo& fi = ingr_.finestra;
        if (ingr_.zona == "mfd_d") return {fi.x + (r.x - so.x) * 2, fi.y + (r.y - so.y) * 2, r.w * 2, r.h * 2};
        // la finestra di un'altra zona sopra l'immagine: lì il clic è suo
        if (r.x < fi.x + fi.w && fi.x < r.x + r.w && r.y < fi.y + fi.h && fi.y < r.y + r.h) return {0, 0, 0, 0};
    }
    return r;
}

void VoloProva::ruote_passo(const ComandiBanco& c, double dt) {
    visiera_pos_ = std::clamp(visiera_pos_ + (visiera_giu_ ? dt : -dt) / 0.4, 0.0, 1.0);
    if (c.freno_fermo) {
        freno_stazionamento_ = !freno_stazionamento_;
        annota(freno_stazionamento_ ? "FRENO DI STAZIONAMENTO TIRATO" : "FRENO DI STAZIONAMENTO VIA");
    }
    if (!regole_.ruote) return;
    const auto& s = aereo_.stato();
    const double suolo = suolo_ruote(s.x, s.y);
    if (s.z - suolo > 12.0) {
        aereo_.contatto({});
        return;
    }
    const double v = aereo_.velocita_suolo() * 3.6;
    const bool cemento = luoghi_->sulla_pista(s.x, s.y);
    if (!cemento && (aereo_.a_terra() || aereo_.scafo_a_terra() || s.z - suolo < 3.0) && static_cast<double>(passi_) / 60.0 - strada_s_ >= 0.5) {
        strada_s_ = static_cast<double>(passi_) / 60.0;
        su_strada_ = luoghi_->su_strada(s.x, s.y);
    }
    ContattoSuolo cont = contatto_ruote(conf_, suolo, v, volo_.pedaliera, c.freni || freno_stazionamento_ ? 1.0 : 0.0, cemento || su_strada_, aereo_.impianti_idraulici() > 0);
    for (auto& g : cont.gambe) g.z = gamba_m();
    // la pancia: μ del dossier 24 §A3.3
    const Suolo tipo_suolo = terreno_.suolo_a(s.x, s.y);
    cont.mu_scafo = cemento || su_strada_ ? 0.22 : tipo_suolo == Suolo::prati ? 0.35 : 0.55;
    // l'acqua: 100–200 m da 250 km/h, 3–5 g al primo colpo (NACA F7U, dossier 24 §P2)
    if (tipo_suolo == Suolo::acqua && regole_.ammaraggio && !cemento && !su_strada_) cont.mu_scafo = 1.8;
    cont.scafo_attivo = regole_.schianto;
    // Il calore e le gomme (dossier 25 §P3): fade da 450 °C, a metà a 800. Il tappo del cerchio a 190 °C: gomma a terra. Oltre i 420 km/h al suolo per più di 5 s la gomma si rompe
    constexpr double DT_RUOTE = 1.0 / 60.0;
    for (int i = 0; i < 3; ++i) {
        const auto k = static_cast<std::size_t>(i);
        GambaSuolo& gg = cont.gambe[k];
        const double fade = 1.0 - 0.5 * std::clamp((freno_t_[k] - 450.0) / 350.0, 0.0, 1.0);
        gg.freno_n *= fade;
        const double F = std::min(gg.freno_n, cont.mu_freno * aereo_.carico_gamba(i));
        freno_t_[k] += (F * (v / 3.6) / 60000.0 - (freno_t_[k] - 15.0) / 900.0) * DT_RUOTE;
        cerchio_t_[k] += (15.0 + 0.6 * (freno_t_[k] - 15.0) - cerchio_t_[k]) / 240.0 * DT_RUOTE;
        gomma_oltre_s_[k] = aereo_.carico_gamba(i) > 0.0 && v > 420.0 ? gomma_oltre_s_[k] + DT_RUOTE : 0.0;
        if (!gomma_giu_[k] && (cerchio_t_[k] >= 190.0 || gomma_oltre_s_[k] > 5.0)) {
            gomma_giu_[k] = true;
            annota(cerchio_t_[k] >= 190.0 ? "IL TAPPO HA CEDUTO: GOMMA A TERRA, " + conf_.dati().gambe[k].nome : "GOMMA SCOPPIATA: TROPPO VELOCE, " + conf_.dati().gambe[k].nome);
        }
        if (gomma_giu_[k]) gg.mu_extra = 0.25;
    }
    aereo_.contatto(cont);
    // la torre: la Sosna non parla, ha una lampada. Rossa, poi verde. Partire prima non ferma nessuno, ma resta scritto (dossier 26)
    if (parte_a_terra_ && !torre_verde_) {
        if (passi_ == 60) annota("TORRE: LAMPADA ROSSA, ASPETTA");
        if (passi_ >= 20 * 60 && eventi_accesi_ && eventi_.annullata && eventi_.in_pista) {
            // 0.88 (P19): la sortita è annullata in testata pista. Il verde non arriva: al suo posto il rosso a lampi (volo_ordini.cpp)
        } else if (passi_ >= 20 * 60) {
            torre_verde_ = true;
            annota("TORRE: LAMPADA VERDE, PISTA LIBERA. RADIO MUTA");
        } else if (v > 30.0 && !senza_verde_) {
            senza_verde_ = true;
            annota("PARTITO SENZA IL VERDE DELLA TORRE");
        }
    }
}

void VoloProva::ruote_dopo() {
    if (!regole_.ruote) return;
    const auto& s = aereo_.stato();
    const double suolo = suolo_ruote(s.x, s.y);
    if (aereo_.a_terra()) {
        const DatiConfigurazione& d = conf_.dati();
        const double scende = -aereo_.verso_mondo({s.u, s.v, s.w})[2];
        if (!a_terra_prima_ && decollato_) {
            // il contatto: quanto forte e quanto dopo la soglia. Massa alta: −0,3 m/s per ogni 1000 kg sopra le 22 t (dossier 25 §P6)
            contatto_ms_ = scende;
            contatto_m_ = guida_.accesa() ? -guida_.leggi(s.x, s.y, s.z).lungo : 0.0;
            annota(scende <= 1.5 ? "CONTATTO BUONO" : scende <= 3.0 ? "CONTATTO DURO" : "CONTATTO MOLTO DURO");
            suono("gomme", std::clamp(0.4 + scende * 0.2, 0.4, 1.0));
            if (scende > 1.5) suono("klunk", 0.8, 0.7);
        }
        const double rottura = d.su_rottura - std::max(aereo_.massa() - 22000.0, 0.0) / 1000.0 * 0.3;
        if (!a_terra_prima_ && scende > rottura)
            for (int i = 0; i < 3; ++i)
                if (aereo_.carico_gamba(i) > 0.0) conf_.gamba_cede(i, "TROPPO DURO, HA CEDUTO");
        // Fuori dal cemento: sulla strada regge. Sul prato duro cede di rado, sul campo molle presto, cominciando dal ruotino. Dossier 24 §P1; ritmi STIMA
        const double kmh = aereo_.velocita_suolo() * 3.6;
        if (!luoghi_->sulla_pista(s.x, s.y) && !su_strada_) {
            const bool prato = terreno_.suolo_a(s.x, s.y) == Suolo::prati;
            const double ritmo = prato ? (kmh > 150.0 ? 0.05 : 0.0) + (kmh > d.su_erba_kmh + 80.0 ? 0.3 : 0.0) : kmh > 100.0 ? 0.5 : 0.0;
            fuori_h_ += ritmo / 60.0;
            if (fuori_h_ >= fuori_soglia_) {
                const int g = conf_.gamba_bloccata_giu(0) ? 0 : conf_.gamba_bloccata_giu(1) ? 1 : 2;
                conf_.gamba_cede(g, "FUORI PISTA, HA CEDUTO");
                fuori_h_ = 0.0;
                const std::uint64_t z = (static_cast<std::uint64_t>(passi_) + 31u) * 0x9E3779B97F4A7C15ull;
                fuori_soglia_ = 0.3 - std::log(std::max(static_cast<double>((z >> 40) & 0xFFFFFF) * 0x1.0p-24, 1e-6));
            }
        }
    }
    const bool tocca_qualcosa = aereo_.a_terra() || aereo_.scafo_a_terra();
    if (aereo_.scafo_a_terra() && !scafo_prima_ && !aereo_.a_terra()) pancia_primo_contatto();
    else if (aereo_.scafo_a_terra() && !scafo_prima_ && pancia_classe_ < 0 && aereo_.velocita_suolo() > 5.0 && aereo_.beccheggio() < 8.0) pancia_primo_contatto();   // una gamba ha ceduto. A muso alto è la coda, non la pancia
    scafo_prima_ = aereo_.scafo_a_terra();
    // bosco e case non sono un fondo: a velocità è la fine (dossier 24 §A3.3). L'acqua ha le sue regole
    if (tocca_qualcosa && regole_.schianto && !luoghi_->sulla_pista(s.x, s.y) && !su_strada_) {
        const Suolo q = terreno_.suolo_a(s.x, s.y);
        if (q == Suolo::acqua && regole_.ammaraggio) {
            if (acqua_classe_ < 0 && aereo_.velocita_suolo() * 3.6 > 30.0) acqua_primo_contatto();
        } else if (aereo_.velocita_suolo() * 3.6 > 60.0 && (q == Suolo::acqua || q == Suolo::latifoglie || q == Suolo::conifere || q == Suolo::abitato)) {
            ala_a_terra_ = true;
        }
    }
    if (acqua_classe_ >= 0) acqua_passo(1.0 / 60.0);
    a_terra_prima_ = aereo_.a_terra();
    if (!decollato_ && s.z - suolo > 10.0) decollato_ = true;
    if (s.z - suolo > 8.0) return;
    // l'estremità d'ala e la coda: dossier 25, limite di coda 13°
    const double b = aereo_.dati().apertura / 2.0;
    for (const double lato : {-b, b})
        if (s.z + aereo_.verso_mondo({-3.0, lato, 1.0})[2] < suolo) {
            // l'ala a terra: oltre i 15° di rollio è la ruota sull'ala, e finisce; sotto si rovina (dossier 24 §P1)
            if (std::abs(aereo_.rollio()) > 15.0) ala_a_terra_ = true;
            else if (!ala_colpita_ && regole_.schianto) {
                ala_colpita_ = true;
                annota("L'ALA HA TOCCATO");
                struttura_.colpo(lato < 0.0 ? ZonaStruttura::ala_est_s : ZonaStruttura::ala_est_d, 0.5);
            }
        }
    if (!coda_toccata_ && s.z + aereo_.verso_mondo({-8.0, 0.0, 0.53})[2] < suolo) {
        coda_toccata_ = true;
        annota("LA CODA HA TOCCATO");
        if (regole_.schianto) struttura_.colpo(ZonaStruttura::coda, 0.4);
    }
}

double VoloProva::gamba_m() const {
    return regole_.carrello_lungo ? conf_.dati().gambe[0].z : 2.0;   // fino alla 0.69 la gamba era di 2,0 m: i nastri di allora
}

double VoloProva::suolo_ruote(double x, double y) const {
    double z = 0.0;
    return luoghi_->suolo_pista(x, y, z) ? std::max(z, terreno_.quota(x, y)) : terreno_.quota(x, y);
}

VoloProva::Fermo VoloProva::fermo() const {
    if (acqua_classe_ >= 0 || !regole_.ruote || !decollato_ || schianto_ || eiezione_.partita() || !(aereo_.a_terra() || aereo_.scafo_a_terra()) || aereo_.velocita_suolo() > 1.0) return Fermo::no;
    const auto& s = aereo_.stato();
    if (!luoghi_->sulla_pista(s.x, s.y)) return Fermo::fuori;
    const auto piste = piste_guida();
    double meglio = 1e18;
    const PistaGuida* q = nullptr;
    for (const PistaGuida& p : piste)
        if (const double d = std::hypot(p.x - s.x, p.y - s.y); d < meglio) meglio = d, q = &p;
    if (!q) return Fermo::fuori;
    return q->nostra ? Fermo::sosna : q->amica ? Fermo::pista_amica : Fermo::pista_nemica;
}

bool VoloProva::emette() const {
    // anche l'RSBN, finché è la fonte scelta: interroga il faro (fino alla 0.72.5 non contava)
    const bool rsbn = regole_.correzioni_072 && avionica_.funziona(Avionica::rsbn) && fonte_fix_ == FIX_RSBN;
    // 0.78: l'interrogazione IFF finché dura (08 §6.1). IRST e casco no; il telemetro laser dell'IRST nel 1986 non lo sente nessuno
    return avionica_.funziona(Avionica::radioaltimetro) || avionica_.funziona(Avionica::doppler) || suolo_attivo_ || radar_meteo_emette() || rsbn || (regole_.sensori_078 && iff_emette()) || radar_bordo_emette();   // 0.80: il radar di bordo
}

void VoloProva::guasto_esercizio(const std::string& quale) {
    // come lo fa l'istruttore: spegne il motore, o il Doppler, con l'interruttore. Si può riaccendere, ma il compito dice di no
    const int m = quale == "motore_sinistro" ? 0 : quale == "motore_destro" ? 1 : -1;
    if (m >= 0 && aereo_.motore_acceso(m)) sistemi_.interruttore_motore(m, aereo_);
    if (quale == "doppler" && avionica_.inserito(Avionica::doppler)) avionica_.interruttore(Avionica::doppler);
}

PistaGuida VoloProva::pista_sosna() const {
    for (const PistaGuida& p : piste_guida())
        if (p.nostra) return p;
    return {};
}

std::vector<PistaGuida> VoloProva::piste_guida() const {
    std::vector<PistaGuida> r;
    for (const Luogo& l : luoghi_->tutti()) {
        if (l.pista_m <= 0.0) continue;
        PistaGuida p;
        p.nome = l.nome, p.x = l.x, p.y = l.y, p.z = suolo_ruote(l.x, l.y), p.prua = l.pista_prua, p.lunghezza = l.pista_m;
        p.nostra = l.nome.find("Sosna") != std::string::npos;
        p.amica = l.fazione == "patto" || l.fazione == "civile_rdt";
        p.prmg = l.fazione == "patto";
        r.push_back(std::move(p));
    }
    return r;
}

void VoloProva::guida_su(const std::string& nome) {
    const auto& s = aereo_.stato();
    for (const PistaGuida& p : piste_guida())
        if (p.nome.find(nome) != std::string::npos) {
            guida_.scegli(p, s.x, s.y);
            annota("GUIDA: " + p.nome);
            return;
        }
}

void VoloProva::guida_prossima() {
    // La Sosna, poi le tre piste più vicine, poi spenta. Se non è la nostra si chiede via radio: si sente
    const auto& s = aereo_.stato();
    auto piste = piste_guida();
    std::stable_sort(piste.begin(), piste.end(), [&](const PistaGuida& a, const PistaGuida& b) {
        if (a.nostra != b.nostra) return a.nostra;
        return std::hypot(a.x - s.x, a.y - s.y) < std::hypot(b.x - s.x, b.y - s.y);
    });
    guida_scelta_ = guida_scelta_ + 1 >= std::min<int>(4, static_cast<int>(piste.size())) ? -1 : guida_scelta_ + 1;
    auth_guida_s_ = -1.0;
    if (guida_scelta_ < 0) {
        guida_.spegni();
        annota("GUIDA SPENTA");
        return;
    }
    const PistaGuida& p = piste[static_cast<std::size_t>(guida_scelta_)];
    guida_.scegli(p, s.x, s.y);
    annota("GUIDA: " + p.nome);
    if (!p.nostra && radio_accesa()) {
        const double t = static_cast<double>(passi_) / 60.0;
        auth_guida_s_ = t + 6.0;
        prove_.aggiungi(4, p.amica ? ParteProva::patto : ParteProva::nato, t, "radio:atterraggio:" + p.nome, "chiede di atterrare a " + p.nome + ", via radio");
        if (p.amica) prove_.aggiungi(3, ParteProva::nato, t, "elint:atterraggio", "una voce sulla frequenza di una base: chiede di atterrare");
    }
}

void VoloProva::guida_passo(const ComandiBanco& c) {
    const auto& s = aereo_.stato();
    if (c.guida_atterraggio) guida_prossima();
    if (rientro_atteso_ && !rientro_detto_ && passi_ % 60 == 0 && !passati_.empty() && passati_.back() >= 0.0) {
        rientro_detto_ = true;
        if (!guida_.accesa()) guida_su("Sosna");
        annota("PIANO FINITO: SI RIENTRA ALLA SOSNA");
    }
    if (auth_guida_s_ > 0.0 && static_cast<double>(passi_) / 60.0 >= auth_guida_s_) {
        auth_guida_s_ = -1.0;
        annota(guida_.pista().amica ? "TORRE " + guida_.pista().nome + ": AUTORIZZATO, VENGA" : guida_.pista().nome + ": NESSUNA RISPOSTA PER NOI");
    }
    // Fermo altrove: l'aereo che non esiste è lì, e qualcuno lo vede (dossier 25 §F, dossier 23 §4.8)
    if (!fermo_detto_ && passi_ % 30 == 0) {
        const Fermo f = fermo();
        if (f != Fermo::no) {
            fermo_detto_ = true;
            const double t = static_cast<double>(passi_) / 60.0;
            const bool est = calendario_ && calendario_->a_est(s.x, s.y);
            if (f == Fermo::pista_amica) {
                prove_.aggiungi(5, ParteProva::patto, t, "teste:base", "atterrato su una base dei nostri: l'hanno visto in tanti");
            } else if (f == Fermo::pista_nemica || (f == Fermo::fuori && !est)) {
                prove_.aggiungi(8, ParteProva::nato, t, "rottami:aereo", "l'aereo è a terra dalla loro parte, intero");
                prove_.aggiungi(9, ParteProva::nato, t, "uomo:pilota", "il pilota è nelle loro mani");
            } else if (f == Fermo::fuori) {
                prove_.aggiungi(5, ParteProva::civili, t, "teste:campo", "un aereo strano, fermo in un campo");
            }
        }
    }
    guida_.passo(s.x, s.y, s.z, aereo_.prua(), !aereo_.a_terra());
    const int m = guida_.accesa() && guida_.agganciata() ? guida_.leggi(s.x, s.y, s.z).marker : 0;
    if (m != 0 && m != marker_) suono(m == 1 ? "marker_esterno" : "marker_interno", 0.8);
    marker_ = m;
}

void VoloProva::paracadute_passo(const ComandiBanco& c, double dt) {
    // Una volta a volo: 1 s di ritardo, 1,5 s per aprirsi. Sopra i 320 km/h si strappa nel primo mezzo secondo; aperto, se si riaccelera lo stesso. Lasciato andare resta dov'è: chi lo raccoglie, lo trova (dossier 25 §P3)
    const double kmh = aereo_.velocita_indicata() * 3.6;
    if (c.paracadute) {
        if (parac_stato_ == 0) {
            parac_stato_ = 1, parac_t_ = 0.0;
            suono("klunk", 0.7);
            suoni_in_viaggio_.push_back({static_cast<double>(passi_) / 60.0 + 1.0, EventoSuono{"vela", 0.8, 1.0, 0.0, true}});
            annota("PARACADUTE FRENO");
        } else if (parac_stato_ == 1 || parac_stato_ == 2) {
            parac_stato_ = 3;
            lascia_pezzo(60.0, false);
            annota("PARACADUTE SGANCIATO");
        }
    }
    if (parac_stato_ == 1 || parac_stato_ == 2) {
        parac_t_ += dt;
        parac_f_ = std::clamp((parac_t_ - 1.0) / 1.5, 0.0, 1.0);
        if (parac_t_ >= 2.5) parac_stato_ = 2;
        if (kmh > 320.0 && parac_t_ > 0.5) {
            parac_stato_ = 3;
            lascia_pezzo(60.0, false);
            suono("klunk", 1.0, 0.7);
            annota("PARACADUTE STRAPPATO: TROPPO VELOCE");
        }
    }
    if (parac_stato_ == 3) parac_f_ = 0.0;
    if (const auto it = posizioni_.find("parac"); it != posizioni_.end()) it->second = parac_stato_ == 1 || parac_stato_ == 2 ? 1 : 0;
}

void VoloProva::pancia_primo_contatto() {
    // Le classi dell'attimo del contatto (dossier 24 §P1): vince la peggiore, due gravi fanno una classe in più
    const auto& s = aereo_.stato();
    const auto vm = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vz = std::max(-vm[2], 0.0), kmh = aereo_.velocita_indicata() * 3.6;
    const double vs = std::sqrt(2.0 * aereo_.massa() * 9.80665 / (1.225 * aereo_.dati().superficie * 1.05)) * 3.6, rv = kmh / std::max(vs, 1.0);
    const double th = aereo_.beccheggio(), fi = std::abs(aereo_.rollio()), be = std::abs(aereo_.beta());
    const auto classe = [](bool c3, bool c2, bool c1) { return c3 ? 3 : c2 ? 2 : c1 ? 1 : 0; };
    const std::array<int, 5> cl{classe(vz > 8.0, vz > 4.0, vz > 2.0), classe(rv > 1.6, rv > 1.35, rv > 1.2 || rv < 1.05), classe(th < -3.0, th < 0.0 || th > 12.0, th < 3.0 || th > 8.0),
                                classe(fi > 15.0, fi > 5.0, fi > 2.0), classe(be > 25.0, be > 10.0, be > 3.0)};
    int k = *std::max_element(cl.begin(), cl.end());
    if (k >= 2 && std::count_if(cl.begin(), cl.end(), [](int c) { return c >= 2; }) >= 2) k = std::min(k + 1, 3);
    pancia_classe_ = std::max(pancia_classe_, k);
    static constexpr const char* NOMI[4] = {"BUONO", "DURO", "GRAVE", "CATASTROFICO"};
    annota(std::string("PANCIA: CONTATTO ") + NOMI[k]);
    suono("colpo_metallo", 1.0, 0.6);
    suono("esplosione", 0.4, 1.8);
    if (k >= 3 && regole_.schianto) {
        ala_a_terra_ = true;
        return;
    }
    if (regole_.schianto) {
        static constexpr double COLPO[3] = {0.1, 0.35, 0.7};
        struttura_.colpo(ZonaStruttura::fusoliera, COLPO[k]);
        if (k >= 2) struttura_.colpo(ZonaStruttura::coda, 0.5);
    }
    // Il fuoco: dal carburante, dal fondo, dai motori accesi. Forma del dossier 24 §P2. Il caso dal volo: stesso volo, stesso esito
    const bool cemento = luoghi_->sulla_pista(s.x, s.y);
    const double kg = aereo_.carburante();
    const double acceso = aereo_.giri() > 0.05 ? 2.0 : 1.0;
    const double p_fuoco = std::min((kg > 6000.0 ? 3.0 : kg > 3000.0 ? 2.0 : kg > 1000.0 ? 1.0 : 0.5) * (cemento ? 0.05 : 0.02) * acceso * (k >= 2 ? 3.0 : 1.0), 0.9);
    const std::uint64_t z = (static_cast<std::uint64_t>(passi_) ^ 0xF0C0ull) * 0x9E3779B97F4A7C15ull;
    if (static_cast<double>((z >> 40) & 0xFFFFFF) * 0x1.0p-24 < p_fuoco) {
        fuoco_pancia_ = true;
        annota("FUOCO A BORDO: VIA DI LÌ");
    }
    if (k >= 1 && static_cast<double>((z >> 16) & 0xFFFFFF) * 0x1.0p-24 < (k == 1 ? 0.05 : 0.35)) {
        pilota_ferito_ = true;
        annota("IL PILOTA È FERITO");
    }
}

// 0.104.1 (regola d93_01041, D93): la Beryoza spenta o guasta non dice niente a nessuno. Fino alla 0.104.0 la riga AGG dell'HUD, la spia PERICOLO,
// la striscia delle viste e la musica leggevano l'elenco dei contatti anche ad apparato spento
bool VoloProva::beryoza_funziona() const { return !regole_.d93_01041 || avionica_.funziona(Avionica::spo15); }

// La sigla del tipo sul pannello: dalla cartuccia del teatro (regola d93_01041), vuota se il radar non c'è; fino alla 0.104.0 MED per un radar
// d'inseguimento e SCO per tutti gli altri, caccia compresi
std::string VoloProva::sigla_spo15(const Contatto& c) const {
    if (!regole_.d93_01041) return c.genere == TipoRadar::inseguimento ? "MED" : "SCO";
    return c.sigla >= 0 && c.sigla < static_cast<int>(std::size(DatiBeryoza::SIGLE)) ? DatiBeryoza::SIGLE[c.sigla] : "";
}

bool VoloProva::in_pericolo() const {
    if (abbattuto_ || sistemi_.grave(aereo_) || avionica_.grave()) return true;
    if (difesa_ && beryoza_funziona())
        for (const auto& c : difesa_->beryoza())
            if (c.aggancio) return true;
    return false;
}

bool VoloProva::allarme_in_cabina() const {
    return in_pericolo() || avviso_in_vista() || avviso_lancio() || (difesa_ && beryoza_funziona() && !difesa_->beryoza().empty());
}

void VoloProva::acqua_primo_contatto() {
    // Dossier 24 §P2. Il muso alto e piano: 3–5 g, salta, 100–200 m. Muso giù o caduta forte: 8–12 g. Le ruote fuori lo capovolgono
    const auto& s = aereo_.stato();
    const auto vm = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vz = std::max(-vm[2], 0.0), th = aereo_.beccheggio(), fi = std::abs(aereo_.rollio());
    suono("esplosione", 0.6, 1.6);
    for (int i = 0; i < 12; ++i) {   // il getto d'acqua: bianco, dietro
        const auto p = aereo_.verso_mondo({-4.0 * i, 0.0, 0.0});
        effetti_.scia(s.x + p[0], s.y + p[1], s.z + 1.0);
    }
    if (conf_.carrello_fuori() || vz > 5.0 || fi > 10.0 || th < 2.0) {
        annota("L'ACQUA L'HA SPEZZATO");
        ala_a_terra_ = true;
        acqua_classe_ = 2;
        return;
    }
    const bool duro = th < 5.0 || vz > 3.0;
    acqua_classe_ = duro ? 1 : 0;
    annota(duro ? "AMMARAGGIO DURO" : "AMMARAGGIO");
    struttura_.colpo(ZonaStruttura::fusoliera, duro ? 0.7 : 0.3);
    for (int i = 0; i < 2; ++i) aereo_.motore_acceso(i, false);   // i motori hanno bevuto
    const std::uint64_t z = (static_cast<std::uint64_t>(passi_) ^ 0xACC0ull) * 0x9E3779B97F4A7C15ull;
    if (duro && static_cast<double>((z >> 16) & 0xFFFFFF) * 0x1.0p-24 < 0.6) {
        pilota_ferito_ = true;
        annota("IL PILOTA È FERITO");
    }
    // Galleggia da 15 a 60 s: STIMA. Il tempo di uscire
    galleggia_s_ = 15.0 + 45.0 * (static_cast<double>((z >> 40) & 0xFFFFFF) * 0x1.0p-24);
    prove_.aggiungi(6, calendario_ && calendario_->a_est(s.x, s.y) ? ParteProva::patto : ParteProva::nato, static_cast<double>(passi_) / 60.0, "rottame:acqua", "un relitto in acqua, e qualcuno ha visto");
}

void VoloProva::acqua_passo(double dt) {
    if (affondato_ || schianto_ || aereo_.velocita_suolo() > 2.0 || galleggia_s_ <= 0.0) return;
    galleggia_s_ -= dt;
    if (static_cast<int>(galleggia_s_ * 60.0) % 600 == 0) annota("GALLEGGIA: FUORI, PRIMA CHE AFFONDI");
    if (galleggia_s_ <= 0.0) {
        affondato_ = true;
        annota("L'AEREO AFFONDA");
    }
}

EsitoRicerca VoloProva::esito_ricerca() const {
    const auto& s = aereo_.stato();
    const bool uscito = eiezione_.partita();
    if (!uscito && !schianto_ && !affondato_ && fermo() != Fermo::fuori) return {};
    prizrak::Caduta c;
    const auto& pp = uscito ? eiezione_.posizione() : std::array<double, 3>{s.x, s.y, s.z};
    c.ovest = !(calendario_ && calendario_->a_est(pp[0], pp[1]));
    c.notte = lux_ < 1.0;
    c.in_acqua = affondato_ || pilota_in_acqua_;
    c.radio = radio_accesa() && !radio_silenzio();
    c.guerra = guerra_aperta_;
    // quanto bosco e quante case nei 3 km attorno
    int n = 0, bosco = 0, case_ = 0;
    for (double dx = -3000.0; dx <= 3000.0; dx += 500.0)
        for (double dy = -3000.0; dy <= 3000.0; dy += 500.0) {
            const Suolo q = terreno_.suolo_a(pp[0] + dx, pp[1] + dy);
            ++n;
            bosco += q == Suolo::latifoglie || q == Suolo::conifere;
            case_ += q == Suolo::abitato || q == Suolo::industria;
        }
    c.bosco = static_cast<double>(bosco) / n, c.abitato = static_cast<double>(case_) * 4.0 / n;
    double confine = 1e18, base = 1e18;
    if (calendario_) {
        // il confine: cercando verso dove cambia, a passi di 2 km in otto direzioni. Basta per dire quante ore a piedi
        for (int a = 0; a < 16; ++a) {
            const double ux = std::sin(a * 0.3926990817), uy = std::cos(a * 0.3926990817);
            for (double r = 2000.0; r < std::min(confine, 200000.0); r += 2000.0)
                if (calendario_->a_est(pp[0] + ux * r, pp[1] + uy * r) == c.ovest) {
                    confine = r;
                    break;
                }
        }
    }
    for (const Luogo& l : luoghi_->tutti())
        if (l.pista_m > 0.0 && (l.fazione == "patto" || l.fazione == "civile_rdt")) base = std::min(base, std::hypot(l.x - pp[0], l.y - pp[1]));
    c.km_dal_confine = confine / 1000.0, c.km_nostra_base = base / 1000.0;
    if (uscito) c.pilota = eiezione_.esito() == Eiezione::Esito::morto ? prizrak::Caduta::Pilota::morto : eiezione_.esito() == Eiezione::Esito::ferito ? prizrak::Caduta::Pilota::ferito : prizrak::Caduta::Pilota::illeso;
    else if (affondato_ || fermo() == Fermo::fuori) c.pilota = pilota_ferito_ ? prizrak::Caduta::Pilota::ferito : prizrak::Caduta::Pilota::illeso;
    c.rottame = affondato_ ? prizrak::Caduta::Rottame::in_acqua : schianto_ || uscito ? prizrak::Caduta::Rottame::bruciato : prizrak::Caduta::Rottame::intero;
    const auto h = [&](std::uint64_t k) { const std::uint64_t z = (k + 53u + (difesa_ ? difesa_->seme() : 1986u) + static_cast<std::uint64_t>(passi_ / 600)) * 0x9E3779B97F4A7C15ull; return static_cast<double>((z >> 40) & 0xFFFFFF) * 0x1.0p-24; };
    return ricerca(c, {h(1), h(2), h(3), h(4)});
}

void VoloProva::scarico_passo(const ComandiBanco& c, double dt) {
    // 600 kg al minuto, si ferma a 800 (dossier 24 §P5). Col postbruciatore non si apre
    if (c.scarico) {
        if (scarico_) scarico_ = false, annota("SCARICO CHIUSO");
        else if (volo_.postbruciatore) annota("SCARICO: NON COL POSTBRUCIATORE");
        else scarico_ = true, annota("SCARICO APERTO");
    }
    if (!scarico_) return;
    if (volo_.postbruciatore || aereo_.carburante() <= 800.0) {
        scarico_ = false;
        annota("SCARICO CHIUSO");
        return;
    }
    sistemi_.scarica(aereo_, 10.0 * dt);
    if (passi_ % 6 == 0) {
        const auto& s = aereo_.stato();
        const auto p = aereo_.verso_mondo({-10.0, 0.0, 0.5});
        effetti_.scia(s.x + p[0], s.y + p[1], s.z + p[2]);
    }
}

void VoloProva::eiezione_passo(const ComandiBanco& c, double dt) {
    const double t = static_cast<double>(passi_) / 60.0;
    const auto u = [&](int k) { const std::uint64_t z = (static_cast<std::uint64_t>(k) + 91u + (difesa_ ? difesa_->seme() : 1986u)) * 0x9E3779B97F4A7C15ull; return static_cast<double>((z >> 40) & 0xFFFFFF) * 0x1.0p-24; };
    if (!eiezione_.partita() && c.eiezione && !schianto_) {
        if (t - eiezione_armata_s_ > 2.0) {
            // due volte: le maniglie non si tirano per sbaglio
            eiezione_armata_s_ = t;
            annota("EIEZIONE: ANCORA UNA VOLTA PER USCIRE");
        } else {
            const auto& s = aereo_.stato();
            const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
            // il sedile: normale al corpo, 16° indietro (dossier 24 §P3)
            const auto asse = aereo_.verso_mondo({-0.276, 0.0, -0.961});
            const auto w = aereo_.vento();
            const double kias = aereo_.velocita_indicata();
            eiezione_.parti({s.x, s.y, s.z + 1.0}, {v[0] + w[0], v[1] + w[1], v[2]}, asse, 0.5 * 1.225 * kias * kias, kias * 3.6, aereo_.nz(), s.p, terreno_.quota(s.x, s.y), t);
            aereo_.aggiungi_resistenza(0.02);   // via il tettuccio
            lascia_pezzo(60.0, true);
            suono("eiezione", 1.0);
            annota("EIEZIONE");
            if (mod_prizrak_) scegli_vista("esterna");
        }
    }
    if (eiezione_.partita() && !eiezione_.a_terra()) {
        const auto& q = eiezione_.posizione();
        if (eiezione_.passo(dt, terreno_.quota(q[0], q[1]), {u(1), u(2), u(3)})) {
            const auto& p = eiezione_.posizione();
            const bool est = calendario_ && calendario_->a_est(p[0], p[1]);
            if (terreno_.suolo_a(p[0], p[1]) == Suolo::acqua && regole_.ammaraggio) {
                pilota_in_acqua_ = true;
                eiezione_.in_acqua(u(5), u(6));
                annota("IN ACQUA");
            }
            lascia_pezzo(150.0, true);
            const bool vivo = eiezione_.esito() != Eiezione::Esito::morto;
            annota(!vivo ? "IL PILOTA NON CE L'HA FATTA" : eiezione_.esito() == Eiezione::Esito::ferito ? "IL PILOTA È A TERRA, FERITO" : "IL PILOTA È A TERRA");
            // Vela e sedile restano. Chi trova un uomo trova tutto (dossier 24 §P6, dossier 23 §4.8)
            prove_.aggiungi(7, est ? ParteProva::patto : ParteProva::nato, t, std::string(est ? "est_" : "") + "sagoma:vela", "una vela e un sedile, dove è sceso");
            if (!est) prove_.aggiungi(9, ParteProva::nato, t, "uomo:pilota", vivo ? "un uomo con una tuta senza segni, che cammina" : "un uomo con una tuta senza segni, morto");
            else prove_.aggiungi(5, ParteProva::patto, t, "teste:pilota", "un pilota sceso col paracadute: di chi è?");
        }
    }
}

void VoloProva::cambia_visiera() {
    visiera_giu_ = !visiera_giu_;
    suono("click_leva", 0.6);
}

void VoloProva::filtro_vista(double prua, double becc, double rollio) {
    // Il filtro del casco, uno solo, marrone scuro, tiene il 12–20% (STIMA, dossier 28): l'occhio di giorno si adatta, e sullo schermo resta metà. Di notte l'occhio non ha più niente da dare
    // Il Sole negli occhi velà tutto, anche l'HUD: dentro i 35° dallo sguardo, e con la visiera un quarto. STIMA
    abbaglio_ = 0.0;
    const bool cabina = vista_ != "esterna" && vista_ != "divina";
    if (!cabina) {
        viso_ = false;
        return;
    }
    if (il_.sole_disco && sole_passa_ > 0.05 && cockpit_.zona(vista_, "mondo").w > 0) {
        const auto [destra, giu] = cockpit_.sguardo(vista_);
        const double cd = std::cos(destra * G), sd = std::sin(destra * G), cg = std::cos(giu * G), sg = std::sin(giu * G);
        const auto av = corpo_a_mondo(prua, becc, rollio, {cd * cg, sd * cg, sg});
        const double coseno = av[0] * il_.sole_vero.x + av[1] * il_.sole_vero.y + av[2] * il_.sole_vero.z;
        const double ang = std::acos(std::clamp(coseno, -1.0, 1.0)) / G;
        if (ang < 35.0) {
            const double f = 1.0 - ang / 35.0;
            abbaglio_ = 0.45 * f * f * std::clamp((sole_el_ + 0.8) / 6.0, 0.0, 1.0) * sole_passa_;
        }
    }
    const double v = visiera_pos_;
    // il corpo: i colori se ne vanno e tutto cala, col carico negativo si vede rosso. Al buio l'occhio abbagliato vede meno (dossier 28)
    const bool c_vero = regole_.fisiologia < 2;
    const double gr = c_vero ? corpo_.grigio() : 0.0, ip = c_vero ? corpo_.ipossia() : 0.0, ro = c_vero ? corpo_.rosso() : 0.0;
    const double notturno = c_vero ? std::clamp((-sole_el_ - 3.0) / 6.0, 0.0, 1.0) : 0.0;
    const double occhio = 1.0 - notturno * 0.5 * (1.0 - adatt_);
    if (v <= 0.0 && abbaglio_ <= 0.002 && gr <= 0.0 && ip <= 0.0 && ro <= 0.0 && occhio >= 0.999) {
        viso_ = false;
        return;
    }
    viso_ = true;
    const double T = 0.28 + 0.22 * std::clamp((sole_el_ + 6.0) / 12.0, 0.0, 1.0);
    const double rf = 1.0 + (T * 1.15 - 1.0) * v, gf = 1.0 + (T - 1.0) * v, bf = 1.0 + (T * 0.8 - 1.0) * v;
    const double w = abbaglio_ * (1.0 - 0.75 * v);
    const double saturo = 1.0 - std::clamp(0.85 * gr + 0.6 * ip, 0.0, 1.0), cala = occhio * (1.0 - 0.3 * ip) * (1.0 - 0.25 * gr);
    for (int i = 0; i < 256; ++i) {
        const auto c = pal_.rgb(i);
        double r = c[0] * rf, gg = c[1] * gf, b = c[2] * bf;
        const double l = 0.3 * r + 0.59 * gg + 0.11 * b;
        r = (l + (r - l) * saturo) * cala, gg = (l + (gg - l) * saturo) * cala, b = (l + (b - l) * saturo) * cala;
        r += (255.0 - r) * 0.45 * ro, gg *= 1.0 - 0.6 * ro, b *= 1.0 - 0.6 * ro;
        const auto vela = [w](double x) { return static_cast<std::uint8_t>(std::clamp(x + (250.0 - x) * w, 0.0, 255.0)); };
        pal_viso_.imposta(i, vela(r), vela(gg), vela(b));
    }
}

bool VoloProva::o2_passa() const {
    const auto it = posizioni_.find("misto");
    return (it == posizioni_.end() || it->second != 0) && o2_bar_ > 0.0;
}

void VoloProva::corpo_passo(double dt) {
    const auto& st = aereo_.stato();
    const double ora = static_cast<double>(passi_) / 60.0;
    // la cabina: fino a 2000 m come fuori, poi sale al 40% (STIMA, circa 30 kPa di differenza). Senza pressurizzazione o coi motori fermi perde in un minuto; con la fusoliera rotta in cinque secondi
    const auto pr = posizioni_.find("pressur");
    const bool tenuta = struttura_.stadio(ZonaStruttura::fusoliera) < Stadio::cricca;
    const bool preme = (pr == posizioni_.end() || pr->second != 0) && tenuta && (aereo_.motore_acceso(0) || aereo_.motore_acceso(1));
    const double voluta = preme ? (st.z <= 2000.0 ? st.z : 2000.0 + (st.z - 2000.0) * 0.4) : st.z;
    if (cabina_z_ <= 0.0) cabina_z_ = voluta;
    cabina_z_ += (voluta - cabina_z_) * (1.0 - std::exp(-dt / (tenuta ? (preme ? 20.0 : 60.0) : 5.0)));
    // la bombola: tre ore e venti a riposo; col respiro svelto di più; se la fusoliera è rotta perde
    if (o2_passa()) o2_bar_ = std::max(o2_bar_ - dt * (0.01 * (1.0 + 0.5 * std::max(aereo_.nz() - 1.0, 0.0)) + (tenuta ? 0.0 : 0.08)), 0.0);
    if (regole_.fisiologia < 2) {
        const double nz = aereo_.a_terra() ? 1.0 : aereo_.nz();
        const std::uint64_t h = (static_cast<std::uint64_t>(passi_ / 600) + 7u) * 0x9E3779B97F4A7C15ull;
        const bool era = corpo_.svenuto();
        if (corpo_.passo(nz, cabina_z_, o2_passa(), static_cast<double>((h >> 40) & 0xFFFFFF) * 0x1.0p-24, ora, dt) && regole_.fisiologia == 0)
            annota(corpo_.per_ipossia() ? "IL PILOTA HA PERSO CONOSCENZA: MANCA L'OSSIGENO" : "IL PILOTA HA PERSO CONOSCENZA: TROPPI G");
        if (era && !corpo_.svenuto() && regole_.fisiologia == 0) annota("IL PILOTA TORNA IN SÉ");
    }
    // Da qui solo disegno. La testa: col casco pesa il suo peso per i g: 2 kg a 7 g fanno 14 kg. A 1 g 240°/s; a 7 g meno di 20 (STIMA)
    if (regole_.fisiologia < 2) {
        const auto [destra, giu] = cockpit_.sguardo(vista_);
        if (!testa_pronta_) testa_destra_ = destra, testa_giu_ = giu, testa_pronta_ = true;
        const double carico = std::max(std::abs(aereo_.nz()) - 1.0, 0.0), vel = 240.0 / (1.0 + 0.35 * carico * carico) * dt;
        testa_destra_ += std::clamp(destra - testa_destra_, -vel, vel);
        testa_giu_ += std::clamp(giu - testa_giu_, -vel, vel);
    } else {
        testa_pronta_ = false;
    }
    // L'occhio al buio: si perde subito, torna in minuti (il vero è di mezz'ora; STIMA di gioco). Una cabina più accesa del normale e i bengala vicini lo tengono giù
    double tetto = 1.0 - 0.15 * std::max(uv_ - 2, 0) - 0.12 * std::max(luce_rossa_ - 1, 0);
    for (const Bengala& b : bengala_)
        if (std::hypot(st.x - b.x, st.y - b.y) < 5000.0) tetto = std::min(tetto, 0.4);
    adatt_ += (tetto - adatt_) * (1.0 - std::exp(-dt / (tetto < adatt_ ? 2.0 : 180.0)));
    // La visiera giù col freddo e il respiro che esce dalla maschera: si appanna. L'aria calda (TEMPERATURA) la tiene pulita; alzata si asciuga. Nessun dato: STIMA
    const auto manopola = posizioni_.find("temp");
    const int aria = manopola == posizioni_.end() ? 1 : std::clamp(manopola->second, 0, 3);
    const bool si_bagna = visiera_pos_ > 0.5 && regole_.appannamento && pelle_c_ < 1e8 && pelle_c_ < 5.0 && aria <= 1;
    nebbia_visiera_ = std::clamp(nebbia_visiera_ + (si_bagna ? dt / 120.0 * (aria == 0 ? 1.5 : 1.0) * (1.0 + 0.5 * std::max(aereo_.nz() - 1.0, 0.0)) : -dt / 10.0), 0.0, 0.7);
}

void VoloProva::vista_stretta(Tela& t) const {
    if (regole_.fisiologia >= 2 || vista_ == "esterna" || vista_ == "divina") return;
    const double gr = corpo_.grigio(), nero = corpo_.buio(), ip = corpo_.ipossia();
    const double chiude = std::max({gr * 0.55, nero, ip * 0.45});
    if (chiude <= 0.01) return;
    const int W = t.larghezza(), H = t.altezza();
    if (nero >= 0.999) {
        for (int y = 0; y < H; ++y) std::fill_n(t.riga(y), W, static_cast<std::uint8_t>(blocco::NERI));
        return;
    }
    // il campo si stringe verso il centro, a retino: dal bordo verso l'HUD
    const double cx = W / 2.0, cy = H * 0.3, raggio = (1.0 - chiude) * 1.05, sfuma = 0.28;
    for (int y = 0; y < H; ++y) {
        std::uint8_t* r = t.riga(y);
        for (int x = 0; x < W; ++x) {
            const double dx = (x - cx) / cx, dy = (y - cy) / (H * 0.7), d = std::sqrt(dx * dx + dy * dy);
            const double q = (d - raggio) / sfuma;
            if (q <= 0.0) continue;
            if (q >= 1.0 || q * 16.0 > BAYER4[y & 3][x & 3] + 0.5) r[x] = blocco::NERI;
        }
    }
}

void VoloProva::graffi_vetro(Tela& t, const Rettangolo& m) const {
    // Il vetro ha i suoi segni: di solito non si vedono, col Sole vicino allo sguardo si accendono. Sempre gli stessi. SPIE 3689: tolgono distanza di scoperta. Qui solo aspetto
    if (abbaglio_ < 0.015) return;
    const int soglia = std::clamp(static_cast<int>(abbaglio_ * 60.0), 1, 12);
    const auto chiaro = static_cast<std::uint8_t>(blocco::CEMENTO + 7);
    for (int k = 0; k < 70; ++k) {
        const std::uint64_t h = (static_cast<std::uint64_t>(k) + 1986u) * 0x9E3779B97F4A7C15ull;
        const double u = static_cast<double>((h >> 8) & 0xFFFF) / 65536.0, v = static_cast<double>((h >> 24) & 0xFFFF) / 65536.0, a = static_cast<double>((h >> 40) & 0xFF) / 256.0 * 3.14159265358979;
        const int l = 6 + static_cast<int>((h >> 48) & 0x1F);
        double x = m.x + u * m.w, y = m.y + v * m.h;
        for (int i = 0; i < l; ++i, x += std::cos(a), y += std::sin(a) * 0.6) {
            const int xi = static_cast<int>(x), yi = static_cast<int>(y);
            if (xi < m.x || xi >= m.x + m.w || yi < m.y || yi >= m.y + m.h) break;
            if (BAYER4[yi & 3][xi & 3] < soglia) t.pixel(xi, yi, chiaro);
        }
    }
}

void VoloProva::visiera_appannata_disegna(Tela& t, const Rettangolo& m) const {
    if (nebbia_visiera_ <= 0.02) return;
    // sale dal basso, dalla maschera
    const int sale = static_cast<int>(m.h * std::min(nebbia_visiera_ * 2.0, 1.0));
    const int soglia = static_cast<int>(nebbia_visiera_ * 14.0);
    const auto colore = static_cast<std::uint8_t>(blocco::CEMENTO + (notte_ ? 1 : 5));
    for (int y = m.y + m.h - sale; y < m.y + m.h; ++y) {
        std::uint8_t* r = t.riga(y);
        for (int x = m.x; x < m.x + m.w; ++x)
            if (BAYER4[y & 3][(x + y) & 3] < soglia) r[x] = colore;
    }
}

void VoloProva::bordo_casco(Tela& t, const Rettangolo& m) const {
    // Il bordo del casco: agli angoli alti del campo, sfocato, a retino. Chi guarda lo vede senza farci caso. La maschera sta sotto, nascosta dal cruscotto
    const double cx = m.x + m.w / 2.0, cy = m.y + m.h * 0.62, ax = m.w * 0.60, ay = m.h * 0.72;
    for (int y = m.y; y < m.y + m.h / 2; ++y) {
        const double ey = (y - cy) / ay;
        // falso: siamo dentro il campo libero, e da lì verso il mezzo lo si è sempre
        const auto punto = [&](int x) {
            const double ex = (x - cx) / ax, e = ex * ex + ey * ey;
            if (e < 1.0) return false;
            const int passo = e > 1.25 ? 1 : e > 1.1 ? 2 : 4;
            if (((x + y) % passo == 0) && (passo < 4 || (y & 1) == 0)) t.pixel(x, y, blocco::NERI);
            return true;
        };
        int x = m.x;
        while (x < m.x + m.w && punto(x)) ++x;
        for (int d = m.x + m.w - 1; d > x && punto(d); --d) {}
    }
}

void VoloProva::disegna(Tela& t, double alfa, const Diagnostica& d) {
    torretta_disegnata_ = false;
    disegna_vista(t, alfa, d);
    // Il registratore guarda con la torretta anche quando la sua immagine non è sullo schermo (vista alta, esterna, un'altra pagina): con una bomba
    // in volo la si disegna a parte, solo per lui. Solo disegno: niente della simulazione
    const double ora = static_cast<double>(passi_) / 60.0;
    if (torretta_disegnata_ || !registratore_acceso() || (bombe_.empty() && ora - t_ultimo_impatto_ >= 1.0)) return;
    auto mix = [alfa](double a, double b) { return a + (b - a) * alfa; };
    auto mix_ang = [alfa](double a, double b) { return a + std::remainder(b - a, 360.0) * alfa; };
    const Posa a{mix(posa_prec_.x, posa_.x), mix(posa_prec_.y, posa_.y), mix(posa_prec_.z, posa_.z),
                 mix_ang(posa_prec_.prua, posa_.prua), mix(posa_prec_.becc, posa_.becc), mix_ang(posa_prec_.rollio, posa_.rollio)};
    const double az = precedente_.az() + (torretta_.az() - precedente_.az()) * alfa;
    const double el = precedente_.el() + (torretta_.el() - precedente_.el()) * alfa;
    Tela fuori;
    disegna_torretta(fuori, {0, 0, 200, 150}, a, az, el);
}

void VoloProva::copia_pannelli(const Tela& t, const StrumentiVolo& s, const Posa& a, double az, double el) {
    auto copia = [&](const Tela& da, std::string_view vista) {
        copia_mfd_->copia(da, cockpit_.zona(vista, "mfd_s"), 0);
        copia_mfd_->copia(da, cockpit_.zona(vista, "mfd_d"), 1);
    };
    copia_mfd_->pronta_ = true;
    if (ingr_.livello != 3 && cockpit_.zona(vista_, "mfd_s").w && cockpit_.zona(vista_, "mfd_d").w) {
        copia(t, vista_);
        return;
    }
    // Fuori vista solo il pannello, senza mondo, HUD, puntatore o finestre sovrapposte.
    Tela fuori;
    cockpit_.disegna(fuori, "frontale", s);
    if (notte_ && uv_ == 0)
        for (const char* z : {"mfd_s", "mfd_d"}) {
            const Rettangolo r = cockpit_.zona("frontale", z);
            for (int y = r.y; y < fondo(r); ++y)
                for (int x = r.x; x < destra(r); ++x)
                    if (BAYER4[y & 3][x & 3] < 14) fuori.pixel(x, y, blocco::NERI);
        }
    const auto sx = cockpit_.interno("frontale", "mfd_s"), dx = cockpit_.interno("frontale", "mfd_d");
    if (pagina_[0] == CART) disegna_mfd_carta(fuori, sx, a);
    else disegna_pagina(fuori, sx, 0, a);
    if (pagina_[1] == TV) torretta_a_parte(fuori, dx, a, az, el);
    else disegna_pagina(fuori, dx, 1, a);
    copia(fuori, "frontale");
}

void VoloProva::disegna_vista(Tela& t, double alfa, const Diagnostica& d) {
    // posa interpolata tra due passi (la prua per la via più corta)
    auto mix = [alfa](double a, double b) { return a + (b - a) * alfa; };
    auto mix_ang = [alfa](double a, double b) { return a + std::remainder(b - a, 360.0) * alfa; };
    const Posa a{mix(posa_prec_.x, posa_.x), mix(posa_prec_.y, posa_.y), mix(posa_prec_.z, posa_.z),
                 mix_ang(posa_prec_.prua, posa_.prua), mix(posa_prec_.becc, posa_.becc), mix_ang(posa_prec_.rollio, posa_.rollio)};
    filtro_vista(a.prua, a.becc, a.rollio);
    const double az = precedente_.az() + (torretta_.az() - precedente_.az()) * alfa;
    const double el = precedente_.el() + (torretta_.el() - precedente_.el()) * alfa;
    const auto t0 = std::chrono::steady_clock::now();
    const StrumentiVolo s = strumenti(a);

    if (ingr_.livello == 3) {
        if (copia_mfd_) copia_pannelli(t, s, a, az, el);
        disegna_mfd_pieno(t, a, az, el, s);
        disegna_striscia_radio(t, PIENO_PAGINA.x + 4, std::max(PIENO_PAGINA.y, testata_px_) + 4, PIENO_PAGINA.w - 8);
        disegna_aiuto(t);
        ms_resa_ += (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() - ms_resa_) * 0.1;
        return;
    }
    if (vista_ == "esterna" || soggetto_m_ != 0.0) {
        disegna_esterna(t, a);
        disegna_striscia_radio(t, 4, std::max(16, 4 + testata_px_), LARGHEZZA_TELA - 8);
        ms_resa_ += (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() - ms_resa_) * 0.1;
        return;
    }
    // 1. il mondo nella zona «mondo» della vista (o la carta, o l'immagine del sensore)
    t.riempi(blocco::NERI);
    const Rettangolo mondo = cockpit_.zona(vista_, "mondo");
    std::optional<Camera> cam;
    if (mondo.w > 0) {
        // la camera sull'asse del corpo; nella vista alta lo sguardo si abbassa perché l'asse cada al centro dell'HUD,
        // nelle console guarda di lato e in basso
        const auto [destra0, giu0] = cockpit_.sguardo(vista_);
        // la testa arriva quando arriva: senza g è subito
        const bool testa = regole_.fisiologia < 2 && testa_pronta_;
        const double destra = testa ? testa_destra_ : destra0, giu = testa ? testa_giu_ : giu0;
        cam = camera_corpo(a, mondo, destra, giu);
        disegna_mondo_dietro_vetro(t, *cam);
        if (grafica_.riflessi) riflessi_tettuccio(t, mondo);
        if (grafica_.pioggia_vetro) pioggia_sul_vetro(t, mondo);
        vetro_appannato(t, mondo);
        cherosene_sul_vetro(t, mondo);   // 0.91
        graffi_vetro(t, mondo);
        visiera_appannata_disegna(t, mondo);
        cockpit_.disegna_vetro(t, vista_, &luce_);
    }
    // 2. il cockpit sopra il mondo
    cockpit_.disegna(t, vista_, s);
    // di notte le scale le fa brillare l'ultravioletto: spento, gli strumenti non si leggono. Gli schermi hanno la luce loro, e si disegnano dopo
    if (notte_ && uv_ == 0) {
        for (int y = 0; y < t.altezza(); ++y) {
            std::uint8_t* riga = t.riga(y);
            const bool fuori = y >= mondo.y && y < mondo.y + mondo.h;   // il mondo resta com'è: ci passa sopra solo la cabina attorno
            for (int x = 0; x < t.larghezza(); ++x)
                if (BAYER4[y & 3][x & 3] < 14 && !(fuori && x >= mondo.x && x < mondo.x + mondo.w)) riga[x] = static_cast<std::uint8_t>(blocco::NERI);
        }
    }
    // 3. le zone dinamiche
    for (const auto& z : cockpit_.zone_dinamiche(vista_)) {
        if (z.id == "hud" && cam) disegna_hud(t, *cam, z.r, a);
        else if (z.id == "mfd_s") {
            if (pagina_[0] == CART) disegna_mfd_carta(t, z.r, a);
            else disegna_pagina(t, z.r, 0, a);
        } else if (z.id == "mfd_d" || z.id == "immagine") {
            if (pagina_[1] == TV) disegna_torretta(t, z.r, a, az, el);
            else disegna_pagina(t, z.r, 1, a);
        } else if (z.id == "spo15") disegna_spo15(t, z.r);
        else if (z.id == "firma") disegna_firma(t, z.r, a);
        else if (z.id == "carta") {
            disegna_carta(t, carta_.area(), a);
            // il margine è sullo stesso foglio
            if (notte_) carta_al_buio(t, {z.r.x, z.r.y, destra(cockpit_.zona("carta", "carta_lato")) - z.r.x, z.r.h});
        }
    }
    if (vista_ == "sensore") disegna_lati_sensore(t, a, az, el, s);
    if (copia_mfd_) copia_pannelli(t, s, a, az, el);
    if (mondo.w > 0 && cam) disegna_anello_casco(t, *cam, mondo, a);   // 0.78: l'anello del casco, nelle viste di cabina in ШЛЕМ
    if (mondo.w > 0 && grafica_.bordo_casco) bordo_casco(t, mondo);
    disegna_evidenza(t);
    if (ingr_.livello == 2) disegna_ingrandimento(t);
    disegna_blocco(t);
    if (mondo.w > 0) disegna_striscia_radio(t, mondo.x + 4, std::max(mondo.y + (grafica_.fps ? 14 : 4), testata_px_ + 4), mondo.w - 8);
    else if (const Rettangolo r = vista_ == "carta" ? carta_.area() : cockpit_.zona(vista_, "immagine"); r.w > 0) disegna_striscia_radio(t, r.x + 4, std::max(r.y, testata_px_) + 4, r.w - 8);
    disegna_aiuto(t);
    vista_stretta(t);
    ms_resa_ += (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() - ms_resa_) * 0.1;
    if (schianto_ && !eiezione_.partita()) {
        const int cy = mondo.w > 0 ? mezzo_y(mondo) : SCHIANTO_Y;
        const Rettangolo r = in(TELA, (TELA.w - SCHIANTO_W) / 2, cy - SCHIANTO_H / 2, SCHIANTO_W, SCHIANTO_H);
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI + 1);
        t.cornice(r.x, r.y, r.w, r.h, blocco::ROSSI + 3);
        a14_.disegna(t, mezzo_x(r), cy - 7, abbattuto_ ? "ABBATTUTO · R PER RIPARTIRE" : "SCHIANTO · R PER RIPARTIRE", blocco::ROSSI + 3,
                     Allinea::centro);
    }
    // diagnostica del motore in un angolo del mondo (F11 è il banco con quella completa)
    if (mondo.w > 0 && mondo.h >= 100 && (grafica_.fps || !errore_difesa_.empty() || !mondo_.condiviso().errori_lotti().empty())) {
        const auto& st = resa_->statistiche();
        std::string diag = numero(d.fps, 0) + " F/S · " + numero(ms_resa_, 1) + " MS · " + std::to_string(st.triangoli) + " TR";
        if (!errore_difesa_.empty()) diag += " · ERRORE NEI DATI DELLA DIFESA";
        if (!mondo_.condiviso().errori_lotti().empty()) diag += " · UN LOTTO DEL MONDO È SBAGLIATO";
        b7_.disegna(t, mondo.x + 4, mondo.y + 3, diag, blocco::NERI + 5, Allinea::sinistra, blocco::NERI);
    }
}

}  // namespace prizrak
