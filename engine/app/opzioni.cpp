#include "opzioni.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "mascherina.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

// Il valore dopo o prima di quello di adesso, in una lista: anche se il file dei comandi ne ha uno che nella lista non c'è
void passo_lista(double& v, const std::vector<double>& lista, int verso) {
    if (verso > 0) {
        for (const double q : lista)
            if (q > v + 1e-9) {
                v = q;
                return;
            }
    } else {
        for (auto it = lista.rbegin(); it != lista.rend(); ++it)
            if (*it < v - 1e-9) {
                v = *it;
                return;
            }
    }
}

bool leggi_numero(const std::string& testo, double min, double max, double& v) {
    char* fine = nullptr;
    const double q = std::strtod(testo.c_str(), &fine);
    if (fine == testo.c_str() || *fine != '\0' || !(q >= min && q <= max)) return false;
    v = q;
    return true;
}

}  // namespace

Opzioni Opzioni::leggi(const std::string& percorso, const Opzioni& base) {
    Opzioni o = base;
    std::ifstream f(percorso);
    for (std::string r; std::getline(f, r);) {
        const std::size_t u = r.find('=');
        if (u == std::string::npos) continue;
        const std::string k = r.substr(0, u), t = r.substr(u + 1);
        double v = 0.0;
        if (k == "aiuti" && leggi_numero(t, 0, 1, v)) o.aiuti = v != 0.0;
        if (k == "uscita_nitida" && leggi_numero(t, 0, 1, v)) o.uscita_nitida = v != 0.0;
        if (k == "tastiera_italiana" && leggi_numero(t, 0, 1, v)) o.tastiera_italiana = v != 0.0;
        if (k == "attesa_aiuto_s" && leggi_numero(t, 0.1, 5.0, v)) o.attesa_aiuto_s = v;
        if (k == "volume" && leggi_numero(t, 0, 10, v)) o.volume = static_cast<int>(v);
        if (k == "inverti_mouse" && leggi_numero(t, 0, 1, v)) o.brandeggio.inverti_mouse = v != 0.0;
        if (k == "conteggi_per_campo") leggi_numero(t, 50.0, 3200.0, o.brandeggio.conteggi_per_campo);
        if (k == "pixel_fondo_scala") leggi_numero(t, 10.0, 640.0, o.brandeggio.pixel_fondo_scala);
        if (k == "fondo_scala") leggi_numero(t, 0.1, 5.0, o.brandeggio.fondo_scala);
        if (k == "lento") leggi_numero(t, 0.01, 1.0, o.brandeggio.lento);
        if (k == "zona_morta") leggi_numero(t, 0.0, 0.5, o.brandeggio.zona_morta);
        if (k == "esponente") leggi_numero(t, 0.5, 5.0, o.brandeggio.esponente);
        if (k == "passo_campi") leggi_numero(t, 0.001, 0.5, o.brandeggio.passo_campi);
        if (k == "rampa_s") leggi_numero(t, 0.05, 10.0, o.brandeggio.rampa_s);
    }
    return o;
}

void Opzioni::scrivi(const std::string& percorso) const {
    const std::filesystem::path p(percorso);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream f(percorso);
    f << "aiuti=" << (aiuti ? 1 : 0) << "\nuscita_nitida=" << (uscita_nitida ? 1 : 0) << "\ntastiera_italiana=" << (tastiera_italiana ? 1 : 0) << "\nattesa_aiuto_s=" << attesa_aiuto_s << "\nvolume=" << volume
      << "\ninverti_mouse=" << (brandeggio.inverti_mouse ? 1 : 0) << "\nconteggi_per_campo=" << brandeggio.conteggi_per_campo << "\npixel_fondo_scala=" << brandeggio.pixel_fondo_scala
      << "\nfondo_scala=" << brandeggio.fondo_scala << "\nlento=" << brandeggio.lento << "\nzona_morta=" << brandeggio.zona_morta << "\nesponente=" << brandeggio.esponente
      << "\npasso_campi=" << brandeggio.passo_campi << "\nrampa_s=" << brandeggio.rampa_s << '\n';
}

