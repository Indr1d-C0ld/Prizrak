// Le pagine degli MFD coi loro tasti e l'ingrandimento delle zone del cockpit (nodo 7; concept 02 §4.3, telaio §4.1).
//
// Ogni pagina si disegna su una griglia di 128×90 a fosforo 5×7, come nelle tavole C1 e C2; nell'MFD si copia uguale, a
// pieno schermo ogni pixel diventa 4×4. L'ingrandimento a 2× raddoppia i pixel già disegnati, quindi vale per ogni zona.
// Pagine e livelli non toccano la simulazione: un tasto che agisce sui sistemi diventa un comando del passo (laser, baie,
// campo, asservimento), come se fosse arrivato dal suo tasto.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr int PAGINE = 4;   // quelle coi contenuti, per ogni MFD (PUL arriverà col radar di bordo)

std::string minuti_secondi(double s) {
    char b[16];
    const int t = static_cast<int>(std::max(s, 0.0));
    std::snprintf(b, sizeof b, "%02d:%02d", t / 60, t % 60);
    return b;
}

// il nome corto d'un radar per le righe della pagina RCS: «AN/MPQ-57 HPI» → «HPI», «AN/TPS-43E» → «TPS-43E»
std::string sigla_radar(const std::string& nome) {
    if (const auto k = nome.rfind(' '); k != std::string::npos) return nome.substr(k + 1);
    if (const auto k = nome.rfind('/'); k != std::string::npos) return nome.substr(k + 1);
    return nome;
}

}  // namespace

std::string VoloProva::orologio(double t) const {
    const int s = static_cast<int>(ora_partenza_ + t);
    char b[16];
    std::snprintf(b, sizeof b, "%02d:%02d:%02d", (s / 3600) % 24, (s / 60) % 60, s % 60);
    return b;
}

void VoloProva::segna(const std::string& testo) {
    if (nastro_acceso_) segni_.push_back({nastro_s_, tempo(), testo});
}

// --- i comandi ---

bool VoloProva::pagina_piena_sinistra() const {
    return ingr_.livello == 3 && ingr_.zona == "mfd_s" && pagina_[0] != CART;
}

void VoloProva::indietro() {
    if (ingr_.livello == 3) {
        vista_ = ingr_.vista;
        ingr_.livello = 2;
    } else if (ingr_.livello == 2) {
        ingr_ = {};
    }
}

void VoloProva::ingrandisci(const std::string& zona, int x, int y) {
    if (ingr_.livello == 3) return;
    const int massimo = cockpit_.livello_massimo(vista_, zona);
    if (zona == "mfd_s" || zona == "mfd_d") mfd_attivo_ = zona == "mfd_d" ? 1 : 0;
    if (ingr_.livello == 2 && ingr_.zona == zona) {
        if (massimo < 3) return;
        ingr_.vista = vista_;
        ingr_.livello = 3;
        vista_ = zona == "mfd_d" ? "sensore" : "carta";
        return;
    }
    const Rettangolo z = cockpit_.zona(vista_, zona);
    if (massimo < 2 || z.w == 0) return;
    // se la zona raddoppiata non entra nello schermo si ingrandisce la parte attorno al clic
    const int w = std::min(z.w, LARGHEZZA_TELA / 2), h = std::min(z.h, ALTEZZA_TELA / 2);
    ingr_.zona = zona;
    ingr_.livello = 2;
    ingr_.sorgente = {std::clamp(x - w / 2, z.x, z.x + z.w - w), std::clamp(y - h / 2, z.y, z.y + z.h - h), w, h};
    // la finestra centrata sulla zona, dentro lo schermo
    ingr_.finestra = {std::clamp(ingr_.sorgente.x + w / 2 - w, 0, LARGHEZZA_TELA - 2 * w),
                      std::clamp(ingr_.sorgente.y + h / 2 - h, 0, ALTEZZA_TELA - 2 * h), 2 * w, 2 * h};
}

void VoloProva::premi_tasto_mfd(int mfd, int tasto, ComandiBanco& c) {
    if (mfd == 0) {
        // MFD sinistro: i tasti in alto scelgono la pagina; in basso la carta ha le sue regolazioni, MENU va avanti
        if (tasto == PIAN && pagina_[0] == PIAN) piano_elenco_ = !piano_elenco_;   // di nuovo PIAN: carta o elenco
        if (tasto <= RCS) pagina_[0] = tasto;
        if (tasto == 9) pagina_[0] = (pagina_[0] + 1) % PAGINE;
        if (pagina_[0] == CART) {
            if (tasto == 5) carta_minacce_ = !carta_minacce_;
            if (tasto == 7) carta_km_ = std::max(carta_km_ / 2.0, 10.0);
            if (tasto == 8) carta_km_ = std::min(carta_km_ * 2.0, 80.0);
        } else if (pagina_[0] == NAV) {
            if (tasto == 5) c.circuito = true;
            if (tasto == 6) cambia_raggio(-1);
            if (tasto == 7) cambia_raggio(1);
            if (tasto == 8 && aereo_.modo_sau() == ModoSau::circuito) aereo_.circuito_verso(-aereo_.circuito().verso);
        } else if (pagina_[0] == PIAN) {
            if (tasto == 5) scegli_prossimo_selezionabile();
            if (tasto == 6) inserisci_col_tasto();
            if (tasto == 7) togli_scelto();
            if (tasto == 8) diretto_al_selezionato();
        }
        return;
    }
    if (tasto == 9) {   // PAG, in ogni pagina
        pagina_[1] = (pagina_[1] + 1) % PAGINE;
        return;
    }
    switch (pagina_[1]) {
        case TV:
            if (tasto == 1) c.campo_ciclo = true;
            if (tasto == 2) c.asservire = true;
            if (tasto == 3) c.laser = true;
            if (tasto == 4) pagina_[1] = ARMA;
            if (tasto == 5) pagina_[1] = REG;
            break;
        case ARMA:
            if (tasto == 1) c.baie = true;
            if (tasto == 4) pagina_[1] = TV;
            break;
        case LASER:
            if (tasto == 2) {
                laser_auto_ = !laser_auto_;
                if (!laser_auto_ && laser_da_auto_) c.laser = true;   // disinserito mentre l'aveva acceso lui: si spegne
            }
            if (tasto == 4) c.laser = true;
            break;
        case REG:
            if (tasto == 0 && nastro_s_ < NASTRO_MAX_S) nastro_acceso_ = !nastro_acceso_;
            if (tasto == 1) segna("SEGNO");
            break;
        default: break;
    }
}

