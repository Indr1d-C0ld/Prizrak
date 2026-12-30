#include "opzioni.hpp"

#include "grafica/schermo.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "libretto.hpp"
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
        if (k == "cartoncini" && leggi_numero(t, 0, 1, v)) o.cartoncini = v != 0.0;   // 1.14.0
        if (k == "segno_in_volo" && leggi_numero(t, 0, 1, v)) o.segno_in_volo = v != 0.0;
        if (k == "uscita_nitida" && leggi_numero(t, 0, 1, v)) o.uscita_nitida = v != 0.0;
        if (k == "tastiera_italiana" && leggi_numero(t, 0, 1, v)) o.tastiera_italiana = v != 0.0;
        if (k == "nome_automatico_ricognizione" && leggi_numero(t, 0, 1, v)) o.nome_automatico_ricognizione = v != 0.0;   // 1.5.0
        if (k == "volume_generale" && leggi_numero(t, 0, 10, v)) o.volume_generale = static_cast<int>(v);
        if (k == "volume_effetti" && leggi_numero(t, 0, 10, v)) o.volume_effetti = static_cast<int>(v);
        if (k == "tono_hz") leggi_numero(t, 300.0, 3000.0, o.tono_hz);
        // fino alla 1.7.0 `scala_finestra` contava volte 640 × 480: presa alla lettera, a 960 × 540 darebbe una finestra più larga di metà
        if (k == "scala_finestra" && leggi_numero(t, 1, 6, v)) o.scala_640 = static_cast<int>(v);
        if (k == "scala_finestra_960" && leggi_numero(t, 0, SCALA_MASSIMA, v)) o.scala_finestra = static_cast<int>(v);
        if (k == "sfumata_chiesta" && leggi_numero(t, 0, 1, v)) o.sfumata_chiesta = v != 0.0;
        if (k == "schermo_intero" && leggi_numero(t, 0, 1, v)) o.schermo_intero = v != 0.0;
        if (k == "libretto") o.libretto = numero_valido(t) ? t : std::string{};   // 1.9.0: un valore storto vale come se mancasse
        if (k == "vsync" && leggi_numero(t, 0, 1, v)) o.vsync = v != 0.0;
        if (k == "gamma") leggi_numero(t, 0.4, 2.5, o.gamma);
        if (k == "g_pixel_per_cella") leggi_numero(t, 2.0, 40.0, o.grafica.pixel_per_cella);
        if (k == "g_dettaglio_mondo") leggi_numero(t, 0.1, 4.0, o.grafica.dettaglio_mondo);
        if (k == "g_ombre_modelli" && leggi_numero(t, 0, 1, v)) o.grafica.ombre_modelli = v != 0.0;
        if (k == "g_ombre_rilievo" && leggi_numero(t, 0, 1, v)) o.grafica.ombre_rilievo = v != 0.0;
        if (k == "g_riflessi" && leggi_numero(t, 0, 1, v)) o.grafica.riflessi = v != 0.0;
        if (k == "g_nubi_piene" && leggi_numero(t, 0, 1, v)) o.grafica.nubi_piene = v != 0.0;
        if (k == "g_bordo_casco" && leggi_numero(t, 0, 1, v)) o.grafica.bordo_casco = v != 0.0;
        if (k == "g_pioggia_vetro" && leggi_numero(t, 0, 1, v)) o.grafica.pioggia_vetro = v != 0.0;
        if (k == "g_fps" && leggi_numero(t, 0, 1, v)) o.grafica.fps = v != 0.0;
        if (k == "voci_radio" && leggi_numero(t, 0, 1, v)) o.voci_radio = v != 0.0;
        if (k == "musica" && leggi_numero(t, 0, 1, v)) o.musica = v != 0.0;
        if (k == "volume_musica" && leggi_numero(t, 0, 10, v)) o.volume_musica = static_cast<int>(v);
        if (k == "scheda_musica" && leggi_numero(t, 0, 1, v)) o.scheda_musica = static_cast<int>(v);
        OpzioniImmagine& im = o.grafica.immagine;
        if (k == "i_bordi_lisci" && leggi_numero(t, 0, 1, v)) im.bordi_lisci = v != 0.0;
        if (k == "i_tubo" && leggi_numero(t, 0, OpzioniImmagine::N_TUBI - 1, v)) im.tubo = static_cast<int>(v);
        if (k == "i_maschera_tipo" && leggi_numero(t, 0, OpzioniImmagine::N_MASCHERE - 1, v)) im.maschera_tipo = static_cast<int>(v);
        if (k == "i_fosfori" && leggi_numero(t, 0, OpzioniImmagine::N_FOSFORI - 1, v)) im.fosfori = static_cast<int>(v);
        if (k == "i_righe") leggi_numero(t, 0.0, 1.0, im.righe);
        if (k == "i_maschera") leggi_numero(t, 0.0, 1.0, im.maschera);
        if (k == "i_curvatura") leggi_numero(t, 0.0, 1.0, im.curvatura);
        if (k == "i_bagliore") leggi_numero(t, 0.0, 1.0, im.bagliore);
        if (k == "i_persistenza") leggi_numero(t, 0.0, 1.0, im.persistenza);
        if (k == "i_sbavatura") leggi_numero(t, 0.0, 1.0, im.sbavatura);
        if (k == "i_convergenza") leggi_numero(t, 0.0, 1.0, im.convergenza);
        if (k == "i_vignetta") leggi_numero(t, 0.0, 1.0, im.vignetta);
        if (k == "i_rumore") leggi_numero(t, 0.0, 1.0, im.rumore);
        if (k == "i_instabilita") leggi_numero(t, 0.0, 1.0, im.instabilita);
        o.regole.leggi_riga(k, t);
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
    f << "aiuti=" << (aiuti ? 1 : 0) << "\nuscita_nitida=" << (uscita_nitida ? 1 : 0) << "\ntastiera_italiana=" << (tastiera_italiana ? 1 : 0)
      << "\nnome_automatico_ricognizione=" << (nome_automatico_ricognizione ? 1 : 0) << "\nattesa_aiuto_s=" << attesa_aiuto_s << "\nvolume=" << volume
      << "\ninverti_mouse=" << (brandeggio.inverti_mouse ? 1 : 0) << "\nconteggi_per_campo=" << brandeggio.conteggi_per_campo << "\npixel_fondo_scala=" << brandeggio.pixel_fondo_scala
      << "\nfondo_scala=" << brandeggio.fondo_scala << "\nlento=" << brandeggio.lento << "\nzona_morta=" << brandeggio.zona_morta << "\nesponente=" << brandeggio.esponente
      << "\npasso_campi=" << brandeggio.passo_campi << "\nrampa_s=" << brandeggio.rampa_s << "\nvolume_effetti=" << volume_effetti << "\nvolume_generale=" << volume_generale << "\ntono_hz=" << tono_hz << "\nscala_finestra=" << scala_640 << "\nscala_finestra_960=" << scala_finestra << "\nsfumata_chiesta=" << sfumata_chiesta
      << "\nschermo_intero=" << schermo_intero << "\nvsync=" << vsync << "\ngamma=" << gamma << "\ng_pixel_per_cella=" << grafica.pixel_per_cella << "\ng_dettaglio_mondo=" << grafica.dettaglio_mondo
      << "\ng_ombre_modelli=" << grafica.ombre_modelli << "\ng_ombre_rilievo=" << grafica.ombre_rilievo << "\ng_nubi_piene=" << grafica.nubi_piene << "\ng_bordo_casco=" << grafica.bordo_casco << "\ng_riflessi=" << grafica.riflessi << "\ng_pioggia_vetro=" << grafica.pioggia_vetro << "\ng_fps=" << grafica.fps << "\nvoci_radio=" << voci_radio << "\nmusica=" << musica << "\nvolume_musica=" << volume_musica << "\nscheda_musica=" << scheda_musica << '\n'
      << "i_bordi_lisci=" << grafica.immagine.bordi_lisci << "\ni_tubo=" << grafica.immagine.tubo << "\ni_maschera_tipo=" << grafica.immagine.maschera_tipo << "\ni_fosfori=" << grafica.immagine.fosfori
      << "\ni_righe=" << grafica.immagine.righe << "\ni_maschera=" << grafica.immagine.maschera << "\ni_curvatura=" << grafica.immagine.curvatura << "\ni_bagliore=" << grafica.immagine.bagliore
      << "\ni_persistenza=" << grafica.immagine.persistenza << "\ni_sbavatura=" << grafica.immagine.sbavatura << "\ni_convergenza=" << grafica.immagine.convergenza << "\ni_vignetta=" << grafica.immagine.vignetta
      << "\ni_rumore=" << grafica.immagine.rumore << "\ni_instabilita=" << grafica.immagine.instabilita << '\n'
      << "cartoncini=" << cartoncini << "\nsegno_in_volo=" << segno_in_volo << '\n'
      << (numero_valido(libretto) ? "libretto=" + libretto + "\n" : std::string{})
      << regole.in_testo();
}