PaginaOpzioni::PaginaOpzioni(Opzioni& o, Opzioni serie) : o_(o), serie_(std::move(serie)), b_(o.brandeggio) {
    const auto si_no = [](bool v, const char* si, const char* no) { return std::string(v ? si : no); };
    const auto interruttore = [](bool& v) { return [&v](int) { v = !v; }; };
    const auto scala = [](double& v, std::vector<double> lista) { return [&v, lista = std::move(lista)](int verso) { passo_lista(v, lista, verso); }; };
    RegolazioniBrandeggio& r = o_.brandeggio;
    voci_ = {
        {"INTERFACCIA", "CARTELLINI DI AIUTO", "IL CARTELLINO CHE DICE CHE COS'È E CHE COSA FA OGNI PARTE DEL COCKPIT. ANCHE COL TASTO I, IN QUALUNQUE MOMENTO.", [&, si_no] { return si_no(o_.aiuti, "ACCESI", "SPENTI"); }, interruttore(o_.aiuti)},
        {"", "ATTESA DEL CARTELLINO", "QUANTO DEVE RESTARE FERMO IL PUNTATORE PRIMA CHE COMPAIA.", [&] { return numero(o_.attesa_aiuto_s, 2) + " S"; }, scala(o_.attesa_aiuto_s, {0.25, 0.5, 1.0, 2.0})},
        {"SCHERMO", "USCITA", "NITIDA: PIXEL A MULTIPLI INTERI, CON LE BANDE ATTORNO. SFUMATA: TUTTA LA FINESTRA, COI BORDI AMMORBIDITI. ANCHE COL TASTO F10.", [&, si_no] { return si_no(o_.uscita_nitida, "NITIDA", "SFUMATA"); }, interruttore(o_.uscita_nitida)},
        {"SONORO", "MORSE DELL'ARK", "IL VOLUME DEL RADIOFARO IN CUFFIA: L'UNICO SUONO, PER ORA.", [&] { return std::to_string(o_.volume); }, [&](int verso) { o_.volume = std::clamp(o_.volume + verso, 0, 10); }},
        {"MOUSE", "MOUSE A SFERA", "NORMALE: LA MIRA VA DOVE VA IL MOUSE. INVERTITO: SI AFFERRA IL TERRENO E SI TRASCINA, AL CONTRARIO.", [&, si_no] { return si_no(o_.brandeggio.inverti_mouse, "INVERTITO", "NORMALE"); }, interruttore(r.inverti_mouse)},
        {"", "SENSIBILITÀ DELLA SFERA", "QUANTO MOUSE PER UN CAMPO DELL'IMMAGINE. MENO CONTEGGI, PIÙ VELOCE.", [&] { return numero(o_.brandeggio.conteggi_per_campo, 0); }, scala(r.conteggi_per_campo, {100, 200, 300, 400, 600, 800, 1200, 1600})},
        {"", "MOUSE A LEVA", "COL DESTRO TENUTO: QUANTI PIXEL DAL PUNTO DI PRESSIONE FANNO IL PIENO COMANDO.", [&] { return numero(o_.brandeggio.pixel_fondo_scala, 0) + " PX"; }, scala(r.pixel_fondo_scala, {20, 40, 60, 80, 120, 160, 240})},
        {"COMANDO DELLA MIRA", "VELOCITÀ MASSIMA", "CAMPI AL SECONDO A PIENO COMANDO. I LIMITI DELLA TORRETTA RESTANO QUELLI VERI.", [&] { return numero(o_.brandeggio.fondo_scala, 2); }, scala(r.fondo_scala, {0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 3.0})},
        {"", "TASTO LENTO", "LA VELOCITÀ COL TASTO LENTO TENUTO, IN CAMPI AL SECONDO.", [&] { return numero(o_.brandeggio.lento, 2); }, scala(r.lento, {0.05, 0.1, 0.25, 0.5})},
        {"", "ZONA MORTA", "ASSI ANALOGICI: QUANTA DEFLESSIONE NON CONTA. PIÙ ALTA, UNO STICK CONSUMATO NON FA DERIVARE LA MIRA.", [&] { return numero(o_.brandeggio.zona_morta, 2); }, scala(r.zona_morta, {0.0, 0.02, 0.04, 0.06, 0.1, 0.15, 0.2, 0.3})},
        {"", "CURVA", "ASSI ANALOGICI: PIÙ ALTA, PIÙ FINE AL CENTRO E PIÙ BRUSCA IN FONDO. A 1 È UNA RETTA.", [&] { return numero(o_.brandeggio.esponente, 1); }, scala(r.esponente, {1.0, 1.5, 2.0, 2.5, 3.0, 4.0})},
        {"", "TOCCO DEL TASTO", "UN TOCCO BREVE DEL TASTIERINO O DEL CAPPELLO: QUANTI CAMPI.", [&] { return "1/" + std::to_string(static_cast<int>(std::lround(1.0 / o_.brandeggio.passo_campi))); }, scala(r.passo_campi, {1.0 / 64, 1.0 / 32, 1.0 / 16, 1.0 / 8, 1.0 / 4})},
        {"", "RAMPA DEL TASTO", "TENENDO IL TASTO, IN QUANTI SECONDI SI ARRIVA ALLA VELOCITÀ PIENA.", [&] { return numero(o_.brandeggio.rampa_s, 1) + " S"; }, scala(r.rampa_s, {0.3, 0.6, 1.2, 2.4, 4.8})},
    };
    for (Voce& v : voci_)
        if (v.nome == "MOUSE A SFERA" || v.nome == "SENSIBILITÀ DELLA SFERA" || v.nome == "MOUSE A LEVA" || v.nome == "VELOCITÀ MASSIMA" || v.nome == "TASTO LENTO" || v.nome == "ZONA MORTA" || v.nome == "CURVA" ||
            v.nome == "TOCCO DEL TASTO" || v.nome == "RAMPA DEL TASTO")
            v.scheda = torretta;
    voci_.push_back({"MASCHERINA", "SCRITTE DELLA TASTIERA", "LA MASCHERINA DA STAMPARE SCRIVE I TASTI COME SU QUESTA TASTIERA. I COMANDI RESTANO PER POSIZIONE FISICA.", [&, si_no] { return si_no(o_.tastiera_italiana, "ITALIANA", "AMERICANA"); }, interruttore(o_.tastiera_italiana)});
    // la scheda del joystick: a destra si assegna muovendo l'asse, a sinistra si inverte
    struct Slot {
        SlotAsse s;
        const char* sezione, *nome, *desc;
    };
    static constexpr Slot SLOT[N_SLOT] = {{rollio, "ASSI: A DESTRA ASSEGNI, A SINISTRA INVERTI", "ROLLIO", "L'ASSE DELLA CLOCHE A DESTRA E A SINISTRA."},
                                          {beccheggio, "", "BECCHEGGIO", "L'ASSE DELLA CLOCHE AVANTI E INDIETRO: INDIETRO È TIRARE."},
                                          {pedaliera, "", "PEDALIERA", "LA TORSIONE DELLO STICK, O I PEDALI."},
                                          {manetta, "", "MANETTA", "LA LEVA COMANDA SOLO QUANDO SI MUOVE: FINCHÉ È FERMA RESTANO BUONI I TASTI E IL MOUSE."},
                                          {mira_x, "", "MIRA, ORIZZONTALE", "UN ASSE PER LA TORRETTA, SE NE AVANZA UNO. DI SOLITO BASTA IL CAPPELLO."},
                                          {mira_y, "", "MIRA, VERTICALE", "UN ASSE PER LA TORRETTA, SE NE AVANZA UNO. DI SOLITO BASTA IL CAPPELLO."}};
    const auto campo = [this](SlotAsse q, const MappaJoystick& j) -> int {
        return q == rollio ? j.asse_rollio : q == beccheggio ? j.asse_beccheggio : q == pedaliera ? j.asse_pedaliera : q == manetta ? j.asse_manetta : q == mira_x ? j.asse_x : j.asse_y;
    };
    const auto invertito = [](SlotAsse q, const MappaJoystick& j) -> bool {
        return q == rollio ? j.inverti_rollio : q == beccheggio ? j.inverti_beccheggio : q == pedaliera ? j.inverti_pedaliera : q == manetta ? j.inverti_manetta : q == mira_x ? j.inverti_x : j.inverti_y;
    };
    for (const Slot& q : SLOT) {
        const SlotAsse sl = q.s;
        Voce v{q.sezione, q.nome, q.desc,
               [this, sl, campo, invertito] {
                   if (!collegata()) return std::string("-");
                   const auto d = s_->dispositivi();
                   const MappaJoystick* j = c_->per_joystick(d.empty() ? "" : d.front().nome);
                   if (!j) return std::string("-");
                   const int a = campo(sl, *j);
                   return a < 0 ? std::string("NESSUNO") : "ASSE " + std::to_string(a) + (invertito(sl, *j) ? " INV." : "");
               },
               [this, sl](int verso) {
                   if (!collegata()) return;
                   if (verso > 0) {
                       slot_cattura_ = sl;
                       inizia_cattura(Cattura::asse);
                       return;
                   }
                   MappaJoystick* j = joystick_da_cambiare();
                   if (!j) return;
                   bool& inv = sl == rollio ? j->inverti_rollio : sl == beccheggio ? j->inverti_beccheggio : sl == pedaliera ? j->inverti_pedaliera : sl == manetta ? j->inverti_manetta : sl == mira_x ? j->inverti_x : j->inverti_y;
                   inv = !inv;
                   comandi_cambiati();
               },
               joystick};
        voci_.push_back(std::move(v));
    }
    const auto del_joystick = [this](const char* sezione, const char* nome, const char* desc, double MappaJoystick::*campo_j, std::vector<double> lista, int cifre) {
        Voce v{sezione, nome, desc,
               [this, campo_j, cifre] {
                   if (!collegata()) return std::string("-");
                   const auto d = s_->dispositivi();
                   const MappaJoystick* j = c_->per_joystick(d.empty() ? "" : d.front().nome);
                   return j ? numero(j->*campo_j, cifre) : std::string("-");
               },
               [this, campo_j, lista = std::move(lista)](int verso) {
                   if (MappaJoystick* j = joystick_da_cambiare()) {
                       passo_lista(j->*campo_j, lista, verso);
                       comandi_cambiati();
                   }
               },
               joystick};
        voci_.push_back(std::move(v));
    };
    del_joystick("RISPOSTA DEGLI ASSI DI VOLO", "ZONA MORTA DELLA CLOCHE", "QUANTA DEFLESSIONE NON CONTA, ATTORNO AL CENTRO.", &MappaJoystick::zona_cloche, {0.0, 0.01, 0.02, 0.03, 0.05, 0.08, 0.12}, 2);
    del_joystick("", "CURVA DELLA CLOCHE", "PIÙ ALTA, PIÙ FINE AL CENTRO E PIÙ BRUSCA IN FONDO. A 1 È UNA RETTA.", &MappaJoystick::curva_cloche, {1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0}, 2);
    del_joystick("", "ZONA MORTA DELLA PEDALIERA", "QUANTA TORSIONE NON CONTA, ATTORNO AL CENTRO.", &MappaJoystick::zona_pedaliera, {0.0, 0.02, 0.05, 0.08, 0.12, 0.2}, 2);
    del_joystick("", "CURVA DELLA PEDALIERA", "PIÙ ALTA, PIÙ FINE AL CENTRO E PIÙ BRUSCA IN FONDO. A 1 È UNA RETTA.", &MappaJoystick::curva_pedaliera, {1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0}, 2);
    voci_.push_back({"", "CAPPELLO", "IL CAPPELLO A OTTO VIE MUOVE LA MIRA DELLA TORRETTA, A TOCCHI E A RAMPA COME IL TASTIERINO.",
                     [this] {
                         if (!collegata()) return std::string("-");
                         const auto d = s_->dispositivi();
                         const MappaJoystick* j = c_->per_joystick(d.empty() ? "" : d.front().nome);
                         return j && j->cappello >= 0 ? std::string("MIRA") : std::string("NIENTE");
                     },
                     [this](int) {
                         if (MappaJoystick* j = joystick_da_cambiare()) {
                             j->cappello = j->cappello >= 0 ? -1 : 0;
                             comandi_cambiati();
                         }
                     },
                     joystick});
    // la posizione sul foglio, scheda per scheda
    for (int k = 0; k < N_SCHEDE; ++k) {
        int y = k == joystick ? 84 : 72;
        for (Voce& v : voci_) {
            if (v.scheda != k) continue;
            if (!v.sezione.empty()) y += 15;
            v.r = {66, y, X_FINE - 66, 16};
            y += 16;
        }
    }
}