void VoloProva::comandi_interfaccia(ComandiBanco& c) {
    if (c.indietro) indietro();
    if (c.togli_punto) togli_scelto();
    if (!c.vista.empty()) scegli_vista(c.vista);
    if (vista_ == "esterna") return;
    if (c.mfd_attivo) mfd_attivo_ = 1 - mfd_attivo_;
    if (c.ingrandisci) {
        const std::string zona = mfd_attivo_ == 1 ? "mfd_d" : "mfd_s";
        const Rettangolo r = cockpit_.zona(vista_, zona);
        if (r.w > 0) ingrandisci(zona, r.x + r.w / 2, r.y + r.h / 2);
    }
    if (c.mfd_tasto >= 0) premi_tasto_mfd(mfd_attivo_, c.mfd_tasto, c);
    if (c.clic.tipo == ClicSchermo::Tipo::nessuno) return;
    if (c.clic.tipo == ClicSchermo::Tipo::riduci) {
        indietro();
        return;
    }
    const int x = c.clic.x, y = c.clic.y;
    if (c.clic.tipo == ClicSchermo::Tipo::ingrandisci) {
        const Rettangolo& fi = ingr_.finestra;
        if (ingr_.livello == 2 && x >= fi.x && y >= fi.y && x < fi.x + fi.w && y < fi.y + fi.h) {
            ingrandisci(ingr_.zona, x, y);
            return;
        }
        const std::string zona = cockpit_.zona_ingrandibile(vista_, x, y);
        if (!zona.empty()) ingrandisci(zona, x, y);
        return;
    }
    int mfd = 0, tasto = -1;
    if (tasto_sotto(x, y, mfd, tasto)) {
        mfd_attivo_ = mfd;
        premi_tasto_mfd(mfd, tasto, c);
        return;
    }
    // sulla carta del tragitto, o sulla carta a pieno schermo: il gesto sul piano di volo
    double mx, my, raggio;
    if (punto_in_pagina_piano(x, y, mx, my, raggio) || punto_in_carta(x, y, mx, my, raggio)) clic_piano(mx, my, raggio);
}

bool VoloProva::tasto_sotto(int x, int y, int& mfd, int& tasto) const {
    // dentro la finestra a 2× vale il punto che la finestra sta mostrando
    if (ingr_.livello == 2) {
        const Rettangolo& fi = ingr_.finestra;
        if (x >= fi.x && y >= fi.y && x < fi.x + fi.w && y < fi.y + fi.h) {
            x = ingr_.sorgente.x + (x - fi.x) / 2;
            y = ingr_.sorgente.y + (y - fi.y) / 2;
        }
    }
    mfd = 0;
    if (pagina_piena_sinistra()) {
        const Rettangolo z = cockpit_.zona("carta", "carta");
        tasto = Cockpit::tasto_fascia({z.x, z.y, z.w, 40}, {z.x, z.y + z.h - 40, z.w, 40}, x, y);
        return tasto >= 0;
    }
    return cockpit_.tasto_mfd(vista_, x, y, mfd, tasto);
}

