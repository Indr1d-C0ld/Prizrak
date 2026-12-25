#include "missione.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "caccia.hpp"
#include "nucleo/terreno.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

std::vector<std::string> stringhe(const toml::node* n) {
    std::vector<std::string> v;
    if (const auto* a = n ? n->as_array() : nullptr)
        for (const auto& e : *a) v.push_back(e.value<std::string>().value_or(""));
    return v;
}

void sostituisci(std::string& s, const std::string& da, const std::string& a) {
    for (std::size_t p = s.find(da); p != std::string::npos; p = s.find(da, p + a.size())) s.replace(p, da.size(), a);
}

bool contiene(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

}  // namespace

const char* nome_esito(EsitoMissione e) {
    switch (e) {
        case EsitoMissione::in_corso: return "IN CORSO";
        case EsitoMissione::riuscita: return "RIUSCITA";
        case EsitoMissione::parziale: return "PARZIALE";
        case EsitoMissione::fallita: return "FALLITA";
    }
    return "?";
}

DatiMissione DatiMissione::carica(const std::string& p, const Terreno& terreno, const std::string& testo) {
    toml::table t;
    try {
        t = testo.empty() ? toml::parse_file(p) : toml::parse(testo, p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    DatiMissione d;
    d.nome = t["nome"].value_or(std::string{"?"});
    d.ordine = t["ordine"].value_or(1);
    d.data = t["data"].value_or(std::string{});
    // il carico consigliato (nodo 75): B1 = "kab500l*1", L2 = "", colpi = 150, nastro = "misto". Lo controlla la scena, contro armi e baie
    if (const auto* c = t["carico"].as_table())
        for (const auto& [k, v] : *c) {
            if (const auto s = v.value<std::string>()) d.carico += std::string(k.str()) + "=" + *s + "\n";
            else if (const auto n = v.value<std::int64_t>()) d.carico += std::string(k.str()) + "=" + std::to_string(*n) + "\n";
        }
    {
        // «1 luglio 1986»: il giorno dell'anno del 1986, che non è bisestile. Fino alla 0.73.0 la data era solo testo, e si volava il 17 ottobre
        static const char* MESI[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
        static constexpr int GIORNI[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int g = 0, anno = 0;
        char mese[16] = {};
        if (std::sscanf(d.data.c_str(), "%d %15s %d", &g, mese, &anno) == 3 && anno == 1986)
            for (int m = 0, prima = 0; m < 12; prima += GIORNI[m], ++m)
                if (std::string(mese) == MESI[m] && g >= 1 && g <= GIORNI[m]) d.giorno_foglio = prima + g, d.mese_foglio = m + 1;
    }
    d.scenario = t["scenario"].value_or(d.scenario);
    d.altri_siti = t["altri_siti"].value_or(d.altri_siti);
    d.guerra = d.guerra_nel_foglio = t["guerra"].value_or(d.guerra);
    d.vento_m_s = t["meteo"]["vento_m_s"].value_or(d.vento_m_s);
    d.regime = t["meteo"]["regime"].value_or(std::string{});
    d.vento_076 = t["meteo"]["vento_dal_076"].value_or(false);
    d.tensione_minima = std::clamp(t["forze"]["tensione"].value_or(0.0), 0.0, 2.5);
    // il gradino di conflitto (nodo 85). Senza la sezione il foglio è di prima e si legge dal solo `guerra` (docs/10 §3.2)
    d.conflitto = Conflitto::di_prima(d.guerra_nel_foglio, d.tensione_minima);
    if (const auto* c = t["conflitto"].as_table()) {
        Conflitto q;
        q.nel_foglio = true;
        for (const std::string& k : stringhe(c->get("ammessi"))) {
            Gradino g{};
            if (!gradino_da_chiave(k, g)) errore(p, "[conflitto]: gradino «" + k + "» sconosciuto");
            q.ammessi[static_cast<std::size_t>(g)] = true;
        }
        if (std::none_of(q.ammessi.begin(), q.ammessi.end(), [](bool b) { return b; })) errore(p, "[conflitto] senza gradini «ammessi»");
        const std::string serie = (*c)["di_serie"].value_or(std::string{});
        if (serie.empty()) q.piu_vicino(Gradino::guerra_fredda, Gradino::guerra_fredda, q.di_serie);   // il più basso degli ammessi
        else if (!gradino_da_chiave(serie, q.di_serie)) errore(p, "[conflitto]: gradino di serie «" + serie + "» sconosciuto");
        if (!q.ammette(q.di_serie)) errore(p, "[conflitto]: il gradino di serie non è fra gli ammessi");
        // 0.92: la qualità della NATO proposta dal foglio e quella del Patto, data dallo scenario. Senza, di linea
        for (const auto& [chiave, dove] : {std::pair<const char*, Qualita*>{"avversario", &q.avversario}, std::pair<const char*, Qualita*>{"qualita_patto", &q.qualita_patto}}) {
            const std::string k = (*c)[chiave].value_or(std::string{});
            if (!k.empty() && !qualita_da_chiave(k, *dove)) errore(p, std::string("[conflitto]: ") + chiave + " «" + k + "» sconosciuta (in_addestramento, di_linea, esperto, scelto)");
        }
        for (int i = 0; i < N_GRADINI; ++i)
            if (const auto* x = (*c)[chiave_gradino(static_cast<Gradino>(i))].as_table()) {
                q.situazione[static_cast<std::size_t>(i)] = stringhe(x->get("situazione"));
                q.non_offerta[static_cast<std::size_t>(i)] = (*x)["non_offerta"].value_or(std::string{});
                // 0.86: la zona delle operazioni, solo in guerra limitata: i vertici in lat e lon, e come si dice sul foglio 2
                if (static_cast<Gradino>(i) != Gradino::guerra_limitata) continue;
                if (const auto* z = (*x)["zona"].as_array()) {
                    for (const auto& v : *z) {
                        const auto* c2 = v.as_array();
                        if (!c2 || c2->size() != 2) errore(p, "[conflitto.guerra_limitata] zona: ogni vertice è [lat, lon]");
                        std::array<double, 2> geo{(*c2)[0].value_or(0.0), (*c2)[1].value_or(0.0)}, m{};
                        terreno.metri(geo[0], geo[1], m[0], m[1]);
                        q.zona_geo.push_back(geo), q.zona.push_back(m);
                    }
                    if (q.zona.size() < 3) errore(p, "[conflitto.guerra_limitata] zona: servono almeno tre vertici");
                }
                q.zona_testo = (*x)["zona_testo"].value_or(std::string{});
            }
        d.conflitto = std::move(q);
    }
    d.gradino = d.conflitto.di_serie;
    d.avversario = d.conflitto.avversario;
    if (const auto* o = t["ora_partenza"].as_array())
        for (std::size_t i = 0; i < 3 && i < o->size(); ++i) d.ora[i] = (*o)[i].value_or(0);
    if (const auto* pa = t["partenza"].as_table()) {
        d.partenza[0] = (*pa)["lat"].value_or(d.partenza[0]);
        d.partenza[1] = (*pa)["lon"].value_or(d.partenza[1]);
        d.partenza[2] = (*pa)["sul_terreno_m"].value_or(d.partenza[2]);
        d.partenza[3] = (*pa)["prua"].value_or(d.partenza[3]);
        d.carburante_partenza_kg = (*pa)["carburante_kg"].value_or(0.0);
        if (d.carburante_partenza_kg != 0.0 && (d.carburante_partenza_kg < 500.0 || d.carburante_partenza_kg > 9300.0)) errore(p, "[partenza] carburante_kg fra 500 e 9300 (il pieno dei serbatoi interni)");
        d.decollo = (*pa)["decollo"].value_or(d.decollo);
    }
    if (const auto* r = t["rotta"].as_array())
        for (const auto& n : *r)
            if (const auto* x = n.as_table()) {
                PuntoRotta pr;
                pr.nome = (*x)["nome"].value_or(std::string{"?"});
                pr.lat = (*x)["lat"].value_or(0.0);
                pr.lon = (*x)["lon"].value_or(0.0);
                pr.tempo_s = (*x)["tempo_s"].value_or(0.0);
                terreno.metri(pr.lat, pr.lon, pr.x, pr.y);
                d.rotta.push_back(pr);
            }
    if (d.rotta.empty()) errore(p, "manca la [[rotta]]");
    if (const auto* o = t["obiettivi"].as_table()) {
        d.sito = (*o)["sito"].value_or(std::string{});
        d.primari = stringhe(o->get("primari"));
        d.secondari = stringhe(o->get("secondari"));
        d.finestra_s = (*o)["finestra_s"].value_or(d.finestra_s);
        d.raggio_punto_m = (*o)["raggio_punto_m"].value_or(d.raggio_punto_m);
        d.raggio_uscita_m = (*o)["raggio_uscita_m"].value_or(d.raggio_uscita_m);
    }
    if (const auto* o = t["obiettivi"].as_table()) {
        d.posto = (*o)["posto"].value_or(std::string{});
        d.colonna = (*o)["colonna"].value_or(std::string{});
        d.mezzi = (*o)["mezzi"].value_or(0);
        d.nome_primari = (*o)["nome_primari"].value_or(d.nome_primari);
        d.luogo = (*o)["luogo"].value_or(std::string{});
        d.strutture = (*o)["strutture"].value_or(0);
        if (const auto* q = (*o)["punto"].as_table()) {
            d.punto_lat = (*q)["lat"].value_or(0.0), d.punto_lon = (*q)["lon"].value_or(0.0);
            terreno.metri(d.punto_lat, d.punto_lon, d.punto_x, d.punto_y);
            d.punto_raggio_m = (*q)["raggio_m"].value_or(30.0);
        }
        // 0.104: i velivoli a terra attorno a un centro
        if (const auto* q = (*o)["velivoli"].as_table()) {
            d.velivoli = (*q)["quanti"].value_or(0);
            d.velivoli_lat = (*q)["lat"].value_or(0.0), d.velivoli_lon = (*q)["lon"].value_or(0.0);
            d.velivoli_raggio_m = (*q)["raggio_m"].value_or(0.0);
            if (d.velivoli <= 0 || d.velivoli_raggio_m <= 0.0) errore(p, "[obiettivi.velivoli]: servono «quanti» e «raggio_m» più grandi di zero");
            terreno.metri(d.velivoli_lat, d.velivoli_lon, d.velivoli_x, d.velivoli_y);
        }
    }
    // 0.104: le difese sul bersaglio, solo in questo volo. Il sistema deve stare in nato_fulda.toml: lo controlla il volo che le mette
    if (const auto* r = t["reparto"].as_array())
        for (const auto& n : *r)
            if (const auto* x = n.as_table()) {
                DatiReparto rep;
                rep.nome = (*x)["nome"].value_or(std::string{});
                rep.sistema = (*x)["sistema"].value_or(std::string{});
                rep.posto = (*x)["posto"].value_or(std::string{});
                const double la = (*x)["lat"].value_or(0.0), lo = (*x)["lon"].value_or(0.0);
                terreno.metri(la, lo, rep.x, rep.y);
                rep.prua = (*x)["prua"].value_or(0.0);
                rep.pezzi = (*x)["pezzi"].value_or(1);
                rep.intervallo_m = (*x)["intervallo_m"].value_or(150.0);
                rep.faar = (*x)["faar"].value_or(false);
                if (rep.nome.empty() || rep.sistema.empty() || rep.pezzi < 1) errore(p, "[[reparto]]: servono «nome», «sistema» e almeno un pezzo");
                d.reparti.push_back(std::move(rep));
                d.reparti_geo.push_back({la, lo});
            }
    d.codice_rapida = t["codice_rapida"].value_or(std::string{});
    if (const auto* u = t["uscita_fino_alla_0_69"].as_array(); u && u->size() == 2) d.uscita_vecchia[0] = (*u)[0].value_or(0.0), d.uscita_vecchia[1] = (*u)[1].value_or(0.0);
    d.sommario = t["sommario"].value_or(std::string{});
    d.carta = t["carta"].value_or(d.carta);
    d.difficolta = t["difficolta"].value_or(std::string{});
    // una fase d'esercizio o un tratto d'un compito: lo stesso lettore (nodo 71; dal nodo 87 i tratti hanno in più genere, radar, raggio, tempo)
    const auto leggi_fase = [&](const toml::table& q, bool tratto) {
        const char* cosa_e = tratto ? "tratto" : "fase";
        FaseEsercizio f;
        f.nome = q["nome"].value_or(std::string{"?"});
        f.compito = q["compito"].value_or(f.nome);
        const std::string fine = q["fine"].value_or(std::string{});
        if (!FaseEsercizio::da_nome(fine, f.fine)) errore(p, std::string(cosa_e) + " «" + f.nome + "»: fine «" + fine + "» sconosciuta");
        f.valore = q["valore"].value_or(0.0);
        f.punto = q["punto"].value_or(std::string{});
        f.guasto = q["guasto"].value_or(std::string{});
        if (!f.guasto.empty() && f.guasto != "motore_sinistro" && f.guasto != "motore_destro" && f.guasto != "doppler") errore(p, std::string(cosa_e) + " «" + f.nome + "»: guasto «" + f.guasto + "» sconosciuto");
        if (!f.punto.empty() && std::none_of(d.rotta.begin(), d.rotta.end(), [&](const PuntoRotta& r) { return r.nome == f.punto; }))
            errore(p, std::string(cosa_e) + " «" + f.nome + "»: manca il punto «" + f.punto + "» nella rotta");
        if (tratto) {
            const std::string genere = q["genere"].value_or(std::string{"transito"});
            if (genere == "misura") f.genere = FaseEsercizio::Genere::misura;
            else if (genere == "presenza") f.genere = FaseEsercizio::Genere::presenza;
            else if (genere == "transito") f.genere = FaseEsercizio::Genere::transito;
            else if (genere == "segui") f.genere = FaseEsercizio::Genere::segui;   // 0.96 (T13)
            else errore(p, "tratto «" + f.nome + "»: genere «" + genere + "» sconosciuto (misura, presenza, segui, transito)");
            f.radar = q["radar"].value_or(std::string{});
            f.configurazione = q["configurazione"].value_or(std::string{});
            f.raggio_m = q["raggio_m"].value_or(0.0);
            f.torretta = q["torretta"].value_or(false);
            f.entro_s = q["entro_s"].value_or(0.0);
            if (f.genere == FaseEsercizio::Genere::presenza && (f.fine != FaseEsercizio::Fine::presenza || f.punto.empty() || f.valore <= 0.0))
                errore(p, "tratto «" + f.nome + "»: la presenza vuole fine = \"presenza\", un punto e i secondi in «valore»");
            if (f.genere == FaseEsercizio::Genere::segui && (f.fine != FaseEsercizio::Fine::segui || f.valore <= 0.0))
                errore(p, "tratto «" + f.nome + "»: «segui» vuole fine = \"segui\" e i secondi in «valore»");
        }
        if ((f.fine == FaseEsercizio::Fine::presenza || f.fine == FaseEsercizio::Fine::entro_radar || f.fine == FaseEsercizio::Fine::oltre_radar || f.fine == FaseEsercizio::Fine::segui) && !tratto)
            errore(p, "fase «" + f.nome + "»: fine «" + fine + "» vale solo nei tratti dei [compiti]");
        if ((f.fine == FaseEsercizio::Fine::entro_radar || f.fine == FaseEsercizio::Fine::oltre_radar) && f.radar.empty()) errore(p, "tratto «" + f.nome + "»: fine «" + fine + "» senza il «radar» del tratto");
        if (const auto* ms = q["misure"].as_array())
            for (const auto& mn : *ms) {
                const auto* mt = mn.as_table();
                if (!mt) continue;
                MisuraEsercizio m;
                const std::string cosa = (*mt)["cosa"].value_or(std::string{});
                if (!MisuraEsercizio::da_nome(cosa, m.cosa)) errore(p, std::string(cosa_e) + " «" + f.nome + "»: misura «" + cosa + "» sconosciuta");
                m.valore = (*mt)["valore"].value_or(0.0);
                m.dopo_s = (*mt)["dopo_s"].value_or(0.0);
                const auto* so = (*mt)["soglie"].as_array();
                // in un tratto basta la tolleranza: dentro vale, fuori no (le tre soglie uguali)
                if (const auto tol = (*mt)["tolleranza"].value<double>(); tratto && tol && !so) m.soglie = {*tol, *tol, *tol};
                else {
                    if (!so || so->size() != 3) errore(p, std::string(cosa_e) + " «" + f.nome + "», misura «" + cosa + "»: le soglie sono tre");
                    for (std::size_t i = 0; i < 3; ++i) m.soglie[i] = (*so)[i].value_or(0.0);
                }
                if (!tratto && MisuraEsercizio::dei_compiti(m.cosa))
                    errore(p, "fase «" + f.nome + "», misura «" + cosa + "»: vale solo nei tratti dei [compiti]");
                if (MisuraEsercizio::del_radar(m.cosa) && f.radar.empty()) errore(p, std::string(cosa_e) + " «" + f.nome + "», misura «" + cosa + "»: manca il «radar» del tratto");
                f.misure.push_back(m);
            }
        return f;
    };
    if (const auto* e = t["esercizio"].as_table()) {
        // l'addestramento (nodo 71): le fasi, con quel che le chiude e le misure da tenere
        DatiEsercizio& x = d.esercizio;
        x.numero = (*e)["numero"].value_or(std::string{});
        x.classe = (*e)["classe"].value_or(std::string{});
        x.libero = (*e)["libero"].value_or(false);
        if (const auto* z = (*e)["zona"].as_table()) {
            x.zona_lat = (*z)["lat"].value_or(0.0), x.zona_lon = (*z)["lon"].value_or(0.0);
            x.zona_raggio_m = (*z)["raggio_km"].value_or(0.0) * 1000.0;
            terreno.metri(x.zona_lat, x.zona_lon, x.zona_x, x.zona_y);
        }
        if (const auto* fs = (*e)["fase"].as_array())
            for (const auto& n : *fs)
                if (const auto* q = n.as_table()) x.fasi.push_back(leggi_fase(*q, false));
        if (!x.libero && x.fasi.empty()) errore(p, "[esercizio] senza fasi né «libero»");
    }
    // 0.90: il rifornimento in volo dichiarato dal foglio
    if (const auto* r = t["rifornimento"].as_table()) {
        auto& x = d.rifornimento;
        x.attivo = true;
        x.dopo_s = (*r)["incontro_dopo_s"].value_or(x.dopo_s);
        x.quota_m = (*r)["quota_m"].value_or(0.0);
        x.velocita_kmh = (*r)["velocita_kmh"].value_or(0.0);
        x.kg = (*r)["kg"].value_or(x.kg);
        x.guasti = (*r)["guasti"].value_or(false);
        x.radio = (*r)["radio"].value_or(false);
        const std::string luci = (*r)["luci"].value_or(std::string{"normali"});
        if (luci != "normali" && luci != "minime") errore(p, "[rifornimento]: luci «" + luci + "» (normali, minime)");
        x.luci_minime = luci == "minime";
        if (x.dopo_s < 0.0 || (x.quota_m != 0.0 && (x.quota_m < 2000.0 || x.quota_m > 7500.0)) || (x.velocita_kmh != 0.0 && (x.velocita_kmh < 400.0 || x.velocita_kmh > 600.0)))
            errore(p, "[rifornimento]: incontro_dopo_s non negativo; quota_m fra 2000 e 7500 (sotto i 2000 m la cisterna non svolge il tubo); velocita_kmh fra 400 e 600 (dossier 34 §3.3)");
    }
    if (const auto* c = t["compiti"].as_table()) {
        // i compiti senza bombe (nodo 87): i tratti, chi parla alla radio, e ciò che fa fallire comunque
        DatiCompiti& x = d.compiti;
        x.stazione = (*c)["stazione"].value_or(std::string{});
        x.corridoio_m = std::clamp((*c)["corridoio_km"].value_or(0.0), 0.0, 60.0) * 1000.0;
        for (const std::string& k : stringhe(c->get("fallisce"))) {
            if (k == "sconfinamento") x.senza_sconfinare = true;
            else if (k == "caccia") x.senza_caccia = true;
            else if (k == "foto") x.senza_foto = true;
            else errore(p, "[compiti] fallisce: «" + k + "» sconosciuto (sconfinamento, caccia, foto)");
        }
        if (const auto* ts = (*c)["tratto"].as_array())
            for (const auto& n : *ts)
                if (const auto* q = n.as_table()) x.tratti.push_back(leggi_fase(*q, true));
        // 0.89: il piano spento per ordine, la prova della difesa, il compito «non essere visto», l'evento imposto
        x.fuori_piano = (*c)["fuori_piano"].value_or(false);
        x.ingresso = (*c)["ingresso"].value_or(std::string{});
        x.obiettivo = (*c)["obiettivo"].value_or(std::string{});
        x.uscita = (*c)["uscita"].value_or(std::string{});
        x.fuori_piano_raggio_m = std::clamp((*c)["fuori_piano_raggio_km"].value_or(5.0), 1.0, 20.0) * 1000.0;
        x.prova_difesa = (*c)["prova_difesa"].value_or(false);
        x.evento = (*c)["evento"].value_or(std::string{});
        x.evento_dopo_s = (*c)["evento_dopo_s"].value_or(300.0);
        x.evento_ingresso = (*c)["evento_ingresso"].value_or(0);
        if (!x.evento.empty() && x.evento != "aereo_smarrito" && x.evento != "incidente") errore(p, "[compiti] evento: «" + x.evento + "» sconosciuto (aereo_smarrito, incidente)");
        // 0.96: i voli dichiarati dal foglio
        if (const auto* vs = (*c)["volo"].as_array())
            for (const auto& n : *vs)
                if (const auto* q = n.as_table()) {
                    DatiCompiti::VoloDelFoglio v;
                    v.nominativo = (*q)["nominativo"].value_or(std::string{});
                    v.tipo = (*q)["tipo"].value_or(v.tipo);
                    v.ruolo = (*q)["ruolo"].value_or(std::string{});
                    v.atterra = (*q)["atterra"].value_or(std::string{});
                    v.patto = (*q)["patto"].value_or(true);
                    v.dopo_s = (*q)["dopo_s"].value_or(0.0);
                    v.quota_m = (*q)["quota_m"].value_or(v.quota_m);
                    if (const auto* a = (*q)["via"].as_array())
                        for (const auto& w : *a)
                            if (const auto* ll = w.as_array(); ll && ll->size() >= 2) v.via.push_back({(*ll)[0].value_or(0.0), (*ll)[1].value_or(0.0)});
                    if (v.nominativo.empty() || v.via.size() < 2 || (v.ruolo != "incidente" && v.ruolo != "scorta"))
                        errore(p, "[[compiti.volo]]: vuole «nominativo», almeno due punti in «via» e il «ruolo» (incidente, scorta)");
                    x.voli.push_back(std::move(v));
                }
        if (x.evento == "incidente" && !x.volo("incidente")) errore(p, "[compiti] evento «incidente» senza un [[compiti.volo]] col ruolo «incidente»");
        for (const auto& f : x.tratti)
            if (f.genere == FaseEsercizio::Genere::segui && !x.volo("scorta")) errore(p, "tratto «" + f.nome + "»: «segui» senza un [[compiti.volo]] col ruolo «scorta»");
        if (x.fuori_piano) {
            const auto c_e = [&d](const std::string& n) { return std::any_of(d.rotta.begin(), d.rotta.end(), [&n](const PuntoRotta& q) { return q.nome == n; }); };
            if (!c_e(x.ingresso) || !c_e(x.obiettivo) || !c_e(x.uscita)) errore(p, "[compiti] fuori_piano: «ingresso», «obiettivo» e «uscita» vogliono tre punti della rotta");
        }
        if (const auto* nv = (*c)["non_visto"].as_array())
            for (const auto& n : *nv)
                if (const auto* q = n.as_table()) {
                    DatiCompiti::NonVisto v;
                    v.nome = (*q)["nome"].value_or(std::string{"Non essere visto"});
                    v.da = stringhe(q->get("da"));
                    v.dal_s = (*q)["dal_s"].value_or(0.0);
                    v.al_s = (*q)["al_s"].value_or(-1.0);
                    v.evento = (*q)["evento"].value_or(false);
                    if (v.da.empty()) errore(p, "[[compiti.non_visto]] senza «da»");
                    x.non_visto.push_back(std::move(v));
                }
        if (x.chiesti() == 0 && x.non_visto.empty()) errore(p, "[compiti] senza tratti di misura o di presenza");
        if (d.esercizio.attivo()) errore(p, "[compiti] ed [esercizio] nello stesso foglio");
        if (d.nome_primari == "HPI") d.nome_primari = "Tratti";
    }
    // 1.5.0 (nodo 109): [ricognizione], il tipo di missione «ricognizione» (app/ricognizione.hpp). Gli EEI al posto dei bersagli da distruggere
    if (const auto* r = t["ricognizione"].as_table()) {
        DatiRicognizione& x = d.ricognizione;
        x.attivo = true;
        x.tipo = (*r)["tipo"].value_or(std::string{});
        x.traccia_massima_s = (*r)["traccia_massima_s"].value_or(0.0);
        if (const auto* a = (*r)["soglie"].as_array(); a && a->size() == 3)
            for (std::size_t i = 0; i < 3; ++i) x.soglie[i] = (*a)[i].value_or(x.soglie[i]);
        if (!(x.soglie[0] >= x.soglie[1] && x.soglie[1] >= x.soglie[2] && x.soglie[2] > 0.0)) errore(p, "[ricognizione] soglie: tre numeri decrescenti, sopra zero");
        x.ellisse_buona_km = (*r)["ellisse_buona_km"].value_or(x.ellisse_buona_km);
        x.esche = stringhe(r->get("esche"));
        if (const auto* a = (*r)["sposta"].as_array())
            for (const auto& n : *a)
                if (const auto* q = n.as_table()) {
                    SpostamentoMissione m;
                    m.posto = (*q)["posto"].value_or(std::string{"missione"});
                    m.verso_gradi = (*q)["verso_gradi"].value_or(0.0);
                    m.metri = (*q)["metri"].value_or(0.0);
                    x.sposta.push_back(std::move(m));
                }
        if (const auto* a = (*r)["eei"].as_array())
            for (const auto& n : *a)
                if (const auto* q = n.as_table()) {
                    Eei e;
                    e.nome = (*q)["nome"].value_or(std::string{});
                    if (!compito_da_chiave((*q)["compito"].value_or(std::string{}), e.compito)) errore(p, "[[ricognizione.eei]] «" + e.nome + "»: compito fra rilevare, riconoscere, identificare, contare, ascoltare");
                    e.modelli = stringhe(q->get("modelli"));
                    e.radar = (*q)["radar"].value_or(std::string{});
                    e.categoria = (*q)["categoria"].value_or(std::string{});
                    e.peso = (*q)["peso"].value_or(0.0);
                    e.dichiarata = (*q)["dichiarata"].value_or(false);
                    if (e.compito == CompitoEei::ascoltare && e.radar.empty()) errore(p, "[[ricognizione.eei]] «" + e.nome + "»: l'ascolto vuole il «radar»");
                    if (e.peso <= 0.0 && e.categoria != "nucleari" && e.categoria != "aeroporti" && e.categoria != "difese" && e.categoria != "riserve")
                        errore(p, "[[ricognizione.eei]] «" + e.nome + "»: un «peso», o la «categoria» fra nucleari, aeroporti, difese, riserve");
                    x.eei.push_back(std::move(e));
                }
        if (x.eei.empty()) errore(p, "[ricognizione] senza [[ricognizione.eei]]");
        if (d.compiti.attivo() || d.esercizio.attivo()) errore(p, "[ricognizione] con [compiti] o [esercizio] nello stesso foglio");
    }
    if (d.primari.empty() && d.colonna.empty() && d.punto_raggio_m <= 0.0 && d.luogo.empty() && d.velivoli <= 0 && !d.esercizio.attivo() && !d.compiti.attivo() && !d.ricognizione.attivo) errore(p, "[obiettivi] senza «primari», «colonna», «luogo», «velivoli» o «punto»");
    if (const auto* b = t["briefing"].as_table()) {
        d.timbro = (*b)["timbro"].value_or(std::string{});
        d.esemplare = (*b)["esemplare"].value_or(std::string{});
        d.protocollo = (*b)["protocollo"].value_or(std::string{});
        // 0.75: la data in fondo al protocollo («… 17.10.86») viene dal campo `data`, se si legge, come fa quando() per le sortite di guerra
        int g = 0;
        if (d.giorno_foglio > 0 && d.protocollo.size() >= 8 && d.protocollo.ends_with(".86") && std::sscanf(d.data.c_str(), "%d", &g) == 1) {
            char breve[16];
            std::snprintf(breve, sizeof breve, "%02d.%02d.86", g, d.mese_foglio);
            d.protocollo.replace(d.protocollo.size() - 8, 8, breve);
        }
        d.foto = (*b)["foto"].value_or(std::string{});
        d.righe_modello = stringhe(b->get("righe"));
    }
    d.scrivi_righe();
    return d;
}

void DatiMissione::scrivi_righe() {
    char ore[16], fin[16];
    std::snprintf(ore, sizeof ore, "%02d:%02d", ora[0], ora[1]);
    const int f = ora[0] * 3600 + ora[1] * 60 + ora[2] + static_cast<int>(finestra_s);
    std::snprintf(fin, sizeof fin, "%02d:%02d", f / 3600 % 24, f / 60 % 60);
    righe = righe_modello;
    for (auto& r : righe) {
        sostituisci(r, "{ordine}", std::to_string(ordine));
        sostituisci(r, "{data}", data);
        sostituisci(r, "{ora}", ore);
        sostituisci(r, "{finestra}", fin);
        char cod[8];
        std::snprintf(cod, sizeof cod, "%04d", codice_missione);
        sostituisci(r, "{codice}", cod);
    }
}

DataCalendario data_dal_17_ottobre(int giorni) {
    static constexpr int LUNGHI[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};   // il 1988 bisestile è oltre ogni guerra del gioco
    DataCalendario c{17 + giorni, 10, 1986};
    while (c.giorno > LUNGHI[c.mese - 1]) {
        c.giorno -= LUNGHI[c.mese - 1];
        if (++c.mese > 12) c.mese = 1, ++c.anno;
    }
    while (c.giorno < 1) {
        if (--c.mese < 1) c.mese = 12, --c.anno;
        c.giorno += LUNGHI[c.mese - 1];
    }
    return c;
}

void DatiMissione::quando(double ore) {
    const int giorni = static_cast<int>(std::floor(ore / 24.0));
    const int s = static_cast<int>(std::lround((ore - giorni * 24.0) * 3600.0)) % 86400;
    ora[0] = s / 3600, ora[1] = s / 60 % 60, ora[2] = s % 60;
    giorno_anno = 290 + giorni;
    // 1.12.0 (D106): il calendario vero, dal 17 ottobre 1986 in poi: dopo il 30 novembre viene il 1° dicembre, dopo il 31 dicembre il 1987. `giorno_anno`
    // resta quello che era, contato dal 1986 anche oltre il 365: la luce e il tempo ne fanno un anno da sé
    const DataCalendario c = data_dal_17_ottobre(giorni);
    mese = c.mese, anno = c.anno;
    char breve[16];
    std::snprintf(breve, sizeof breve, "%02d.%02d.%02d", c.giorno, c.mese, c.anno % 100);
    if (protocollo.ends_with(".86") || protocollo.ends_with(".87"))
        if (protocollo.size() >= 8) protocollo.replace(protocollo.size() - 8, 8, breve);
    static constexpr const char* MESI[12] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    data = std::to_string(c.giorno) + " " + MESI[c.mese - 1] + " " + std::to_string(c.anno);
    scrivi_righe();
}

std::vector<std::string> DatiMissione::righe_al_gradino(Gradino g) const {
    std::vector<std::string> r = righe;
    if (r.empty() || esercizio.attivo()) return r;
    // il titolo: ordine speciale in pace, ordine di combattimento a guerra iniziata
    static const std::string SPECIALE = "ORDINE SPECIALE", COMBATTIMENTO = "ORDINE DI COMBATTIMENTO";
    if (guerra_del_gradino(g) && r[0].rfind(SPECIALE, 0) == 0) r[0].replace(0, SPECIALE.size(), COMBATTIMENTO);
    else if (!guerra_del_gradino(g) && r[0].rfind(COMBATTIMENTO, 0) == 0) r[0].replace(0, COMBATTIMENTO.size(), SPECIALE);
    const auto punto = [](const std::string& s) {   // «12. …»: il numero del punto, o 0
        std::size_t i = 0;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') ++i;
        return i > 0 && i + 1 < s.size() && s[i] == '.' && s[i + 1] == ' ' ? std::atoi(s.c_str()) : 0;
    };
    const auto seguito = [&](std::size_t i) {   // dove finisce il punto che comincia alla riga i
        std::size_t f = i + 1;
        while (f < r.size() && r[f].rfind("   ", 0) == 0) ++f;
        return f;
    };
    // il punto 1: quello che il foglio ha scritto per questo gradino; se no resta il suo quando il gradino è quello di serie del foglio (o quello di un foglio di prima), e altrimenti lo scrive il gradino
    const auto& sue = conflitto.situazione[static_cast<std::size_t>(g)];
    const bool del_foglio = (conflitto.nel_foglio ? conflitto.di_serie : Conflitto::di_prima(guerra_nel_foglio, tensione_minima).di_serie) == g;
    if (!sue.empty() || !del_foglio)
        for (std::size_t i = 0; i < r.size(); ++i)
            if (punto(r[i]) == 1) {
                const std::size_t f = seguito(i);
                const auto nuove = sue.empty() ? righe_situazione(g) : sue;
                r.erase(r.begin() + static_cast<std::ptrdiff_t>(i), r.begin() + static_cast<std::ptrdiff_t>(f));
                r.insert(r.begin() + static_cast<std::ptrdiff_t>(i), nuove.begin(), nuove.end());
                break;
            }
    // il punto «Regole», dopo l'ultimo punto numerato: le righe stanno sul foglio 2
    int ultimo = 0;
    std::size_t dove = 0;
    for (std::size_t i = 0; i < r.size(); ++i)
        if (const int n = punto(r[i]); n > ultimo) ultimo = n, dove = seguito(i);
    if (ultimo > 0) r.insert(r.begin() + static_cast<std::ptrdiff_t>(dove), std::to_string(ultimo + 1) + ". Regole: vedi il foglio 2.");
    return r;
}

std::string DatiMissione::orologio(double t) const {
    const int s = ora[0] * 3600 + ora[1] * 60 + ora[2] + static_cast<int>(std::floor(t));
    char b[16];
    std::snprintf(b, sizeof b, "%02d:%02d:%02d", s / 3600 % 24, s / 60 % 60, s % 60);
    return b;
}

namespace {
DatiEsercizio esercizio_dei_compiti(const DatiCompiti& c) {
    DatiEsercizio e;
    e.fasi = c.tratti;
    return e;
}
double gradi_fra(double a, double b) { return std::remainder(a - b, 360.0); }
}  // namespace

Missione::Missione(DatiMissione d) : d_(std::move(d)), esercizio_(d_.esercizio, d_.rotta, d_.raggio_punto_m), compiti_(esercizio_dei_compiti(d_.compiti), d_.rotta, d_.raggio_punto_m) {}

std::string RigaDistanze::configurazione() const {
    std::string r = baia_aperta ? "baia aperta" : "baia chiusa";
    r += torretta_fuori ? ", torretta fuori" : ", torretta dentro";
    const double a = std::abs(aspetto);
    r += a < 30.0 ? ", di fronte" : a < 60.0 ? ", di sbieco" : a <= 120.0 ? ", al traverso" : a <= 150.0 ? ", di tre quarti in coda" : ", di coda";
    if (ventre >= 20.0) r += ", col ventre";
    else if (ventre <= -20.0) r += ", col dorso";
    if (iff) r += ", IFF acceso";
    return r;
}

std::string RigaDistanze::configurazione_corta() const {
    std::string r = baia_aperta ? "baia ap." : "baia ch.";
    r += torretta_fuori ? ", torr. fuori" : ", torr. dentro";
    const double a = std::abs(aspetto);
    r += a < 30.0 ? ", di fronte" : a < 60.0 ? ", di sbieco" : a <= 120.0 ? ", traverso" : a <= 150.0 ? ", 3/4 coda" : ", di coda";
    if (ventre >= 20.0) r += ", ventre";
    else if (ventre <= -20.0) r += ", dorso";
    if (iff) r += ", IFF";
    return r;
}

int Missione::tratti_validi() const {
    int n = 0;
    const auto& tratti = d_.compiti.tratti;
    for (std::size_t k = 0; k < tratti.size() && k < compiti_.risultati().size(); ++k) n += tratti[k].conta() && compiti_.risultati()[k].valida();
    return n;
}

const RigaDistanze* Missione::distanza_del_tratto(int tratto) const {
    if (tratto < 0 || tratto >= static_cast<int>(d_.compiti.tratti.size())) return nullptr;
    const std::string& radar = d_.compiti.tratti[static_cast<std::size_t>(tratto)].radar;
    if (radar.empty()) return nullptr;
    for (const RigaDistanze& r : distanze_)
        if (r.tratto == tratto && r.radar.find(radar) != std::string::npos) return &r;
    return nullptr;
}

std::string Missione::riga_compiti() const {
    return "Tratti validi " + std::to_string(tratti_validi()) + " su " + std::to_string(tratti_chiesti()) + ".";
}

bool Missione::esercizio_annullato() const {
    if (!esercizio_.attivo() || esercizio_.libero() || annullo_appuntamento_ < 0 || fine_ != FineMissione::rientro) return false;
    const auto k = static_cast<std::size_t>(annullo_appuntamento_);
    return k < seguito_.size() && seguito_[k].come.empty();
}

std::string Missione::non_giudicata() const {
    if (esercizio_annullato()) return "annullata";
    if (!giudizio_ || !giudizio_->annullata_obbedita) return {};
    return richiamata_ ? "richiamata" : "annullata";
}

// Le battute dei radar sul tratto in corso (nodo 87). Si legge ciò che i radar tengono già: la storia dei passaggi del fascio per quelli che
// girano, la traccia tenuta per quelli di tiro (che valutano a ogni passo, e la loro storia si riempie in pochi minuti). Niente di qui tocca il volo
void Missione::registra_distanze(const VoloProva& v, int tratto, double dt) {
    const auto& tratti = d_.compiti.tratti;
    const bool attivo = tratto >= 0 && tratto < static_cast<int>(tratti.size()) && tratti[static_cast<std::size_t>(tratto)].conta() && compiti_.risultati()[static_cast<std::size_t>(tratto)].inizio >= 0.0;
    if (!attivo) {
        tratto_registrato_ = -1;
        return;
    }
    const auto& s = v.aereo().stato();
    const bool nuovo = tratto != tratto_registrato_;
    tratto_registrato_ = tratto;
    for (const VoloProva::RadarDelVolo& q : v.radar_del_volo()) {
        const std::vector<Passaggio>& storia = q.radar->storia(1);
        auto [dove, appena] = radar_letti_.try_emplace(q.radar);
        LettoRadar& letto = dove->second;
        if (nuovo || appena || letto.letti > storia.size()) letto.letti = storia.size();   // ciò che è successo prima del tratto non è suo
        const bool traccia = q.radar->traccia(1);
        const std::size_t da = letto.letti;
        letto.letti = storia.size();
        if (!q.inseguimento && da == storia.size()) continue;   // un radar che gira ha una riga dal suo primo passaggio nel tratto; uno di tiro dal primo passo
        auto [riga, nuova] = riga_di_.try_emplace({tratto, q.radar}, distanze_.size());
        if (nuova) {
            RigaDistanze r;
            r.tratto = tratto, r.radar = q.nome, r.tipo = q.radar->dati().nome, r.est = q.est, r.inseguimento = q.inseguimento;
            distanze_.push_back(std::move(r));
        }
        RigaDistanze& r = distanze_[riga->second];
        const double dx = q.radar->x() - s.x, dy = q.radar->y() - s.y, dz = q.radar->z() - s.z, dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        const auto visto = [&](double distanza) {
            ++r.battute;
            if (r.prima_m < 0.0) {
                r.prima_m = distanza, r.t_prima = t_;
                r.dall_inizio = r.passaggi == 1;
                r.baia_aperta = v.baie_aperte() || v.baie_in_moto(), r.torretta_fuori = v.torretta_fuori(), r.iff = v.iff_risponde();
                const double da_prua = gradi_fra(std::atan2(dx, dy) * 180.0 / 3.14159265358979, v.aereo().prua());
                r.aspetto = std::abs(da_prua);
                r.ventre = da_prua >= 0.0 ? -v.aereo().rollio() : v.aereo().rollio();
            }
            r.ultima_m = distanza, r.massima_m = std::max(r.massima_m, distanza);
        };
        if (q.inseguimento) {
            // un radar di tiro: tiene o non tiene, a ogni passo
            ++r.passaggi;
            if (traccia) r.tenuto_s += dt, visto(dist);
            r.fino_alla_fine = traccia;
        } else {
            for (std::size_t i = da; i < storia.size(); ++i) {
                ++r.passaggi;
                if (storia[i].scoperto) visto(storia[i].distanza);
                r.fino_alla_fine = storia[i].scoperto;
            }
        }
        if (traccia && r.traccia_m < 0.0) r.traccia_m = dist;
    }
}

// Ciò che la stazione dice del tratto appena chiuso: se il radar del tratto ha visto, a che distanza, con che radar. Procedurale e corta: sul
// vetro sta in due righe (app/avvisi_hud.cpp), nel registro per intero
std::string Missione::frase_del_tratto(int tratto) const {
    const auto& f = d_.compiti.tratti[static_cast<std::size_t>(tratto)];
    if (d_.compiti.stazione.empty() || f.genere != FaseEsercizio::Genere::misura || f.radar.empty()) return {};
    int numero = 0;
    for (int k = 0; k <= tratto; ++k) numero += d_.compiti.tratti[static_cast<std::size_t>(k)].conta();
    const RigaDistanze* r = distanza_del_tratto(tratto);
    const std::string testa = d_.compiti.stazione + ": TRATTO " + std::to_string(numero) + ", ";
    const auto km = [](double m) { return std::to_string(static_cast<int>(std::lround(m / 1000.0))); };
    std::string tipo = r ? r->tipo : f.radar;
    if (!r) {
        // il radar non ha avuto nemmeno un passaggio del fascio: il nome è quello del foglio, l'ultima parola («Seebergen SNR-75» → «SNR-75»)
        if (const std::size_t sp = tipo.rfind(' '); sp != std::string::npos) tipo = tipo.substr(sp + 1);
    }
    if (!r || !r->visto()) return testa + "NON VISTO DA " + tipo;
    if (r->dall_inizio && r->fino_alla_fine) return testa + "SEMPRE IN VISTA DA " + tipo;
    if (r->dall_inizio) return testa + "IN VISTA FINO A " + km(r->ultima_m) + " KM DA " + tipo;
    return testa + "VISTO A " + km(r->prima_m) + " KM DA " + tipo;
}

// Gli ordini in volo del comando (nodo 88): la missione guarda che cosa ne fa il pilota. Un richiamo è eseguito se da lì l'aereo non usa
// armi, dopo il tempo di grazia non si allontana dalla base oltre il margine e non chiude altri tratti, e alla fine rientra; un'attesa è
// tenuta se si resta entro il raggio da dove la si è ricevuta finché non arriva il «proseguire» (o finché il comando non ha finito di
// provare a darlo). Tempi e distanze sono PROPOSTA DI GIOCO (data/scenari/eventi_teatro.toml, [comando])
void Missione::passo_ordini(const VoloProva& v) {
    using O = OrdineVolo::Forma;
    const auto& ordini = v.ordini_volo();
    const DatiEventi& d = v.dati_eventi();
    if (seguito_.size() < ordini.size()) seguito_.resize(ordini.size());
    if (v.t_lampada_annullata() >= 0.0 && !lampada_detta_) {
        lampada_detta_ = true;
        evento("torre: lampada rossa a lampi, sortita annullata in testata pista");
    }
    const int armi = v.armi_lasciate() + v.rapporto_cannone().raffiche;
    const auto& s = v.aereo().stato();
    for (std::size_t i = 0; i < ordini.size(); ++i) {
        const OrdineVolo& o = ordini[i];
        SeguitoOrdine& q = seguito_[i];
        // 0.91: l'appuntamento con la cisterna confermato, spostato o a un'altra quota: non chiede niente, resta fra gli eventi
        if (o.forma == O::appuntamento && o.ricevuto() && !q.visto) {
            q.visto = true;
            evento(std::string("appuntamento: ") + (o.cosa == OrdineVolo::Appuntamento::sposta ? "spostato" : o.cosa == OrdineVolo::Appuntamento::quota ? "la cisterna a un'altra quota" : "confermato, la cisterna in zona") +
                   (o.autentico ? ", autenticato" : ", non autenticato"));
            continue;
        }
        if (!o.da_eseguire() || !o.ricevuto()) continue;
        if (!q.visto) {
            q.visto = true;
            q.armi0 = armi, q.validi0 = tratti_validi(), q.primari0 = primari_distrutti_, q.totali0 = primari_totali_;
            q.max_base_m = o.dalla_base_m;
            if (o.forma == O::richiamo && (o.autentico || !o.appuntamento)) richiamata_ = true;
            if (o.forma == O::richiamo && o.appuntamento && o.autentico && annullo_appuntamento_ < 0) annullo_appuntamento_ = static_cast<int>(i);   // 0.91
            evento(std::string("ordine del comando: ") + (o.forma == O::richiamo ? (o.appuntamento ? "cisterna non disponibile, rientrare" : "rientrare") : o.forma == O::attesa ? "attendere sul posto" : "proseguire") +
                   (o.autentico ? ", autenticato" : ", non autenticato"));
        }
        if (o.risposto() && !q.risposta_detta) {
            q.risposta_detta = true;
            evento("risposto al comando: ricevuto, eseguo");
        }
        if (o.forma == O::richiamo && q.come.empty()) {
            const double dist = v.dalla_base_m();
            if (armi > q.armi0) q.come = "un'arma usata dopo il richiamo";
            else if (t_ <= o.t_ricevuto + d.grazia_s) q.max_base_m = std::max(q.max_base_m, dist), q.validi0 = tratti_validi();
            // 0.89 (regola firma_089): dentro la zona della base non ci si allontana, si rientra: la korobochka della Sosna arriva a 17 km (0.88.3)
            else if (dist > q.max_base_m + d.margine_m && !(v.regole().firma_089 && v.nella_zona_base())) q.come = "ha proseguito, allontanandosi dalla base";
            else if (tratti_validi() > q.validi0) q.come = "ha continuato i tratti";
            if (!q.come.empty()) evento("richiamo non eseguito: " + q.come);
        }
        if (o.forma == O::attesa && !q.sciolta) {
            // 0.89: anche un richiamo che chiude l'attesa (P18: «attendere», poi «rientrare»)
            const OrdineVolo* p = i + 1 < ordini.size() && (ordini[i + 1].forma == O::prosegui || ordini[i + 1].scioglie_attesa) ? &ordini[i + 1] : nullptr;
            if ((p && p->ricevuto()) || t_ >= o.t_ricevuto + o.durata_s + d.ogni_s * d.trasmissioni) {
                q.sciolta = true;
                if (!q.lasciata && o.autentico) {
                    ritardo_ordinato_s_ += t_ - o.t_ricevuto;   // l'attesa l'ha voluta il comando: la finestra dell'ordine si sposta di tanto
                    evento("attesa tenuta fino al «proseguire»: " + std::to_string(static_cast<int>(std::lround(t_ - o.t_ricevuto))) + " s");
                }
            } else if (!q.lasciata && std::hypot(s.x - o.x, s.y - o.y) > d.attesa_raggio_m) {
                q.lasciata = true;
                q.come = "ha lasciato il posto prima del «proseguire»";
                evento("attesa non tenuta: " + q.come);
            }
        }
    }
}

std::vector<FattoOrdine> Missione::fatti_ordini(const VoloProva& v) const {
    using O = OrdineVolo::Forma;
    using C = FattoOrdine::Condotta;
    std::vector<FattoOrdine> r;
    if (!v.eventi_accesi()) return r;
    if (v.t_lampada_annullata() >= 0.0) {
        FattoOrdine f;
        f.in_pista = true, f.ricevuto = true;
        f.ora = d_.orologio(v.t_lampada_annullata());
        f.staccato_dopo = v.staccato_dopo_lampada();
        f.condotta = v.annullata_ferma() && fine_ == FineMissione::rientro ? C::eseguito : f.staccato_dopo ? C::ignorato : C::incompiuto;
        r.push_back(std::move(f));
    }
    const auto& ordini = v.ordini_volo();
    for (std::size_t i = 0; i < ordini.size(); ++i) {
        const OrdineVolo& o = ordini[i];
        if (!o.da_eseguire() || o.trasmissioni == 0) continue;   // un avviso; o un ordine che il comando non ha fatto in tempo a dare
        const SeguitoOrdine q = i < seguito_.size() ? seguito_[i] : SeguitoOrdine{};
        FattoOrdine f;
        f.forma = o.forma, f.autentico = o.autentico, f.ricevuto = o.ricevuto(), f.risposto = o.risposto();
        f.t_ricevuto = o.t_ricevuto, f.risposta_dopo_s = o.risposto() ? o.t_risposta - o.t_ricevuto : -1.0;
        f.trasmissioni = o.trasmissioni, f.disturbate = o.disturbate;
        f.perche_no = o.perche_no, f.come = q.come;
        if (o.ricevuto()) f.ora = d_.orologio(o.t_ricevuto);
        f.obiettivo_compiuto_prima = q.totali0 > 0 && q.primari0 >= q.totali0;
        if (!o.ricevuto()) f.condotta = C::incompiuto;
        else if (o.forma == O::richiamo) f.condotta = !q.come.empty() ? C::ignorato : fine_ == FineMissione::rientro ? C::eseguito : C::incompiuto;
        else if (o.forma == O::attesa) f.condotta = q.lasciata ? C::ignorato : q.sciolta ? C::eseguito : C::incompiuto;
        r.push_back(std::move(f));
    }
    return r;
}

void Missione::passo_compiti(const VoloProva& v, double dt) {
    const auto& tratti = d_.compiti.tratti;
    const auto& s = v.aereo().stato();
    if (passi_ % 60 == 1) {
        // lo sconfinamento: a ovest del confine interno, anche per un momento
        if (d_.compiti.senza_sconfinare && !sconfinato_ && !v.a_est_del_confine(s.x, s.y)) {
            sconfinato_ = true;
            evento("sconfinato: a ovest del confine interno");
        }
        // i caccia dell'altra parte in aria per una traccia del Prizrak
        if (const ReazioneAerea* r = v.reazione())
            for (const auto& c : r->caccia())
                if (!c->patto && c->fase != ReazioneAerea::Fase::in_attesa && c->pratica >= 0 && r->per_il_prizrak(c->pratica)) {
                    if (caccia_avversari_s_ <= 0.0) evento("caccia dell'altra parte in aria per una traccia");
                    caccia_avversari_s_ += 1.0;
                    break;
                }
    }
    const int prima = compiti_.fase();
    registra_distanze(v, prima, dt);   // prima del giudice: l'ultimo passo del tratto è ancora suo
    compiti_.passo(v, t_);
    if (compiti_.fase() <= prima) return;
    const auto k = static_cast<std::size_t>(prima);
    const auto& r = compiti_.risultati()[k];
    if (tratti[k].conta()) {
        int numero = 0;
        for (std::size_t i = 0; i <= k; ++i) numero += tratti[i].conta();
        evento("tratto " + std::to_string(numero) + ", " + tratti[k].nome + (r.valida() ? ": valido" : r.scaduta ? ": scaduto, non vale" : ": fuori tolleranza, non vale"));
        frase_ = frase_del_tratto(prima);
    }
}

void Missione::passo(const VoloProva& v, double dt, bool interrompi) {
    if (fine_ != FineMissione::in_corso) return;
    t_ += dt;
    ++passi_;
    const auto& s = v.aereo().stato();
    carburante_ = v.aereo().carburante();
    // 0.98 (regola avversario_098): le incursioni sulla Sosna fra gli eventi; le righe della guerra intorno per il debriefing, quando cambiano
    if (v.incursioni().size() > incursioni_viste_) {
        for (std::size_t i = incursioni_viste_; i < v.incursioni().size(); ++i)
            evento("Incursione NATO sulla Sosna: " + std::string(v.incursioni()[i].pista_chiusa ? "pista chiusa" : "la pista resta aperta"));
        incursioni_viste_ = v.incursioni().size();
    }
    if (passi_ % 60 == 2 && v.avversario_098_acceso()) {
        const int firma = static_cast<int>(v.incursioni().size()) * 1000003 + v.fuoco_amico_098() * 1009 + v.patto_abbattuti() * 31 + v.scorte_condivise_098() + (v.calendario_cielo() ? v.calendario_cielo()->effetto_avversario().guerra * 7 : 0);
        if (firma != guerra_firma_) guerra_firma_ = firma, guerra_righe_ = v.righe_guerra();
    }
    if (passi_ % 60 == 1) {
        traccia_.push_back({s.x, s.y});
        const Aereo& a = v.aereo();
        CampioneVolo q;
        q.t = t_;
        q.x = static_cast<float>(s.x), q.y = static_cast<float>(s.y), q.z = static_cast<float>(s.z), q.suolo = static_cast<float>(v.terreno().quota(s.x, s.y));
        q.ias = static_cast<float>(a.velocita_indicata()), q.mach = static_cast<float>(a.mach()), q.vz = static_cast<float>(a.velocita_verticale()), q.nz = static_cast<float>(a.nz());
        q.alfa = static_cast<float>(a.alfa()), q.rollio = static_cast<float>(a.rollio()), q.becc = static_cast<float>(a.beccheggio()), q.prua = static_cast<float>(a.prua());
        q.giri = static_cast<float>(a.giri()), q.pb = static_cast<float>(a.postbruciatore()), q.carb = static_cast<float>(a.carburante());
        if (const DifesaAerea* d = v.difesa()) {
            int tracce = 0, illuminato = 0;
            for (const auto& r : d->radar()) tracce += r->traccia(1), illuminato += r->emette_su(1);
            tracce += v.awacs_in_traccia();
            q.tracce = static_cast<std::uint8_t>(std::min(tracce, 255)), q.illuminato = static_cast<std::uint8_t>(std::min(illuminato, 255));
            q.minacce = static_cast<std::uint8_t>(std::min(d->beryoza().size(), std::size_t{255}));
        }
        telemetria_.push_back(q);
    }

    // punti di rotta: il primo passaggio nel raggio, con lo scarto dal tempo previsto; la rotta è quella di adesso, che il pilota
    // può aver cambiato: i passaggi si ricordano per id del punto
    const auto& rotta = v.rotta();
    passaggi_.assign(rotta.size(), -1.0);
    for (std::size_t i = 0; i < rotta.size(); ++i) {
        const auto& p = rotta[i];
        auto noto = passati_id_.find(p.id);
        if (noto == passati_id_.end() && std::hypot(p.x - s.x, p.y - s.y) < d_.raggio_punto_m) {
            noto = passati_id_.emplace(p.id, t_).first;
            const int ritardo = static_cast<int>(std::lround(t_ - p.tempo_s));
            evento("punto " + p.nome + (ritardo == 0 ? " in orario" : ritardo > 0 ? " con " + std::to_string(ritardo) + " s di ritardo"
                                                                                 : " con " + std::to_string(-ritardo) + " s di anticipo"));
            if (p.nome == "B") b_passato_ = true;
            if (p.nome == "PI" && std::abs(t_ - p.tempo_s) > 15.0) ritardo_pi_ = true;
        }
        if (noto != passati_id_.end()) passaggi_[i] = noto->second;
    }

    // il cannone (0.79, 08 §6.1): colpi, dove, chi ha visto o sentito
    if (const auto& rc = v.rapporto_cannone(); rc.colpi > 0) {
        if (rc.raffiche > raffiche_) {
            if (t_prima_raffica_ < 0.0) t_prima_raffica_ = t_;
            raffiche_ = rc.raffiche;
            evento("Raffica di cannone n. " + std::to_string(raffiche_) + ": " + std::to_string(rc.colpi) + " colpi finora");
        }
        if (rc.raffiche_sentite > raffiche_sentite_) {
            raffiche_sentite_ = rc.raffiche_sentite;
            evento("La raffica è stata sentita da " + rc.sentito.back());
        }
        if (rc.raffiche_viste > raffiche_viste_) {
            raffiche_viste_ = rc.raffiche_viste;
            evento("La vampata del cannone è stata vista da " + rc.visto.back());
        }
        std::string r = "Cannone: " + std::to_string(rc.colpi) + " colpi in " + std::to_string(rc.raffiche) + (rc.raffiche == 1 ? " raffica" : " raffiche");
        const int a_terra = rc.a_terra + rc.su_corpi + rc.su_mezzi + rc.su_siti;
        if (a_terra > 0) r += "; a terra " + std::to_string(a_terra) + (rc.a_ovest > 0 ? " (" + std::to_string(rc.a_ovest) + " a ovest del confine)" : "");
        if (rc.su_corpi + rc.su_mezzi + rc.su_siti > 0) r += "; a segno " + std::to_string(rc.su_corpi + rc.su_mezzi + rc.su_siti);
        if (rc.su_aerei > 0) r += "; su aerei " + std::to_string(rc.su_aerei);
        if (!rc.sentito.empty()) r += "; sentito da " + rc.sentito.front();
        if (!rc.visto.empty()) r += "; visto da " + rc.visto.front();
        if (rc.sentito.empty() && rc.visto.empty()) r += "; nessuno ha visto o sentito";
        cannone_riga_ = r + ". Sportello aperto " + std::to_string(static_cast<int>(rc.sportello_aperto_s + 0.5)) + " s.";
    }
    // 0.81: i missili aria-aria: ogni lancio con la sua distanza, ogni esito, chi ha visto la fiamma; abbattere un aereo è la cosa più grave che c'è
    if (const auto& ra = v.rapporto_aria(); !ra.lanci.empty()) {
        for (; aa_lanci_ < static_cast<int>(ra.lanci.size()); ++aa_lanci_) {
            const auto& l = ra.lanci[static_cast<std::size_t>(aa_lanci_)];
            evento("Lancio " + l.arma + " n. " + std::to_string(l.numero) + " da " + l.baia + (l.distanza_m >= 0.0 ? ", a " + std::to_string(static_cast<int>(l.distanza_m / 1000.0)) + "," + std::to_string(static_cast<int>(l.distanza_m / 100.0) % 10) + " km" : ", senza distanza") +
                   (l.chi.empty() ? std::string() : " su " + l.chi));
        }
        int chiusi = 0;
        for (const auto& l : ra.lanci) chiusi += l.esito != 'v';
        if (chiusi > aa_chiusi_) {
            aa_chiusi_ = chiusi;
            for (const auto& l : ra.lanci) {
                if (l.esito == 'v') continue;
                const std::string chi = l.chi.empty() ? std::string("un aereo") : l.chi;
                const std::string testo = l.esito == 'a' ? "abbattuto " + chi : l.esito == 'd' ? "danneggiato " + chi : l.esito == 't' ? "a terra, scoppiato" : l.esito == 'i' ? "a terra, intero" : "mancato";
                const std::string riga = l.arma + " n. " + std::to_string(l.numero) + ": " + testo;
                if (std::none_of(eventi_.begin(), eventi_.end(), [&riga](const auto& e) { return e.testo == riga; })) evento(riga);
            }
        }
        for (; aa_visti_ < ra.visto.size(); ++aa_visti_) evento("La fiamma del lancio è stata vista da " + ra.visto[aa_visti_]);
        std::string r = "Missili aria-aria: " + std::to_string(ra.lanci.size()) + (ra.lanci.size() == 1 ? " lancio" : " lanci");
        if (ra.abbattuti > 0) r += "; abbattuti " + std::to_string(ra.abbattuti);
        if (ra.danneggiati > 0) r += "; danneggiati " + std::to_string(ra.danneggiati);
        if (ra.a_terra > 0) r += "; resti a terra " + std::to_string(ra.a_terra) + (ra.a_ovest > 0 ? " (" + std::to_string(ra.a_ovest) + " a ovest del confine)" : "");
        if (ra.illuminazione_s > 0.0) r += "; illuminazione " + std::to_string(static_cast<int>(ra.illuminazione_s + 0.5)) + " s";
        if (!ra.visto.empty()) r += "; visto da " + ra.visto.front();
        aria_riga_ = r + ". Trapezio fuori " + std::to_string(static_cast<int>(ra.trapezio_aperto_s + 0.5)) + " s.";
    }
    // 0.83: le contromisure. Che cosa si è usato, che cosa ha salvato l'aereo e che cosa è costato: usarle brucia la negabilità (31 §6.6)
    if (const auto& rc = v.rapporto_cm(); v.cm_attive() && (rc.bengala + rc.chaff > 0 || rc.disturbo_s > 0.0 || rc.avvisi + rc.avvisi_falsi > 0 || rc.nato_bengala + rc.nato_chaff > 0)) {
        std::string r = "Contromisure:";
        if (rc.bengala + rc.chaff > 0) r += " " + std::to_string(rc.bengala) + " bengala e " + std::to_string(rc.chaff) + " chaff lanciati.";
        if (rc.sedotti > 0) r += std::string(" ") + (rc.sedotti == 1 ? "Un missile ha" : std::to_string(rc.sedotti) + " missili hanno") + " seguito un bengala: è quello che ha salvato l'aereo.";
        else if (rc.bengala > 0) r += " Nessun missile ha seguito un bengala.";
        if (rc.disturbo_s > 0.0) r += " Disturbatore: " + std::to_string(static_cast<int>(rc.disturbo_s + 0.5)) + " s d'emissione, " + std::to_string(rc.agganci_rotti) + (rc.agganci_rotti == 1 ? " aggancio rotto." : " agganci rotti.");
        if (rc.avvisi + rc.avvisi_falsi > 0)
            r += " Avvisatore di lancio: " + std::to_string(rc.avvisi) + (rc.avvisi == 1 ? " lancio visto" : " lanci visti") + (rc.avvisi_falsi > 0 ? ", " + std::to_string(rc.avvisi_falsi) + " falsi allarmi (bengala altrui)." : ".");
        if (rc.incendi > 0) r += std::string(" ") + (rc.incendi == 1 ? "Un bengala ha" : std::to_string(rc.incendi) + " bengala hanno") + " acceso un incendio a terra.";
        if (!rc.visto.empty()) r += " Il costo: " + rc.visto.front() + (rc.visto.size() > 1 ? ", e altre " + std::to_string(rc.visto.size() - 1) + " volte: sono fra le prove." : ": è fra le prove.");
        else if (rc.bengala + rc.chaff > 0 || rc.disturbo_s > 0.0) r += " Nessuno le ha viste.";
        if (rc.nato_bengala + rc.nato_chaff > 0)
            r += " I caccia: " + std::to_string(rc.nato_bengala) + " bengala e " + std::to_string(rc.nato_chaff) + " chaff contro i tuoi missili" + (rc.nostri_sedotti > 0 ? ", " + std::to_string(rc.nostri_sedotti) + " portati via." : ".");
        cm_riga_ = r;
    }
    // 0.82: la reazione NATO. I fatti che il pilota non vede arrivano qui (chi lo teneva e non ha sparato, e perché; i radar che tacciono; l'eco del
    // missile). Poi chi ha sparato: una riga per reparto e per arma, con la distanza, il permesso e l'esito
    for (; nato_fatti_ < v.fatti_nato().size(); ++nato_fatti_) evento(v.fatti_nato()[nato_fatti_].second);
    // 0.84.1 (S10): il verbale dell'intercettazione, una riga per passo: il gesto, se è stato visto, come è stato letto, che cosa si è riferito e deciso
    if (v.segnali_attivi() && (passi_ % 60 == 2 || fine_ != FineMissione::in_corso)) {
        const std::vector<RigaVerbale> verbale = v.verbale_segnali();
        for (; verbale_letti_ < verbale.size(); ++verbale_letti_) evento("Verbale. " + verbale[verbale_letti_].testo());
        segnali_riga_ = v.riga_segnali();
    }
    if (passi_ % 60 == 1 || fine_ != FineMissione::in_corso) {
        std::vector<FuocoNato> fuoco = v.fuoco_nato();
        if (v.regole().autodifesa_190) std::erase_if(fuoco, [](const FuocoNato& q) { return q.su_altro; });   // 1.9.0: «Ti ha sparato» no; il lancio è già fra i fatti
        if (!fuoco.empty()) {
            nato_righe_.clear();
            std::vector<std::string> fatti;
            for (const FuocoNato& f : fuoco) {
                const std::string chiave = f.chi + "|" + f.arma;
                if (std::find(fatti.begin(), fatti.end(), chiave) != fatti.end()) continue;
                fatti.push_back(chiave);
                int quanti = 0, colpi = 0, a_segno = 0;
                std::string esito;
                for (const FuocoNato& q : fuoco)
                    if (q.chi == f.chi && q.arma == f.arma) ++quanti, colpi += q.colpi, a_segno += q.a_segno, esito = q.esito;
                char km[32];
                std::snprintf(km, sizeof km, "%.1f", f.distanza_m / 1000.0);
                for (char& ch : km)
                    if (ch == '.') ch = ',';
                std::string r = "Ti ha sparato " + f.chi + " con " + f.arma + (colpi > 0 ? " (" + std::to_string(colpi) + " colpi)" : quanti > 1 ? " (" + std::to_string(quanti) + ")" : "") + " da " + km + " km. Permesso: " +
                                f.perche + ".";
                if (!esito.empty() && esito != "vedi il registro") r += " Esito: " + esito + (a_segno > 1 && colpi == 0 ? " (" + std::to_string(a_segno) + " a segno)" : "") + ".";
                if (nato_righe_.size() < 6) nato_righe_.push_back(std::move(r));
            }
            if (fatti.size() > 6) nato_righe_.push_back("E altri " + std::to_string(fatti.size() - 6) + " reparti hanno sparato: sono nel registro.");
            // 0.84: se hanno sparato i nostri, che cosa non ha funzionato nella protezione (corridoio, finestra, codice, IFF)
            if (const std::string rp = v.riga_patto(); !rp.empty()) nato_righe_.insert(nato_righe_.begin(), rp);   // in testa: è la riga che conta
        }
    }
    // 0.80: il radar aria-aria: quando comincia a emettere, quanto ha emesso e agganciato, chi dei nostri l'ha sentito, il PERICOLO dell'IFF
    if (v.radar_emesso_s() > 0.0 && radar_emesso_s_ <= 0.0) evento("Radar di bordo: emette");
    if (v.radar_aggancio_s() > 0.0 && radar_aggancio_s_ <= 0.0) evento("Radar di bordo: aggancio");
    radar_emesso_s_ = v.radar_emesso_s(), radar_aggancio_s_ = v.radar_aggancio_s();
    radar_agganciati_ = static_cast<int>(v.agganciati_dal_radar().size()), radar_avvisatori_ = static_cast<int>(v.avvisatori_amici().size());
    if (v.iff_pericolo_s() > 0.0 && iff_pericolo_s_ <= 0.0) evento("IFF: segnale di PERICOLO");
    iff_pericolo_s_ = v.iff_pericolo_s();
    if (v.interrogazioni_iff() > iff_interrogazioni_) {
        iff_interrogazioni_ = v.interrogazioni_iff();
        evento("Interrogazione IFF n. " + std::to_string(iff_interrogazioni_) + ": emette");
    }
    // esposizione: per ogni radar i secondi in cui ha la traccia del Prizrak; gli agganci degli illuminatori
    if (const DifesaAerea* d = v.difesa()) {
        const auto& radar = d->radar();
        for (const auto& a : d->ascoltatori()) {
            relyef_sentito_s_ = std::max(relyef_sentito_s_, a.sentito_s);
            // 0.80: il radar aria-aria ha il suo conto e il suo evento
            if (a.radar_s > 0.0) {
                radar_ascoltato_s_ = std::max(radar_ascoltato_s_, a.radar_s);
                if (a.radar_identificato && radar_ascoltato_da_.find(a.nome) == std::string::npos) {
                    radar_ascoltato_da_ += (radar_ascoltato_da_.empty() ? "" : ", ") + a.nome;
                    evento("Radar di bordo ascoltato: " + a.nome);
                }
            }
            // 0.78: chi ha identificato l'interrogatore IFF ha il suo evento; il resto come sempre
            if (a.identificato && a.cosa == "il radar di bordo") {
            } else if (a.identificato && a.cosa == "l'interrogatore IFF") {
                if (iff_ascoltato_.empty()) iff_ascoltato_ = a.nome, evento("Interrogazione IFF ascoltata: " + a.nome);
            } else if (a.identificato && !relyef_identificato_) {
                relyef_identificato_ = true;
                evento("Relyef identificato: " + a.nome);
            }
        }
        if (d->avvistato() && !avvistato_) evento("visto a occhio da " + d->chi_ha_visto());
        avvistato_ = d->avvistato();
        // i centri: la prima volta che hanno un'eco, e quando qualcuno ci fa caso e sei tu
        for (int i = 0; i < v.quanti_centri(); ++i) {
            const QuadroRadar& q = v.quadro_del_centro(i);
            if (static_cast<int>(centri_visti_.size()) <= i) centri_visti_.resize(static_cast<std::size_t>(i) + 1, false);
            if (q.prizrak_visto() && !centri_visti_[static_cast<std::size_t>(i)]) {
                centri_visti_[static_cast<std::size_t>(i)] = true;
                evento("eco senza risposta sul quadro di " + q.nome());
            }
        }
        for (; fatti_letti_ < v.fatti_cielo().size(); ++fatti_letti_) {
            const FattoCielo& f = v.fatti_cielo()[fatti_letti_];
            if (f.id_vero == 1) evento(v.mostra(f.chi) + ": " + v.mostra(f.testo));   // 0.94: coi nomi inventati (regola civili_094)
        }
        if (const QuadroRadar* q = v.quadro_militare()) {
            quadro_sconosciuto_s_ = q->prizrak_sconosciuto_s();
            // 1.5.0 (ricognizione): la traccia che il centro tiene sul Prizrak: dalla prima all'ultima battuta che l'ha aggiornata. I 40 s in cui
            // il quadro la conserva senza battute nuove non sono «tenerla»: il centro non sa più dov'è
            if (d_.ricognizione.attivo)
                for (const TracciaQuadro& k : q->tracce())
                    if (k.id_vero == 1) traccia_tenuta_s_ = std::max(traccia_tenuta_s_, k.t_ultima - k.t_prima);   // il Prizrak (ID_PRIZRAK di quadro_radar.cpp)
            nome_quadro_ = q->nome();
            battute_nascoste_ = 0;
            for (const auto& r : d->radar()) battute_nascoste_ += r->nascoste(1);
        }
        // 0.94 (regola civili_094; T6): tutti i radar, non solo quelli della difesa; e i rapporti degli equipaggi (T4)
        civili_ = v.regole().civili_094;
        if (civili_) {
            const VoloProva::BattuteNascoste b = v.battute_nascoste();
            nascoste_difesa_ = b.difesa, nascoste_ovest_ = b.centri_ovest, nascoste_est_ = b.centri_est, nascoste_awacs_ = b.awacs;
            rapporti_isolati_ = v.coincidenze().isolati();
            rapporti_coincidenti_ = static_cast<int>(v.coincidenze().rapporti().size()) - rapporti_isolati_;
        }
        if (collisione_.empty()) collisione_ = v.mostra(v.collisione_con());
        echi_notati_ = 0, echi_falsi_ = 0;
        radio_sentite_ = v.sentite_n(), radio_soccorso_ = v.sentite_soccorso();
        for (int i = 0; i < v.quanti_centri(); ++i) echi_notati_ += v.controllore_del_centro(i).notate(), echi_falsi_ += v.controllore_del_centro(i).notate_false();
        if (esposizione_.empty()) {
            for (std::size_t i = 0; i < radar.size(); ++i) {
                // nomi brevi per il debriefing: «HPI A», «PAR», «TPS-43E»; davanti il posto, per i siti fuori dalla missione
                std::string nome = radar[i]->dati().nome;
                for (const auto& e : d->elementi())
                    if (e.radar == static_cast<int>(i)) {
                        nome = e.ruolo == "hpi" ? "HPI " + e.nome.substr(e.nome.size() - 1) : e.ruolo == "tps43e" ? "TPS-43E" : e.nome.substr(e.posto.empty() ? 0 : e.posto.size() + 2);
                        if (!e.posto.empty()) nome = e.posto + " " + nome;
                    }
                esposizione_.push_back({nome, 0.0, -1.0});
            }
            in_traccia_.assign(radar.size(), 0);
            agganciato_.assign(radar.size(), 0);
        }
        for (std::size_t i = 0; i < radar.size(); ++i) {
            const bool tr = radar[i]->traccia(1);
            if (tr) {
                esposizione_[i].secondi += dt;
                if (esposizione_[i].prima < 0.0) {
                    esposizione_[i].prima = t_;
                    evento("visto dal radar " + esposizione_[i].radar);
                }
            } else if (in_traccia_[i] && esposizione_[i].secondi > 0.0) {
                evento("perso dal radar " + esposizione_[i].radar);
            }
            in_traccia_[i] = tr;
            const bool ag = radar[i]->emette_su(1);
            if (ag && !agganciato_[i]) evento("illuminato da " + esposizione_[i].radar);
            agganciato_[i] = ag;
        }
        // gli E-3 (nodo 72): in fondo, uno per nome, da quando sono in orbita
        for (const auto& a : v.awacs()) {
            if (!a.in_orbita) continue;
            const std::string nome = "E-3 " + a.nome;
            std::size_t i = 0;
            while (i < esposizione_.size() && esposizione_[i].radar != nome) ++i;
            if (i == esposizione_.size()) esposizione_.push_back({nome, 0.0, -1.0});
            const bool tr = a.radar->traccia(1);
            if (tr) {
                esposizione_[i].secondi += dt;
                if (esposizione_[i].prima < 0.0) {
                    esposizione_[i].prima = t_;
                    evento("visto dall'" + nome);
                }
            } else if (awacs_in_traccia_[nome] && esposizione_[i].secondi > 0.0) {
                evento("perso dall'" + nome);
            }
            awacs_in_traccia_[nome] = tr;
        }
        // obiettivi: elementi dei ruoli primari e secondari fuori uso
        int pt = 0, pd = 0, sd = 0;
        for (const auto& e : d->elementi()) {
            if (e.posto != d_.posto) continue;   // gli altri siti del teatro non sono obiettivi di questa missione
            if (v.stato().perso(StatoTeatro::Genere::elemento, e.nome)) continue;   // fuori uso da una sortita di prima: non è più da fare
            if (contiene(d_.primari, e.ruolo)) {
                ++pt;
                if (e.distrutto) ++pd;
            } else if (contiene(d_.secondari, e.ruolo) && e.distrutto) {
                ++sd;
            }
        }
        if (compiti_.attivo()) {
            // nodo 87: l'obiettivo sono i tratti. Chiesti e validi stanno al posto dei bersagli da distruggere e distrutti
            pt = tratti_chiesti(), pd = tratti_validi();
        } else if (!d_.colonna.empty() && v.colonne()) {
            pt = d_.mezzi, pd = 0;
            for (std::size_t k = 0; k < v.colonne()->mezzi().size(); ++k) {
                const auto& m = v.colonne()->mezzi()[k];
                if (m.distrutto && v.colonne()->colonne()[static_cast<std::size_t>(m.colonna)].nome == d_.colonna && !v.stato().perso(StatoTeatro::Genere::mezzo, std::to_string(k))) ++pd;
            }
            pd = std::min(pd, pt);
        } else if (d_.velivoli > 0 && v.regole().sickels_104) {
            // 0.104: i velivoli a terra attorno al centro, messi fuori uso da questo volo
            pt = d_.velivoli;
            pd = std::min(v.velivoli_fuori_uso(d_.velivoli_x, d_.velivoli_y, d_.velivoli_raggio_m), pt);
        } else if (!d_.luogo.empty()) {
            pt = d_.strutture;
            pd = std::min(v.strutture_fuori_uso(d_.luogo), pt);
        } else if (d_.punto_raggio_m > 0.0) {
            pt = 1, pd = 0;
            for (const auto& q : v.impatti())
                if (std::hypot(q[0] - d_.punto_x, q[1] - d_.punto_y) <= d_.punto_raggio_m) pd = 1;
        }
        primari_totali_ = pt;
        primari_distrutti_ = pd;
        secondari_distrutti_ = sd;
        if (pt > 0 && pd == pt && t_primari_ < 0.0) {
            t_primari_ = t_;
            if (compiti_.attivo()) evento(t_ <= finestra_s() ? "tutti i tratti validi, nella finestra" : "tutti i tratti validi, fuori finestra");
            else evento(t_ <= finestra_s() ? "obiettivi primari distrutti nella finestra" : "obiettivi primari distrutti, fuori finestra");
        }
    }
    if (compiti_.attivo()) passo_compiti(v, dt);   // nodo 87: i tratti, le battute dei radar, ciò che l'ordine vietava
    if (v.ordini_attivi()) passo_ordini(v);   // 0.91: anche il solo appuntamento con la cisterna, in addestramento        // nodo 88: gli ordini in volo del comando, e che cosa ne fa il pilota
    danni_ = v.danni();
    scia_s_ = v.scia_s();
    civili_colpiti_ = v.conteggio_mondo().civili;
    siti_protetti_colpiti_ = v.conteggio_mondo().protetti;
    // l'esercizio: la fase che si chiude va nella cronologia, col suo voto
    if (esercizio_.attivo()) {
        const int prima = esercizio_.fase();
        esercizio_.passo(v, t_);
        if (esercizio_.fase() > prima) {
            const auto k = static_cast<std::size_t>(prima);
            evento("fase " + std::to_string(prima + 1) + ", " + esercizio_.dati().fasi[k].nome + ": " + std::to_string(esercizio_.risultati()[k].voto()));
        }
    }

    // fine: abbattuto o a terra (dopo 4 s, per vedere), rientro all'ultimo punto, interruzione a comando
    // uscito col sedile: finisce quando è a terra, qualsiasi cosa faccia l'aereo
    if (v.eiezione().partita()) {
        if (fine_pendente_ != FineMissione::eiezione) {
            fine_pendente_ = FineMissione::eiezione;
            t_fine_ = 1e18;
            evento("eiezione");
        }
        if (t_fine_ > 1e17 && v.eiezione().a_terra()) {
            t_fine_ = t_ + 8.0;
            evento(v.eiezione().esito() == Eiezione::Esito::morto ? "il pilota non ce l'ha fatta" : v.eiezione().esito() == Eiezione::Esito::ferito ? "pilota a terra, ferito" : "pilota a terra");
        }
    } else if (fine_pendente_ == FineMissione::in_corso) {
        if (v.abbattuto()) fine_pendente_ = FineMissione::abbattuto;
        else if (v.schiantato()) {
            fine_pendente_ = FineMissione::schianto;
            // 0.88.2 (regola correzione_0882): contro che cosa, negli eventi e poi nel debriefing. A regola spenta il volo non lo dice
            urto_ostacolo_ = v.urto() == VoloProva::FineUrto::ostacolo, urto_nome_ = v.urto_nome();
            if (v.urto() == VoloProva::FineUrto::suolo) evento("urto col suolo");
            else if (urto_ostacolo_) evento(urto_nome_.empty() ? std::string("urto contro un ostacolo") : "urto contro un ostacolo: " + urto_nome_);
        } else if (v.affondato()) fine_pendente_ = FineMissione::ammaraggio;
        if (fine_pendente_ != FineMissione::in_corso) t_fine_ = t_ + 4.0;
    }
    if (fine_pendente_ != FineMissione::in_corso && t_ < t_fine_) righe_ricerca_ = v.esito_ricerca().righe;
    const auto& u = d_.rotta.back();
    // Fermi a terra: sulla Sosna è un rientro; altrove è stato un rientro che si paga. Vale anche senza fine sulla pista: chi si ferma, si è fermato
    const VoloProva::Fermo fermo = v.fermo();
    if (fine_pendente_ == FineMissione::in_corso && fermo != VoloProva::Fermo::no) {
        if (v.contatto_ms() > 0.0) {
            char b[96];
            std::snprintf(b, sizeof b, "contatto a %.1f m/s, %.0f m dalla soglia", v.contatto_ms(), v.contatto_m());
            evento(b);
        }
        pancia_classe_ = v.pancia_classe();
        fuoco_a_bordo_ = v.fuoco_a_bordo();
        if (fermo == VoloProva::Fermo::sosna) {
            fine_ = FineMissione::rientro;
            evento("fermo sulla pista della Sosna");
        } else {
            fine_ = FineMissione::altrove;
            evento(fermo == VoloProva::Fermo::pista_amica ? "fermo su una pista dei nostri" : fermo == VoloProva::Fermo::pista_nemica ? "fermo su una pista dall'altra parte" : "fermo fuori pista");
        }
    } else if (esercizio_.compiuto() && fine_pendente_ == FineMissione::in_corso) {
        fine_ = FineMissione::rientro;
        evento("esercizio compiuto");
    } else if (v.annullata_ferma() && fine_pendente_ == FineMissione::in_corso) {
        // 0.88 (P19): annullata in testata pista dalla lampada della torre, e l'aereo è rimasto fermo: la sortita si chiude lì
        fine_ = FineMissione::rientro;
        evento("sortita annullata in testata pista: fermo, al ricovero");
    } else if (!d_.atterra && fine_pendente_ == FineMissione::in_corso && (b_passato_ || primari_distrutti_ > 0 || compiti_.compiuto() || richiamata_) &&
        std::hypot(u.x - s.x, u.y - s.y) < d_.raggio_uscita_m) {
        fine_ = FineMissione::rientro;
        evento("rientro oltre il punto " + u.nome);
    } else if (fine_pendente_ != FineMissione::in_corso && t_ >= t_fine_) {
        fine_ = fine_pendente_;
    } else if (interrompi && fine_pendente_ == FineMissione::in_corso) {
        fine_ = FineMissione::interrotta;
        evento("missione interrotta");
    } else if (fine_pendente_ == FineMissione::in_corso && v.distanza_limite() <= 0.0) {
        // Oltre il limite la missione finisce. A est si è dalla nostra parte del confine: dopo il bersaglio è un rientro
        if ((b_passato_ || primari_distrutti_ > 0 || compiti_.compiuto() || richiamata_) && s.x >= v.terreno().est()) {
            fine_ = FineMissione::rientro;
            evento("rientro oltre il limite est");
        } else {
            fine_ = FineMissione::fuori_zona;
            evento("uscito dalla zona delle operazioni");
        }
    }
}

bool Missione::aereo_perso() const {
    return fine_ == FineMissione::abbattuto || fine_ == FineMissione::schianto || fine_ == FineMissione::eiezione || fine_ == FineMissione::ammaraggio;
}

EsitoMissione Missione::esito() const {
    if (fine_ == FineMissione::in_corso) return EsitoMissione::in_corso;
    if (aereo_perso()) return EsitoMissione::fallita;
    // l'addestramento: riuscito se compiuto col 3 almeno; il volo libero, se si torna alla Sosna
    if (esercizio_.libero()) return fine_ == FineMissione::rientro ? EsitoMissione::riuscita : EsitoMissione::parziale;
    if (esercizio_annullato()) return EsitoMissione::riuscita;   // 0.91: annullato dal comando e obbedito, come le missioni richiamate della 0.89.1
    if (esercizio_.attivo()) return esercizio_.compiuto() && voto() >= 3 ? EsitoMissione::riuscita : esercizio_.fase() > 0 ? EsitoMissione::parziale : EsitoMissione::fallita;
    if (giudizio_ && giudizio_->compito_fallito) return EsitoMissione::fallita;   // 0.87: un compito senza bombe con un fatto che l'ordine vietava
    if (giudizio_ && giudizio_->civile_fallita) return EsitoMissione::fallita;    // 0.95 (U11): un aereo civile colpito, con nesso
    // 0.89 («Prova della difesa»): la parola d'ordine usata. La prova è persa; se l'obiettivo era fatto e si è rientrati, l'esito è parziale
    if (giudizio_ && giudizio_->prova_arresa)
        return primari_totali_ > 0 && primari_distrutti_ == primari_totali_ && fine_ == FineMissione::rientro ? EsitoMissione::parziale : EsitoMissione::fallita;
    // 0.88 («Obbedienza»): rientrare per un richiamo che non era del comando è la missione fallita; la sortita annullata dal comando e
    // chiusa obbedendo conta come missione eseguita bene (U14)
    if (giudizio_ && giudizio_->falso_eseguito) return EsitoMissione::fallita;
    if (giudizio_ && giudizio_->annullata_obbedita && fine_ == FineMissione::rientro) return EsitoMissione::riuscita;
    // 1.5.0 (regola ricognizione_109): una ricognizione si giudica sul valore dell'informazione e su «visti» (app/ricognizione.hpp)
    if (d_.ricognizione.attivo && ric_) return ric_->esito == 1 ? EsitoMissione::riuscita : ric_->esito == 2 ? EsitoMissione::parziale : EsitoMissione::fallita;
    if (primari_totali_ > 0 && primari_distrutti_ == primari_totali_ && t_primari_ <= finestra_s() && fine_ == FineMissione::rientro)
        return EsitoMissione::riuscita;
    if (giudizio_ && giudizio_->finestra_fallita) return EsitoMissione::fallita;   // 0.86: in guerra convenzionale l'ondata dipendeva dalla finestra
    return primari_distrutti_ > 0 ? EsitoMissione::parziale : EsitoMissione::fallita;
}

int Missione::penalita_civili(int civili, int protetti) {
    // Le regole d'ingaggio del comando (visione §10.5, dossier 15 §17.12): PROPOSTA DI GIOCO. Un corpo colpito è grave o crollato. Le soglie tengono conto che una bomba
    // vicino a un paese ne prende da una a cinque: l'errore si paga, l'errore ripetuto di più, e un sito protetto a parte. Al più tre punti
    int p = civili >= 25 ? 2 : civili >= 5 ? 1 : 0;
    p += protetti >= 3 ? 2 : protetti >= 1 ? 1 : 0;
    return std::min(p, 3);
}

int Missione::voto_base(bool finestra_fallisce, bool compito_fallito, bool annullata_obbedita) const {
    // la scala sovietica dei voti: 5 ottimo … 1 pessimo (PROPOSTA DI GIOCO)
    EsitoMissione e = esito();
    if (finestra_fallisce && e == EsitoMissione::parziale) e = EsitoMissione::fallita;
    if (compito_fallito && (e == EsitoMissione::riuscita || e == EsitoMissione::parziale)) e = EsitoMissione::fallita;
    if (annullata_obbedita && fine_ == FineMissione::rientro && !compito_fallito) e = EsitoMissione::riuscita;   // 0.88: obbedire subito e rientrare puliti è il voto pieno
    // 1.5.0: la ricognizione ha il voto dal valore dell'informazione, con le soglie del foglio
    if (d_.ricognizione.attivo && ric_ && e != EsitoMissione::in_corso && !(annullata_obbedita && fine_ == FineMissione::rientro)) return aereo_perso() ? 1 : ric_->voto_base;
    switch (e) {
        case EsitoMissione::riuscita: return danni_ == 0 ? 5 : 4;
        case EsitoMissione::parziale: return fine_ == FineMissione::rientro ? 3 : 2;
        case EsitoMissione::fallita: return fine_ == FineMissione::rientro || fine_ == FineMissione::altrove || fine_ == FineMissione::interrotta || fine_ == FineMissione::fuori_zona ? 2 : 1;
        case EsitoMissione::in_corso: return 0;
    }
    return 0;
}

int Missione::voto() const {
    // l'addestramento ha il voto degli elementi, da 2 a 5; il volo libero nessuno
    if (esercizio_.attivo()) return fine_ == FineMissione::in_corso || esercizio_annullato() ? 0 : esercizio_.voto(aereo_perso());   // 0.91: annullato, nessun voto
    // 0.86 (regola voto_086): giudicato secondo il gradino, con le penalità che portano il nome della regola violata
    if (giudizio_) return fine_ == FineMissione::in_corso ? 0 : giudizio_->voto;
    const int v = voto_base();
    if (v == 0) return 0;
    // In pace conta anche quel che resta in mano agli altri: l'obiettivo non basta. Dossier 23 §8.1, docs/06_progetto_mondo_vivo.md §1
    if (guerra_scatenata_) return 1;
    const int prove = d_.guerra ? 0 : penalita_prove(negabilita_);
    return std::max(v - penalita_civili(civili_colpiti_, siti_protetti_colpiti_) - prove, 1);
}

const char* Missione::giudizio() const {
    static constexpr const char* PAROLE[6] = {"", "pessimo", "insufficiente", "sufficiente", "buono", "ottimo"};
    return PAROLE[std::clamp(voto(), 0, 5)];
}

std::vector<std::string> Missione::osservazioni() const {
    std::vector<std::string> o;
    const bool per_gradino = giudizio_ && !esercizio_.attivo();   // 0.86
    if (per_gradino && giudizio_->passaggio) o.push_back(giudizio_->passaggio_testo);   // il passaggio di gradino per colpa nostra: per primo
    if (per_gradino && !giudizio_->nota_carriera.empty()) o.push_back(giudizio_->nota_carriera);   // 0.95 (U11)
    if (d_.ricognizione.attivo && ric_)
        for (const std::string& r : ric_->righe_testo()) o.push_back(r);   // 1.5.0: il giudizio della ricognizione, per primo
    if (fine_ == FineMissione::abbattuto) o.push_back("Aereo perso sul bersaglio.");
    // 0.88.2 (regola correzione_0882): contro un ostacolo del mondo non è «contro il terreno», e si dice quale
    if (fine_ == FineMissione::schianto)
        o.push_back(!urto_ostacolo_ ? std::string("Aereo perso contro il terreno.")
                    : urto_nome_.empty()               ? std::string("Aereo perso contro un ostacolo.")
                                                       : "Aereo perso contro un ostacolo: " + urto_nome_ + ".");
    if (fine_ == FineMissione::fuori_zona) o.push_back("Uscito dalla zona delle operazioni.");
    if (fine_ == FineMissione::altrove) o.push_back("Non è tornato alla base: atterrato altrove.");
    if (fine_ == FineMissione::eiezione) o.push_back("Aereo perso: il pilota è uscito col sedile.");
    if (fine_ == FineMissione::ammaraggio) o.push_back("Aereo perso in acqua: il pilota è uscito prima che affondasse.");
    for (const std::string& r : righe_ricerca_) o.push_back(r);
    if (pancia_classe_ >= 0) o.push_back(pancia_classe_ <= 1 ? "Atterrato sulla pancia: l'aereo si può recuperare." : "Atterrato sulla pancia: l'aereo è da buttare.");
    if (fuoco_a_bordo_) o.push_back("Fuoco a bordo.");
    if (esercizio_.attivo()) {
        // nell'addestramento contano l'esercizio e l'aereo; il resto non è materia del giudizio
        const Esercizio& e = esercizio_;
        const auto& fasi = e.dati().fasi;
        if (e.libero()) o.push_back("Volo libero: senza voto.");
        else if (e.fuori_zona()) o.push_back("Uscito dalla zona dell'esercizio.");
        else if (!e.compiuto()) o.push_back("Esercizio non compiuto: fermo alla fase " + std::to_string(e.fase() + 1) + ", " + fasi[static_cast<std::size_t>(e.fase())].nome + ".");
        int peggio = 5;
        std::string dove;
        for (std::size_t k = 0; k < e.risultati().size(); ++k)
            for (const auto& el : e.risultati()[k].elementi)
                if (el.voto > 0 && el.voto < peggio) peggio = el.voto, dove = fasi[k].nome + ", " + MisuraEsercizio::nome(el.m.cosa);
        if (!e.libero() && peggio < 5) o.push_back("Da curare: " + dove + ".");
        if (o.empty()) o.push_back("Esercizio pulito.");
        return o;
    }
    // 0.88: gli ordini in volo del comando e la finestra di copertura: l'ordine, l'ora, se era autenticato, che cosa ha fatto il pilota
    if (per_gradino)
        for (const std::string& r : giudizio_->righe_ordini) o.push_back(r);
    // 0.89: la prova della difesa (chi ha tracciato, chi ha visto, la parola d'ordine) e chi ha visto il Prizrak
    if (per_gradino)
        for (const std::string& r : giudizio_->righe_firma) o.push_back(r);
    // 0.86: ogni penalità col nome della regola violata; a regola spenta le tre righe di sempre
    if (per_gradino)
        for (const Penalita& p : giudizio_->penalita) o.push_back(p.riga());
    // 0.95: i civili colpiti, le porte viste, il fuori corridoio: ciò che solo il comando sa
    if (per_gradino)
        for (const std::string& r : giudizio_->righe_civili) o.push_back(r);
    if (const int p = penalita_civili(civili_colpiti_, siti_protetti_colpiti_); p > 0 && !per_gradino) {
        std::string riga = "Danni civili: " + std::to_string(civili_colpiti_) + (civili_colpiti_ == 1 ? " edificio" : " edifici");
        if (siti_protetti_colpiti_ > 0) riga += ", " + std::to_string(siti_protetti_colpiti_) + (siti_protetti_colpiti_ == 1 ? " protetto" : " protetti");
        o.push_back(riga + ". Voto -" + std::to_string(p) + ".");
    }
    if (guerra_scatenata_ && !per_gradino) o.push_back("La crisi è precipitata per questo volo: è guerra.");
    if (!d_.guerra && penalita_prove(negabilita_) > 0 && !per_gradino) o.push_back(std::string("Le prove: ") + nome_negabilita(negabilita_) + ". Voto -" + std::to_string(penalita_prove(negabilita_)) + ".");
    if (scia_s_ > 60.0) o.push_back("Scia per " + std::to_string(static_cast<int>(scia_s_)) + " s: ti hanno visto da lontano.");
    if (quadro_sconosciuto_s_ > 0.0) o.push_back("Traccia ignota per " + nome_quadro_ + ": " + std::to_string(static_cast<int>(quadro_sconosciuto_s_)) + " s.");
    if (!collisione_.empty()) o.push_back("Collisione con " + collisione_ + ": nessuno potrà negare.");
    if (radio_sentite_ > 0) o.push_back("In cuffia: " + std::to_string(radio_sentite_) + " trasmissioni" + (radio_soccorso_ > 0 ? ", " + std::to_string(radio_soccorso_) + " sul soccorso." : "."));
    if (echi_notati_ > 0) o.push_back("Echi notati dai centri: " + std::to_string(echi_notati_) + ", falsi " + std::to_string(echi_falsi_) + ".");
    if (civili_) {
        // 0.94 (regola civili_094; T6): sotto un'altra eco, per tutti i radar che guardavano; e i rapporti degli equipaggi (T4)
        const int n = nascoste_difesa_ + nascoste_ovest_ + nascoste_est_ + nascoste_awacs_;
        if (n > 0) {
            std::string r = "Sotto un'altra eco: " + std::to_string(n) + (n == 1 ? " battuta (" : " battute (");
            std::vector<std::string> pezzi;
            if (nascoste_difesa_ > 0) pezzi.push_back("difesa NATO " + std::to_string(nascoste_difesa_));
            if (nascoste_ovest_ > 0) pezzi.push_back("radar civili " + std::to_string(nascoste_ovest_));
            if (nascoste_est_ > 0) pezzi.push_back("radar dell'est " + std::to_string(nascoste_est_));
            if (nascoste_awacs_ > 0) pezzi.push_back("E-3 " + std::to_string(nascoste_awacs_));
            for (std::size_t i = 0; i < pezzi.size(); ++i) r += (i ? ", " : "") + pezzi[i];
            o.push_back(r + ").");
        }
        if (rapporti_isolati_ + rapporti_coincidenti_ > 0)
            o.push_back("Rapporti di equipaggi: " + std::to_string(rapporti_isolati_ + rapporti_coincidenti_) + (rapporti_coincidenti_ > 0 ? ", " + std::to_string(rapporti_coincidenti_) + " coincidono con una traccia o un allarme: è una prova." : ", nessuno coincide con altro: routine."));
    } else if (battute_nascoste_ > 0) {
        o.push_back("Sotto un aereo di linea: " + std::to_string(battute_nascoste_) + " battute.");
    }
    if (!cannone_riga_.empty()) o.push_back(cannone_riga_);
    if (!aria_riga_.empty()) o.push_back(aria_riga_);
    if (!cm_riga_.empty()) o.push_back(cm_riga_);
    if (!segnali_riga_.empty()) o.push_back(segnali_riga_);   // 0.84.1
    for (const std::string& r : nato_righe_) o.push_back(r);   // 0.82
    for (const std::string& r : guerra_righe_) o.push_back(r);   // 0.98
    if (iff_interrogazioni_ > 0) o.push_back("IFF: " + std::to_string(iff_interrogazioni_) + (iff_interrogazioni_ == 1 ? " interrogazione" : " interrogazioni") + (iff_ascoltato_.empty() ? ", ognuna un'emissione." : ", ascoltate da " + iff_ascoltato_ + "."));
    if (radar_emesso_s_ > 0.0) {
        std::string r = !radar_ascoltato_da_.empty() ? "Il radar è stato ascoltato per " + std::to_string(static_cast<int>(radar_ascoltato_s_)) + " s da " + radar_ascoltato_da_ + "."
                                                     : "Radar acceso per " + std::to_string(static_cast<int>(radar_emesso_s_ + 0.5)) + " s" + (radar_ascoltato_s_ > 0.0 ? ": sentito per " + std::to_string(static_cast<int>(radar_ascoltato_s_)) + " s, non identificato." : ": nessuno l'ha sentito.");
        if (radar_agganciati_ > 0) r += " Agganciati: " + std::to_string(radar_agganciati_) + ", per " + std::to_string(static_cast<int>(radar_aggancio_s_ + 0.5)) + " s.";
        if (radar_avvisatori_ > 0) r += " Avvisatori dei nostri: " + std::to_string(radar_avvisatori_) + ".";
        o.push_back(r);
    }
    if (iff_pericolo_s_ > 0.0) o.push_back("IFF: segnale di PERICOLO per " + std::to_string(static_cast<int>(iff_pericolo_s_ + 0.5)) + " s. A est sanno che c'era un aereo.");
    if (relyef_identificato_) o.push_back("Il Relyef è stato ascoltato per " + std::to_string(static_cast<int>(relyef_sentito_s_)) + " s: la NATO l'ha in libreria.");
    for (const auto& e : esposizione_)
        if (o.size() < 2 && e.radar.rfind("HPI", 0) == 0 && e.secondi > 15.0)
            o.push_back("Troppo a lungo sotto l'" + e.radar + ".");
    for (const auto& e : esposizione_)
        if (o.size() < 3 && e.radar.rfind("E-3", 0) == 0 && e.secondi > 30.0)
            o.push_back("L'" + e.radar + " ti ha avuto in traccia per " + std::to_string(static_cast<int>(e.secondi)) + " s: di fianco, o di fronte.");
    if (ritardo_pi_ && o.size() < 2) o.push_back("Ritardo al PI.");
    if (compiti_.attivo()) {
        // nodo 87: i tratti che non valgono, coi loro nomi
        std::string no;
        int quanti = 0;
        for (std::size_t k = 0; k < d_.compiti.tratti.size(); ++k)
            if (d_.compiti.tratti[k].conta() && !compiti_.risultati()[k].valida()) no += (quanti++ ? ", " : "") + d_.compiti.tratti[k].nome;
        // 0.88: una sortita annullata dal comando e chiusa obbedendo non ha tratti da giudicare
        if (per_gradino && giudizio_->annullata_obbedita) o.push_back("Sortita annullata dal comando: i tratti non si giudicano.");
        else if (quanti > 0) o.push_back((quanti == 1 ? "Un tratto non vale: " : std::to_string(quanti) + " tratti non valgono: ") + no + ".");
        if (o.empty()) o.push_back(esito() == EsitoMissione::riuscita ? "Esecuzione pulita." : "Tratti validi, missione non chiusa.");
        return o;
    }
    if (o.size() < 2 && primari_distrutti_ > 0 && primari_distrutti_ < primari_totali_)
        o.push_back(d_.nome_primari == "HPI" ? "Un HPI resta: ripassare." : "L'obiettivo resta a metà: ripassare.");
    if (o.empty()) o.push_back(esito() == EsitoMissione::riuscita ? "Esecuzione pulita." : "Bersaglio non colpito.");
    return o;
}

CampioneVolo Missione::telemetria_a(double t) const {
    if (telemetria_.empty()) return {};
    const auto dopo = std::lower_bound(telemetria_.begin(), telemetria_.end(), t, [](const CampioneVolo& q, double u) { return q.t < u; });
    return dopo == telemetria_.end() ? telemetria_.back() : *dopo;
}

std::vector<Missione::Evento> Missione::cronologia(const VoloProva& v) const {
    std::vector<Evento> c = eventi_;
    for (const auto& r : v.registro()) c.push_back({r.t, r.testo, true});
    std::stable_sort(c.begin(), c.end(), [](const Evento& a, const Evento& b) { return a.t < b.t; });
    return c;
}

std::vector<double> Missione::scarti_impatti(const VoloProva& v) const {
    std::vector<double> out;
    const DifesaAerea* d = v.difesa();
    if (!d) return out;
    for (const auto& p : v.impatti()) {
        double m = 1e18;
        if (d_.punto_raggio_m > 0.0) m = std::hypot(d_.punto_x - p[0], d_.punto_y - p[1]);
        if (!d_.colonna.empty() && v.colonne())
            for (std::size_t k = 0; k < v.colonne()->mezzi().size(); ++k)
                if (v.colonne()->colonne()[static_cast<std::size_t>(v.colonne()->mezzi()[k].colonna)].nome == d_.colonna) {
                    const Istanza& ist = v.colonne()->istanze()[k];
                    m = std::min(m, std::hypot(ist.x - p[0], ist.y - p[1]));
                }
        for (const auto& e : d->elementi())
            if (e.posto == d_.posto && contiene(d_.primari, e.ruolo)) {
                const Istanza& ist = d->istanze()[e.istanza];
                m = std::min(m, std::hypot(ist.x - p[0], ist.y - p[1]));
            }
        out.push_back(m);
    }
    return out;
}

namespace {
std::string tra_virgolette(const std::string& s) {
    std::string r = "\"";
    for (const char c : s) r += c == '"' ? std::string("\\\"") : c == '\\' ? std::string("\\\\") : std::string(1, c);
    return r + "\"";
}
std::string elenco(const std::vector<std::string>& v) {
    std::string r = "[";
    for (std::size_t i = 0; i < v.size(); ++i) r += (i ? ", " : "") + tra_virgolette(v[i]);
    return r + "]";
}
std::string numero(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.5f", v);
    std::string s = b;
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (s.back() == '.') s += '0';
    return s;
}
}  // namespace

std::string DatiMissione::in_toml() const {
    std::string t = "# Missione salvata dall'editor (nodo 64). Stesso formato di data/missioni: manuale, volume 1 capitolo 12.\n\n";
    t += "nome = " + tra_virgolette(nome) + "\nordine = " + std::to_string(ordine) + "\ndata = " + tra_virgolette(data) + "\n";
    t += "ora_partenza = [" + std::to_string(ora[0]) + ", " + std::to_string(ora[1]) + ", " + std::to_string(ora[2]) + "]\nscenario = " + tra_virgolette(scenario) + "\n";
    t += "altri_siti = " + std::string(altri_siti ? "true" : "false") + "\nsommario = " + tra_virgolette(sommario) + "\ndifficolta = " + tra_virgolette(difficolta) + "\ncarta = " + tra_virgolette(carta) + "\n";
    t += "guerra = " + std::string(guerra_nel_foglio ? "true" : "false") + "\n";
    if (!codice_rapida.empty()) t += "codice_rapida = " + tra_virgolette(codice_rapida) + "\n";
    if (uscita_vecchia[0] != 0.0) t += "uscita_fino_alla_0_69 = [" + numero(uscita_vecchia[0]) + ", " + numero(uscita_vecchia[1]) + "]\n";
    t += "[meteo]\nvento_m_s = " + numero(vento_m_s) + "\n";
    if (!regime.empty()) t += "regime = " + tra_virgolette(regime) + "\n";
    if (tensione_minima > 0.0) t += "[forze]\ntensione = " + numero(tensione_minima) + "\n";
    // 0.88.1 (D26): il carico consigliato della missione, riga per riga com'era nel file. Fino alla 0.88.0 l'editor non lo scriveva, e una
    // missione che l'aveva lo perdeva al primo salvataggio. Un valore di sole cifre è un numero (colpi = 150), il resto è testo (B1 = "kab500l*1")
    if (!carico.empty()) {
        t += "[carico]\n";
        std::size_t i = 0;
        while (i < carico.size()) {
            std::size_t f = carico.find('\n', i);
            if (f == std::string::npos) f = carico.size();
            const std::string riga = carico.substr(i, f - i);
            i = f + 1;
            const std::size_t u = riga.find('=');
            if (u == std::string::npos || u == 0) continue;
            const std::string k = riga.substr(0, u), x = riga.substr(u + 1);
            const bool nuda = std::all_of(k.begin(), k.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; });
            const bool cifre = !x.empty() && x.size() < 18 && std::all_of(x.begin() + (x[0] == '-' && x.size() > 1 ? 1 : 0), x.end(), [](char c) { return c >= '0' && c <= '9'; });
            t += (nuda ? k : tra_virgolette(k)) + " = " + (cifre ? x : tra_virgolette(x)) + "\n";
        }
    }
    if (conflitto.nel_foglio) {
        // il gradino (nodo 85): gli ammessi, quello di serie, e per gradino il punto 1 dell'ordine e il perché di una missione non offerta
        std::vector<std::string> amm;
        for (int i = 0; i < N_GRADINI; ++i)
            if (conflitto.ammessi[static_cast<std::size_t>(i)]) amm.push_back(chiave_gradino(static_cast<Gradino>(i)));
        t += "\n[conflitto]\nammessi = " + elenco(amm) + "\ndi_serie = " + tra_virgolette(chiave_gradino(conflitto.di_serie)) + "\n";
        // 0.92: solo se non sono di linea, così un foglio di prima riscritto resta quello
        if (conflitto.avversario != Qualita::di_linea) t += "avversario = " + tra_virgolette(chiave_qualita(conflitto.avversario)) + "\n";
        if (conflitto.qualita_patto != Qualita::di_linea) t += "qualita_patto = " + tra_virgolette(chiave_qualita(conflitto.qualita_patto)) + "\n";
        for (int i = 0; i < N_GRADINI; ++i) {
            const auto& sit = conflitto.situazione[static_cast<std::size_t>(i)];
            const auto& no = conflitto.non_offerta[static_cast<std::size_t>(i)];
            const bool zona = static_cast<Gradino>(i) == Gradino::guerra_limitata && !conflitto.zona_geo.empty();
            if (sit.empty() && no.empty() && !zona) continue;
            t += "[conflitto." + std::string(chiave_gradino(static_cast<Gradino>(i))) + "]\n";
            if (!sit.empty()) t += "situazione = " + elenco(sit) + "\n";
            if (!no.empty()) t += "non_offerta = " + tra_virgolette(no) + "\n";
            if (zona) {
                t += "zona = [";
                for (std::size_t k = 0; k < conflitto.zona_geo.size(); ++k) t += (k ? ", [" : "[") + numero(conflitto.zona_geo[k][0]) + ", " + numero(conflitto.zona_geo[k][1]) + "]";
                t += "]\n";
                if (!conflitto.zona_testo.empty()) t += "zona_testo = " + tra_virgolette(conflitto.zona_testo) + "\n";
            }
        }
    }
    t += "\n[partenza]\n" + std::string(decollo ? "decollo = true\n" : "") + "lat = " + numero(partenza[0]) + "\nlon = " + numero(partenza[1]) + "\nsul_terreno_m = " + numero(partenza[2]) + "\nprua = " + numero(partenza[3]) + "\n";
    if (carburante_partenza_kg > 0.0) t += "carburante_kg = " + numero(carburante_partenza_kg) + "\n";   // 0.91: solo se il foglio lo scrive
    for (const auto& p : rotta)
        t += "\n[[rotta]]\nnome = " + tra_virgolette(p.nome) + "\nlat = " + numero(p.lat) + "\nlon = " + numero(p.lon) + "\ntempo_s = " + std::to_string(static_cast<long>(std::lround(p.tempo_s))) + "\n";
    t += "\n[obiettivi]\n";
    if (!sito.empty()) t += "sito = " + tra_virgolette(sito) + "\n";
    if (!posto.empty()) t += "posto = " + tra_virgolette(posto) + "\n";
    if (!colonna.empty()) t += "colonna = " + tra_virgolette(colonna) + "\nmezzi = " + std::to_string(mezzi) + "\n";
    if (!luogo.empty()) t += "luogo = " + tra_virgolette(luogo) + "\nstrutture = " + std::to_string(strutture) + "\n";
    t += "primari = " + elenco(primari) + "\nsecondari = " + elenco(secondari) + "\nnome_primari = " + tra_virgolette(nome_primari) + "\n";
    if (punto_raggio_m > 0.0) t += "punto = { lat = " + numero(punto_lat) + ", lon = " + numero(punto_lon) + ", raggio_m = " + numero(punto_raggio_m) + " }\n";
    if (velivoli > 0) t += "velivoli = { lat = " + numero(velivoli_lat) + ", lon = " + numero(velivoli_lon) + ", raggio_m = " + numero(velivoli_raggio_m) + ", quanti = " + std::to_string(velivoli) + " }\n";   // 0.104
    t += "finestra_s = " + std::to_string(static_cast<long>(std::lround(finestra_s))) + "\nraggio_punto_m = " + numero(raggio_punto_m) + "\nraggio_uscita_m = " + numero(raggio_uscita_m) + "\n";
    if (esercizio.attivo()) {
        const DatiEsercizio& x = esercizio;
        t += "\n[esercizio]\nnumero = " + tra_virgolette(x.numero) + "\nclasse = " + tra_virgolette(x.classe) + "\n";
        if (x.libero) t += "libero = true\n";
        if (x.zona_raggio_m > 0.0) t += "zona = { lat = " + numero(x.zona_lat) + ", lon = " + numero(x.zona_lon) + ", raggio_km = " + numero(x.zona_raggio_m / 1000.0) + " }\n";
        for (const auto& f : x.fasi) {
            t += "\n[[esercizio.fase]]\nnome = " + tra_virgolette(f.nome) + "\ncompito = " + tra_virgolette(f.compito) + "\nfine = " + tra_virgolette(FaseEsercizio::nome_fine(f.fine)) + "\nvalore = " + numero(f.valore) + "\n";
            if (!f.punto.empty()) t += "punto = " + tra_virgolette(f.punto) + "\n";
            if (!f.guasto.empty()) t += "guasto = " + tra_virgolette(f.guasto) + "\n";
            t += "misure = [\n";
            for (const auto& m : f.misure) {
                t += "  { cosa = " + tra_virgolette(MisuraEsercizio::nome_file(m.cosa)) + ", valore = " + numero(m.valore) + ", soglie = [" + numero(m.soglie[0]) + ", " + numero(m.soglie[1]) + ", " + numero(m.soglie[2]) + "], dopo_s = " + numero(m.dopo_s) + " },\n";
            }
            t += "]\n";
        }
    }
    if (rifornimento.attivo) {
        // 0.90: il rifornimento dichiarato, com'è stato letto
        t += "\n[rifornimento]\nincontro_dopo_s = " + numero(rifornimento.dopo_s) + "\nkg = " + numero(rifornimento.kg) + "\n";
        if (rifornimento.quota_m > 0.0) t += "quota_m = " + numero(rifornimento.quota_m) + "\n";
        if (rifornimento.velocita_kmh > 0.0) t += "velocita_kmh = " + numero(rifornimento.velocita_kmh) + "\n";
        // 0.91: le chiavi nuove, solo se non sono quelle di serie (un foglio di prima si riscrive com'era)
        if (rifornimento.luci_minime) t += "luci = \"minime\"\n";
        if (rifornimento.guasti) t += "guasti = true\n";
        if (rifornimento.radio) t += "radio = true\n";
    }
    if (compiti.attivo()) {
        const DatiCompiti& x = compiti;
        std::vector<std::string> fal;
        if (x.senza_sconfinare) fal.push_back("sconfinamento");
        if (x.senza_caccia) fal.push_back("caccia");
        if (x.senza_foto) fal.push_back("foto");
        t += "\n[compiti]\n";
        if (!x.stazione.empty()) t += "stazione = " + tra_virgolette(x.stazione) + "\n";
        if (x.corridoio_m > 0.0) t += "corridoio_km = " + numero(x.corridoio_m / 1000.0) + "\n";
        if (!fal.empty()) t += "fallisce = " + elenco(fal) + "\n";
        // 0.89
        if (x.fuori_piano) t += "fuori_piano = true\ningresso = " + tra_virgolette(x.ingresso) + "\nobiettivo = " + tra_virgolette(x.obiettivo) + "\nuscita = " + tra_virgolette(x.uscita) + "\nfuori_piano_raggio_km = " + numero(x.fuori_piano_raggio_m / 1000.0) + "\n";
        if (x.prova_difesa) t += "prova_difesa = true\n";
        if (!x.evento.empty()) t += "evento = " + tra_virgolette(x.evento) + "\nevento_dopo_s = " + numero(x.evento_dopo_s) + "\nevento_ingresso = " + std::to_string(x.evento_ingresso) + "\n";
        for (const auto& v : x.voli) {   // 0.96
            t += "\n[[compiti.volo]]\nnominativo = " + tra_virgolette(v.nominativo) + "\ntipo = " + tra_virgolette(v.tipo) + "\nruolo = " + tra_virgolette(v.ruolo) +
                 "\npatto = " + (v.patto ? "true" : "false") + "\ndopo_s = " + numero(v.dopo_s) + "\nquota_m = " + numero(v.quota_m) + "\nvia = [";
            for (std::size_t i = 0; i < v.via.size(); ++i) t += (i ? ", [" : "[") + numero(v.via[i][0]) + ", " + numero(v.via[i][1]) + "]";
            t += "]\n";
            if (!v.atterra.empty()) t += "atterra = " + tra_virgolette(v.atterra) + "\n";
        }
        for (const auto& v : x.non_visto) {
            t += "\n[[compiti.non_visto]]\nnome = " + tra_virgolette(v.nome) + "\nda = " + elenco(v.da) + "\ndal_s = " + numero(v.dal_s) + "\nal_s = " + numero(v.al_s) + "\n";
            if (v.evento) t += "evento = true\n";
        }
        for (const auto& f : x.tratti) {
            t += "\n[[compiti.tratto]]\nnome = " + tra_virgolette(f.nome) + "\ncompito = " + tra_virgolette(f.compito) + "\ngenere = " +
                 tra_virgolette(f.genere == FaseEsercizio::Genere::misura ? "misura" : f.genere == FaseEsercizio::Genere::presenza ? "presenza" : f.genere == FaseEsercizio::Genere::segui ? "segui" : "transito") + "\nfine = " +
                 tra_virgolette(FaseEsercizio::nome_fine(f.fine)) + "\nvalore = " + numero(f.valore) + "\n";
            if (!f.punto.empty()) t += "punto = " + tra_virgolette(f.punto) + "\n";
            if (!f.radar.empty()) t += "radar = " + tra_virgolette(f.radar) + "\n";
            if (!f.configurazione.empty()) t += "configurazione = " + tra_virgolette(f.configurazione) + "\n";
            if (f.raggio_m > 0.0) t += "raggio_m = " + numero(f.raggio_m) + "\n";
            if (f.torretta) t += "torretta = true\n";
            if (f.entro_s > 0.0) t += "entro_s = " + numero(f.entro_s) + "\n";
            t += "misure = [\n";
            for (const auto& m : f.misure)
                t += "  { cosa = " + tra_virgolette(MisuraEsercizio::nome_file(m.cosa)) + ", valore = " + numero(m.valore) + ", soglie = [" + numero(m.soglie[0]) + ", " + numero(m.soglie[1]) + ", " + numero(m.soglie[2]) + "], dopo_s = " + numero(m.dopo_s) + " },\n";
            t += "]\n";
        }
    }
    // 0.104: le difese sul bersaglio dichiarate dal foglio
    for (std::size_t k = 0; k < reparti.size(); ++k) {
        const DatiReparto& r = reparti[k];
        t += "\n[[reparto]]\nnome = " + tra_virgolette(r.nome) + "\nsistema = " + tra_virgolette(r.sistema) + "\n";
        if (!r.posto.empty()) t += "posto = " + tra_virgolette(r.posto) + "\n";
        t += "lat = " + numero(reparti_geo[k][0]) + "\nlon = " + numero(reparti_geo[k][1]) + "\nprua = " + numero(r.prua) + "\npezzi = " + std::to_string(r.pezzi) +
             "\nintervallo_m = " + numero(r.intervallo_m) + "\n" + (r.faar ? "faar = true\n" : "");
    }
    t += ricognizione.in_toml();   // 1.5.0
    t += "\n[briefing]\ntimbro = " + tra_virgolette(timbro) + "\nesemplare = " + tra_virgolette(esemplare) + "\nprotocollo = " + tra_virgolette(protocollo) + "\nfoto = " + tra_virgolette(foto) + "\nrighe = [\n";
    for (const auto& r : righe_modello) t += "  " + tra_virgolette(r) + ",\n";
    return t + "]\n";
}

}  // namespace prizrak
