#include "opzioni.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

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
    f << "aiuti=" << (aiuti ? 1 : 0) << "\nuscita_nitida=" << (uscita_nitida ? 1 : 0) << "\nattesa_aiuto_s=" << attesa_aiuto_s << "\nvolume=" << volume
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
        {"TORRETTA", "MOUSE A SFERA", "NORMALE: LA MIRA VA DOVE VA IL MOUSE. INVERTITO: SI AFFERRA IL TERRENO E SI TRASCINA, AL CONTRARIO.", [&, si_no] { return si_no(o_.brandeggio.inverti_mouse, "INVERTITO", "NORMALE"); }, interruttore(r.inverti_mouse)},
        {"", "SENSIBILITÀ DELLA SFERA", "QUANTO MOUSE PER UN CAMPO DELL'IMMAGINE. MENO CONTEGGI, PIÙ VELOCE.", [&] { return numero(o_.brandeggio.conteggi_per_campo, 0); }, scala(r.conteggi_per_campo, {100, 200, 300, 400, 600, 800, 1200, 1600})},
        {"", "MOUSE A LEVA", "COL DESTRO TENUTO: QUANTI PIXEL DAL PUNTO DI PRESSIONE FANNO IL PIENO COMANDO.", [&] { return numero(o_.brandeggio.pixel_fondo_scala, 0) + " PX"; }, scala(r.pixel_fondo_scala, {20, 40, 60, 80, 120, 160, 240})},
        {"", "VELOCITÀ MASSIMA", "CAMPI AL SECONDO A PIENO COMANDO. I LIMITI DELLA TORRETTA RESTANO QUELLI VERI.", [&] { return numero(o_.brandeggio.fondo_scala, 2); }, scala(r.fondo_scala, {0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 3.0})},
        {"", "TASTO LENTO", "LA VELOCITÀ COL TASTO LENTO TENUTO, IN CAMPI AL SECONDO.", [&] { return numero(o_.brandeggio.lento, 2); }, scala(r.lento, {0.05, 0.1, 0.25, 0.5})},
        {"", "ZONA MORTA", "ASSI ANALOGICI: QUANTA DEFLESSIONE NON CONTA. PIÙ ALTA, UNO STICK CONSUMATO NON FA DERIVARE LA MIRA.", [&] { return numero(o_.brandeggio.zona_morta, 2); }, scala(r.zona_morta, {0.0, 0.02, 0.04, 0.06, 0.1, 0.15, 0.2, 0.3})},
        {"", "CURVA", "ASSI ANALOGICI: PIÙ ALTA, PIÙ FINE AL CENTRO E PIÙ BRUSCA IN FONDO. A 1 È UNA RETTA.", [&] { return numero(o_.brandeggio.esponente, 1); }, scala(r.esponente, {1.0, 1.5, 2.0, 2.5, 3.0, 4.0})},
        {"", "TOCCO DEL TASTO", "UN TOCCO BREVE DEL TASTIERINO O DEL CAPPELLO: QUANTI CAMPI.", [&] { return "1/" + std::to_string(static_cast<int>(std::lround(1.0 / o_.brandeggio.passo_campi))); }, scala(r.passo_campi, {1.0 / 64, 1.0 / 32, 1.0 / 16, 1.0 / 8, 1.0 / 4})},
        {"", "RAMPA DEL TASTO", "TENENDO IL TASTO, IN QUANTI SECONDI SI ARRIVA ALLA VELOCITÀ PIENA.", [&] { return numero(o_.brandeggio.rampa_s, 1) + " S"; }, scala(r.rampa_s, {0.3, 0.6, 1.2, 2.4, 4.8})},
    };
    int y = 76;
    for (Voce& v : voci_) {
        if (!v.sezione.empty()) y += 16;
        v.r = {66, y, X_FINE - 66, 17};
        y += 17;
    }
}

int PaginaOpzioni::sotto_il_puntatore() const {
    for (std::size_t i = 0; i < voci_.size(); ++i) {
        const Rettangolo& q = voci_[i].r;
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
    const auto dentro = [&](const Rettangolo& q) { return c.clic.x >= q.x && c.clic.y >= q.y && c.clic.x < q.x + q.w && c.clic.y < q.y + q.h; };
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        if (dentro(TORNA)) chiudi_ = true;
        if (dentro(SERIE)) o_ = serie_;
        for (std::size_t i = 0; i < voci_.size(); ++i)
            if (dentro(voci_[i].r)) {
                scelta_ = static_cast<int>(i);
                // sul valore, a sinistra indietro e a destra avanti; sul nome, avanti
                voci_[i].cambia(c.clic.x >= X_VALORE && c.clic.x < (X_VALORE + X_FINE) / 2 ? -1 : 1);
            }
    }
    // da tastiera: frecce su e giù per scegliere, sinistra e destra per cambiare
    if (c.volo.dir_y != 0 && dir_y_ == 0) scelta_ = std::clamp(scelta_ + (c.volo.dir_y > 0 ? -1 : 1), 0, static_cast<int>(voci_.size()) - 1);
    if (c.volo.dir_x != 0 && dir_x_ == 0) voci_[static_cast<std::size_t>(scelta_)].cambia(c.volo.dir_x);
    dir_x_ = c.volo.dir_x, dir_y_ = c.volo.dir_y;
    const bool cambiate = o_.aiuti != prima.aiuti || o_.attesa_aiuto_s != prima.attesa_aiuto_s || o_.uscita_nitida != prima.uscita_nitida || o_.volume != prima.volume ||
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