std::string VoloProva::aiuto(int mfd, int tasto) const {
    // che cosa fa ogni tasto, pagina per pagina: lo stesso ordine di premi_tasto_mfd e tasti_mfd
    const char* cosa = "";
    bool nel_gioco = true;
    const auto futuro = [&](const char* s) {
        cosa = s;
        nel_gioco = false;
    };
    if (mfd == 0) {
        static const char* PAGINE_S[4] = {"CARTA: ROTTA, RADAR, SCIA, MISSILI, LINEA DI MIRA", "NAVIGAZIONE: PROSSIMO PUNTO, DISTANZA, ORARI",
                                          "PIANO DI VOLO: LA CARTA DEL TRAGITTO, CHE SI CAMBIA; DI NUOVO: L'ELENCO DEGLI ORARI", "FIRMA RADAR: PER SETTORE E VERSO I RADAR VICINI"};
        if (tasto >= 0 && tasto < 4) cosa = PAGINE_S[tasto];
        else if (tasto == 4) futuro("IL RADAR DI BORDO");
        else if (tasto >= 5 && tasto <= 8) {
            switch (pagina_[0]) {
                case CART:
                    if (tasto == 5) cosa = "MOSTRA O NASCONDE LE PORTATE DEI RADAR";
                    else if (tasto == 6) futuro("L'ORA SULLA CARTA");
                    else if (tasto == 7) cosa = "AVVICINA LA CARTA, FINO A 10 KM DI LATO";
                    else cosa = "ALLONTANA LA CARTA, FINO A 80 KM DI LATO";
                    break;
                case NAV:
                    if (tasto == 5) cosa = "CIRCUITAZIONE: GIRA ALLA QUOTA DI ADESSO ATTORNO AL PUNTO CHE LA TORRETTA GUARDA, O AL PUNTO DI ROTTA";
                    else if (tasto == 6) cosa = "RAGGIO DEL CERCHIO: 500 M IN MENO, FINO A 1 KM";
                    else if (tasto == 7) cosa = "RAGGIO DEL CERCHIO: 500 M IN PIÙ, FINO A 20 KM";
                    else cosa = "GIRA NELL'ALTRO VERSO";
                    break;
                case PIAN:
                    if (tasto == 5) cosa = "SCEGLIE IL PUNTO SUCCESSIVO DELLA ROTTA";
                    else if (tasto == 6) cosa = "NUOVO PUNTO DOPO QUELLO SCELTO; UN CLIC SULLA CARTA LO METTE AL SUO POSTO";
                    else if (tasto == 7) cosa = "TOGLIE IL PUNTO SCELTO; B E L'USCITA RESTANO";
                    else cosa = "VOLA DIRETTI AL PUNTO SCELTO";
                    break;
                default: break;
            }
        }
        else if (tasto == 9) cosa = "LA PAGINA SUCCESSIVA";
    } else if (tasto == 9) {
        cosa = "LA PAGINA SUCCESSIVA: TV, ARMA, LASER, REG";
    } else {
        switch (pagina_[1]) {
            case ARMA:
                if (tasto == 0) cosa = "SIETE SU QUESTA PAGINA: L'ARMA SCELTA E LA ZONA DI LANCIO";
                else if (tasto == 1) cosa = "APRE O CHIUDE LE BAIE (2,5 S); APERTE, AUMENTANO LA FIRMA";
                else if (tasto == 2) futuro("LA SALVA DI BOMBE");
                else if (tasto == 3) futuro("L'AGGANCIO DEL BERSAGLIO");
                else if (tasto == 4) cosa = "TORNA ALLA PAGINA TV";
                break;
            case LASER:
                if (tasto == 0 || tasto == 1) futuro("IL CAMBIO DI CODICE DEL LASER");
                else if (tasto == 2) cosa = "LASER DA SOLO: ACCESO A T−12 S, SPENTO QUANDO LE BOMBE SONO CADUTE";
                else if (tasto == 3) futuro("IL TELEMETRO");
                else if (tasto == 4) cosa = "ACCENDE O SPEGNE IL LASER SUL PUNTO GUARDATO: 40 S, POI 60 S A RAFFREDDARE";
                break;
            case REG:
                if (tasto == 0) cosa = "FA PARTIRE O FERMA IL NASTRO DA 20 MINUTI";
                else if (tasto == 1) cosa = "METTE UN SEGNO SUL NASTRO";
                else if (tasto == 2) futuro("IL RIAVVOLGIMENTO");
                break;
            default:   // TV
                if (tasto == 0) cosa = "IL CANALE: PER ORA C'È SOLO LA TV";
                else if (tasto == 1) cosa = "CAMBIA IL CAMPO: ×1, ×3,5, ×16";
                else if (tasto == 2) cosa = "RIPORTA LA TORRETTA A RIPOSO: AVANTI E 20° IN BASSO";
                else if (tasto == 3) cosa = "ACCENDE O SPEGNE IL LASER SUL PUNTO GUARDATO: 40 S, POI 60 S A RAFFREDDARE";
                else if (tasto == 4) cosa = "VA ALLA PAGINA ARMA";
                else if (tasto == 5) cosa = "VA ALLA PAGINA DEL REGISTRATORE";
                else if (tasto == 6) futuro("IL CONTRASTO");
                else if (tasto == 7) futuro("L'INSEGUIMENTO DEL BERSAGLIO");
                else if (tasto == 8) futuro("QUESTO COMANDO");
                break;
        }
    }
    if (*cosa == '\0') return "";
    const auto e = tasti_mfd(mfd)[static_cast<std::size_t>(tasto)];
    std::string s = (e.lungo.empty() ? e.testo : e.lungo) + ": ";
    if (!nel_gioco) return s + cosa + " NON C'È ANCORA";
    s += cosa;
    // la tastiera: 1…5 in alto, 6…0 in basso, sull'MFD attivo
    s += " · TASTO " + std::to_string((tasto + 1) % 10);
    if (mfd != mfd_attivo_) s += " DOPO M";
    return s;
}

std::string VoloProva::aiuto_al_puntatore() const {
    int mfd = 0, tasto = -1;
    if (puntatore_.x < 0 || puntatore_.fermo_s < AIUTO_DOPO_S || vista_ == "esterna" || !tasto_sotto(puntatore_.x, puntatore_.y, mfd, tasto)) return "";
    return aiuto(mfd, tasto);
}