void PaginaOpzioni::collega(ServiziIngressi* s, Comandi* c, Comandi serie, std::string cartella) {
    s_ = s, c_ = c, serie_comandi_ = std::move(serie), cartella_ = std::move(cartella);
    if (collegata() && !cartella_.empty()) {
        if (std::filesystem::exists(cartella_ + "/comandi.toml")) nome_profilo_ = "PERSONALE";
        if (!std::filesystem::exists(file_mascherina())) rifai_mascherina();
    }
}

void PaginaOpzioni::scegli_scheda(Scheda q) {
    if (in_cattura()) fine_cattura();
    scheda_ = q;
    messaggio_.clear();
    for (std::size_t i = 0; i < voci_.size(); ++i)
        if (voci_[i].scheda == q) {
            scelta_ = static_cast<int>(i);
            break;
        }
}

std::vector<StatoDispositivo> PaginaOpzioni::dispositivi() const { return s_ ? s_->dispositivi() : std::vector<StatoDispositivo>{}; }

std::string PaginaOpzioni::profilo_del_joystick() const {
    if (!collegata()) return "";
    const auto d = s_->dispositivi();
    if (d.empty()) return "NESSUN JOYSTICK COLLEGATO";
    const MappaJoystick* j = c_->per_joystick(d.front().nome);
    return d.front().nome + (j && j->nome != "*" ? ": PROFILO SUO" : ": PROFILO GENERICO");
}

