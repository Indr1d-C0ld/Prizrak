#include "comandi_dati.hpp"

#include <algorithm>
#include <array>
#include <cctype>

namespace prizrak {

namespace {

constexpr std::array<const char*, static_cast<std::size_t>(Azione::quante)> NOMI = {
    "nessuna",
    "brandeggio_su", "brandeggio_giu", "brandeggio_sinistra", "brandeggio_destra",
    "brandeggio_su_sinistra", "brandeggio_su_destra", "brandeggio_giu_sinistra", "brandeggio_giu_destra",
    "lento", "campo_stretto", "campo_largo", "campo_ciclo", "asservire",
    "aggancio", "laser", "canale", "scatto", "torretta",
    "istantanea", "uscita_schermo", "musica", "esci", "vista_banco", "vista_frontale",
    "cloche_avanti", "cloche_indietro", "cloche_sinistra", "cloche_destra", "pedale_sinistro", "pedale_destro",
    "manetta_piu", "manetta_meno", "postbruciatore", "orizzonte", "quota", "riparti", "vista_carta",
    "baie", "sgancio",
    "vista_alta", "vista_sensore", "vista_pannello", "vista_console_sinistra", "vista_console_destra", "vista_fianco_sinistro", "vista_fianco_destro",
    "conferma", "fine_missione", "vista_esterna",
    "mfd_attivo", "ingrandisci",
    "vista_divina",
    "togli_punto",
    "pagina_stato",
    "luce_cabina",
    "sportello",
    "carrello", "flap_giu", "flap_su", "aerofreno", "carrello_emergenza",
    "autentica", "blocco_appunti",
    "visiera", "freni", "freno_fermo",
    "paracadute", "guida_atterraggio",
    "scarico", "eiezione",
    "getto",
    "contromisure",
    "sonda",
    "grilletto", "primo_scatto", "modo_vicino", "griglia", "iff", "grilletto_arma",
    "aiuti",
    "opzioni",
    "pausa", "autopilota_fuori",
    "bersaglio_dopo", "bersaglio_prima", "bersaglio_vai", "segna_punto",
    "mfd_tasto_1", "mfd_tasto_2", "mfd_tasto_3", "mfd_tasto_4", "mfd_tasto_5",
    "mfd_tasto_6", "mfd_tasto_7", "mfd_tasto_8", "mfd_tasto_9", "mfd_tasto_10"};

std::string minuscolo(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

Azione azione_da_nome(std::string_view nome) {
    for (std::size_t i = 1; i < NOMI.size(); ++i)
        if (nome == NOMI[i]) return static_cast<Azione>(i);
    return Azione::nessuna;
}

const char* nome_azione(Azione a) { return NOMI[static_cast<std::size_t>(a)]; }

bool azione_tenuta(Azione a) {
    return (a >= Azione::brandeggio_su && a <= Azione::brandeggio_giu_destra) || a == Azione::lento ||
           (a >= Azione::cloche_avanti && a <= Azione::manetta_meno) || a == Azione::grilletto || a == Azione::primo_scatto || a == Azione::grilletto_arma || a == Azione::scatto;
}

Azione Comandi::azione_tasto(const std::string& nome_tastiera, int scancode) const {
    const std::string n = minuscolo(nome_tastiera);
    for (const auto& d : dedicate)
        if (n.find(minuscolo(d.nome)) != std::string::npos)
            if (const auto it = d.mappa.tasti.find(scancode); it != d.mappa.tasti.end()) return it->second;
    const auto it = tastiera.tasti.find(scancode);
    return it == tastiera.tasti.end() ? Azione::nessuna : it->second;
}

const MappaJoystick* Comandi::per_joystick(const std::string& nome) const {
    const std::string n = minuscolo(nome);
    const MappaJoystick* qualunque = nullptr;
    for (const auto& j : joystick) {
        if (j.nome == "*") { if (!qualunque) qualunque = &j; }
        else if (n.find(minuscolo(j.nome)) != std::string::npos) return &j;
    }
    return qualunque;
}

MappaJoystick* Comandi::per_joystick_modifica(const std::string& nome) { return const_cast<MappaJoystick*>(per_joystick(nome)); }

const std::vector<VoceAzione>& catalogo_azioni() {
    using A = Azione;
    static const std::vector<VoceAzione> V = {
        {A::cloche_avanti, "CLOCHE AVANTI", "PICCHIA", "VOLO"}, {A::cloche_indietro, "CLOCHE INDIETRO", "CABRA", "VOLO"},
        {A::cloche_sinistra, "CLOCHE A SINISTRA", "ROLLIO SX", "VOLO"}, {A::cloche_destra, "CLOCHE A DESTRA", "ROLLIO DX", "VOLO"},
        {A::pedale_sinistro, "PEDALE SINISTRO; TELEMETRIA: SCORRE INDIETRO", "PEDALE SX", "VOLO"}, {A::pedale_destro, "PEDALE DESTRO; TELEMETRIA: SCORRE AVANTI", "PEDALE DX", "VOLO"},
        {A::manetta_piu, "MANETTA PIÙ; TELEMETRIA: PIÙ DA VICINO", "MANETTA +", "VOLO"}, {A::manetta_meno, "MANETTA MENO; TELEMETRIA: PIÙ DA LONTANO", "MANETTA -", "VOLO"},
        {A::postbruciatore, "POSTBRUCIATORE", "POSTBRUC.", "VOLO"},
        {A::orizzonte, "SAU: RITORNO ALL'ORIZZONTE", "SAU ORIZZ.", "VOLO"}, {A::quota, "SAU: TIENI LA QUOTA", "SAU QUOTA", "VOLO"},
        {A::autopilota_fuori, "SAU: SCOLLEGA", "SAU FUORI", "VOLO"}, {A::riparti, "RIPARTI, DOPO UNO SCHIANTO", "RIPARTI", "VOLO"},
        {A::carrello, "CARRELLO SU O GIÙ; TELEMETRIA: IL CONFRONTO", "CARRELLO", "VOLO"}, {A::flap_giu, "FLAP GIÙ DI UNA TACCA", "FLAP GIÙ", "VOLO"},
        {A::flap_su, "FLAP SU DI UNA TACCA", "FLAP SU", "VOLO"}, {A::aerofreno, "AEROFRENO, TENUTO", "AEROFR.", "VOLO"},
        {A::carrello_emergenza, "CARRELLO D'EMERGENZA", "CARR. EM.", "VOLO"},
        {A::autentica, "AUTENTICAZIONE: IL LAMPO", "AUTENTICA", "VOLO"}, {A::blocco_appunti, "BLOCCO APPUNTI IN CABINA", "BLOCCO", "VOLO"},
        {A::visiera, "VISIERA DEL CASCO, SU O GIÙ", "VISIERA", "VOLO"}, {A::freni, "FRENI ALLE RUOTE, TENUTO", "FRENI", "VOLO"}, {A::freno_fermo, "FRENO DI STAZIONAMENTO", "FRENO FERMO", "VOLO"},
        {A::paracadute, "PARACADUTE FRENO: APRE, POI SGANCIA", "PARACADUTE", "VOLO"}, {A::guida_atterraggio, "GUIDA D'ATTERRAGGIO: LA PISTA DOPO", "GUIDA", "VOLO"},
        {A::scarico, "SCARICO DEL CARBURANTE", "SCARICO", "VOLO"}, {A::eiezione, "EIEZIONE: DUE VOLTE IN 2 SECONDI", "EIEZIONE", "VOLO"},
        {A::getto, "GETTO D'EMERGENZA DEI CARICHI: DUE VOLTE IN 2 SECONDI", "GETTO", "ARMI"},
        {A::contromisure, "CONTROMISURE: LANCIA IL PROGRAMMA DI CHAFF E BENGALA", "CONTROMIS.", "ARMI"},
        {A::sonda, "SONDA DEL RIFORNIMENTO: FUORI O DENTRO (5 S FUORI, 7 DENTRO)", "SONDA", "VOLO"},
        {A::grilletto, "GRILLETTO DEL CANNONE, TENUTO: IL PRIMO ISTANTE È IL PRIMO SCATTO", "GRILLETTO", "ARMI"},
        {A::primo_scatto, "PRIMO SCATTO, TENUTO: MODO VPU, SPORTELLO IN AUTO APERTO", "1° SCATTO", "ARMI"},
        {A::modo_vicino, "COMBATTIMENTO VICINO: VS, OPT, SHLEM, FI0 IN CICLO", "VICINO", "ARMI"}, {A::griglia, "GRIGLIA DELL'HUD", "GRIGLIA", "ARMI"},
        {A::iff, "INTERROGAZIONE IFF: EMETTE", "IFF", "ARMI"},
        {A::grilletto_arma, "GRILLETTO DELLA CLOCHE, TENUTO: IL CANNONE SE IL VPU È INSERITO, SE NO LANCIO O SGANCIO", "GRILL. ARMA", "ARMI"},
        {A::baie, "BAIE APERTE O CHIUSE", "BAIE", "ARMI"}, {A::sgancio, "SGANCIO", "SGANCIO", "ARMI"}, {A::laser, "LASER; ORDINI E DEBRIEFING: IL LIBRETTO", "LASER LIBRETTO", "ARMI"},
        {A::sportello, "SPORTELLO DEL CANNONE", "SPORTELLO", "ARMI"},
        {A::torretta, "TORRETTA FUORI O DENTRO", "TORRETTA", "TORRETTA"},
        {A::brandeggio_su, "MIRA SU", "MIRA SU", "TORRETTA"}, {A::brandeggio_giu, "MIRA GIÙ", "MIRA GIÙ", "TORRETTA"},
        {A::brandeggio_sinistra, "MIRA A SINISTRA", "MIRA SX", "TORRETTA"}, {A::brandeggio_destra, "MIRA A DESTRA", "MIRA DX", "TORRETTA"},
        {A::brandeggio_su_sinistra, "MIRA SU E A SINISTRA", "SU SX", "TORRETTA"}, {A::brandeggio_su_destra, "MIRA SU E A DESTRA", "SU DX", "TORRETTA"},
        {A::brandeggio_giu_sinistra, "MIRA GIÙ E A SINISTRA", "GIÙ SX", "TORRETTA"}, {A::brandeggio_giu_destra, "MIRA GIÙ E A DESTRA", "GIÙ DX", "TORRETTA"},
        {A::lento, "MIRA LENTA, TENUTO", "LENTO", "TORRETTA"}, {A::campo_stretto, "CAMPO PIÙ STRETTO", "CAMPO +", "TORRETTA"}, {A::campo_largo, "CAMPO PIÙ LARGO", "CAMPO -", "TORRETTA"},
        {A::campo_ciclo, "CAMPO IN CICLO", "CAMPO", "TORRETTA"}, {A::asservire, "ASSERVIRE AL PUNTO; ORDINI: ADDESTRAMENTO", "ASSERVIRE ADDESTR.", "TORRETTA"}, {A::aggancio, "AGGANCIO, AREA POI PUNTO", "AGGANCIO", "TORRETTA"},
        {A::canale, "CANALE: TV, BL, TERMICO", "CANALE", "TORRETTA"}, {A::scatto, "SCATTO DEL FOTOREGISTRATORE FKP: TENUTO, UNO AL SECONDO", "SCATTO", "TORRETTA"},
        {A::bersaglio_dopo, "BERSAGLIO DOPO; ORDINI: PAGINA DOPO", "BERS. + PAG. +", "TORRETTA"}, {A::bersaglio_prima, "BERSAGLIO PRIMA; ORDINI: PAGINA PRIMA", "BERS. - PAG. -", "TORRETTA"}, {A::bersaglio_vai, "VAI AL BERSAGLIO", "BERS. VAI", "TORRETTA"}, {A::segna_punto, "SEGNA IL PUNTO", "SEGNA", "TORRETTA"},
        {A::vista_frontale, "VISTA FRONTALE", "FRONTALE", "VISTE"}, {A::vista_alta, "VISTA ALTA", "ALTA", "VISTE"}, {A::vista_carta, "CARTA", "CARTA", "VISTE"},
        {A::vista_sensore, "SENSORE", "SENSORE", "VISTE"}, {A::vista_pannello, "PANNELLO", "PANNELLO", "VISTE"}, {A::vista_console_sinistra, "CONSOLE SINISTRA", "CONSOLE S", "VISTE"},
        {A::vista_console_destra, "CONSOLE DESTRA", "CONSOLE D", "VISTE"}, {A::vista_fianco_sinistro, "VISTA A SINISTRA", "VISTA SX", "VISTE"}, {A::vista_fianco_destro, "VISTA A DESTRA", "VISTA DX", "VISTE"},
        {A::vista_esterna, "VISTA ESTERNA", "ESTERNA", "VISTE"}, {A::vista_divina, "INSEGUIMENTO; NEL REPLAY VISTA DIVINA", "INSEG.", "VISTE"}, {A::vista_banco, "BANCO DI PROVA", "BANCO", "VISTE"},
        {A::mfd_attivo, "MFD ATTIVO", "MFD", "MFD"}, {A::pagina_stato, "PAGINA STAT", "STAT", "MFD"}, {A::ingrandisci, "SCALA DELLA CARTA, NEL REPLAY; TELEMETRIA: TUTTO", "SCALA", "MFD"}, {A::togli_punto, "TOGLI IL PUNTO DI ROTTA", "TOGLI PT.", "MFD"},
        {A::mfd_tasto_1, "TASTO 1 DELL'MFD", "MFD 1", "MFD"}, {A::mfd_tasto_2, "TASTO 2 DELL'MFD", "MFD 2", "MFD"}, {A::mfd_tasto_3, "TASTO 3 DELL'MFD", "MFD 3", "MFD"}, {A::mfd_tasto_4, "TASTO 4 DELL'MFD", "MFD 4", "MFD"},
        {A::mfd_tasto_5, "TASTO 5 DELL'MFD", "MFD 5", "MFD"}, {A::mfd_tasto_6, "TASTO 6 DELL'MFD", "MFD 6", "MFD"}, {A::mfd_tasto_7, "TASTO 7 DELL'MFD", "MFD 7", "MFD"}, {A::mfd_tasto_8, "TASTO 8 DELL'MFD", "MFD 8", "MFD"},
        {A::mfd_tasto_9, "TASTO 9 DELL'MFD", "MFD 9", "MFD"}, {A::mfd_tasto_10, "TASTO 10 DELL'MFD", "MFD 10", "MFD"},
        {A::luce_cabina, "LUCE ROSSA DELLA CABINA", "LUCE", "PROGRAMMA"}, {A::conferma, "CONFERMA: DECOLLO, NUOVA MISSIONE", "CONFERMA", "PROGRAMMA"}, {A::fine_missione, "CHIUDI IL VOLO; TELEMETRIA: SCRIVE IL .CSV", "FINE VOLO", "PROGRAMMA"},
        {A::pausa, "PAUSA", "PAUSA", "PROGRAMMA"}, {A::opzioni, "OPZIONI", "OPZIONI", "PROGRAMMA"}, {A::aiuti, "CARTELLINI DI AIUTO", "AIUTI", "PROGRAMMA"},
        {A::istantanea, "ISTANTANEA", "FOTO", "PROGRAMMA"}, {A::uscita_schermo, "USCITA DELLO SCHERMO", "USCITA", "PROGRAMMA"}, {A::musica, "MUSICA ACCESA O SPENTA", "MUSICA", "PROGRAMMA", true},
        {A::esci, "INDIETRO, E IL MENÙ DI PAUSA", "INDIETRO PAUSA", "PROGRAMMA", true},
    };
    return V;
}

const VoceAzione* voce_azione(Azione a) {
    for (const auto& v : catalogo_azioni())
        if (v.azione == a) return &v;
    return nullptr;
}

}  // namespace prizrak