void VoloProva::disegna_aiuto(Tela& t) {
    const std::string testo = aiuto_al_puntatore();
    if (testo.empty()) return;
    // a capo per parole, sul cartellino; sopra il puntatore, dentro lo schermo
    constexpr int LARGHEZZA = 200;
    std::vector<std::string> righe;
    std::string riga;
    for (std::size_t p = 0; p <= testo.size();) {
        const std::size_t q = std::min(testo.find(' ', p), testo.size());
        const std::string parola = testo.substr(p, q - p);
        const std::string prova = riga.empty() ? parola : riga + " " + parola;
        if (!riga.empty() && b7_.misura(prova) > LARGHEZZA) {
            righe.push_back(riga);
            riga = parola;
        } else {
            riga = prova;
        }
        p = q + 1;
    }
    if (!riga.empty()) righe.push_back(riga);
    int w = 0;
    for (const auto& r : righe) w = std::max(w, b7_.misura(r));
    w += 10;
    const int h = static_cast<int>(righe.size()) * 10 + 7;
    const int x = std::clamp(puntatore_.x - w / 2, 2, LARGHEZZA_TELA - w - 2);
    const int y = puntatore_.y - h - 8 >= 2 ? puntatore_.y - h - 8 : puntatore_.y + 14;
    t.rettangolo_pieno(x, y, w, h, blocco::NERI);
    t.cornice(x, y, w, h, blocco::AMBRA + 6);
    for (std::size_t i = 0; i < righe.size(); ++i) b7_.disegna(t, x + 5, y + 4 + static_cast<int>(i) * 10, righe[i], blocco::NERI + 7);
}

std::array<EtichettaMfd, 10> VoloProva::tasti_mfd(int mfd) const {
    std::array<EtichettaMfd, 10> e;
    if (mfd == 0) {
        static const char* SU[5] = {"CART", "NAV", "PIAN", "RCS", "PUL"};
        for (int i = 0; i < 5; ++i) e[static_cast<std::size_t>(i)] = {SU[i], i == pagina_[0] ? 2 : i == 4 ? 0 : 1, ""};
        const bool circ = aereo_.modo_sau() == ModoSau::circuito;
        if (pagina_[0] == CART) {
            e[5] = {"MIN", carta_minacce_ ? 2 : 1, ""};
            e[6] = {"ORA", 0, ""};
            e[7] = {"+", carta_km_ > 10.0 ? 1 : 0, ""};
            e[8] = {"−", carta_km_ < 80.0 ? 1 : 0, ""};
        } else if (pagina_[0] == NAV) {
            e[5] = {"CIRC", circ ? 2 : 1, ""};
            e[6] = {"R-", circ ? 1 : 0, "RAGGIO −"};
            e[7] = {"R+", circ ? 1 : 0, "RAGGIO +"};
            e[8] = {"VER", circ ? 1 : 0, "VERSO"};
        } else if (pagina_[0] == PIAN) {
            e[5] = {"SEL", selezionato_ >= 0 ? 2 : 1, "SCEGLI"};
            e[6] = {"INS", 1, "INSERISCI"};
            e[7] = {"TOG", selezionato_ >= 0 && punto_modificabile(selezionato_) ? 1 : 0, "TOGLI"};
            e[8] = {"DIR", selezionato_ >= 0 ? 1 : 0, "DIRETTO"};
        }
        e[9] = {"MENU", 1, ""};
        return e;
    }
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    const bool baie = baie_aperte_ || baie_moto_ > 0.0;
    switch (pagina_[1]) {
        case ARMA:
            e[0] = {"ARMA", 2, ""};
            e[1] = {"BAIA", baie ? 2 : 1, ""};
            e[2] = {"SAL", 0, "SALVA"};
            e[3] = {"AGG", 0, "AGGANCIO"};
            e[4] = {"TV", 1, ""};
            break;
        case LASER:
            e[0] = {"C-", 0, "CODICE −"};
            e[1] = {"C+", 0, "CODICE +"};
            e[2] = {"AUTO", laser_auto_ ? 2 : 1, ""};
            e[3] = {"TEL", 0, "TELEMETRO"};
            e[4] = {"DES", laser_ ? 2 : 1, "DESIGNA"};
            break;
        case REG:
            e[0] = {"REG", nastro_acceso_ ? 2 : 1, ""};
            e[1] = {"SEGN", nastro_acceso_ ? 1 : 0, "SEGNA"};
            e[2] = {"RIAV", 0, "RIAVVOLGI"};
            break;
        default:   // TV
            e[0] = {"TV", 2, ""};
            e[1] = {ZOOM[torretta_.campo()], 1, ""};
            e[2] = {"SERV", 1, "ASSERV"};
            e[3] = {"LAS", laser_ ? 2 : 1, "LASER"};
            e[4] = {"ARMI", 1, ""};
            e[5] = {"REG", 1, ""};
            e[6] = {"CON", 0, "CONTR"};
            e[7] = {"INS", 0, ""};
            e[8] = {"POS", 0, ""};
            break;
    }
    e[9] = {"PAG", 1, ""};
    return e;
}

// --- le pagine, sulla griglia 128×90 ---