std::vector<PaginaOpzioni::RigaComando> PaginaOpzioni::righe_comandi() const {
    std::vector<RigaComando> r;
    if (!collegata()) return r;
    const auto d = s_->dispositivi();
    const MappaJoystick* j = c_->per_joystick(d.empty() ? "" : d.front().nome);
    std::string gruppo;
    for (const VoceAzione& v : catalogo_azioni()) {
        RigaComando q;
        q.azione = v.azione, q.nome = v.nome, q.fissa = v.fissa;
        if (gruppo != v.gruppo) q.gruppo = gruppo = v.gruppo;
        std::vector<int> tasti;
        for (const auto& [sc, a] : c_->tastiera.tasti)
            if (a == v.azione) tasti.push_back(sc);
        std::sort(tasti.begin(), tasti.end());
        for (const int sc : tasti) q.tasti += (q.tasti.empty() ? "" : ", ") + s_->nome_tasto(sc);
        if (j)
            for (const auto& [n, a] : j->pulsanti)
                if (a == v.azione) q.pulsanti += (q.pulsanti.empty() ? "" : ", ") + std::to_string(n + 1);
        r.push_back(std::move(q));
    }
    return r;
}

void PaginaOpzioni::rifai_mascherina() {
    if (!collegata() || cartella_.empty()) return;
    try {
        Mascherina::crea(*c_, o_.tastiera_italiana, "PROFILO " + nome_profilo_ + ", VERSIONE " + PRIZRAK_VERSIONE).scrivi(cartella_ + "/mascherine");
    } catch (const std::exception& e) {
        messaggio_ = "MASCHERINA: NON SI PUÒ SCRIVERE";
        std::fprintf(stderr, "prizrak: %s\n", e.what());
    }
}

