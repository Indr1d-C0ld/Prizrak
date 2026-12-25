// L'addestramento (nodo 71; visione §10.6, dossier 05 §3.2 e §4, dossier 25 §E). Un foglio in più sul tavolo degli ordini: gli esercizi numerati di
// data/addestramento e il volo libero. Un esercizio si vola come una missione: briefing, volo con la striscia del compito in alto, debriefing con la scheda
// delle fasi e il voto da 2 a 5. Non è una sortita: il teatro della guerra non lo vede, e la macchina che si rompe in addestramento non manca alla flotta.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "grafica/palette.hpp"
#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"

namespace prizrak {

namespace {

bool dentro(const ClicSchermo& c, const Rettangolo& r) { return c.x >= r.x && c.y >= r.y && c.x < r.x + r.w && c.y < r.y + r.h; }

constexpr const char* NOMI_ORA[4] = {"ALBA", "GIORNO", "TRAMONTO", "NOTTE"};
constexpr int ORE_LIBERO[4] = {7, 11, 17, 22};   // il 17 ottobre il Sole sorge alle 6:50 e tramonta alle 17:15 (ora dell'Europa centrale)

// Dove può stare la striscia del compito: la riga in fondo e quanto può essere larga. Con un MFD a pieno schermo o in una vista senza fuori, in fondo alla pagina, alla carta o
// all'immagine; nelle viste di cabina sopra il bordo di sotto del mondo. In F7 il mondo è una striscia sola: sta in fondo al pozzetto
Rettangolo posto_compito(const Cockpit& c, const std::string& vista) {
    const auto sopra = [](const Rettangolo& r) { return Rettangolo{r.x + 2, r.y, r.w - 4, r.h - STRISCIA_COMPITO_SOPRA}; };
    if (vista == "carta") return sopra(c.zona(vista, "carta"));
    if (vista == "sensore") return sopra(c.zona(vista, "immagine"));
    if (vista == "basso") return sopra(TELA);
    if (const Rettangolo m = c.zona(vista, "mondo"); vista.starts_with("console") && m.w > 0) return sopra({m.x, m.y, m.w, m.h - 16});   // il davanzale resta libero
    return {TELA.x + 2, TELA.y, TELA.w - 4, c.zona("frontale", "palpebra").y - STRISCIA_COMPITO_SOPRA};
}

// una soglia come sta nella tabella: col decimale solo sotto il 10
std::string soglia(double x) {
    char b[16];
    std::snprintf(b, sizeof b, x < 10.0 && x != std::floor(x) ? "%.1f" : "%.0f", x);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

// il nome della misura con la sua unità, senza numeri: «VELOCITÀ, KM/H»
std::string nome_misura(const MisuraEsercizio& m) {
    std::string u = MisuraEsercizio::con_unita(m.cosa, "");
    while (!u.empty() && u.front() == ' ') u.erase(0, 1);
    return std::string(MisuraEsercizio::nome(m.cosa)) + (u.empty() ? "" : ", " + u);
}

}  // namespace

void ScenaMissione::apri_addestramento() {
    esercizi_.clear();
    fasi_esercizi_.clear();
    const std::string cartella = dati_ + "/addestramento";
    std::vector<std::pair<VoceOrdine, DatiEsercizio>> letti;
    if (std::filesystem::exists(cartella))
        for (const auto& e : std::filesystem::directory_iterator(cartella)) {
            if (e.path().extension() != ".toml") continue;
            DatiMissione q = DatiMissione::carica(e.path().string(), volo_->terreno());   // sono dati del gioco: un errore si vede subito
            VoceOrdine o;
            o.file = e.path().string(), o.nome = q.nome, o.sommario = q.sommario, o.difficolta = q.difficolta, o.ordine = q.ordine;
            DatiEsercizio fasi = q.esercizio;
            o.foglio = std::make_shared<const DatiMissione>(std::move(q));   // 1.12.0: la cartina della scheda
            letti.emplace_back(std::move(o), std::move(fasi));
        }
    std::sort(letti.begin(), letti.end(), [](const auto& a, const auto& b) { return a.first.ordine < b.first.ordine; });
    for (auto& [o, d] : letti) esercizi_.push_back(std::move(o)), fasi_esercizi_.push_back(std::move(d));
    VoceOrdine libero;
    libero.nome = "Volo libero", libero.sommario = "Dove si vuole e quanto si vuole, dalla Sosna.", libero.difficolta = "SENZA VOTO";
    DatiEsercizio dl;
    dl.libero = true;
    esercizi_.push_back(std::move(libero));
    fasi_esercizi_.push_back(std::move(dl));
    esercizio_scelto_ = std::clamp(esercizio_scelto_, 0, static_cast<int>(esercizi_.size()) - 1);
    fase_ = Fase::addestramento;
}

std::string ScenaMissione::scrivi_volo_libero() {
    // un file come gli altri: si vola, si rivede, e il nastro lo porta con sé
    const std::string cartella = (cartella_replay_.empty() ? std::string("replay") : cartella_replay_) + "/addestramento";
    std::filesystem::create_directories(cartella);
    const std::string f = cartella + "/volo_libero.toml";
    std::vector<std::string> regimi{""};
    for (const auto& r : volo_->meteo_dati().nomi_regimi()) regimi.push_back(r);
    const std::string regime = regimi[static_cast<std::size_t>(std::clamp(libero_.meteo, 0, static_cast<int>(regimi.size()) - 1))];
    const int ora = ORE_LIBERO[std::clamp(libero_.ora, 0, 3)];
    std::ofstream o(f);
    o << "# Il volo libero (nodo 71): scritto dalla pagina dell'addestramento coi parametri scelti. Si rifà a ogni decollo.\n\n"
      << "nome = \"Volo libero\"\nordine = 0\ndata = \"17 ottobre 1986\"\nora_partenza = [" << ora << ", 0, 0]\nscenario = \"slice_fulda\"\naltri_siti = true\n"
      << "sommario = \"Dove si vuole e quanto si vuole, dalla Sosna.\"\ndifficolta = \"SENZA VOTO\"\n\n[meteo]\nvento_m_s = 3.0\n";
    if (!regime.empty()) o << "regime = \"" << regime << "\"\n";
    o << "\n[partenza]\ndecollo = " << (libero_.in_volo ? "false" : "true") << "\nlat = 50.810\nlon = 10.840\nsul_terreno_m = 1000.0\nprua = 60.0\n\n"
      << "[[rotta]]\nnome = \"SOSNA\"\nlat = 50.810\nlon = 10.840\ntempo_s = 0\n\n[obiettivi]\nraggio_punto_m = 2000.0\n\n[esercizio]\nlibero = true\n\n"
      << "[briefing]\ntimbro = \"PER SERVIZIO\"\nesemplare = \"Esemplare № 1\"\nprotocollo = \"Tabella dei voli   17.10.86\"\nfoto = \"La pista\"\nrighe = [\n"
      << "  \"VOLO LIBERO\",\n  \"al pilota del T-6S\",\n  \"{data}, ore {ora}\",\n  \"\",\n"
      << "  \"1. Zona: il cielo della RDT.\",\n  \"   Il confine non si passa: di là\",\n  \"   c'è la NATO, e ti guarda.\",\n  \"\",\n"
      << "  \"2. Partenza: " << (libero_.in_volo ? "in volo sopra" : "dalla pista della") << "\",\n  \"   Sosna, rotta 60°.\",\n  \"\",\n"
      << "  \"3. Rientro: pista della Sosna.\",\n  \"   La guida (tasto ;) disegna la\",\n  \"   korobochka.\",\n  \"\",\n"
      << "  \"4. Nessun voto: E chiude il volo.\",\n]\n";
    if (!o) throw std::runtime_error("non riesco a scrivere " + f);
    return f;
}

void ScenaMissione::scegli_esercizio(int i) {
    if (i < 0 || i >= static_cast<int>(esercizi_.size())) return;
    esercizio_scelto_ = i;
    const VoceOrdine& o = esercizi_[static_cast<std::size_t>(i)];
    const std::string file = o.file.empty() ? scrivi_volo_libero() : o.file;
    nome_missione_ = std::filesystem::path(file).stem().string();
    dm_ = DatiMissione::carica(file, volo_->terreno());
    file_missione_ = file;
    volo_->imposta_altri_siti(dm_.altri_siti);
    foto_.clear();
    prepara_missione();
    da_addestramento_ = true;
    fase_ = Fase::briefing;
}

void ScenaMissione::passo_addestramento(const ComandiBanco& c) {
    if (c.indietro) {
        fase_ = ordini_.empty() ? Fase::debriefing : Fase::scelta;
        return;
    }
    const int n = static_cast<int>(esercizi_.size());
    if (c.mfd_tasto >= 0 && c.mfd_tasto < n) esercizio_scelto_ = c.mfd_tasto;
    // le frecce su e giù, una riga a pressione: oltre il 10 i tasti dei numeri non arrivano
    if (c.volo.dir_y != 0 && dir_esercizi_ == 0 && n > 0) esercizio_scelto_ = std::clamp(esercizio_scelto_ + (c.volo.dir_y > 0 ? 1 : -1), 0, n - 1);
    dir_esercizi_ = c.volo.dir_y;
    const bool libero = esercizio_scelto_ == n - 1;
    bool vai = c.conferma;
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        for (int i = 0; i < n; ++i)
            if (dentro(c.clic, riga_esercizio(i))) esercizio_scelto_ = i;
        if (libero)
            for (int i = 0; i < 3; ++i) {
                const Rettangolo r = riga_libero(i);
                if (!dentro(c.clic, r)) continue;
                const int verso = c.clic.x < r.x + r.w / 2 ? -1 : 1;
                const int regimi = 1 + static_cast<int>(volo_->meteo_dati().nomi_regimi().size());
                if (i == 0) libero_.in_volo = !libero_.in_volo;
                else if (i == 1) libero_.ora = (libero_.ora + verso + 4) % 4;
                else libero_.meteo = (libero_.meteo + verso + regimi) % regimi;
            }
        if (dentro(c.clic, VAI_ESERCIZIO)) vai = true;
        if (dentro(c.clic, TORNA_ESERCIZI)) {
            fase_ = ordini_.empty() ? Fase::debriefing : Fase::scelta;
            return;
        }
    }
    if (!vai) return;
    try {
        ed_messaggio_.clear();
        scegli_esercizio(esercizio_scelto_);
    } catch (const std::exception& e) {
        ed_messaggio_ = e.what();
        fase_ = Fase::addestramento;
    }
}

void ScenaMissione::disegna_addestramento(Tela& t) {
    namespace ad = addestramento;
    const Rettangolo &fo = ad::ELENCO, &sc = ad::SCHEDA;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    // il quaderno a quadretti dell'istruttore: a sinistra l'indice, a destra la scheda; in mezzo la spirale
    fogli::foglio(t, fo, 13.6, fogli::Carta::quadretti, 71);
    fogli::foglio(t, sc, 13.9, fogli::Carta::quadretti, 72);
    for (int y = fo.y + 14; y < fondo(fo) - 8; y += 16) {
        for (const int x : {destra(fo) - 8, sc.x + 6}) t.rettangolo_pieno(x - 1, y - 1, 4, 4, fogli::tinta8(tinta::LEGNO + 2));
        for (int x = destra(fo) - 7; x < sc.x + 8; ++x) {
            const double u = static_cast<double>(x - destra(fo) + 7) / (sc.x + 15 - destra(fo));
            const int yy = y - static_cast<int>(std::lround(4.0 * std::sin(u * 3.14159)));
            t.pixel(x, yy, fogli::tinta8(fogli::ACCIAIO + 7 - static_cast<int>(u * 3.0))), t.pixel(x, yy + 1, fogli::tinta8(fogli::ACCIAIO + 3)), t.pixel(x, yy + 2, fogli::tinta8(tinta::LEGNO + 1));
        }
    }
    a14_.disegna(t, fo.x + 16, fo.y + 12, "ADDESTRAMENTO", tinta::S_NERO);
    b7_.disegna(t, fo.x + 16, fo.y + 32, "GLI ESERCIZI, DALLA 3ª CLASSE", tinta::GRAFITE);
    fogli::timbro(t, stampino_, destra(fo) - 24, fo.y + 12, "PER SERVIZIO");
    const int n = static_cast<int>(esercizi_.size());
    const auto classe = [](const std::string& s) { return s.substr(0, s.find(" · ")); };
    for (int i = 0; i < n; ++i) {
        const VoceOrdine& o = esercizi_[static_cast<std::size_t>(i)];
        const Rettangolo q = riga_esercizio(i);
        if (i == esercizio_scelto_) fogli::riga_scelta(t, q);
        const int y = q.y + (q.h - 11) / 2;
        b7_.disegna(t, q.x + 22, y + 2, std::to_string(i + 1), tinta::GRAFITE, Allinea::destra);
        const std::string c = classe(o.difficolta);
        b10_.disegna(t, q.x + 30, y, fogli::entro(b10_, o.nome, q.w - 44 - b7_.misura(c)), tinta::S_NERO);
        b7_.disegna(t, destra(q) - 6, y + 2, c, tinta::MATITA_ROSSA, Allinea::destra);
    }
    if (n == 0) return;
    const VoceOrdine& o = esercizi_[static_cast<std::size_t>(esercizio_scelto_)];
    const DatiEsercizio& d = fasi_esercizi_[static_cast<std::size_t>(esercizio_scelto_)];
    const int x0 = sc.x + 20, x1 = destra(sc) - 16;
    const bool cartina = !d.libero && o.foglio != nullptr;
    const int largo = cartina ? ad::CARTINA.x - x0 - 12 : x1 - x0;
    b7_.disegna(t, x0, sc.y + 12, d.libero ? "SENZA NUMERO" : "ESERCIZIO " + std::to_string(o.ordine), tinta::GRAFITE);
    a14_.disegna(t, x0, sc.y + 24, fogli::entro(a14_, o.nome, x1 - x0), tinta::S_NERO);
    int y = sc.y + 50;
    for (const std::string& r : fogli::a_capo_punti(b7_, o.difficolta, largo)) b7_.disegna(t, x0, y, r, tinta::MATITA_ROSSA), y += 11;
    y += 4;
    for (const std::string& r : fogli::a_capo_punti(b10_, o.sommario, largo)) b10_.disegna(t, x0, y, r, tinta::S_NERO), y += 13;
    if (d.libero) {
        std::vector<std::string> regimi{""};
        for (const auto& r : volo_->meteo_dati().nomi_regimi()) regimi.push_back(r);
        const std::string regime = regimi[static_cast<std::size_t>(std::clamp(libero_.meteo, 0, static_cast<int>(regimi.size()) - 1))];
        const std::string valori[3] = {libero_.in_volo ? "IN VOLO SULLA SOSNA" : "DALLA PISTA DELLA SOSNA", NOMI_ORA[std::clamp(libero_.ora, 0, 3)], nome_regime(regime)};
        // la luce di quell'ora, il 17 ottobre, che è il giorno scritto nel foglio del volo libero
        const int ora = ORE_LIBERO[std::clamp(libero_.ora, 0, 3)];
        fogli::sezione(t, b7_, x0, sc.y + 120, x1, "LA LUCE DEL 17 OTTOBRE");
        b10_.disegna(t, x0, sc.y + 136, "ORE " + std::to_string(ora) + ":00", tinta::S_NERO);
        b7_.disegna(t, x1, sc.y + 138, luce_in_parole(290, ora), tinta::S_NERO, Allinea::destra);
        disegna_fascia_luce(t, {x0, sc.y + 156, x1 - x0, 64}, 290, ora);
        fogli::sezione(t, b7_, x0, sc.y + 250, x1, "COME SI PARTE");
        static constexpr const char* NOMI[3] = {"PARTENZA", "ORA", "METEO"};
        for (int i = 0; i < 3; ++i) {
            const Rettangolo r = riga_libero(i);
            t.rettangolo_pieno(r.x, r.y, r.w, r.h - 4, fogli::tinta8(tinta::FOGLIO + 15));
            t.cornice(r.x, r.y, r.w, r.h - 4, tinta::GRAFITE);
            b7_.disegna(t, r.x + 24, r.y + 14, NOMI[i], tinta::MATITA_ROSSA);
            b10_.disegna(t, mezzo_x(r), r.y + 12, valori[i], tinta::S_NERO, Allinea::centro);
            b10_.disegna(t, r.x + 8, r.y + 12, "<", tinta::MATITA_ROSSA);
            b10_.disegna(t, destra(r) - 8, r.y + 12, ">", tinta::MATITA_ROSSA, Allinea::destra);
        }
        int yy = sc.y + 412;
        for (const std::string& r : fogli::a_capo_punti(b10_, "Il cielo della RDT, senza compiti e senza voto. Il confine resta un confine: di là c'è la NATO, e ti guarda. Il tasto E chiude il volo.", x1 - x0)) b10_.disegna(t, x0, yy, r, tinta::GRAFITE), yy += 13;
    } else {
        if (cartina) {
            std::vector<VoloProva::Punto> rotta;
            int id = 0;
            for (const auto& p : o.foglio->rotta) rotta.push_back({p.nome, p.x, p.y, p.tempo_s, ++id});
            const bool base = o.foglio->decollo && !opzioni_.regole.partenza_in_volo;
            std::array<double, 2> da{};
            if (base) volo_->terreno().metri(BASE_LAT, BASE_LON, da[0], da[1]);
            else volo_->terreno().metri(o.foglio->partenza[0], o.foglio->partenza[1], da[0], da[1]);
            disegna_cartina(t, cartina_esercizi_, ad::CARTINA, rotta, da, base);
        }
        // la tabella: ogni fase, le sue misure e le tre soglie. Quando non ci sta in larghezza piena va su due colonne
        const int y0 = std::max(fondo(ad::CARTINA) + 14, y + 8), y1 = ad::VAI.y - 12;
        std::size_t righe = 0;
        for (const FaseEsercizio& f : d.fasi) righe += 1 + f.misure.size();
        const int posto = (y1 - y0 - 14) / 11;
        const int colonne = static_cast<int>(righe) + static_cast<int>(d.fasi.size()) / 3 > posto ? 2 : 1, lc = (x1 - x0 - (colonne - 1) * 14) / colonne;
        // dove finisce la prima colonna: la fase che passa la metà va nella seconda, intera
        std::size_t taglio = d.fasi.size(), conta = 0;
        if (colonne == 2)
            for (std::size_t k = 0; k < d.fasi.size(); ++k) {
                conta += 1 + d.fasi[k].misure.size();
                if (2 * conta > righe) {
                    taglio = 2 * conta - righe > 1 + d.fasi[k].misure.size() ? k : k + 1;
                    break;
                }
            }
        for (int c = 0; c < colonne; ++c) {
            const int xc = x0 + c * (lc + 14);
            b7_.disegna(t, xc, y0, "FASE E MISURA", tinta::MATITA_ROSSA);
            for (int k = 0; k < 3; ++k) b7_.disegna(t, xc + lc - 4 - (2 - k) * 30, y0, std::to_string(5 - k), tinta::MATITA_ROSSA, Allinea::destra);
            t.linea_orizzontale(xc, xc + lc - 1, y0 + 10, tinta::S_NERO);
            int yy = y0 + 14;
            const std::size_t da = c == 0 ? 0 : taglio, a = c == 0 ? taglio : d.fasi.size();
            const int aria = std::clamp((y1 - yy - 11 * static_cast<int>([&] { std::size_t q = 0; for (std::size_t k = da; k < a; ++k) q += 1 + d.fasi[k].misure.size(); return q; }())) / std::max(static_cast<int>(a - da), 1), 1, 7);
            for (std::size_t k = da; k < a; ++k) {
                const FaseEsercizio& f = d.fasi[k];
                b7_.disegna(t, xc, yy, fogli::entro(b7_, std::to_string(k + 1) + ". " + f.nome, lc), tinta::S_NERO), yy += 11;
                for (const auto& m : f.misure) {
                    b7_.disegna(t, xc + 12, yy, fogli::entro(b7_, nome_misura(m), lc - 96), tinta::GRAFITE);
                    for (int q = 0; q < 3; ++q) b7_.disegna(t, xc + lc - 4 - (2 - q) * 30, yy, soglia(m.soglie[static_cast<std::size_t>(q)]), tinta::PENNA + 1, Allinea::destra);
                    yy += 11;
                }
                yy += aria;
                if (k + 1 < a)
                    for (int x = xc; x < xc + lc; x += 3) t.pixel(x, yy - aria / 2 - 1, tinta::GRAFITE + 1);
            }
        }
    }
    fogli::bottone(t, b7_, VAI_ESERCIZIO, "AL BRIEFING: INVIO", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, TORNA_ESERCIZI, "TORNA AGLI ORDINI: ESC");
    if (!ed_messaggio_.empty()) b7_.disegna(t, x0, VAI_ESERCIZIO.y - 12, fogli::entro(b7_, ed_messaggio_, x1 - x0), tinta::MATITA_ROSSA);
}

// 0.87 (regola compiti_087): la striscia dei compiti di una missione. La stessa dell'esercizio: il tratto, che cosa si deve fare, e le misure
// di adesso col valore da tenere. Solo disegno
void ScenaMissione::disegna_striscia_compiti(Tela& t) {
    const Esercizio& e = missione_->compiti();
    const auto& tratti = missione_->dati().compiti.tratti;
    const int n = static_cast<int>(tratti.size()), k = e.fase();
    std::string compito;
    if (k >= n) compito = "COMPITI CHIUSI: " + std::to_string(missione_->tratti_validi()) + " TRATTI VALIDI SU " + std::to_string(missione_->tratti_chiesti()) + ". RIENTRARE";
    else {
        const FaseEsercizio& f = tratti[static_cast<std::size_t>(k)];
        int numero = 0;
        for (int i = 0; i <= k; ++i) numero += tratti[static_cast<std::size_t>(i)].conta();
        compito = (f.conta() ? "TRATTO " + std::to_string(numero) + " DI " + std::to_string(missione_->tratti_chiesti()) + ": " : std::string("TRANSITO: ")) + f.compito;
    }
    std::string letture;
    for (const auto& l : e.letture()) letture += (letture.empty() ? "" : "   ") + l;
    const Rettangolo posto = posto_compito(volo_->cockpit(), volo_->vista());
    const int w = std::min(std::max(b7_.misura(compito), b7_.misura(letture)) + 14, posto.w), h = letture.empty() ? 14 : 24, y = fondo(posto) - h, xm = mezzo_x(posto);
    t.rettangolo_pieno(xm - w / 2, y, w, h, blocco::NERI);
    t.cornice(xm - w / 2, y, w, h, blocco::AMBRA + 4);
    b7_.disegna(t, xm, y + 3, compito, blocco::AMBRA + 7, Allinea::centro);
    if (!letture.empty()) b7_.disegna(t, xm, y + 13, letture, blocco::NERI + 7, Allinea::centro);
}

void ScenaMissione::disegna_striscia_esercizio(Tela& t) {
    // la striscia del compito, in alto: la fase, e sotto le misure di adesso col valore da tenere
    const Esercizio& e = missione_->esercizio();
    const std::string compito = e.compito();
    std::string letture;
    for (const auto& l : e.letture()) letture += (letture.empty() ? "" : "   ") + l;
    // sotto l'HUD, sopra il cruscotto: dove nel cockpit c'è il muso, e non copre né gli strumenti né le scritte in alto
    const Rettangolo posto = posto_compito(volo_->cockpit(), volo_->vista());
    const int w = std::min(std::max(b7_.misura(compito), b7_.misura(letture)) + 14, posto.w), h = letture.empty() ? 14 : 24, y = fondo(posto) - h, xm = mezzo_x(posto);
    t.rettangolo_pieno(xm - w / 2, y, w, h, blocco::NERI);
    t.cornice(xm - w / 2, y, w, h, blocco::AMBRA + 4);
    b7_.disegna(t, xm, y + 3, compito, blocco::AMBRA + 7, Allinea::centro);
    if (!letture.empty()) b7_.disegna(t, xm, y + 13, letture, blocco::NERI + 7, Allinea::centro);
}

}  // namespace prizrak