void VoloProva::pagina_arma() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    if (!kab_) {
        scrivi(64, 40, "NESSUNA ARMA", 6, Allinea::centro);
        return;
    }
    scrivi(4, 3, "KAB-500L", 7);
    // la prima parte dalla baia 1
    scrivi(100, 3, "B1", kab_rimaste_ >= 2 ? 7 : 2, Allinea::destra);
    scrivi(124, 3, "B2", kab_rimaste_ >= 1 ? 7 : 2, Allinea::destra);
    const auto& s = aereo_.stato();
    // la zona di lancio: la portata balistica di adesso, con quanto la guida può recuperare (come «SGANCIO» nell'HUD), e
    // la distanza dal bersaglio designato
    scrivi(4, 15, "ZONA DI LANCIO", 5);
    std::optional<double> distanza;
    if (punto_ && torretta_fuori()) distanza = std::hypot((*punto_)[0] - s.x, (*punto_)[1] - s.y) / 1000.0;
    if (distanza) scrivi(124, 15, numero(*distanza, 1), 7, Allinea::destra);
    t.cornice(4, 25, 120, 10, static_cast<std::uint8_t>(C + 5));
    if (impatto_ && kab_rimaste_ > 0) {
        const double portata = std::hypot((*impatto_)[0] - s.x, (*impatto_)[1] - s.y) / 1000.0;
        const double dmin = std::max(portata - 0.25, 0.0), dmax = portata + 0.25;
        const double fondo = std::max({8.0, dmax * 1.25, distanza.value_or(0.0) * 1.1});
        const double k = 120.0 / fondo;
        const int x0 = 4 + static_cast<int>(dmin * k), x1 = 4 + static_cast<int>(dmax * k);
        t.rettangolo_pieno(x0, 26, std::max(x1 - x0, 1), 8, static_cast<std::uint8_t>(C + 3));
        if (distanza) {
            const int x = std::min(4 + static_cast<int>(*distanza * k), 123);
            t.linea_verticale(x, 23, 36, static_cast<std::uint8_t>(C + 7));
        }
        scrivi(4, 37, numero(dmin, 1) + " - " + numero(dmax, 1) + " KM", 5);
    } else {
        scrivi(4, 37, "NESSUNA SOLUZIONE", 3);
    }
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    const bool quota_ok = sul_terreno >= kab_->quota_min && sul_terreno <= kab_->quota_max;
    scrivi(4, 49, "QUOTA " + numero(sul_terreno, 0) + " M", 6);
    scrivi(124, 49, quota_ok ? "OK" : "NO", quota_ok ? 6 : 7, Allinea::destra);
    scrivi(4, 58, "V " + numero(aereo_.velocita_indicata() * 3.6, 0) + " KM/H", 6);
    scrivi(4, 67, std::string("LASER ") + (laser_auto_ ? "DA T-12" : "A MANO"), 6);
    if (t_impatto_) scrivi(4, 76, "IMPATTO T-" + numero(*t_impatto_, 0), 7);
    else if (impatto_ && kab_rimaste_ > 0) scrivi(4, 76, "CADUTA " + numero(caduta_s_, 0) + " S", 6);
}

void VoloProva::pagina_laser() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    // i codici non si cambiano ancora: laser e bombe hanno lo stesso, e i tasti COD sono spenti
    scrivi(4, 3, "CODICE K2", 6);
    scrivi(4, 12, std::string("B1 KAB ") + (kab_rimaste_ >= 2 ? "K2  OK" : "VUOTA"), kab_rimaste_ >= 2 ? 6 : 3);
    scrivi(4, 21, std::string("B2 KAB ") + (kab_rimaste_ >= 1 ? "K2  OK" : "VUOTA"), kab_rimaste_ >= 1 ? 6 : 3);
    const std::string stato = raffredda_ ? "RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0) + " S"
                              : laser_   ? "ACCESO"
                              : torretta_fuori() ? "PRONTO" : "TORRETTA DENTRO";
    scrivi(4, 32, stato, raffredda_ || laser_ ? 7 : 5);
    // il ciclo: pieno = pronto, si svuota designando (tavola C1)
    scrivi(4, 43, "CICLO", 5);
    t.cornice(40, 42, 84, 8, static_cast<std::uint8_t>(C + 5));
    const int pieno = static_cast<int>(std::lround((1.0 - calore_s_ / LASER_MAX_S) * 82.0));
    if (pieno > 0) t.rettangolo_pieno(41, 43, pieno, 6, static_cast<std::uint8_t>(C + 6));
    // il tempo di designazione che serve contro quello che resta
    const double disp = raffredda_ ? 0.0 : LASER_MAX_S - calore_s_;
    const double serve = t_impatto_ ? *t_impatto_ : caduta_s_;
    const bool soluzione = t_impatto_ || (impatto_ && kab_rimaste_ > 0);
    scrivi(4, 54, "SERVE " + (soluzione ? numero(serve, 0) : std::string("--")) + " S  DISP " + numero(disp, 0) + " S",
           soluzione && serve > disp ? 7 : 6);
    scrivi(4, 66, std::string("AUTO ") + (laser_auto_ ? "T-12 INSERITO" : "DISINSERITO"), laser_auto_ ? 7 : 5);
    scrivi(4, 78, "IR NON IN USO", 3);
}

void VoloProva::pagina_reg() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g)); };
    t.riempi(static_cast<std::uint8_t>(C));
    scrivi(4, 3, "NASTRO " + minuti_secondi(nastro_s_) + "/" + minuti_secondi(NASTRO_MAX_S), nastro_acceso_ ? 7 : 4);
    t.cornice(4, 14, 120, 8, static_cast<std::uint8_t>(C + 5));
    const int pieno = static_cast<int>(nastro_s_ / NASTRO_MAX_S * 118.0);
    if (pieno > 0) t.rettangolo_pieno(5, 15, pieno, 6, static_cast<std::uint8_t>(C + 6));
    for (const auto& s : segni_) {
        const int x = 4 + static_cast<int>(s.nastro / NASTRO_MAX_S * 119.0);
        t.linea_verticale(x, 23, 27, static_cast<std::uint8_t>(C + 7));
    }
    // gli ultimi segni, coi più recenti in fondo
    const std::size_t da = segni_.size() > 6 ? segni_.size() - 6 : 0;
    for (std::size_t i = da; i < segni_.size(); ++i)
        scrivi(4, 31 + static_cast<int>(i - da) * 10, orologio(segni_[i].t) + " " + segni_[i].testo, 6);
    if (segni_.empty()) scrivi(4, 31, nastro_acceso_ ? "NESSUN SEGNO" : "FERMO", 4);
}