void PaginaOpzioni::comandi_cambiati() {
    c_->brandeggio = o_.brandeggio;
    s_->applica(*c_);
    if (!cartella_.empty()) {
        if (!s_->salva(*c_, cartella_ + "/comandi.toml")) messaggio_ = "NON SI PUÒ SALVARE LA COPIA PERSONALE";
        nome_profilo_ = "PERSONALE";
        indice_profilo_ = -1;
        rifai_mascherina();
    }
}

MappaJoystick* PaginaOpzioni::joystick_da_cambiare() {
    if (!collegata()) return nullptr;
    const auto d = s_->dispositivi();
    if (d.empty()) {
        messaggio_ = "NESSUN JOYSTICK COLLEGATO";
        return nullptr;
    }
    MappaJoystick* j = c_->per_joystick_modifica(d.front().nome);
    // chi ha solo il profilo generico ne prende uno suo: gli altri joystick non cambiano
    if (!j || j->nome == "*") {
        MappaJoystick nuovo = j ? *j : MappaJoystick{};
        nuovo.nome = d.front().nome;
        c_->joystick.insert(c_->joystick.begin(), std::move(nuovo));
        j = &c_->joystick.front();
    }
    return j;
}

void PaginaOpzioni::inizia_cattura(Cattura q) {
    if (!collegata()) return;
    if (q != Cattura::tasto && s_->dispositivi().empty()) {
        messaggio_ = "NESSUN JOYSTICK COLLEGATO";
        return;
    }
    cattura_ = q;
    base_cattura_ = s_->dispositivi();
    s_->cattura(true);
    messaggio_.clear();
}

void PaginaOpzioni::fine_cattura() {
    cattura_ = Cattura::niente;
    if (s_) s_->cattura(false);
}

