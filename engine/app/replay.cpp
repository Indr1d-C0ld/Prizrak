#include "replay.hpp"

#include "geometria_nastro_640.hpp"
#include "grafica/cockpit.hpp"
#include "vista_carta.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string_view>

namespace prizrak {

namespace {

constexpr char MAGIA[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', 'A'};     // dalla 1.6.0: le azioni al posto dei punti, e la versione delle regole
constexpr char MAGIA_9[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '9'};   // i nastri fino alla 1.5.1: uguali, coi punti dello schermo
constexpr char MAGIA_8[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '8'};   // i nastri fino alla 0.84.3: uguali, senza il gradino di conflitto
constexpr char MAGIA_7[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '7'};   // i nastri fino alla 0.74: uguali, senza carico e interfaccia
constexpr char MAGIA_6[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '6'};   // i nastri fino alla 0.69: uguali, senza il file della missione
constexpr char MAGIA_5[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '5'};   // i nastri fino al nodo 52: uguali, senza i militari
constexpr char MAGIA_4[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '4'};   // i nastri fino al nodo 48: uguali, volati senza traffico nei radar
constexpr char MAGIA_3[8] = {'P', 'R', 'Z', 'R', 'P', 'L', 'Y', '3'};   // i nastri di prima: uguali, senza le regole
constexpr std::size_t STATO_MASSIMO = 1u << 20;
constexpr std::size_t MISSIONE_MASSIMA = 1u << 18;
constexpr std::uint32_t PASSI_MASSIMI = 60u * 3600u * 24u;   // un giorno di volo: oltre, il file è rovinato
constexpr std::size_t TESTO_MASSIMO = 64;
constexpr std::uint64_t PUNTI_MASSIMI = 64;
constexpr double METRI_MASSIMI = 1e8;   // un'azione oltre i centomila chilometri: il file è rovinato
constexpr int VERSO_VALORE = 3;         // il valore di un comando: 0, 1, 2 per −1, 0, +1; 3 se segue per intero
// Le zone che si ingrandiscono nate dopo la tela 640 × 480, che un'azione può nominare: le colonne MOTORI e ARMI E SAU (1.8.0). Fino alla 1.8.0 la lettura
// non le conosceva, e una rotellata lì rendeva illeggibile tutto il nastro. Nomi del formato: non si cambiano e non si tolgono. Una zona nuova del
// cockpit va aggiunta qui (prove_correzioni_117.cpp, «ogni clic dello schermo di oggi»)
constexpr std::string_view ZONE_NUOVE[] = {"quadro_motori", "quadro_armi"};

// i bit di un passo sul nastro: i tasti e quali parti seguono
enum Bit : std::uint64_t {
    B_STRETTO = 1u << 0, B_LARGO = 1u << 1, B_CICLO = 1u << 2, B_ASSERVIRE = 1u << 3, B_TORRETTA = 1u << 4, B_BAIE = 1u << 5,
    B_LASER = 1u << 6, B_SGANCIO = 1u << 7, B_FINE = 1u << 8, B_MFD_ATTIVO = 1u << 9, B_INGRANDISCI = 1u << 10,
    B_INDIETRO = 1u << 11, B_POST = 1u << 12, B_ORIZZONTE = 1u << 13, B_QUOTA = 1u << 14, B_CLOCHE_AN = 1u << 15,
    B_PEDALIERA_AN = 1u << 16, B_MANETTA_AN = 1u << 17,
    B_DIREZIONI = 1u << 18, B_BRANDEGGIO = 1u << 19, B_CLOCHE_X = 1u << 20, B_CLOCHE_Y = 1u << 21, B_PEDALIERA = 1u << 22,
    B_MANETTA = 1u << 23, B_CLIC = 1u << 24, B_TASTO = 1u << 25, B_VISTA = 1u << 26, B_PUNTA = 1u << 27,
    B_CIRCUITO = 1u << 28, B_TOGLI = 1u << 29, B_STATO = 1u << 30, B_CARTA = 1u << 31,
    B_AGGANCIO = 1ull << 32, B_BERS_DOPO = 1ull << 33, B_BERS_PRIMA = 1ull << 34, B_BERS_VAI = 1ull << 35, B_SEGNA = 1ull << 36, B_CANALE = 1ull << 37, B_SPORTELLO = 1ull << 38,
    B_SAU_FUORI = 1ull << 39,
    B_CARRELLO = 1ull << 40, B_FLAP_GIU = 1ull << 41, B_FLAP_SU = 1ull << 42, B_AEROFRENO = 1ull << 43, B_CARR_EM = 1ull << 44,
    B_AUTENTICA = 1ull << 45, B_BLOCCO = 1ull << 46, B_FRENI = 1ull << 47, B_FERMO = 1ull << 48,
    B_PARAC = 1ull << 49, B_GUIDA = 1ull << 50, B_SCARICO = 1ull << 51, B_EIEZIONE = 1ull << 52,
    // 53–58 dal nodo 76 (docs/08_progetto_puntamento_e_cannone.md §7): grilletto e primo scatto tenuti, il brandeggio al cursore dell'HUD, il modo vicino, la griglia, l'IFF
    B_GRILLETTO = 1ull << 53, B_PRIMO_SCATTO = 1ull << 54, B_CURSORE = 1ull << 55, B_VICINO = 1ull << 56, B_GRIGLIA = 1ull << 57, B_IFF = 1ull << 58,
    B_GETTO = 1ull << 59,
    B_CONTROMISURE = 1ull << 60,   // nodo 83: il lancio del programma delle contromisure
    B_SONDA = 1ull << 61,          // nodo 90: la leva della sonda. Un bit libero del formato «9»: i nastri di prima non l'hanno, il formato non cambia
    B_SCATTO = 1ull << 62,         // 1.1.0: K o il * del tastierino tenuti, lo scatto del ФКП. Come la sonda: un bit libero del «9», il formato non cambia
    B_TUTTI = 0x1FFFFFFFFFFFFFull | B_GRILLETTO | B_PRIMO_SCATTO | B_CURSORE | B_VICINO | B_GRIGLIA | B_IFF | B_GETTO | B_CONTROMISURE | B_SONDA | B_SCATTO
};

struct Scrittura {
    std::vector<std::uint8_t> b;
    void u8(std::uint8_t v) { b.push_back(v); }
    void fisso(std::uint64_t v, int byte) {
        for (int i = 0; i < byte; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
    }
    void varint(std::uint64_t v) {
        while (v >= 0x80) {
            b.push_back(static_cast<std::uint8_t>(v | 0x80));
            v >>= 7;
        }
        b.push_back(static_cast<std::uint8_t>(v));
    }
    void zigzag(std::int64_t v) { varint((static_cast<std::uint64_t>(v) << 1) ^ static_cast<std::uint64_t>(v >> 63)); }
    void testo(const std::string& s) {
        varint(s.size());
        b.insert(b.end(), s.begin(), s.end());
    }
};

struct Lettura {
    const std::vector<std::uint8_t>& b;
    std::size_t p = 0;
    std::size_t restano() const { return b.size() - p; }
    void serve(std::size_t n) const {
        if (n > restano()) throw std::runtime_error("replay: il file è tagliato");
    }
    std::uint8_t u8() {
        serve(1);
        return b[p++];
    }
    std::uint64_t fisso(int byte) {
        serve(static_cast<std::size_t>(byte));
        std::uint64_t v = 0;
        for (int i = 0; i < byte; ++i) v |= static_cast<std::uint64_t>(b[p++]) << (8 * i);
        return v;
    }
    std::uint64_t varint() {
        std::uint64_t v = 0;
        for (int s = 0; s < 64; s += 7) {
            const std::uint8_t c = u8();
            v |= static_cast<std::uint64_t>(c & 0x7F) << s;
            if (!(c & 0x80)) return v;
        }
        throw std::runtime_error("replay: un numero troppo lungo, il file è rovinato");
    }
    std::int64_t zigzag() {
        const std::uint64_t v = varint();
        return static_cast<std::int64_t>(v >> 1) ^ -static_cast<std::int64_t>(v & 1);
    }
    std::string testo() {
        const std::uint64_t n = varint();
        if (n > TESTO_MASSIMO) throw std::runtime_error("replay: una scritta troppo lunga, il file è rovinato");
        serve(n);
        std::string s(b.begin() + static_cast<std::ptrdiff_t>(p), b.begin() + static_cast<std::ptrdiff_t>(p + n));
        p += n;
        return s;
    }
    double reale32() {
        const float f = std::bit_cast<float>(static_cast<std::uint32_t>(fisso(4)));
        if (!std::isfinite(f)) throw std::runtime_error("replay: un asse non è un numero, il file è rovinato");
        return f;
    }
    double reale64() {
        const double d = std::bit_cast<double>(fisso(8));
        if (!std::isfinite(d)) throw std::runtime_error("replay: una coordinata non è un numero, il file è rovinato");
        return d;
    }
};

// Un'azione dell'interfaccia (nodo 110): il tipo, poi i soli campi che gli servono. I metri in doppia precisione, come i punti del piano di volo
void scrivi_azione(Scrittura& w, const AzioneInterfaccia& a) {
    using T = AzioneInterfaccia::Tipo;
    const auto reale = [&w](double x) { w.fisso(std::bit_cast<std::uint64_t>(x), 8); };
    const auto frazione = [&w](float x) { w.fisso(std::bit_cast<std::uint32_t>(x), 4); };
    w.u8(static_cast<std::uint8_t>(a.tipo));
    switch (a.tipo) {
        case T::nessuna:
        case T::indietro:
        case T::rilascia: break;
        case T::tasto: w.u8(static_cast<std::uint8_t>(a.parte * 10 + a.n)); break;
        case T::comando: {
            w.testo(a.id);
            w.u8(static_cast<std::uint8_t>(a.parte));
            const int verso = a.a == -1.0 ? 0 : a.a == 0.0 ? 1 : a.a == 1.0 ? 2 : VERSO_VALORE;
            w.u8(static_cast<std::uint8_t>(verso));
            if (verso == VERSO_VALORE) reale(a.a);
            frazione(a.u), frazione(a.v);
            break;
        }
        case T::ingrandisci: w.testo(a.id), w.u8(static_cast<std::uint8_t>(a.n)), frazione(a.u), frazione(a.v); break;
        case T::manetta: reale(a.a); break;
        case T::piano_clic: reale(a.a), reale(a.b), reale(a.c); break;
        case T::piano_trascina:
        case T::piano_sposta:
        case T::carta_mfd: reale(a.a), reale(a.b); break;
        case T::carta: reale(a.a), reale(a.b), w.u8(static_cast<std::uint8_t>(a.n * 2 + (a.segue ? 1 : 0))); break;
        case T::blocco_foglio:
        case T::blocco_spunta: w.u8(static_cast<std::uint8_t>(a.n)); break;
    }
}

[[noreturn]] void azione_rovinata(const char* che) { throw std::runtime_error(std::string("replay: ") + che + ", il file è rovinato"); }

AzioneInterfaccia leggi_azione(Lettura& r) {
    using T = AzioneInterfaccia::Tipo;
    AzioneInterfaccia a;
    const int t = r.u8();
    if (t < 1 || t > AzioneInterfaccia::TIPI) azione_rovinata("un'azione sconosciuta");
    a.tipo = static_cast<T>(t);
    const auto metri = [&r] {
        const double x = r.reale64();
        if (std::abs(x) > METRI_MASSIMI) azione_rovinata("un'azione fuori dal mondo");
        return x;
    };
    const auto frazione = [&r] {
        const auto x = static_cast<float>(r.reale32());
        if (!(x >= 0.0f && x <= 1.0f)) azione_rovinata("un'azione fuori dal suo rettangolo");
        return x;
    };
    const auto fino = [&r](int massimo, const char* che) {
        const int n = r.u8();
        if (n > massimo) azione_rovinata(che);
        return n;
    };
    const auto posizione = [&r] {
        const double x = r.reale64();
        if (!(x >= 0.0 && x <= 1.0)) azione_rovinata("una manetta oltre la corsa");
        return x;
    };
    switch (a.tipo) {
        case T::nessuna:
        case T::indietro:
        case T::rilascia: break;
        case T::tasto: {
            const int k = fino(19, "un tasto dell'MFD che non esiste");
            a.parte = k / 10, a.n = k % 10;
            break;
        }
        case T::comando: {
            a.id = r.testo();
            Cockpit::TipoElemento tipo{};
            if (!Cockpit::tipo_comando(a.id, tipo)) azione_rovinata("un comando dei pannelli che non esiste");
            a.parte = fino(15, "un comando dei pannelli che non esiste");
            const int verso = fino(VERSO_VALORE, "un comando con un valore sbagliato");
            a.a = verso == VERSO_VALORE ? posizione() : verso - 1.0;
            a.u = frazione(), a.v = frazione();
            break;
        }
        case T::ingrandisci: {
            a.id = r.testo();
            bool nota = false;
            for (const auto& v : geometria_nastro_640().viste)
                for (const auto& z : v.zone) nota = nota || (z.id == a.id && z.livello >= 2);
            for (const std::string_view z : ZONE_NUOVE) nota = nota || z == a.id;
            if (!nota) azione_rovinata("una zona del cockpit che non esiste");
            a.n = r.u8();
            if (a.n != 2 && a.n != 3) azione_rovinata("un ingrandimento che non esiste");
            a.u = frazione(), a.v = frazione();
            break;
        }
        case T::manetta: a.a = posizione(); break;
        case T::piano_clic:
            a.a = metri(), a.b = metri(), a.c = metri();
            if (a.c < 0.0) azione_rovinata("un raggio negativo");
            break;
        case T::piano_trascina:
        case T::piano_sposta:
        case T::carta_mfd: a.a = metri(), a.b = metri(); break;
        case T::carta: {
            a.a = metri(), a.b = metri();
            const int k = fino(VistaCarta::LIVELLO_MAX * 2 + 1, "un ingrandimento della carta che non esiste");
            a.n = k / 2, a.segue = k % 2 != 0;
            break;
        }
        case T::blocco_foglio: a.n = fino(3, "un foglio del blocco che non esiste"); break;
        case T::blocco_spunta: a.n = fino(26, "una voce del blocco che non esiste"); break;
    }
    return a;
}

// il nome della missione diventa un percorso in data/missioni: solo lettere, cifre, _ e -
bool nome_valido(const std::string& s) {
    if (s.empty()) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

void scrivi_passo(Scrittura& w, const ComandiBanco& c, bool a_punti) {
    const auto& v = c.volo;
    const ComandoBrandeggio fin = c.brandeggio_finale.value_or(ComandoBrandeggio{});
    std::uint64_t f = 0;
    const auto se = [&f](bool cond, std::uint64_t bit) { if (cond) f |= bit; };
    se(c.campo_stretto, B_STRETTO), se(c.campo_largo, B_LARGO), se(c.campo_ciclo, B_CICLO), se(c.asservire, B_ASSERVIRE);
    se(c.torretta, B_TORRETTA), se(c.baie, B_BAIE), se(c.laser, B_LASER), se(c.sgancio, B_SGANCIO), se(c.fine_missione, B_FINE);
    se(c.mfd_attivo, B_MFD_ATTIVO), se(c.ingrandisci, B_INGRANDISCI), se(c.indietro, B_INDIETRO);
    se(v.postbruciatore, B_POST), se(v.orizzonte, B_ORIZZONTE), se(v.quota, B_QUOTA);
    se(v.cloche_analogica, B_CLOCHE_AN), se(v.pedaliera_analogica, B_PEDALIERA_AN), se(v.manetta_analogica, B_MANETTA_AN);
    se(v.dir_x != 0 || v.dir_y != 0 || v.pedale != 0 || v.manetta_dir != 0, B_DIREZIONI);
    se(fin != ComandoBrandeggio{}, B_BRANDEGGIO);
    se(v.cloche_x != 0.0, B_CLOCHE_X), se(v.cloche_y != 0.0, B_CLOCHE_Y), se(v.pedaliera != 0.0, B_PEDALIERA), se(v.manetta != 0.0, B_MANETTA);
    se(a_punti ? c.clic.tipo != ClicSchermo::Tipo::nessuno : static_cast<bool>(c.azione), B_CLIC), se(c.mfd_tasto >= 0, B_TASTO), se(!c.vista.empty(), B_VISTA);
    se(c.punta.has_value(), B_PUNTA);
    se(c.circuito, B_CIRCUITO), se(c.togli_punto, B_TOGLI), se(c.pagina_stato, B_STATO), se(a_punti ? c.carta_dx != 0 || c.carta_dy != 0 : static_cast<bool>(c.azione_carta), B_CARTA);
    se(c.aggancio, B_AGGANCIO);
    se(c.bersaglio > 0, B_BERS_DOPO);
    se(c.bersaglio < 0, B_BERS_PRIMA);
    se(c.bersaglio_vai, B_BERS_VAI);
    se(c.segna_punto, B_SEGNA);
    se(c.canale, B_CANALE);
    se(c.sportello, B_SPORTELLO);
    se(c.carrello, B_CARRELLO), se(c.flap_giu, B_FLAP_GIU), se(c.flap_su, B_FLAP_SU), se(c.aerofreno, B_AEROFRENO), se(c.carrello_emergenza, B_CARR_EM);
    se(c.autentica, B_AUTENTICA), se(c.blocco_appunti, B_BLOCCO), se(c.freni, B_FRENI), se(c.freno_fermo, B_FERMO), se(c.paracadute, B_PARAC), se(c.guida_atterraggio, B_GUIDA), se(c.scarico, B_SCARICO), se(c.eiezione, B_EIEZIONE);
    se(c.sau_fuori, B_SAU_FUORI);
    se(c.getto, B_GETTO);
    se(c.contromisure, B_CONTROMISURE);
    se(c.sonda, B_SONDA);
    se(c.scatto, B_SCATTO);
    se(c.grilletto, B_GRILLETTO), se(c.primo_scatto, B_PRIMO_SCATTO), se(c.cursore_hud, B_CURSORE), se(c.modo_vicino, B_VICINO), se(c.griglia, B_GRIGLIA), se(c.iff, B_IFF);
    w.varint(f);
    if (f & B_DIREZIONI)
        w.u8(static_cast<std::uint8_t>((v.dir_x + 1) | ((v.dir_y + 1) << 2) | ((v.pedale + 1) << 4) | ((v.manetta_dir + 1) << 6)));
    if (f & B_BRANDEGGIO) {
        // esatti: il brandeggio è già quantizzato a 1/4096 di campo/s e 1/65536 di campo (Brandeggio::quantizza)
        w.zigzag(std::llround(fin.vel_x * 4096.0));
        w.zigzag(std::llround(fin.vel_y * 4096.0));
        w.zigzag(std::llround(fin.passo_x * 65536.0));
        w.zigzag(std::llround(fin.passo_y * 65536.0));
    }
    const auto asse = [&w](double a) { w.fisso(std::bit_cast<std::uint32_t>(static_cast<float>(a)), 4); };
    if (f & B_CLOCHE_X) asse(v.cloche_x);
    if (f & B_CLOCHE_Y) asse(v.cloche_y);
    if (f & B_PEDALIERA) asse(v.pedaliera);
    if (f & B_MANETTA) asse(v.manetta);
    if ((f & B_CLIC) && !a_punti) scrivi_azione(w, c.azione);
    else if (f & B_CLIC) {
        w.u8(static_cast<std::uint8_t>(c.clic.tipo));
        w.zigzag(c.clic.x);
        w.zigzag(c.clic.y);
    }
    if (f & B_TASTO) w.u8(static_cast<std::uint8_t>(c.mfd_tasto));
    if (f & B_VISTA) w.testo(c.vista);
    if (f & B_PUNTA)
        for (const double x : *c.punta) w.fisso(std::bit_cast<std::uint64_t>(x), 8);
    if ((f & B_CARTA) && !a_punti) scrivi_azione(w, c.azione_carta);
    else if (f & B_CARTA) {
        w.zigzag(c.carta_dx);
        w.zigzag(c.carta_dy);
    }
}

ComandiBanco leggi_passo(Lettura& r, bool a_punti) {
    ComandiBanco c;
    auto& v = c.volo;
    const std::uint64_t f = r.varint();
    if (f & ~static_cast<std::uint64_t>(B_TUTTI)) throw std::runtime_error("replay: un passo con bit sconosciuti, il file è rovinato");
    c.campo_stretto = f & B_STRETTO, c.campo_largo = f & B_LARGO, c.campo_ciclo = f & B_CICLO, c.asservire = f & B_ASSERVIRE;
    c.torretta = f & B_TORRETTA, c.baie = f & B_BAIE, c.laser = f & B_LASER, c.sgancio = f & B_SGANCIO, c.fine_missione = f & B_FINE;
    c.mfd_attivo = f & B_MFD_ATTIVO, c.ingrandisci = f & B_INGRANDISCI, c.indietro = f & B_INDIETRO;
    c.circuito = f & B_CIRCUITO, c.togli_punto = f & B_TOGLI, c.pagina_stato = f & B_STATO;
    c.aggancio = f & B_AGGANCIO;
    c.bersaglio = f & B_BERS_DOPO ? 1 : f & B_BERS_PRIMA ? -1 : 0;
    c.bersaglio_vai = f & B_BERS_VAI;
    c.segna_punto = f & B_SEGNA;
    c.canale = f & B_CANALE;
    c.sportello = f & B_SPORTELLO;
    c.carrello = f & B_CARRELLO, c.flap_giu = f & B_FLAP_GIU, c.flap_su = f & B_FLAP_SU, c.aerofreno = f & B_AEROFRENO, c.carrello_emergenza = f & B_CARR_EM;
    c.autentica = f & B_AUTENTICA, c.blocco_appunti = f & B_BLOCCO, c.freni = f & B_FRENI, c.freno_fermo = f & B_FERMO, c.paracadute = f & B_PARAC, c.guida_atterraggio = f & B_GUIDA, c.scarico = f & B_SCARICO, c.eiezione = f & B_EIEZIONE;
    c.sau_fuori = f & B_SAU_FUORI;
    c.getto = f & B_GETTO;
    c.contromisure = f & B_CONTROMISURE;
    c.sonda = f & B_SONDA;
    c.scatto = f & B_SCATTO;
    c.grilletto = f & B_GRILLETTO, c.primo_scatto = f & B_PRIMO_SCATTO, c.cursore_hud = f & B_CURSORE, c.modo_vicino = f & B_VICINO, c.griglia = f & B_GRIGLIA, c.iff = f & B_IFF;
    v.postbruciatore = f & B_POST, v.orizzonte = f & B_ORIZZONTE, v.quota = f & B_QUOTA;
    v.cloche_analogica = f & B_CLOCHE_AN, v.pedaliera_analogica = f & B_PEDALIERA_AN, v.manetta_analogica = f & B_MANETTA_AN;
    if (f & B_DIREZIONI) {
        const int d = r.u8();
        const auto dir = [d](int s) {
            const int x = (d >> s) & 3;
            if (x == 3) throw std::runtime_error("replay: una direzione sbagliata, il file è rovinato");
            return x - 1;
        };
        v.dir_x = dir(0), v.dir_y = dir(2), v.pedale = dir(4), v.manetta_dir = dir(6);
    }
    ComandoBrandeggio fin;
    if (f & B_BRANDEGGIO) {
        fin.vel_x = static_cast<double>(r.zigzag()) / 4096.0;
        fin.vel_y = static_cast<double>(r.zigzag()) / 4096.0;
        fin.passo_x = static_cast<double>(r.zigzag()) / 65536.0;
        fin.passo_y = static_cast<double>(r.zigzag()) / 65536.0;
    }
    c.brandeggio_finale = fin;
    if (f & B_CLOCHE_X) v.cloche_x = r.reale32();
    if (f & B_CLOCHE_Y) v.cloche_y = r.reale32();
    if (f & B_PEDALIERA) v.pedaliera = r.reale32();
    if (f & B_MANETTA) v.manetta = r.reale32();
    if ((f & B_CLIC) && !a_punti) c.azione = leggi_azione(r);
    else if (f & B_CLIC) {
        const int t = r.u8();
        if (t < 1 || t > 5) throw std::runtime_error("replay: un clic sconosciuto, il file è rovinato");
        c.clic.tipo = static_cast<ClicSchermo::Tipo>(t);
        c.clic.x = static_cast<int>(std::clamp<std::int64_t>(r.zigzag(), -1, NASTRO_640_W));
        c.clic.y = static_cast<int>(std::clamp<std::int64_t>(r.zigzag(), -1, NASTRO_640_H));
    }
    if (f & B_TASTO) {
        c.mfd_tasto = r.u8();
        if (c.mfd_tasto > 9) throw std::runtime_error("replay: un tasto dell'MFD che non esiste, il file è rovinato");
    }
    if (f & B_VISTA) c.vista = r.testo();
    if (f & B_PUNTA) {
        std::array<double, 3> a{};
        for (double& x : a) x = r.reale64();
        c.punta = a;
    }
    if ((f & B_CARTA) && !a_punti) {
        c.azione_carta = leggi_azione(r);
        using T = AzioneInterfaccia::Tipo;
        if (const T t = c.azione_carta.tipo; t != T::carta && t != T::carta_mfd && t != T::piano_sposta) azione_rovinata("un trascinamento che non è di una carta");
    } else if (f & B_CARTA) {
        c.carta_dx = static_cast<int>(std::clamp<std::int64_t>(r.zigzag(), -100000, 100000));
        c.carta_dy = static_cast<int>(std::clamp<std::int64_t>(r.zigzag(), -100000, 100000));
    }
    // il punto si legge con la geometria di allora: che cosa vuol dire lo dice il volo, nel passo (VoloProva::comandi_interfaccia)
    c.punti_nastro = a_punti && (f & (B_CLIC | B_CARTA)) != 0;
    return c;
}

}  // namespace

void RegistroComandi::risolvi_grilletto_arma(ComandiBanco& c, bool vpu, bool& tenuto) {
    if (c.grilletto_arma) {
        if (vpu) c.grilletto = true;
        else if (!tenuto) c.sgancio = true;
    }
    tenuto = c.grilletto_arma;
    c.grilletto_arma = false;
}

ComandiBanco RegistroComandi::puliti(const ComandiBanco& c) {
    ComandiBanco o = c;
    o.conferma = false;
    o.luce_cabina = false;
    o.visiera = false;
    o.aiuti = false;
    o.opzioni = false;
    o.pausa = false;
    o.volo.riparti = false;
    o.volo.cloche_x = static_cast<float>(c.volo.cloche_x);
    o.volo.cloche_y = static_cast<float>(c.volo.cloche_y);
    o.volo.pedaliera = static_cast<float>(c.volo.pedaliera);
    o.volo.manetta = static_cast<float>(c.volo.manetta);
    return o;
}

void RegistroComandi::aggiungi(ComandiBanco c, const ComandoBrandeggio& finale) {
    c.brandeggio = {};
    c.brandeggio_finale = finale;
    if (a_punti_) {
        c.punti_nastro = c.clic.tipo != ClicSchermo::Tipo::nessuno || c.carta_dx != 0 || c.carta_dy != 0;
        c.azione = c.azione_carta = {};
    } else {
        c.punti_nastro = false;
        c.clic = {};
        c.carta_dx = c.carta_dy = 0;
    }
    if (cambi_.empty() || !(cambi_.back().c == c)) cambi_.push_back({passi_, std::move(c)});
    ++passi_;
}

void RegistroComandi::svuota() {
    cambi_.clear();
    controlli_.clear();
    passi_ = 0;
    testa.impronta_finale = 0;
    testa.fine = testa.esito = testa.voto = 0;
}

const ComandiBanco& RegistroComandi::al_passo(std::uint32_t i) const {
    const auto it = std::upper_bound(cambi_.begin(), cambi_.end(), i, [](std::uint32_t p, const Cambio& k) { return p < k.passo; });
    return std::prev(it)->c;
}

std::vector<std::uint8_t> RegistroComandi::in_byte() const {
    Scrittura w;
    const auto& magia = a_punti_ ? MAGIA_9 : MAGIA;
    w.b.insert(w.b.end(), std::begin(magia), std::end(magia));
    w.testo(testa.versione);
    w.testo(testa.missione);
    w.fisso(testa.dati, 8);
    w.fisso(testa.seme, 8);
    w.fisso(testa.impronta_finale, 8);
    w.u8(testa.fine);
    w.u8(testa.esito);
    w.u8(testa.voto);
    w.fisso(passi_, 4);
    w.varint(testa.piano.size());
    for (const auto& p : testa.piano) {
        w.testo(p.nome);
        w.fisso(std::bit_cast<std::uint64_t>(p.x), 8);
        w.fisso(std::bit_cast<std::uint64_t>(p.y), 8);
        w.fisso(std::bit_cast<std::uint64_t>(p.tempo_s), 8);
        w.varint(static_cast<std::uint64_t>(p.id));
    }
    w.varint(testa.stato.size());
    w.b.insert(w.b.end(), testa.stato.begin(), testa.stato.end());
    w.varint(testa.regole.size());
    w.b.insert(w.b.end(), testa.regole.begin(), testa.regole.end());
    w.varint(testa.testo_missione.size());
    w.b.insert(w.b.end(), testa.testo_missione.begin(), testa.testo_missione.end());
    w.varint(testa.carico.size());
    w.b.insert(w.b.end(), testa.carico.begin(), testa.carico.end());
    w.varint(testa.interfaccia.size());
    w.b.insert(w.b.end(), testa.interfaccia.begin(), testa.interfaccia.end());
    w.varint(testa.conflitto.size());
    w.b.insert(w.b.end(), testa.conflitto.begin(), testa.conflitto.end());
    if (!a_punti_) w.testo(testa.versione_regole);
    w.varint(controlli_.size());
    for (const std::uint64_t h : controlli_) w.fisso(h, 8);
    w.varint(cambi_.size());
    std::uint32_t prima = 0;
    for (const Cambio& k : cambi_) {
        w.varint(k.passo - prima);
        prima = k.passo;
        scrivi_passo(w, k.c, a_punti_);
    }
    return std::move(w.b);
}

void RegistroComandi::salva(const std::string& percorso) const {
    const auto byte = in_byte();
    std::ofstream f(percorso, std::ios::binary);
    if (f) f.write(reinterpret_cast<const char*>(byte.data()), static_cast<std::streamsize>(byte.size()));
    if (!f) throw std::runtime_error("replay: non riesco a scrivere " + percorso);
}

RegistroComandi RegistroComandi::da_byte(const std::vector<std::uint8_t>& byte) {
    Lettura r{byte};
    r.serve(sizeof MAGIA);
    const bool ad_azioni = std::equal(std::begin(MAGIA), std::end(MAGIA), byte.begin());
    const bool nono = ad_azioni || std::equal(std::begin(MAGIA_9), std::end(MAGIA_9), byte.begin());
    const bool ottavo = nono || std::equal(std::begin(MAGIA_8), std::end(MAGIA_8), byte.begin());
    const bool settimo = ottavo || std::equal(std::begin(MAGIA_7), std::end(MAGIA_7), byte.begin());
    const bool sesto = settimo || std::equal(std::begin(MAGIA_6), std::end(MAGIA_6), byte.begin());
    const bool nuovo = sesto || std::equal(std::begin(MAGIA_5), std::end(MAGIA_5), byte.begin());
    const bool con_regole = nuovo || std::equal(std::begin(MAGIA_4), std::end(MAGIA_4), byte.begin());
    if (!con_regole && !std::equal(std::begin(MAGIA_3), std::end(MAGIA_3), byte.begin())) throw std::runtime_error("replay: non è un file di replay di questa versione");
    r.p = sizeof MAGIA;
    RegistroComandi o;
    o.a_punti_ = !ad_azioni;
    o.testa.versione = r.testo();
    o.testa.missione = r.testo();
    if (!nome_valido(o.testa.missione)) throw std::runtime_error("replay: il nome della missione non è valido");
    o.testa.dati = r.fisso(8);
    o.testa.seme = r.fisso(8);
    o.testa.impronta_finale = r.fisso(8);
    o.testa.fine = r.u8();
    o.testa.esito = r.u8();
    o.testa.voto = r.u8();
    o.passi_ = static_cast<std::uint32_t>(r.fisso(4));
    if (o.passi_ == 0 || o.passi_ > PASSI_MASSIMI) throw std::runtime_error("replay: la durata non è valida");
    const std::uint64_t np = r.varint();
    if (np > PUNTI_MASSIMI) throw std::runtime_error("replay: troppi punti nel piano di volo");
    for (std::uint64_t i = 0; i < np; ++i) {
        PuntoPiano p;
        p.nome = r.testo();
        p.x = r.reale64();
        p.y = r.reale64();
        p.tempo_s = r.reale64();
        const std::uint64_t id = r.varint();
        if (id > 1000000u) throw std::runtime_error("replay: un punto del piano non è valido");
        p.id = static_cast<int>(id);
        o.testa.piano.push_back(std::move(p));
    }
    const std::uint64_t ns = r.varint();
    if (ns > STATO_MASSIMO) throw std::runtime_error("replay: lo stato del teatro è troppo lungo, il file è rovinato");
    r.serve(ns);
    o.testa.stato.assign(byte.begin() + static_cast<std::ptrdiff_t>(r.p), byte.begin() + static_cast<std::ptrdiff_t>(r.p + ns));
    r.p += ns;
    if (con_regole) {
        const std::uint64_t nr = r.varint();
        if (nr > 4096) throw std::runtime_error("replay: le regole sono troppo lunghe, il file è rovinato");
        r.serve(nr);
        o.testa.regole.assign(byte.begin() + static_cast<std::ptrdiff_t>(r.p), byte.begin() + static_cast<std::ptrdiff_t>(r.p + nr));
        r.p += nr;
    }
    if (settimo) {
        const std::uint64_t nm = r.varint();
        if (nm > MISSIONE_MASSIMA) throw std::runtime_error("replay: il file della missione è troppo lungo, il file è rovinato");
        r.serve(nm);
        o.testa.testo_missione.assign(byte.begin() + static_cast<std::ptrdiff_t>(r.p), byte.begin() + static_cast<std::ptrdiff_t>(r.p + nm));
        r.p += nm;
    }
    if (ottavo) {
        // il carico e l'interfaccia al decollo (0.75), in testo: si controllano dopo, contro le armi e le baie
        for (std::string* q : {&o.testa.carico, &o.testa.interfaccia}) {
            const std::uint64_t n = r.varint();
            if (n > 4096) throw std::runtime_error("replay: il carico o l'interfaccia sono troppo lunghi, il file è rovinato");
            r.serve(n);
            q->assign(byte.begin() + static_cast<std::ptrdiff_t>(r.p), byte.begin() + static_cast<std::ptrdiff_t>(r.p + n));
            r.p += n;
        }
    }
    if (nono) {
        // il gradino di conflitto scelto (0.85): una chiave corta; si controlla dopo, contro i gradini che il motore conosce
        const std::uint64_t n = r.varint();
        if (n > 64) throw std::runtime_error("replay: il gradino di conflitto è troppo lungo, il file è rovinato");
        r.serve(n);
        o.testa.conflitto.assign(byte.begin() + static_cast<std::ptrdiff_t>(r.p), byte.begin() + static_cast<std::ptrdiff_t>(r.p + n));
        r.p += n;
    }
    if (ad_azioni) {
        // la versione di cui il volo segue le regole, se è un'altra: solo numeri e punti
        o.testa.versione_regole = r.testo();
        for (const char c : o.testa.versione_regole)
            if (c != '.' && (c < '0' || c > '9')) throw std::runtime_error("replay: la versione delle regole non è valida, il file è rovinato");
    }
    if (!nuovo) o.testa.regole += "r_traffico_aereo=0\n";
    if (!sesto) o.testa.regole += "r_traffico_militare=0\nr_caccia=0\n";
    const std::uint64_t nc = r.varint();
    if (nc != o.passi_ / PASSI_CONTROLLO || nc * 8 > r.restano()) throw std::runtime_error("replay: i punti di controllo non tornano");
    o.controlli_.reserve(nc);
    for (std::uint64_t i = 0; i < nc; ++i) o.controlli_.push_back(r.fisso(8));
    const std::uint64_t n = r.varint();
    if (n == 0 || n > o.passi_ || n > r.restano()) throw std::runtime_error("replay: il numero dei comandi non torna");
    o.cambi_.reserve(n);
    std::uint64_t passo = 0;
    for (std::uint64_t i = 0; i < n; ++i) {
        const std::uint64_t salto = r.varint();
        passo += salto;
        if ((i == 0) != (salto == 0) || passo >= o.passi_) throw std::runtime_error("replay: i passi dei comandi non tornano");
        o.cambi_.push_back({static_cast<std::uint32_t>(passo), leggi_passo(r, o.a_punti_)});
    }
    if (r.restano() != 0) throw std::runtime_error("replay: ci sono byte in più in fondo al file");
    return o;
}

RegistroComandi RegistroComandi::carica(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("replay: non riesco ad aprire " + percorso);
    const std::vector<std::uint8_t> byte{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    return da_byte(byte);
}

std::uint64_t impronta_dati(const std::string& cartella_dati, std::uint64_t* fino_0730) {
    namespace fs = std::filesystem;
    // le prime undici sono quelle fino alla 0.73.0, nello stesso ordine: l'impronta di allora è quella a metà strada
    static const char* CARTELLE[] = {"aerei", "armi", "danni", "missioni", "modelli", "radar", "scenari", "sensori", "siti", "terreno", "luoghi", "mondo", "carta", "traffico_aereo"};
    constexpr std::size_t FINO_0730 = 11;
    // 1.16.0: i lotti non contano. Un nastro vede quelli fino alla sua versione (RegoleVolo::lotti_fino), e un lotto pubblicato non cambia più: contarli
    // farebbe dire «altri dati» a ogni nastro vecchio appena se ne aggiunge uno, senza che per lui sia cambiato niente
    static const std::string LOTTI = "mondo/lotti/";
    std::uint64_t h = 14695981039346656037ull;
    const auto mescola = [&h](const char* p, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) h = (h ^ static_cast<unsigned char>(p[i])) * 1099511628211ull;
    };
    for (std::size_t i = 0; i < std::size(CARTELLE); ++i) {
        if (i == FINO_0730 && fino_0730) *fino_0730 = h;
        const fs::path base = fs::path(cartella_dati) / CARTELLE[i];
        if (!fs::exists(base)) continue;
        std::vector<fs::path> file;
        for (const auto& e : fs::recursive_directory_iterator(base))
            if (e.is_regular_file()) file.push_back(e.path());
        std::sort(file.begin(), file.end());
        std::vector<char> buf(1 << 16);
        for (const auto& p : file) {
            const std::string nome = fs::relative(p, cartella_dati).generic_string();
            if (nome.compare(0, LOTTI.size(), LOTTI) == 0) continue;
            mescola(nome.data(), nome.size());
            std::ifstream f(p, std::ios::binary);
            while (f.read(buf.data(), static_cast<std::streamsize>(buf.size())) || f.gcount() > 0)
                mescola(buf.data(), static_cast<std::size_t>(f.gcount()));
        }
    }
    return h;
}

// Il file (tutti i numeri in little endian; varint a 7 bit per byte, zigzag per quelli con segno):
//   «PRZRPLYA» (dalla 1.6.0: come il «9», ma il clic e la carta trascinata sono azioni, e dopo il gradino di conflitto c'è la versione di cui il volo segue
//   le regole, varint + byte, vuota se è quella di chi ha scritto; più bassa solo in un volo ripreso da un nastro di prima) ·
//   «PRZRPLY9» (i nastri fino alla 1.5.1: come l'«8», e dopo l'interfaccia il gradino di conflitto scelto, varint + byte: la chiave di app/conflitto.hpp; gli «8» non l'hanno e si rivedono a regola conflitto_085 spenta) ·
//   «PRZRPLY8» (dopo lo stato le regole, varint + byte, il file della missione, varint + byte, vuoto per quelle del gioco, poi il carico e l'interfaccia al decollo,
//   varint + byte ciascuno, in righe chiave=valore; i «7» non hanno carico e interfaccia: si rivedono col carico fisso e l'interfaccia di serie; i «6» non hanno il file; i «3» non hanno le regole;
//   i «3» e i «4» si rivedono senza traffico, i «5» senza i militari: l'hanno volato così) · versione, missione (varint + byte) · dati, seme, impronta finale (u64) · fine, esito, voto (u8) · passi (u32)
//   n punti (varint) · per ogni punto del piano al decollo: nome (varint + byte), x, y, tempo (double), id (varint)
//   n controlli (varint) · n × u64: l'impronta della scena ogni 600 passi
//   n cambi (varint) · per ogni cambio: passi dal cambio prima (varint) · bit (varint, enum Bit) · le parti indicate dai bit:
//     direzioni (u8, 2 bit a testa: x, y, pedale, manetta + 1) · brandeggio (4 zigzag a 1/4096 e 1/65536) · assi (float)
//     azione del clic (sotto; fino al «9» tipo u8, x, y zigzag, coi limiti fissi 640 e 480) · tasto dell'MFD (u8) · vista (varint + byte) · punta (3 double) ·
//     azione del trascinamento col destro (solo piano_sposta, carta, carta_mfd; fino al «9» 2 zigzag). Il bit 59 è il getto (0.75); il 60 il lancio delle contromisure (0.83); il 61 la leva della sonda (0.90); il 62 lo scatto del ФКП, tenuto (1.1.0); 53–58 dalla 0.76: grilletto, primo scatto, brandeggio al cursore dell'HUD, modo vicino, griglia, IFF
//   un'azione (app/azione.hpp): il tipo (u8, 1–13), poi
//     1 tasto: u8, 10 · MFD + tasto · 2 comando: nome (varint + byte), quale rettangolo (u8), verso (u8: 0 indietro, 1 premuto, 2 avanti, 3 segue la posizione, double), u, v (float)
//     3 ingrandisci: zona (varint + byte), livello (u8, 2 o 3), u, v (float) · 4 indietro · 5 manetta: posizione (double) · 6 rilascia
//     7 piano_clic: x, y, raggio (double, metri) · 8 piano_trascina, 9 piano_sposta, 11 carta_mfd: x, y (double, metri)
//     10 carta: x, y (double, metri), 2 · livello + segue (u8) · 12 blocco_foglio, 13 blocco_spunta: u8
// Un cambio vale fino al successivo.

}  // namespace prizrak