void VoloProva::pagina_nav(const Posa& a) {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    if (rotta_.empty()) {
        scrivi(64, 40, "NESSUNA ROTTA", 6, Allinea::centro);
        return;
    }
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double v_suolo = std::hypot(v[0], v[1]);
    scrivi(4, 3, "PRUA " + numero(std::fmod(a.prua + 360.0, 360.0), 0), 6);
    scrivi(124, 3, "VS " + numero(v_suolo * 3.6, 0), 6, Allinea::destra);
    if (aereo_.modo_sau() == ModoSau::circuito) {
        // sul cerchio: il raggio voluto e quello vero, il verso, l'inclinazione, la quota che tiene
        const auto& k = aereo_.circuito();
        scrivi(4, 15, "CIRCUITAZIONE", 7);
        scrivi(4, 27, "RAGGIO " + numero(k.raggio / 1000.0, 1) + " KM", 6);
        scrivi(4, 39, "ORA    " + numero(std::hypot(s.x - k.x, s.y - k.y) / 1000.0, 1) + " KM", 6);
        scrivi(4, 51, std::string("VERSO  ") + (k.verso >= 0 ? "ORARIO" : "ANTIOR"), 6);
        scrivi(4, 63, "INCL   " + numero(std::abs(aereo_.rollio()), 0), 6);
        scrivi(4, 75, "QUOTA  " + numero(s.z, 0) + " M", 6);
        return;
    }
    if (prossimo_ >= static_cast<int>(rotta_.size())) {
        scrivi(64, 40, "ROTTA FINITA", 6, Allinea::centro);
        return;
    }
    const Punto& p = rotta_[static_cast<std::size_t>(prossimo_)];
    const double dist = std::hypot(p.x - a.x, p.y - a.y);
    const double ril = std::fmod(std::atan2(p.x - a.x, p.y - a.y) / G + 360.0, 360.0);
    scrivi(4, 15, "PUNTO " + p.nome, 7);
    scrivi(124, 15, std::to_string(prossimo_ + 1) + "/" + std::to_string(rotta_.size()), 5, Allinea::destra);
    scrivi(4, 27, "RIL  " + numero(ril, 0), 6);
    scrivi(124, 27, numero(dist / 1000.0, 1) + " KM", 6, Allinea::destra);
    // l'arrivo stimato alla velocità al suolo di adesso, contro il tempo previsto
    const double arrivo = v_suolo > 1.0 ? tempo() + dist / v_suolo : -1.0;
    scrivi(4, 39, "TRA  " + (arrivo >= 0.0 ? minuti_secondi(arrivo - tempo()) : std::string("--:--")), 6);
    if (arrivo >= 0.0) scrivi(4, 51, "STIMA " + orologio(arrivo), 6);
    if (p.tempo_s >= 0.0) {
        scrivi(4, 63, "PREV  " + orologio(p.tempo_s), 6);
        if (arrivo >= 0.0) {
            // il fosforo non ha il meno tipografico di numero()
            const double scarto = arrivo - p.tempo_s;
            scrivi(4, 75, std::string("SCARTO ") + (scarto < 0.0 ? "-" : "+") + numero(std::abs(scarto), 0) + " S", std::abs(scarto) > 30.0 ? 7 : 6);
        }
    }
}

void VoloProva::pagina_elenco() {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g)); };
    t.riempi(static_cast<std::uint8_t>(C));
    if (rotta_.empty()) {
        scrivi(4, 40, "NESSUN PIANO", 6);
        return;
    }
    scrivi(4, 3, "PT", 4);
    scrivi(28, 3, "PREVISTO", 4);
    scrivi(80, 3, "PASSATO", 4);
    t.linea_orizzontale(4, 123, 11, static_cast<std::uint8_t>(C + 3));
    // sette righe, che comprendano il prossimo punto
    const int n = static_cast<int>(rotta_.size()), da = std::clamp(prossimo_ - 3, 0, std::max(n - 7, 0));
    for (int i = da; i < std::min(da + 7, n); ++i) {
        const auto k = static_cast<std::size_t>(i);
        const int y = 15 + (i - da) * 10;
        const int g = i == prossimo_ ? 7 : i < prossimo_ ? 4 : 6;
        scrivi(4, y, (i == prossimo_ ? ">" : " ") + rotta_[k].nome, g);
        scrivi(28, y, rotta_[k].tempo_s >= 0.0 ? orologio(rotta_[k].tempo_s) : "--", g);
        if (k < passati_.size() && passati_[k] >= 0.0) scrivi(80, y, orologio(passati_[k]), g);
    }
}