void PaginaOpzioni::assegna_tasto(int sc) {
    // un tasto fa una cosa sola: se ne faceva un'altra, quella lo perde e si dice
    const auto it = c_->tastiera.tasti.find(sc);
    if (it != c_->tastiera.tasti.end() && it->second != azione_cattura_) {
        const VoceAzione* v = voce_azione(it->second);
        if (v && v->fissa) {
            messaggio_ = s_->nome_tasto(sc) + " È FISSO: " + v->nome;
            return;
        }
        messaggio_ = s_->nome_tasto(sc) + " ERA DI " + (v ? v->nome : nome_azione(it->second)) + ": ORA QUELLA NON HA QUESTO TASTO";
    } else {
        messaggio_.clear();
    }
    c_->tastiera.tasti[sc] = azione_cattura_;
    comandi_cambiati();
}

void PaginaOpzioni::assegna_pulsante(int n) {
    MappaJoystick* j = joystick_da_cambiare();
    if (!j) return;
    const auto it = j->pulsanti.find(n);
    if (it != j->pulsanti.end() && it->second != azione_cattura_) {
        const VoceAzione* v = voce_azione(it->second);
        messaggio_ = "IL PULSANTE " + std::to_string(n + 1) + " ERA DI " + (v ? v->nome : nome_azione(it->second)) + ": ORA QUELLA NON L'HA PIÙ";
    } else {
        messaggio_.clear();
    }
    j->pulsanti[n] = azione_cattura_;
    comandi_cambiati();
}

void PaginaOpzioni::assegna_asse(int a) {
    MappaJoystick* j = joystick_da_cambiare();
    if (!j) return;
    int& campo_j = slot_cattura_ == rollio ? j->asse_rollio : slot_cattura_ == beccheggio ? j->asse_beccheggio : slot_cattura_ == pedaliera ? j->asse_pedaliera : slot_cattura_ == manetta ? j->asse_manetta : slot_cattura_ == mira_x ? j->asse_x : j->asse_y;
    campo_j = a;
    comandi_cambiati();
}

void PaginaOpzioni::gira_profilo(int verso) {
    // Le copie sono file: si possono rinominare a mano, e la lista li trova
    if (!collegata() || cartella_.empty()) return;
    std::vector<std::string> copie;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(cartella_ + "/profili", ec))
        if (e.path().extension() == ".toml") copie.push_back(e.path().string());
    std::sort(copie.begin(), copie.end());
    if (copie.empty()) {
        messaggio_ = "NESSUNA COPIA SALVATA";
        return;
    }
    indice_profilo_ = indice_profilo_ < 0 ? (verso > 0 ? 0 : static_cast<int>(copie.size()) - 1) : (indice_profilo_ + verso + static_cast<int>(copie.size())) % static_cast<int>(copie.size());
    const std::string& f = copie[static_cast<std::size_t>(indice_profilo_)];
    const int indice = indice_profilo_;
    Comandi nuovi;
    if (!s_->carica(f, nuovi)) {
        messaggio_ = "QUESTA COPIA NON SI LEGGE";
        return;
    }
    *c_ = std::move(nuovi);
    o_.brandeggio = c_->brandeggio;
    b_ = Brandeggio(o_.brandeggio);
    comandi_cambiati();
    indice_profilo_ = indice;
    nome_profilo_ = std::filesystem::path(f).stem().string();
    for (auto& ch : nome_profilo_) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    rifai_mascherina();
    messaggio_ = "CARICATA LA COPIA " + nome_profilo_;
}

void PaginaOpzioni::salva_copia() {
    if (!collegata() || cartella_.empty()) return;
    int n = 1;
    std::string f;
    do {
        f = cartella_ + "/profili/profilo_" + std::to_string(n++) + ".toml";
    } while (std::filesystem::exists(f));
    c_->brandeggio = o_.brandeggio;
    messaggio_ = s_->salva(*c_, f) ? "COPIA SALVATA: " + std::filesystem::path(f).filename().string() : "NON SI PUÒ SALVARE LA COPIA";
}

void PaginaOpzioni::clic_comandi(int x, int y) {
    if (y < Y_LISTA || y >= Y_LISTA + RIGHE_VISTE * ALTEZZA_RIGA || x < 66 || x >= 574) return;
    const auto righe = righe_comandi();
    const int i = prima_ + (y - Y_LISTA) / ALTEZZA_RIGA;
    if (i < 0 || i >= static_cast<int>(righe.size())) return;
    riga_ = i;
    azione_cattura_ = righe[static_cast<std::size_t>(i)].azione;
    if (righe[static_cast<std::size_t>(i)].fissa) {
        messaggio_ = "QUESTO È FISSO: SENZA NON SI TORNA INDIETRO";
        return;
    }
    if (x >= X_PULSANTE) inizia_cattura(Cattura::pulsante);
    else inizia_cattura(Cattura::tasto);
}