bool Opzioni::scrivi_libretto(const std::string& percorso, const std::string& numero) {
    if (!numero_valido(numero)) return false;
    std::string testo;
    {
        std::ifstream f(percorso);
        for (std::string r; std::getline(f, r);)
            if (r.rfind("libretto=", 0) != 0) testo += r + "\n";
    }
    std::error_code e;
    const std::filesystem::path p(percorso), provvisorio(percorso + ".nuovo");
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), e);
    {
        std::ofstream f(provvisorio);
        f << testo << "libretto=" << numero << '\n';
        f.close();
        if (!f) {
            std::filesystem::remove(provvisorio, e);
            return false;
        }
    }
    std::filesystem::rename(provvisorio, p, e);   // o tutto il file, o quello di prima
    return !e;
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
        {"SONORO", "MORSE DELL'ARK", "IL VOLUME DEL RADIOFARO IN CUFFIA. LA RADIO HA LA SUA MANOPOLA SUL PANNELLO.", [&] { return std::to_string(o_.volume); }, [&](int verso) { o_.volume = std::clamp(o_.volume + verso, 0, 10); }},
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
    for (Voce& v : voci_)
        if (v.nome == "USCITA") v.sezione = "FINESTRA", v.scheda = grafica;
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
    // Grafica, sonoro, e le regole del volo: un aiuto per scrivere meno
    const auto interr = [this, si_no](Scheda sc, const char* sez, const char* nome, const char* desc, bool& campo, const char* si = "SÌ", const char* no = "NO") {
        Voce v{sez, nome, desc, [&campo, si, no, si_no] { return si_no(campo, si, no); }, [&campo](int) { campo = !campo; }, sc};
        voci_.push_back(std::move(v));
    };
    const auto lista = [this](Scheda sc, const char* sez, const char* nome, const char* desc, double& campo, std::vector<double> valori, int cifre, const char* unita = "") {
        Voce v{sez, nome, desc, [&campo, cifre, unita] { return numero(campo, cifre) + unita; }, [&campo, valori = std::move(valori)](int verso) { passo_lista(campo, valori, verso); }, sc};
        voci_.push_back(std::move(v));
    };
    const auto intero = [this](Scheda sc, const char* sez, const char* nome, const std::string& desc, int& campo, int min, int max) {
        Voce v{sez, nome, desc, [&campo] { return std::to_string(campo); }, [&campo, min, max](int verso) { campo = std::clamp(campo + verso, min, max); }, sc};
        voci_.push_back(std::move(v));
    };
    // generale: il sonoro
    intero(generale, "", "VOLUME GENERALE", "TUTTI I SUONI.", o_.volume_generale, 0, 10);
    intero(generale, "", "VOLUME EFFETTI", "MOTORE, VENTO, INTERRUTTORI, CARRELLO, SCOPPI.", o_.volume_effetti, 0, 10);
    interr(generale, "", "VOCI DELLA RADIO", "IN ONDA: RUSSO I NOSTRI, TEDESCO ALL'EST, INGLESE ALL'OVEST; LA STRISCIA RESTA IN ITALIANO. SPENTE: UN BORBOTTIO.", o_.voci_radio, "ACCESE", "SPENTE");
    lista(generale, "", "ALTEZZA DEL MORSE", "IL TONO DEL RADIOFARO, IN HERTZ. QUELLO VERO DELL'ARK È 1020.", o_.tono_hz, {600.0, 800.0, 1020.0, 1200.0, 1500.0}, 0, " HZ");
    interr(generale, "MISSIONE", "FINE DELLA MISSIONE", "FERMO SULLA PISTA: BISOGNA ATTERRARE. ALL'ULTIMO PUNTO: LA MISSIONE FINISCE LÀ, IN VOLO. VALE DAL PROSSIMO DECOLLO.", o_.regole.fine_al_punto, "ALL'ULTIMO PUNTO", "SULLA PISTA");
    interr(generale, "", "PARTENZA", "DALLA BASE: DECOLLI DALLA SOSNA. IN VOLO: GIÀ IN ARIA, COL CARRELLO SU. VALE DAL PROSSIMO DECOLLO.", o_.regole.partenza_in_volo, "IN VOLO", "DALLA BASE");
    // 1.3.0 (nodo 107, decisione C8): l'assistenza dichiarata «nome automatico». Non rende il volo non standard: cambia ciò che si legge, non il volo
    interr(generale, "", "NOME DEL BERSAGLIO", "ASSISTENZA. AUTOMATICO: TORRETTA E HUD DANNO IL NOME DALLA LISTA. DICHIARATO: SOLO CIÒ CHE LA FISICA PERMETTE, RILEVATO O LA CLASSE; IL TIPO LO DICHIARATE SULLA PAGINA FASC. IL DEBRIEFING LA SEGNA. VALE DAL PROSSIMO DECOLLO.",
           o_.regole.nome_automatico, "AUTOMATICO", "DICHIARATO");
    // 1.5.0 (nodo 109, decisione C8): la stessa assistenza nelle missioni di ricognizione, dove è spenta di serie
    interr(generale, "", "NOME IN RICOGNIZIONE", "ASSISTENZA, NELLE MISSIONI DI RICOGNIZIONE. DI SERIE DICHIARATO: L'IDENTIFICAZIONE LA DICHIARA IL PILOTA. AUTOMATICO: COME NELLE ALTRE MISSIONI. IL DEBRIEFING LA SEGNA. VALE DAL PROSSIMO DECOLLO.",
           o_.nome_automatico_ricognizione, "AUTOMATICO", "DICHIARATO");
    voci_.back().scheda = torretta, voci_.back().sezione = "RICOGNIZIONE";   // la scheda GENERALE è piena: sta con la torretta, che dà il nome
    // 1.4.0 (nodo 108, docs/05 §12): l'assistenza dichiarata «fascicolo senza errori». Come il nome automatico, non rende il volo non standard
    interr(generale, "", "FASCICOLO SENZA ERRORI", "ASSISTENZA. SÌ: IL FASCICOLO DEL BERSAGLIO NON HA GLI ERRORI DAL SEME (IL MOBILE SPOSTATO, L'ESCA, LA DIFESA NON SEGNATA, LE COORDINATE, LO SCHIZZO). IL DEBRIEFING LA SEGNA. VALE DAL PROSSIMO DECOLLO.",
           o_.regole.fascicolo_esatto);
    interr(generale, "MUSICA", "MUSICA", "SCRITTA PER IL GIOCO. ANCHE CON ALT+M, IN OGNI MOMENTO.", o_.musica, "ACCESA", "SPENTA");
    intero(generale, "", "VOLUME MUSICA", "NON TOCCA I SUONI NÉ LA RADIO.", o_.volume_musica, 0, 10);
    voci_.push_back({"", "SCHEDA SONORA", "LO STESSO SPARTITO SU DUE SUONI DELL'EPOCA: I CAMPIONI E IL RIVERBERO DI UN ROLAND MT-32, O LA FM DI UNA SOUND BLASTER. SONO IMITAZIONI NOSTRE.",
                     [this] { return std::string(o_.scheda_musica == 0 ? "ROLAND MT-32" : "SOUND BLASTER"); }, [this](int) { o_.scheda_musica = 1 - o_.scheda_musica; }});
    voci_.push_back({"MASCHERINA", "SCRITTE DELLA TASTIERA", "LA MASCHERINA DA STAMPARE SCRIVE I TASTI COME SU QUESTA TASTIERA. I COMANDI RESTANO PER POSIZIONE FISICA.", [&, si_no] { return si_no(o_.tastiera_italiana, "ITALIANA", "AMERICANA"); }, interruttore(o_.tastiera_italiana)});
    // grafica
    voci_.push_back({"", "SCALA DELLA FINESTRA", "QUANTE VOLTE SI INGRANDISCE LA TELA DI " + std::to_string(LARGHEZZA_TELA) + " PER " + std::to_string(ALTEZZA_TELA) + ": A 2 LA FINESTRA È DI " + std::to_string(2 * LARGHEZZA_TELA) + " PER " + std::to_string(2 * ALTEZZA_TELA) + ". LA PIÙ GRANDE: QUANTE CE NE STANNO SULLO SCHERMO. A SCHERMO INTERO NON CONTA.",
                     [this] { return o_.scala_finestra == 0 ? std::string("LA PIÙ GRANDE") : std::to_string(o_.scala_finestra); },
                     [this](int verso) { o_.scala_finestra = std::clamp(o_.scala_finestra + verso, 0, SCALA_MASSIMA); }, grafica});
    interr(grafica, "", "SCHERMO INTERO", "TUTTO LO SCHERMO, CON LE BANDE SE NON È UN MULTIPLO.", o_.schermo_intero);
    interr(grafica, "", "ATTESA DEL MONITOR", "IL DISEGNO ASPETTA IL MONITOR: NIENTE STRAPPI. SPENTA, PIÙ IMMAGINI AL SECONDO.", o_.vsync, "ACCESA", "SPENTA");
    lista(grafica, "", "LUMINOSITÀ", "SOPRA 1 PIÙ CHIARO, UTILE DI NOTTE CON UN MONITOR SCURO. A 1 I COLORI DEL GIOCO.", o_.gamma, {0.7, 0.85, 1.0, 1.15, 1.3, 1.5, 1.8}, 2);
    lista(grafica, "DETTAGLIO", "TERRENO", "PIXEL PER CELLA PRIMA DI PASSARE A UNA MAGLIA PIÙ LARGA: MENO È, PIÙ TRIANGOLI DA LONTANO E PIÙ LAVORO.", o_.grafica.pixel_per_cella, {5.0, 7.0, 10.0, 14.0, 20.0}, 0, " PX");
    lista(grafica, "", "MONDO", "QUANTI MODELLI E FIN DOVE: CASE, MEZZI, TRALICCI. 1 È IL DI SERIE. CONTA PIÙ DI TUTTO SOPRA LE CITTÀ.", o_.grafica.dettaglio_mondo, {0.5, 0.75, 1.0, 1.5, 2.0}, 2);
    interr(grafica, "", "OMBRE DEI MODELLI", "LE OMBRE SUL SUOLO DI CASE E MEZZI.", o_.grafica.ombre_modelli);
    interr(grafica, "", "OMBRE DEL RILIEVO", "LE OMBRE LUNGHE DI VALLI E COLLINE COL SOLE BASSO.", o_.grafica.ombre_rilievo);
    interr(grafica, "", "DETTAGLIO DELLE NUBI", "PIENO: I CUMULI COL VOLUME, LA CIMA AL SOLE E LA BASE IN OMBRA. SEMPLICE: PIATTI, COSTA MENO. I TEMPORALI HANNO SEMPRE IL LORO VOLUME.", o_.grafica.nubi_piene, "PIENO", "SEMPLICE");
    interr(grafica, "", "BORDO DEL CASCO", "IL CASCO CHE SI VEDE AGLI ANGOLI ALTI DEL VETRO. SOLO ASPETTO.", o_.grafica.bordo_casco);
    interr(grafica, "", "RIFLESSI SUL VETRO", "GLI MFD ACCESI CHE SI RIFLETTONO SUL TETTUCCIO.", o_.grafica.riflessi);
    interr(grafica, "", "PIOGGIA SUL VETRO", "LE RIGHE D'ACQUA SUL TETTUCCIO.", o_.grafica.pioggia_vetro);
    interr(grafica, "", "IMMAGINI AL SECONDO", "LA RIGA IN ALTO COI F/S E I TEMPI DEL DISEGNO.", o_.grafica.fps);
    // 1.14.0: gli obiettivi. Valgono subito, e non toccano né il volo né il nastro
    interr(grafica, "OBIETTIVI", "CARTONCINI AL DEBRIEFING", "LE SPILLE APPENA PRESE, POSATE SUL TAVOLO ACCANTO AL SOMMARIO. SPENTI: C'È IL LIBRETTO CHIUSO, E SI TROVANO LÀ.", o_.cartoncini, "ACCESI", "SPENTI");
    interr(grafica, "", "SEGNO IN VOLO", "UN CARTELLINO DI QUATTRO SECONDI IN ALTO A DESTRA QUANDO UN OBIETTIVO SAREBBE PRESO SE IL VOLO FINISSE COSÌ. MUTO, MAI SOTTO MINACCIA NÉ A BASSA QUOTA, E SOLO DA QUEL CHE IL PILOTA PUÒ SAPERE.", o_.segno_in_volo, "ACCESO", "SPENTO");
    // l'immagine: i bordi e il tubo. Si vede subito, su questa stessa pagina
    {
        OpzioniImmagine& im = o_.grafica.immagine;
        voci_.push_back({"BORDI", "SCALETTATURA", "LISCI: DIETRO OGNI GRADINO LA LINEA VERA, IL RESTO DELL'IMMAGINE RESTA COM'È. ANNI 90: I PIXEL NUDI, COME ALLORA.",
                         [&im] { return std::string(im.bordi_lisci ? "BORDI LISCI" : "ANNI 90"); }, [&im](int) { im.bordi_lisci = !im.bordi_lisci; }, immagine});
        voci_.push_back({"TUBO", "SCHERMO", "UN MONITOR O UN TELEVISORE DELL'EPOCA, GIÀ REGOLATO. NESSUNO: L'IMMAGINE PULITA. TOCCANDO UNA RIGA SOTTO DIVENTA A MANO.",
                         [&im] { static constexpr const char* N[OpzioniImmagine::N_TUBI] = {"NESSUNO", "MONITOR VGA", "MONITOR SVGA", "TV DA CAVO", "TV D'ANTENNA", "FOSFORI VERDI", "FOSFORI AMBRA", "A MANO"}; return std::string(N[std::clamp(im.tubo, 0, OpzioniImmagine::N_TUBI - 1)]); },
                         [&im](int verso) { im.scegli_tubo((im.tubo + verso + OpzioniImmagine::N_TUBI) % OpzioniImmagine::N_TUBI); }, immagine});
        const auto forza = [&](const char* sez, const char* nome, const char* desc, double& campo) {
            voci_.push_back({sez, nome, desc, [&campo] { return numero(campo * 100.0, 0) + " %"; },
                             [&im, &campo](int verso) { campo = std::clamp(std::round(campo * 10.0 + verso) / 10.0, 0.0, 1.0); im.tubo = OpzioniImmagine::a_mano; }, immagine});
        };
        forza("A MANO", "RIGHE DI SCANSIONE", "IL BUIO FRA UNA RIGA E L'ALTRA DEL CANNONE.", im.righe);
        forza("", "MASCHERA", "I PUNTI ROSSI, VERDI E BLU DEL VETRO. SI VEDE MEGLIO CON LA FINESTRA GRANDE.", im.maschera);
        voci_.push_back({"", "TIPO DI MASCHERA", "GRIGLIA: A STRISCE, COME I TRINITRON. TRIADI: A PUNTI, COME I MONITOR. FESSURE: COME I TELEVISORI.",
                         [&im] { static constexpr const char* N[OpzioniImmagine::N_MASCHERE] = {"GRIGLIA", "TRIADI", "FESSURE"}; return std::string(N[std::clamp(im.maschera_tipo, 0, OpzioniImmagine::N_MASCHERE - 1)]); },
                         [&im](int verso) { im.maschera_tipo = (im.maschera_tipo + verso + OpzioniImmagine::N_MASCHERE) % OpzioniImmagine::N_MASCHERE; im.tubo = OpzioniImmagine::a_mano; }, immagine});
        forza("", "CURVATURA", "IL VETRO BOMBATO DEL TUBO, CON GLI ANGOLI TONDI. IL PUNTATORE LA SEGUE.", im.curvatura);
        forza("", "BAGLIORE", "LA LUCE DEI CHIARI CHE SI SPANDE NEL VETRO.", im.bagliore);
        forza("", "PERSISTENZA DEL FOSFORO", "QUEL CHE SI MUOVE LASCIA UNA SCIA CHE SI SPEGNE.", im.persistenza);
        forza("", "SBAVATURA DEL COLORE", "IL SEGNALE COMPOSITO: IL COLORE ESCE DAI BORDI, E DOVE L'IMMAGINE CAMBIA IN FRETTA SI TINGE.", im.sbavatura);
        forza("", "CONVERGENZA", "I TRE CANNONI NON PROPRIO ALLINEATI: ORLI ROSSI E BLU.", im.convergenza);
        forza("", "VIGNETTA", "GLI ANGOLI PIÙ SCURI DEL CENTRO.", im.vignetta);
        forza("", "RUMORE", "LA NEVE DEL SEGNALE DEBOLE.", im.rumore);
        forza("", "INSTABILITÀ", "LE RIGHE TREMANO, E OGNI TANTO UNA FASCIA SCORRE.", im.instabilita);
        voci_.push_back({"", "FOSFORI", "A COLORI, O IL MONITOR MONOCROMATICO DA UFFICIO.",
                         [&im] { static constexpr const char* N[OpzioniImmagine::N_FOSFORI] = {"A COLORI", "VERDI", "AMBRA", "BIANCHI"}; return std::string(N[std::clamp(im.fosfori, 0, OpzioniImmagine::N_FOSFORI - 1)]); },
                         [&im](int verso) { im.fosfori = (im.fosfori + verso + OpzioniImmagine::N_FOSFORI) % OpzioniImmagine::N_FOSFORI; im.tubo = OpzioniImmagine::a_mano; }, immagine});
    }
    // il volo
    RegoleVolo& g = o_.regole;
    lista(volo, "MOTORI E AERODINAMICA", "SPINTA", "MOLTIPLICA LA SPINTA VERA DEI MOTORI. VALE DAL PROSSIMO DECOLLO.", g.spinta, {0.8, 0.9, 1.0, 1.1, 1.25, 1.5, 2.0}, 2);
    lista(volo, "", "RESISTENZA", "MOLTIPLICA LA RESISTENZA DI BASE. VALE DAL PROSSIMO DECOLLO.", g.resistenza, {0.5, 0.75, 1.0, 1.25, 1.5}, 2);
    lista(volo, "", "CONSUMO", "MOLTIPLICA IL CONSUMO DI CARBURANTE. A ZERO NON FINISCE MAI. VALE DAL PROSSIMO DECOLLO.", g.consumo, {0.0, 0.25, 0.5, 1.0, 1.5, 2.0}, 2);
    lista(volo, "LIMITI DEL FLY-BY-WIRE", "FATTORE DI CARICO", "QUANTI G CONCEDE IL FLY-BY-WIRE. QUELLI VERI SONO 7. VALE DAL PROSSIMO DECOLLO.", g.nz_max, {5.0, 6.0, 7.0, 8.0, 9.0, 12.0}, 0, " G");
    lista(volo, "", "INCIDENZA", "L'INCIDENZA MASSIMA. QUELLA VERA È 24 GRADI. VALE DAL PROSSIMO DECOLLO.", g.alfa_max, {15.0, 20.0, 24.0, 30.0, 40.0}, 0, " GR");
    voci_.push_back({"DANNI", "DANNI AL PRIZRAK", "VERI; OPPURE I COLPI ROMPONO MA NON TI ABBATTONO; OPPURE NIENTE. VALE DAL PROSSIMO DECOLLO.",
                     [&g] { return std::string(g.danni == 0 ? "VERI" : g.danni == 1 ? "NON ABBATTONO" : "NESSUNO"); }, [&g](int verso) { g.danni = std::clamp(g.danni + verso, 0, 2); }, volo});
    voci_.push_back({"STRUTTURA", "PRESET", "REALISTICA: CARICHI, CRICCHE, FLUTTER E FATICA VERI, SEMPRE COL SINTOMO PRIMA. INDULGENTE: MARGINI PIÙ LARGHI, PIÙ PREAVVISO. INDISTRUTTIBILE: NON SI ROMPE. VALE DAL PROSSIMO DECOLLO.",
                     [&g] { return std::string(g.struttura == 0 ? "REALISTICA" : g.struttura == 1 ? "INDULGENTE" : "INDISTRUTTIBILE"); }, [&g](int verso) { g.struttura = std::clamp(g.struttura + verso, 0, 2); }, volo});
    lista(volo, "", "RESISTENZA", "MOLTIPLICA QUANTO REGGE AL CARICO. REGOLAZIONE FINE, SOPRA IL PRESET. VALE DAL PROSSIMO DECOLLO.", g.resistenza_struttura, {0.75, 1.0, 1.25, 1.5, 2.0}, 1);
    lista(volo, "", "CRICCHE", "MOLTIPLICA QUANTO IN FRETTA CRESCE UNA CRICCA. VALE DAL PROSSIMO DECOLLO.", g.velocita_cricche, {0.0, 0.5, 1.0, 2.0}, 2);
    lista(volo, "", "MARGINE AL FLUTTER", "MOLTIPLICA LA PRESSIONE A CUI COMINCIA. VALE DAL PROSSIMO DECOLLO.", g.margine_flutter, {0.75, 1.0, 1.25, 1.5, 2.0}, 1);
    lista(volo, "", "FATICA", "MOLTIPLICA QUANTO CONSUMA OGNI TIRATA. SI VEDE SULLA SCHEDA. VALE DAL PROSSIMO DECOLLO.", g.fatica, {0.0, 0.5, 1.0, 2.0, 5.0}, 2);
    {
        Voce v{"", "CORPO DEL PILOTA", "VERO: I G E LA QUOTA STRINGONO LA VISTA E FANNO SVENIRE. SOLO LA VISTA: MAI SVENUTO. VALE DAL PROSSIMO DECOLLO.",
               [&f = g.fisiologia] { static constexpr const char* N[3] = {"VERO", "SOLO LA VISTA", "SPENTO"}; return std::string(N[std::clamp(f, 0, 2)]); },
               [&f = g.fisiologia](int verso) { f = std::clamp(f + verso, 0, 2); }, volo};
        voci_.push_back(std::move(v));
    }
    interr(volo, "", "MOTORI E SERBATOI A STADI", "OLIO, CUSCINETTI, POMPAGGI, ARIETE IDRAULICO, FUOCO E VAPORI. SPENTI: UN COLPO ROMPE E BASTA. VALE DAL PROSSIMO DECOLLO.", g.motori_stadi, "ACCESI", "SPENTI");
    interr(volo, "", "SCHIANTI", "SPENTI, IL SUOLO TI REGGE E GLI OSTACOLI NON CI SONO. VALE DAL PROSSIMO DECOLLO.", g.schianto, "ACCESI", "SPENTI");
    interr(volo, "", "GUASTI ALL'AVIONICA", "LE SCHEGGE PRENDONO ANCHE GLI APPARATI. VALE DAL PROSSIMO DECOLLO.", g.guasti_avionica, "ACCESI", "SPENTI");
    // 0.90.1 (R6-A): il livello indulgente del contatto col cestello. Va sul nastro, e il debriefing dice che il volo non è standard
    interr(volo, "", "CONTATTO COL CESTELLO", "VERO: PRESA DI 0,3 M, CHIUSURA FRA 0,7 E 2,5 M/S. INDULGENTE: PRESA DOPPIA, CHIUSURA FRA 0,4 E 3,5 M/S. VALE DAL PROSSIMO DECOLLO.",
           g.rifornimento_aiuto, "INDULGENTE", "VERO");
    // il tempo, la difesa, il mondo
    interr(mondo, "TEMPO", "VENTO", "IL VENTO SPOSTA L'AEREO E PIEGA IL FUMO. VALE DAL PROSSIMO DECOLLO.", g.vento);
    lista(mondo, "", "TURBOLENZA", "MOLTIPLICA GLI SCOSSONI. VALE DAL PROSSIMO DECOLLO.", g.turbolenza, {0.0, 0.5, 1.0, 1.5, 2.0}, 1);
    interr(mondo, "", "TEMPORALI", "LE CELLE, COI LORO SCOSSONI E LA GRANDINE. VALE DAL PROSSIMO DECOLLO.", g.temporali);
    interr(mondo, "", "GHIACCIO", "NELLE NUBI FREDDE: RESISTENZA, MENO SPINTA, ANEMOMETRO CHE RITARDA. VALE DAL PROSSIMO DECOLLO.", g.ghiaccio);
    interr(mondo, "", "APPANNAMENTO", "IL VETRO CHE SI BAGNA SCENDENDO IN ARIA UMIDA. VALE DAL PROSSIMO DECOLLO.", g.appannamento);
    interr(mondo, "", "SCIE DI CONDENSAZIONE", "IN QUOTA TI FANNO VEDERE DA LONTANO. VALE DAL PROSSIMO DECOLLO.", g.scie);
    lista(mondo, "DIFESA", "FIRMA RADAR", "MOLTIPLICA QUANTO SEI GRANDE PER I RADAR. VALE DAL PROSSIMO DECOLLO.", g.firma, {0.25, 0.5, 1.0, 2.0, 4.0, 10.0}, 2);
    lista(mondo, "", "TEMPO DI ALLERTA", "MOLTIPLICA QUANTO CI METTE UNA BATTERIA A METTERSI IN ALLERTA. VALE DAL PROSSIMO DECOLLO.", g.allerta, {0.5, 1.0, 2.0, 4.0}, 1);
    interr(mondo, "", "TUTTE LE BATTERIE", "ACCESE ANCHE LE BATTERIE VICINE, CHE LA MISSIONE TIENE SPENTE. MOLTO PIÙ DURO. VALE DAL PROSSIMO DECOLLO.", g.altri_siti, "ACCESE", "DELLA MISSIONE");
    lista(mondo, "MONDO", "TRAFFICO", "QUANTI MEZZI SULLE STRADE. VALE DAL PROSSIMO DECOLLO.", g.traffico, {0.0, 0.5, 1.0, 1.5, 2.0}, 1);
    lista(mondo, "", "VOLI CIVILI", "QUANTI AEREI DI LINEA, CARGO E DA TURISMO NEL CIELO, SECONDO L'ORARIO DEL GIORNO. VALE DAL PROSSIMO DECOLLO.", g.traffico_aereo, {0.0, 0.5, 1.0, 1.5, 2.0}, 1);
    lista(mondo, "", "IMPREVISTI DEI VOLI", "QUANTI GUASTI, RIENTRI E DIROTTAMENTI. 1: I TASSI VERI, CHE SONO RARI. VALE DAL PROSSIMO DECOLLO.", g.imprevisti, {0.0, 1.0, 10.0, 100.0}, 1);
    lista(mondo, "", "VOLI MILITARI", "QUANTI AEREI ED ELICOTTERI DELLE DUE PARTI IN ADDESTRAMENTO E IN SERVIZIO, SECONDO IL CALENDARIO. VALE DAL PROSSIMO DECOLLO.", g.traffico_militare, {0.0, 0.5, 1.0, 2.0}, 1);
    interr(mondo, "", "CACCIA D'ALLARME", "UNA TRACCIA CHE NESSUNO SA DIRE CHI SIA FA DECOLLARE I CACCIA DELLA SUA PARTE. VALE DAL PROSSIMO DECOLLO.", g.caccia);
    interr(mondo, "", "IL FUOCO SI ALLARGA", "IL FRONTE NEI BOSCHI E NEI CAMPI. VALE DAL PROSSIMO DECOLLO.", g.fuoco_fronte);
    interr(mondo, "", "STRADE INTERROTTE", "BUCHE E MACERIE CHIUDONO LE STRADE. VALE DAL PROSSIMO DECOLLO.", g.strade_interrotte);
    // la posizione sul foglio, scheda per scheda
    for (int k = 0; k < N_SCHEDE; ++k) {
        int y = k == joystick ? pagina_opzioni::CIMA_VOCI_JOYSTICK : pagina_opzioni::CIMA_VOCI;
        for (Voce& v : voci_) {
            if (v.scheda != k) continue;
            if (!v.sezione.empty()) y += pagina_opzioni::ALTO_SEZIONE;
            v.r = pagina_opzioni::voce(y);
            y += pagina_opzioni::PASSO_VOCE;
        }
    }
}

std::string PaginaOpzioni::valore_di_serie(std::size_t i) {
    if (i >= voci_.size() || voci_[i].scheda == joystick) return {};   // quelli del joystick stanno nei comandi, non nelle opzioni
    // le voci leggono le opzioni dove stanno: si mettono un momento quelle di serie
    const Opzioni adesso = o_;
    o_ = serie_;
    std::string s = voci_[i].valore();
    o_ = adesso;
    return s;
}

void PaginaOpzioni::torna_di_serie() {
    const int scala_640 = o_.scala_640;
    const bool chiesta = o_.sfumata_chiesta;
    const std::string libretto = o_.libretto;   // chi vola non è una regolazione
    o_ = serie_;
    o_.scala_640 = scala_640, o_.sfumata_chiesta = chiesta, o_.libretto = libretto;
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

const MappaJoystick* PaginaOpzioni::mappa_del_joystick() const {
    const auto d = dispositivi();
    return !c_ || d.empty() ? nullptr : c_->per_joystick(d.front().nome);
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
    if (!contiene(LISTA, x, y)) return;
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
                torna_di_serie();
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
    const bool cambiate = !(o_ == prima);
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