void VoloProva::pagina_piano() {
    if (piano_elenco_) {
        pagina_elenco();
        return;
    }
    // la carta del tragitto: la rotta con i suoi punti, il prossimo pieno, quello scelto cerchiato, la partenza, l'aereo, i radar
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    const auto colore = [C](int g) { return static_cast<std::uint8_t>(C + g); };
    t.riempi(colore(0));
    if (rotta_.empty()) {
        fosforo_.disegna(t, 64, 30, "NESSUN PIANO", colore(6), Allinea::centro);
        return;
    }
    double cx, cy, scala;
    griglia_piano(cx, cy, scala);
    const auto griglia = [&](double x, double y, int& gx, int& gy) {
        gx = static_cast<int>(std::lround(PIANO_W / 2.0 + (x - cx) / scala));
        gy = static_cast<int>(std::lround(PIANO_H / 2.0 - (y - cy) / scala));
    };
    t.imposta_ritaglio({0, 0, PIANO_W, PIANO_H});
    int qx, qy, px, py;
    if (difesa_)
        for (const auto& rd : difesa_->radar())
            if (rd->acceso()) {
                griglia(rd->x(), rd->y(), px, py);
                t.pixel(px, py, colore(3));
                t.pixel(px + 1, py, colore(3));
                t.pixel(px, py + 1, colore(3));
                t.pixel(px + 1, py + 1, colore(3));
            }
    griglia(partenza_xy_[0], partenza_xy_[1], qx, qy);
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        griglia(rotta_[i].x, rotta_[i].y, px, py);
        t.linea(qx, qy, px, py, colore(static_cast<int>(i) < prossimo_ ? 3 : 5));
        qx = px, qy = py;
    }
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        griglia(rotta_[i].x, rotta_[i].y, px, py);
        const int k = static_cast<int>(i);
        const int g = k == selezionato_ ? 7 : k < prossimo_ ? 3 : 6;
        if (k == prossimo_) t.rettangolo_pieno(px - 1, py - 1, 3, 3, colore(g));
        else t.cornice(px - 1, py - 1, 3, 3, colore(g));
        if (k == selezionato_) t.cornice(px - 3, py - 3, 7, 7, colore(7));
        fosforo_.disegna(t, std::min(px + 4, PIANO_W - 12), py - 3, rotta_[i].nome, colore(g));
    }
    if (aereo_.modo_sau() == ModoSau::circuito) {
        const auto& k = aereo_.circuito();
        for (int a = 0; a < 60; a += 2) {
            griglia(k.x + k.raggio * std::sin(a * 6.0 * G), k.y + k.raggio * std::cos(a * 6.0 * G), px, py);
            griglia(k.x + k.raggio * std::sin((a + 1) * 6.0 * G), k.y + k.raggio * std::cos((a + 1) * 6.0 * G), qx, qy);
            t.linea(px, py, qx, qy, colore(5));
        }
    }
    griglia(posa_.x, posa_.y, px, py);
    const double pr = posa_.prua * G;
    t.linea(px, py, px + static_cast<int>(std::lround(std::sin(pr) * 5)), py - static_cast<int>(std::lround(std::cos(pr) * 5)), colore(7));
    t.rettangolo_pieno(px - 1, py - 1, 2, 2, colore(7));
    t.togli_ritaglio();
    // sotto, il punto scelto, o che cosa si può fare
    t.linea_orizzontale(0, 127, PIANO_H, colore(3));
    if (selezionato_ >= 0 && selezionato_ < static_cast<int>(rotta_.size())) {
        const Punto& p = rotta_[static_cast<std::size_t>(selezionato_)];
        fosforo_.disegna(t, 3, PIANO_H + 3, p.nome + " " + numero(std::hypot(p.x - posa_.x, p.y - posa_.y) / 1000.0, 1) + " KM", colore(7));
        fosforo_.disegna(t, 125, PIANO_H + 3, p.tempo_s >= 0.0 ? orologio(p.tempo_s) : std::string("--"), colore(6), Allinea::destra);
        fosforo_.disegna(t, 3, PIANO_H + 13, punto_modificabile(selezionato_) ? "CLIC: LO SPOSTA" : "FISSO", colore(5));
    } else {
        fosforo_.disegna(t, 3, PIANO_H + 3, "CLIC SU PUNTO: SCEGLI", colore(5));
        fosforo_.disegna(t, 3, PIANO_H + 13, "ALTROVE: PUNTO NUOVO", colore(5));
    }
}

void VoloProva::pagina_rcs(const Posa& a) {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g)); };
    t.riempi(static_cast<std::uint8_t>(C));
    // la σ in banda X per settore di 30°, in scala logaritmica, con le configurazioni di adesso (come l'indicatore di
    // firma): dritta in alto la prua
    const int cx = 26, cy = 26, raggio = 23;
    unsigned conf = 0;
    if (const int k = firma_.indice_configurazione("torretta_fuori"); k >= 0 && (torretta_fuori_ || torretta_moto_ > 0.0)) conf |= 1u << k;
    if (const int k = firma_.indice_configurazione("baie_aperte"); k >= 0 && (baie_aperte_ || baie_moto_ > 0.0)) conf |= 1u << k;
    for (int i = 0; i < 12; ++i) {
        const double val = firma_.sigma(10.0, i * 30.0 > 180.0 ? i * 30.0 - 360.0 : i * 30.0, -5.0, conf);
        const double lung = std::clamp((std::log10(std::max(val, 1e-3)) + 2.0) / 3.6, 0.05, 1.0) * (raggio - 2);
        for (int k = -12; k <= 12; k += 3) {
            const double an = (i * 30 + k) * G;
            t.linea(cx, cy, cx + static_cast<int>(std::lround(std::sin(an) * lung)), cy - static_cast<int>(std::lround(std::cos(an) * lung)),
                    static_cast<std::uint8_t>(C + (val < 0.1 ? 3 : val < 2.0 ? 5 : 7)));
        }
    }
    for (int k = 0; k < 48; ++k) {
        const double an = k * std::numbers::pi / 24.0;
        t.pixel(cx + static_cast<int>(std::lround(std::sin(an) * raggio)), cy - static_cast<int>(std::lround(std::cos(an) * raggio)),
                static_cast<std::uint8_t>(C + 4));
    }
    scrivi(56, 3, "FIRMA  X", 6);
    scrivi(56, 15, baie_aperte_ || baie_moto_ > 0.0 ? "BAIE APERTE" : "BAIE CHIUSE", baie_aperte_ || baie_moto_ > 0.0 ? 7 : 5);
    scrivi(56, 27, torretta_fuori_ || torretta_moto_ > 0.0 ? "TORR FUORI" : "TORR DENTRO", torretta_fuori_ || torretta_moto_ > 0.0 ? 7 : 5);
    // la σ che mostriamo ora ai radar accesi, i più vicini per primi
    struct Riga {
        double dist, sigma;
        std::string nome;
    };
    std::vector<Riga> righe;
    if (difesa_)
        for (const auto& rp : difesa_->radar()) {
            const Radar& rd = *rp;
            if (!rd.acceso()) continue;
            const double dx = rd.x() - a.x, dy = rd.y() - a.y, dist = std::hypot(dx, dy);
            const double ril = std::atan2(dx, dy) / G - a.prua, el = std::atan2(rd.z() - a.z, dist) / G;
            righe.push_back({dist, firma_.sigma(rd.dati().f_ghz, std::remainder(ril, 360.0), el - a.becc, conf), sigla_radar(rd.dati().nome)});
        }
    std::sort(righe.begin(), righe.end(), [](const Riga& p, const Riga& q) { return p.dist < q.dist; });
    if (righe.empty()) {
        scrivi(4, 61, "NESSUN RADAR NOTO", 4);
    } else {
        fosforo_.disegna(t, 88, 41, "KM", static_cast<std::uint8_t>(C + 4), Allinea::destra);
        fosforo_.disegna(t, 124, 41, "M²", static_cast<std::uint8_t>(C + 4), Allinea::destra);
    }
    for (std::size_t i = 0; i < std::min<std::size_t>(righe.size(), 4); ++i) {
        const auto& r = righe[i];
        const int y = 52 + static_cast<int>(i) * 9;
        scrivi(4, y, r.nome, 6);
        fosforo_.disegna(t, 88, y, numero(r.dist / 1000.0, 0), static_cast<std::uint8_t>(C + 5), Allinea::destra);
        fosforo_.disegna(t, 124, y, numero(r.sigma, r.sigma < 1.0 ? 2 : 1), static_cast<std::uint8_t>(C + (r.sigma < 0.1 ? 5 : 7)), Allinea::destra);
    }
}