int PaginaOpzioni::sotto_il_puntatore() const {
    for (std::size_t i = 0; i < voci_.size(); ++i) {
        const Rettangolo& q = voci_[i].r;
        if (voci_[i].scheda != scheda_) continue;
        if (px_ >= q.x && py_ >= q.y && px_ < q.x + q.w && py_ < q.y + q.h) return static_cast<int>(i);
    }
    return -1;
}

double PaginaOpzioni::velocita_asse(double deflessione) const {
    Brandeggio b(o_.brandeggio);
    IngressoBrandeggio in;
    in.asse_x = deflessione;
    return b.aggiorna(in, 1.0 / 60.0).vel_x;
}

bool PaginaOpzioni::passo(const ComandiBanco& c, double dt) {
    const Opzioni prima = o_;
    // si aspetta quel che si vuole assegnare: Esc annulla, Backspace toglie
    if (in_cattura()) {
        const int t = s_->tasto_catturato();
        constexpr int ESC = 41, BACKSPACE = 42;
        if (c.clic.tipo == ClicSchermo::Tipo::sinistro || t == ESC) {
            fine_cattura();
        } else if (t == BACKSPACE) {
            if (cattura_ == Cattura::tasto) {
                for (auto it = c_->tastiera.tasti.begin(); it != c_->tastiera.tasti.end();) it = it->second == azione_cattura_ ? c_->tastiera.tasti.erase(it) : std::next(it);
            } else if (cattura_ == Cattura::pulsante) {
                if (MappaJoystick* j = joystick_da_cambiare())
                    for (auto it = j->pulsanti.begin(); it != j->pulsanti.end();) it = it->second == azione_cattura_ ? j->pulsanti.erase(it) : std::next(it);
            } else {
                assegna_asse(-1);
            }
            comandi_cambiati();
            fine_cattura();
        } else if (cattura_ == Cattura::tasto && t >= 0) {
            assegna_tasto(t);
            fine_cattura();
        } else if (cattura_ == Cattura::pulsante || cattura_ == Cattura::asse) {
            const auto d = s_->dispositivi();
            for (std::size_t k = 0; k < d.size() && k < base_cattura_.size() && in_cattura(); ++k) {
                if (cattura_ == Cattura::pulsante) {
                    for (std::size_t b = 0; b < d[k].pulsanti.size() && b < base_cattura_[k].pulsanti.size(); ++b)
                        if (d[k].pulsanti[b] && !base_cattura_[k].pulsanti[b]) {
                            assegna_pulsante(static_cast<int>(b));
                            fine_cattura();
                            break;
                        }
                } else {
                    for (std::size_t a = 0; a < d[k].assi.size() && a < base_cattura_[k].assi.size(); ++a)
                        if (std::abs(d[k].assi[a] - base_cattura_[k].assi[a]) > 0.5) {
                            assegna_asse(static_cast<int>(a));
                            fine_cattura();
                            break;
                        }
                }
            }
        }
        return false;
    }
    const auto dentro = [&](const Rettangolo& q) { return c.clic.x >= q.x && c.clic.y >= q.y && c.clic.x < q.x + q.w && c.clic.y < q.y + q.h; };
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        for (int k = 0; k < N_SCHEDE; ++k)
            if (dentro(linguetta(k))) scegli_scheda(static_cast<Scheda>(k));
        if (dentro(TORNA)) chiudi_ = true;
        const bool sui_comandi = scheda_ == comandi || scheda_ == joystick;
        if (dentro(SERIE)) {
            if (sui_comandi && collegata()) {
                *c_ = serie_comandi_;
                c_->brandeggio = o_.brandeggio;
                s_->applica(*c_);
                std::error_code ec;
                if (!cartella_.empty()) std::filesystem::remove(cartella_ + "/comandi.toml", ec);
                nome_profilo_ = "DI SERIE";
                indice_profilo_ = -1;
                rifai_mascherina();
                messaggio_ = "COMANDI DI SERIE";
            } else if (!sui_comandi) {
                o_ = serie_;
            }
        }
        if (sui_comandi && dentro(PROFILO)) gira_profilo(c.clic.x < PROFILO.x + PROFILO.w / 2 ? -1 : 1);
        if (sui_comandi && dentro(COPIA)) salva_copia();
        if (sui_comandi && dentro(MASCHERINA)) {
            rifai_mascherina();
            if (messaggio_.empty() || messaggio_.rfind("MASCHERINA", 0) != 0) messaggio_ = "MASCHERINA PRONTA: " + file_mascherina();
        }
        if (scheda_ == comandi) clic_comandi(c.clic.x, c.clic.y);
        else
            for (std::size_t i = 0; i < voci_.size(); ++i)
                if (voci_[i].scheda == scheda_ && dentro(voci_[i].r)) {
                    scelta_ = static_cast<int>(i);
                    // sul valore, a sinistra indietro e a destra avanti; sul nome, avanti
                    voci_[i].cambia(c.clic.x >= X_VALORE && c.clic.x < (X_VALORE + X_FINE) / 2 ? -1 : 1);
                }
    }
    if (scheda_ == comandi) {
        // la rotella e le frecce scorrono la lista; Invio assegna il tasto alla riga scelta
        const int n = static_cast<int>(righe_comandi().size());
        if (c.clic.tipo == ClicSchermo::Tipo::ingrandisci) riga_ = std::max(riga_ - 3, 0);
        if (c.clic.tipo == ClicSchermo::Tipo::riduci) riga_ = std::min(riga_ + 3, std::max(n - 1, 0));
        if (c.volo.dir_y != 0 && dir_y_ == 0) riga_ = std::clamp(riga_ + (c.volo.dir_y > 0 ? 1 : -1), 0, std::max(n - 1, 0));
        if (riga_ < prima_) prima_ = riga_;
        if (riga_ >= prima_ + RIGHE_VISTE) prima_ = riga_ - RIGHE_VISTE + 1;
        if (c.conferma && n > 0) {
            const auto righe = righe_comandi();
            if (!righe[static_cast<std::size_t>(riga_)].fissa) {
                azione_cattura_ = righe[static_cast<std::size_t>(riga_)].azione;
                inizia_cattura(Cattura::tasto);
            }
        }
    } else {
        // da tastiera: frecce su e giù per scegliere, sinistra e destra per cambiare
        if (c.volo.dir_y != 0 && dir_y_ == 0) {
            const int verso = c.volo.dir_y > 0 ? 1 : -1;
            for (int i = scelta_ + verso; i >= 0 && i < static_cast<int>(voci_.size()); i += verso)
                if (voci_[static_cast<std::size_t>(i)].scheda == scheda_) {
                    scelta_ = i;
                    break;
                }
        }
        if (c.volo.dir_x != 0 && dir_x_ == 0) voci_[static_cast<std::size_t>(scelta_)].cambia(c.volo.dir_x);
    }
    dir_x_ = c.volo.dir_x, dir_y_ = c.volo.dir_y;
    if (o_.tastiera_italiana != prima.tastiera_italiana) rifai_mascherina();
    const bool cambiate = o_.tastiera_italiana != prima.tastiera_italiana || o_.aiuti != prima.aiuti || o_.attesa_aiuto_s != prima.attesa_aiuto_s || o_.uscita_nitida != prima.uscita_nitida || o_.volume != prima.volume ||
                          o_.brandeggio.inverti_mouse != prima.brandeggio.inverti_mouse || o_.brandeggio.conteggi_per_campo != prima.brandeggio.conteggi_per_campo ||
                          o_.brandeggio.pixel_fondo_scala != prima.brandeggio.pixel_fondo_scala || o_.brandeggio.fondo_scala != prima.brandeggio.fondo_scala || o_.brandeggio.lento != prima.brandeggio.lento ||
                          o_.brandeggio.zona_morta != prima.brandeggio.zona_morta || o_.brandeggio.esponente != prima.brandeggio.esponente || o_.brandeggio.passo_campi != prima.brandeggio.passo_campi ||
                          o_.brandeggio.rampa_s != prima.brandeggio.rampa_s;
    if (cambiate) b_ = Brandeggio(o_.brandeggio);
    // la prova: la stessa legge che muove la torretta. Un campo è tutta la larghezza del riquadro, e chi esce rientra dall'altra parte
    const ComandoBrandeggio q = b_.aggiorna(c.brandeggio, dt);
    prova_x_ += q.vel_x * dt + q.passo_x;
    prova_y_ += q.vel_y * dt + q.passo_y;
    prova_x_ = std::remainder(prova_x_, 1.0);
    prova_y_ = std::remainder(prova_y_, 0.75);
    v_prova_ = std::hypot(q.vel_x, q.vel_y);
    return cambiate;
}

}  // namespace prizrak
