// L'addestramento (nodo 71; visione §10.6, dossier 05 §3.2 e §4, dossier 25 §E). Un foglio in più sul tavolo degli ordini: gli esercizi numerati di
// data/addestramento e il volo libero. Un esercizio si vola come una missione: briefing, volo con la striscia del compito in alto, debriefing con la scheda
// delle fasi e il voto da 2 a 5. Non è una sortita: il teatro della guerra non lo vede, e la macchina che si rompe in addestramento non manca alla flotta.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "grafica/palette.hpp"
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

std::string soglie(const MisuraEsercizio& m) {
    const auto n = [&](double x) {
        char b[16];
        std::snprintf(b, sizeof b, x < 10.0 && x != std::floor(x) ? "%.1f" : "%.0f", x);
        std::string s = b;
        std::replace(s.begin(), s.end(), '.', ',');
        return s;
    };
    return std::string(MisuraEsercizio::nome(m.cosa)) + " " + MisuraEsercizio::con_unita(m.cosa, n(m.soglie[0]) + "/" + n(m.soglie[1]) + "/" + n(m.soglie[2]));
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
            const DatiMissione q = DatiMissione::carica(e.path().string(), volo_->terreno());   // sono dati del gioco: un errore si vede subito
            VoceOrdine o;
            o.file = e.path().string(), o.nome = q.nome, o.sommario = q.sommario, o.difficolta = q.difficolta, o.ordine = q.ordine;
            letti.emplace_back(std::move(o), q.esercizio);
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
    const Rettangolo& fo = FOGLIO_SCHEDA;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    ombra_e_foglio(t, FOGLIO_SCHEDA, tinta::FOGLIO + 13);
    stampino_.disegna(t, mezzo_x(fo), fo.y + 12, "PER SERVIZIO", tinta::PENNA + 1, Allinea::centro);
    a14_.disegna(t, mezzo_x(fo), fo.y + 38, "ADDESTRAMENTO", tinta::S_NERO, Allinea::centro);
    const int n = static_cast<int>(esercizi_.size());
    for (int i = 0; i < n; ++i) {
        const VoceOrdine& o = esercizi_[static_cast<std::size_t>(i)];
        const Rettangolo q = riga_esercizio(i);
        if (i == esercizio_scelto_) {
            t.rettangolo_pieno(q.x, q.y, q.w, q.h - 2, tinta::FOGLIO + 15);
            t.cornice(q.x, q.y, q.w, q.h - 2, tinta::MATITA_ROSSA);
        }
        if (q.h < 24) {
            // stretta: una riga, il nome e la classe; la difficoltà intera è a destra
            b10_.disegna(t, q.x + 6, q.y + 3, std::to_string(i + 1) + ".  " + o.nome, tinta::S_NERO);
            b7_.disegna(t, q.x + q.w - 4, q.y + 5, o.difficolta.substr(0, o.difficolta.find(" · ")), tinta::MATITA_ROSSA, Allinea::destra);
        } else {
            const std::string numero = i == n - 1 ? "" : "ESERCIZIO " + std::to_string(o.ordine) + "  ";
            b10_.disegna(t, q.x + 6, q.y + 3, std::to_string(i + 1) + ".  " + numero + o.nome, tinta::S_NERO);
            b7_.disegna(t, q.x + 6, q.y + 16, o.difficolta, tinta::MATITA_ROSSA);
        }
    }
    int y_destra = fo.y + 64;
    if (n > 0) {
        // a destra, in cima: il numero, la difficoltà e di che si tratta
        const VoceOrdine& o = esercizi_[static_cast<std::size_t>(esercizio_scelto_)];
        for (const std::string& r : a_capo((esercizio_scelto_ == n - 1 ? std::string() : "ESERCIZIO " + std::to_string(o.ordine) + " · ") + o.difficolta, 40, 1))
            b7_.disegna(t, addestramento::X_SCHEDA, y_destra, r, tinta::MATITA_ROSSA), y_destra += 10;
        y_destra += 2;
        for (const std::string& r : a_capo(o.sommario, 40, 0)) b7_.disegna(t, addestramento::X_SCHEDA, y_destra, r, tinta::GRAFITE), y_destra += 10;
        y_destra += 6;
    }
    // a destra: la scheda delle fasi con le soglie del 5, del 4 e del 3; per il volo libero, come partire
    const DatiEsercizio* d = n > 0 ? &fasi_esercizi_[static_cast<std::size_t>(esercizio_scelto_)] : nullptr;
    if (d && d->libero) {
        b7_.disegna(t, addestramento::X_SCHEDA, fo.y + 104, "IL VOLO LIBERO", tinta::S_NERO);
        std::vector<std::string> regimi{""};
        for (const auto& r : volo_->meteo_dati().nomi_regimi()) regimi.push_back(r);
        const std::string valori[3] = {libero_.in_volo ? "IN VOLO SULLA SOSNA" : "DALLA PISTA DELLA SOSNA", NOMI_ORA[std::clamp(libero_.ora, 0, 3)],
                                       nome_regime(regimi[static_cast<std::size_t>(std::clamp(libero_.meteo, 0, static_cast<int>(regimi.size()) - 1))])};
        static constexpr const char* NOMI[3] = {"PARTENZA", "ORA", "METEO"};
        for (int i = 0; i < 3; ++i) {
            const Rettangolo r = riga_libero(i);
            t.cornice(r.x, r.y, r.w, r.h - 4, tinta::GRAFITE + 2);
            b7_.disegna(t, r.x + 6, r.y + 3, NOMI[i], tinta::MATITA_ROSSA);
            b7_.disegna(t, r.x + r.w / 2, r.y + 15, valori[i], tinta::S_NERO, Allinea::centro);
            b7_.disegna(t, r.x + 6, r.y + 15, "<", tinta::GRAFITE);
            b7_.disegna(t, r.x + r.w - 6, r.y + 15, ">", tinta::GRAFITE, Allinea::destra);
        }
    } else if (d) {
        b7_.disegna(t, addestramento::X_SCHEDA, y_destra, "LE FASI E LE SOGLIE DEL 5, 4, 3", tinta::S_NERO);
        int y = y_destra + 14;
        for (std::size_t k = 0; k < d->fasi.size() && y < fo.y + 340; ++k) {
            const FaseEsercizio& f = d->fasi[k];
            b7_.disegna(t, addestramento::X_SCHEDA, y, std::to_string(k + 1) + ". " + f.nome, tinta::S_NERO);
            y += 10;
            std::string m;
            for (const auto& q : f.misure) m += (m.empty() ? "" : " · ") + soglie(q);
            for (const std::string& r : a_capo(m, 40, 1))
                if (y < fo.y + 342) b7_.disegna(t, addestramento::X_SCHEDA + 6, y, r, tinta::GRAFITE), y += 10;
            y += 3;
        }
    }
    const auto bottone = [&](const Rettangolo& r, const std::string& s, std::uint8_t colore) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        t.cornice(r.x, r.y, r.w, r.h, colore);
        b7_.disegna(t, r.x + r.w / 2, r.y + r.h / 2 - 3, s, colore, Allinea::centro);
    };
    bottone(VAI_ESERCIZIO, "AL BRIEFING: INVIO", tinta::MATITA_ROSSA);
    bottone(TORNA_ESERCIZI, "TORNA AGLI ORDINI: ESC", tinta::S_NERO);
    if (!ed_messaggio_.empty()) b7_.disegna(t, mezzo_x(fo), fo.y + 405, ed_messaggio_.substr(0, 90), tinta::MATITA_ROSSA, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), fo.y + 420, "CLIC O TASTI NUMERICI: SCEGLIE · IL VOTO VA DA 2 A 5 · IL TEATRO NON CAMBIA", tinta::S_NERO, Allinea::centro);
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