void VoloProva::disegna_pagina(Tela& t, const Rettangolo& r, int mfd, const Posa& a) {
    if (mfd == 0) {
        if (pagina_[0] == NAV) pagina_nav(a);
        else if (pagina_[0] == PIAN) pagina_piano();
        else pagina_rcs(a);
    } else {
        if (pagina_[1] == ARMA) pagina_arma();
        else if (pagina_[1] == LASER) pagina_laser();
        else pagina_reg();
    }
    // nell'MFD pixel per pixel; a pieno schermo al multiplo intero più grande che entra, centrata
    const int k = std::max(std::min(r.w / 128, r.h / 90), 1);
    const int x0 = r.x + (r.w - 128 * k) / 2, y0 = r.y + (r.h - 90 * k) / 2;
    if (k > 1) t.rettangolo_pieno(r.x, r.y, r.w, r.h, static_cast<std::uint8_t>(mfd == 0 ? blocco::HUD : blocco::AMBRA));
    for (int y = 0; y < 90 * k; ++y) {
        const std::uint8_t* da = pagina_tela_.riga(y / k);
        std::uint8_t* su = t.riga(y0 + y) + x0;
        for (int x = 0; x < 128 * k; ++x) su[x] = da[x / k];
    }
}

void VoloProva::disegna_ingrandimento(Tela& t) {
    // i pixel della sorgente raddoppiati senza filtri (telaio §4.1); poi la cornice e il nome con l'uscita
    const Rettangolo& so = ingr_.sorgente;
    const Rettangolo& fi = ingr_.finestra;
    std::vector<std::uint8_t> copia(static_cast<std::size_t>(so.w) * so.h);
    for (int y = 0; y < so.h; ++y) std::copy_n(t.riga(so.y + y) + so.x, so.w, copia.begin() + static_cast<std::ptrdiff_t>(y) * so.w);
    for (int y = 0; y < fi.h; ++y) {
        const std::uint8_t* da = copia.data() + static_cast<std::ptrdiff_t>(y / 2) * so.w;
        std::uint8_t* su = t.riga(fi.y + y) + fi.x;
        for (int x = 0; x < fi.w; ++x) su[x] = da[x / 2];
    }
    t.togli_ritaglio();
    t.cornice(fi.x, fi.y, fi.w, fi.h, blocco::NERI + 6);
    if (fi.x > 0 || fi.y > 0) t.cornice(std::max(fi.x - 1, 0), std::max(fi.y - 1, 0), std::min(fi.w + 2, LARGHEZZA_TELA), std::min(fi.h + 2, ALTEZZA_TELA), blocco::NERI);
    static const std::map<std::string, const char*, std::less<>> NOMI = {
        {"mfd_s", "MFD SINISTRO"}, {"mfd_d", "MFD DESTRO"}, {"volo", "STRUMENTI DI VOLO"}, {"minacce", "MINACCE E FIRMA"},
        {"palpebra", "PALPEBRA"}, {"motori", "MOTORI E CARBURANTE"}, {"armi", "ARMAMENTO"}, {"riserva", "STRUMENTI DI RISERVA"}};
    const auto it = NOMI.find(ingr_.zona);
    const std::string testo = std::string(it != NOMI.end() ? it->second : "CONSOLE") + " ×2 · ESC TORNA";
    const int w = b7_.misura(testo) + 6, y = fi.y >= 11 ? fi.y - 11 : fi.y + fi.h;
    if (y + 11 <= ALTEZZA_TELA) {
        t.rettangolo_pieno(fi.x, y, w, 11, blocco::NERI);
        b7_.disegna(t, fi.x + 3, y + 2, testo, blocco::NERI + 6);
    }
}

}  // namespace prizrak
