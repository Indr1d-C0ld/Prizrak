#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "caccia.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "nato_prova.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "segnali.hpp"
#include "stato_teatro.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Correzione 0.84.1 (regola segnali_0841; dossier 37): lo scambio dei segnali fra intercettore e intercettato dentro il volo vero, col terreno,
// i radar, i quadri e i caccia veri. Lo scenario del Patto è quello del nodo 84: fuori corridoio a nord di Halle, in pace, firma ×1000, senza
// rispondere all'autenticazione; la coppia di Köthen arriva in 13–14 minuti. Quello della NATO è quello della 0.82.1: in cerchio
// sull'Hunsrück, la coppia di Bitburg. Il pilota della prova usa i comandi veri: la cloche per dondolare e per seguire, la manopola delle luci
// di formazione, la leva del carrello. Le istantanee della consegna escono con PRIZRAK_FOTO_0841=cartella.
namespace {

using Atto = ReazioneAerea::Caccia::Atto;

void prepara(VoloProva& v, double lat, double lon, double sul_terreno, double prua, bool pace, double ora_h, double tensione = -1.0) {
    if (tensione >= 0.0) {
        StatoTeatro s;
        s.tensione = tensione;
        v.imposta_stato(s);
    }
    if (pace) v.armi_ferme(true);
    v.imposta_ora(ora_h * 3600.0);
    v.imposta_partenza(lat, lon, sul_terreno, prua);
    v.imposta_sole(290, ora_h, lat, lon);
    v.prova_esercitazione(0);
}
void regole_di_prova(RegoleVolo& r, bool regola) {
    r.firma = 1000.0;
    r.danni = 1;
    r.guasti_avionica = false;
    r.segnali_0841 = regola;
}
// `portata`: la regola portata_01012 (0.102.1); spenta per i copioni scritti sui tempi dei radar d'allora (Copione::radar_di_prima)
std::unique_ptr<VoloProva> in_volo(double lat, double lon, double sul_terreno, double prua, bool pace, double ora_h, bool regola = true, bool in_cerchio = true, double tensione = -1.0,
                                   bool portata = true) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    regole_di_prova(r, regola);
    r.portata_01012 = portata;
    v->imposta_regole(r);
    prepara(*v, lat, lon, sul_terreno, prua, pace, ora_h, tensione);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    v->passo({}, DT);
    if (in_cerchio) v->aereo_prova().sau_circuito(v->aereo().stato().x + 8000.0, v->aereo().stato().y, 8000.0, 1);
    return v;
}
const ReazioneAerea::Caccia* della_coppia(const VoloProva& v, bool patto, bool capo) {
    // (0.84.3: se le coppie alzate per lui sono più d'una, quella che gli sta accanto: dentro una missione la prima può essere già rientrata,
    // e la prova guardava quella per tutto il volo)
    const ReazioneAerea::Caccia* primo = nullptr;
    if (const ReazioneAerea* re = v.reazione())
        for (const auto& c : re->caccia())
            if (c->patto == patto && c->capo == capo && c->pratica >= 0 && re->per_il_prizrak(c->pratica) && c->fase != ReazioneAerea::Fase::in_attesa) {
                if (c->fase == ReazioneAerea::Fase::scorta) return c.get();
                if (!primo) primo = c.get();
            }
    return primo;
}
std::string storia(const VoloProva& v, int id = 1) {
    std::string s;
    for (const auto& f : v.fatti_cielo())
        if (f.tipo == FattoCielo::Tipo::caccia && f.id_vero == id) s += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
    return s;
}
std::string verbale(const VoloProva& v) {
    std::string s;
    for (const RigaVerbale& r : v.verbale_segnali()) s += "\n    " + std::to_string(static_cast<int>(r.t)) + " s  " + r.testo();
    return s;
}
bool nel_verbale(const VoloProva& v, const std::string& a, const std::string& b = {}) {
    for (const RigaVerbale& r : v.verbale_segnali())
        if (const std::string t = r.testo(); t.find(a) != std::string::npos && (b.empty() || t.find(b) != std::string::npos)) return true;
    return false;
}
double quando_verbale(const VoloProva& v, const std::string& a) {
    for (const RigaVerbale& r : v.verbale_segnali())
        if (r.testo().find(a) != std::string::npos) return r.t;
    return -1.0;
}
bool nella_storia(const VoloProva& v, const std::string& s, int id = 1) {
    return std::any_of(v.fatti_cielo().begin(), v.fatti_cielo().end(), [&](const FattoCielo& f) { return f.id_vero == id && f.testo.find(s) != std::string::npos; });
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
// PRIZRAK_FOTO_0842=cartella (o PRIZRAK_FOTO_0841): le istantanee della consegna, dalla vista di prova (solo disegno)
const char* cartella_foto() {
    if (const char* c = std::getenv("PRIZRAK_FOTO_0843")) return c;
    const char* c = std::getenv("PRIZRAK_FOTO_0842");
    return c ? c : std::getenv("PRIZRAK_FOTO_0841");
}
void foto_da(VoloProva& v, const std::string& nome, std::array<double, 3> da, std::array<double, 3> verso) {
    const char* c = cartella_foto();
    if (!c) return;
    v.prova_vista_da(da, verso);
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
    v.prova_vista_soggetto({}, 0.0);
}
void foto_cabina(VoloProva& v, const std::string& nome) {
    const char* c = cartella_foto();
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
// un punto accanto a quell'aereo: tanti metri dietro, a destra e sopra, secondo la sua prua
std::array<double, 3> accanto_a(double x, double y, double z, double prua, double dietro, double destra, double su) {
    return {x - std::sin(prua * G) * dietro + std::cos(prua * G) * destra, y - std::cos(prua * G) * dietro - std::sin(prua * G) * destra, z + su};
}

// Il pilota della prova, a mano: tiene una prua e una quota con la cloche, e una velocità con la manetta
ComandiBanco verso(const VoloProva& v, double prua, double quota, double v_ms = -1.0, double inclinazione = 45.0, double vz_voluta = 0.0) {
    ComandiBanco c;
    const auto& s = v.aereo().stato();
    const double errore = std::remainder(prua - v.aereo().prua(), 360.0);
    c.volo.cloche_analogica = true;
    // con mano leggera: una correzione brusca passerebbe i 15° dall'altra parte, e a chi guarda sembrerebbe un dondolio
    c.volo.cloche_x = std::clamp((std::clamp(errore * 2.0, -inclinazione, inclinazione) - v.aereo().rollio()) / 60.0, -0.5, 0.5);
    const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (quota - s.z) - 0.05 * (v.aereo().velocita_verticale() - vz_voluta), -1.0, 4.0);
    c.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
    if (v_ms > 0.0) {
        c.volo.manetta_analogica = true;
        c.volo.manetta = std::clamp(0.5 + (v_ms - v.aereo().velocita()) * 0.03, 0.0, 1.0);
        c.aerofreno = v.aereo().velocita() > v_ms + 15.0;
    }
    return c;
}
// il dondolio del pilota: l'ala a 30° da una parte e dall'altra, un secondo e mezzo per parte. Rende la cloche
double dondolio(const VoloProva& v, int passi_da_inizio, int per_parte = 90) {
    const double voluta = (passi_da_inizio / per_parte) % 2 == 0 ? 30.0 : -30.0;
    return std::clamp((voluta - v.aereo().rollio()) / 25.0, -0.8, 0.8);
}
// segue quel caccia: dietro di lui e a destra, dove il caccia l'ha messo per la serie 1, alla sua quota. La distanza la tiene il caccia, che
// regola la sua velocità su chi lo segue: qui la manetta non si tocca
ComandiBanco segui(const VoloProva& v, const ReazioneAerea::Caccia& c, double v_ms = -1.0) {
    const auto& s = v.aereo().stato();
    const auto p = accanto_a(c.x, c.y, c.z, c.prua, 150.0, 40.0, -15.0);
    const double d = std::hypot(p[0] - s.x, p[1] - s.y);
    // lontano dal posto punta al posto; vicino prende la sua prua
    const double prua = d > 400.0 ? std::atan2(p[0] - s.x, p[1] - s.y) / G : c.prua + std::clamp(std::remainder(std::atan2(p[0] - s.x, p[1] - s.y) / G - c.prua, 360.0) * 0.3, -15.0, 15.0);
    // da vicino corregge piano, come chi vola in coda a un altro: mai oltre i 12° d'inclinazione, se no ogni correzione sembrerebbe un dondolio
    // e scende con lui: chi segue guarda la quota e il variometro di chi guida
    return verso(v, prua, p[2], v_ms, d > 250.0 ? 35.0 : 12.0, c.vz);
}

struct Copione {
    bool patto = true;
    double ora_h = 11.0;
    int luci = 0;               // le luci di navigazione per tutto il volo
    bool dondola = true;        // risponde alla serie 1 col dondolio
    bool segue = true;          // e poi segue il caccia
    bool fugge = false;         // alla serie 1 vira via di 150° a manetta piena
    double prua_dopo = -1.0;    // se non segue, dopo la serie 1 prende questa prua
    bool finestra = true;       // dentro la finestra oraria della sortita: la terra, cercando, trova chi sa
    int luci_gesto = 0;         // 5: accende e spegne a ritmo regolare; 6: irregolare (dopo la serie 1)
    bool serie4 = false;        // sopra la pista rialza il carrello
    bool atterra = false;       // dopo la serie 3 atterra
    int traccianti = -1;        // 0: il reparto non li ha; 1: li ha; −1: dal seme
    double dopo_s = 150.0;      // quanto si va avanti dopo la fine (il richiamo, il primo colpo, l'atterraggio, la riga cercata)
    const char* fino_a = nullptr;   // la riga del verbale che chiude la prova
    double al_massimo_min = 45.0;
    bool regola = true;
    const char* foto_serie1 = nullptr;
    const char* foto_serie3 = nullptr;
    const char* foto_sotto = nullptr;
    // --- 0.84.2 ---
    double tempi_arrivo = 1.0;      // accorcia la catena fino al decollo dei caccia (età della traccia, ordine, prontezza), non lo scambio
    bool radio_seguendo = false;    // mentre il caccia guida: leva SILENZIO giù e il tasto della radio (WILCO)
    bool radio_dopo_luci = false;   // finito il gesto con le luci: il tasto della radio (CAN NOT, MAYDAY)
    bool ripensa = false;           // ignora la serie 1; alla prima raffica dondola, e da lì segue
    bool codice_accanto = false;    // col caccia accanto, quando i nostri richiedono il codice, manda quello giusto
    int esercitazione = 0;          // 1: i nostri sono in esercitazione
    double tensione = -1.0;         // ≥ 0: la tensione del teatro (1: crisi), e non è più pace
    bool circuito_vero = false;     // l'atterraggio volato per intero dietro al caccia, senza essere messi sul finale
    bool luci_sulla_pista = false;  // serie 4 di notte: sopra la pista lampeggia le luci di formazione
    double v_ms = -1.0;             // se positiva, il Prizrak tiene questa velocità fin dall'inizio (per stare sotto la minima dei caccia)
    double visibilita_m = -1.0;     // se positiva, la visibilità con cui guardano i caccia
    double faro_gradi = -1.0;       // se positivo, il mezzo cono del faro dei caccia (numero forzato, solo per la prova)
    int dondolio_passi = 90;        // quanti passi per parte nel dondolio del pilota (un aereo lento rolla piano)
    const char* foto_segnale = nullptr;   // la cabina con la riga del segnale riconosciuto
    // --- 0.84.3 ---
    int leva_soccorso = 2;          // dove sta la leva SOCCORSO quando si preme il tasto della radio: 2 ascolto e trasmissione, 1 ascolto, 0 spento
    bool radio_all_arrivo = false;  // col caccia accanto, prima della serie 1: il tasto della radio (da soli si può dire solo MAYDAY)
    bool radio_due_volte = false;   // cinque secondi dopo, il tasto un'altra volta
    const char* foto_pronta = nullptr;   // la cabina con la frase pronta, prima di premere il tasto
    double dopo_radio_s = -1.0;     // se positivo, la prova finisce tanti secondi dopo il tasto della radio
    // --- 0.102.1 ---
    bool radar_di_prima = false;    // il copione è scritto sui tempi dei radar d'allora: vola con la regola portata_01012 spenta
};
struct Esito {
    bool arrivato = false, serie1 = false, visto_dondolio = false, riferito = false, richiamo = false, serie2 = false, serie3 = false, raffica = false, ordine = false, sparato = false, riconosciuto = false;
    bool rientrati = false, a_terra = false, schiantato = false;
    int dondolii = 0;
    double capo_lato_m = 0.0, capo_avanti_m = 0.0, capo_su_m = 0.0, gregario_dietro_m = 0.0, gregario_su_m = 0.0;   // in fase I
    double capo_minimo_m = 1e9, fase2_minimo_m = 1e9, sotto_m = 0.0, altro_lato_m = 0.0;
    double capo_v_min = 1e9, capo_lento_v_min = 1e9;   // 0.84.2: la velocità più bassa del capo in scorta, e mentre fa i circuiti a ippodromo
    bool capo_lento = false;
    double rollio_min = 0.0, rollio_max = 0.0;   // nel dondolio del pilota
    double finale_da_m = 0.0;                    // il circuito volato davvero: a che distanza dalla soglia ha preso il finale
    VoloProva::Fermo fermo = VoloProva::Fermo::no;
    std::string storia, verbale, riga, campo, sentite;   // sentite: le frasi arrivate in cuffia
    std::uint64_t impronta = 0;
    std::vector<std::uint64_t> controlli;
    std::unique_ptr<VoloProva> volo;
    VoloProva* v = nullptr;
};

// Un'intercettazione intera. `m`: dentro una missione (per il debriefing). `reg`: registra i comandi. `da`: li rilegge dal nastro, e il pilota non fa niente
Esito scambio(const Copione& k, ScenaMissione* m = nullptr, RegistroComandi* reg = nullptr, const RegistroComandi* da = nullptr) {
    Esito r;
    const double lat = k.patto ? 51.42 : 50.0, lon = k.patto ? 11.70 : 7.6, sul_terreno = k.patto ? 3000.0 : 3500.0;
    if (m) {
        prepara(m->volo(), lat, lon, sul_terreno, 0.0, false, k.ora_h);   // pace o guerra le dice la missione
        ComandiBanco q;
        q.volo.quota = true;
        m->passo(q, DT);
        m->passo({}, DT);
        m->volo().aereo_prova().sau_circuito(m->volo().aereo().stato().x + 8000.0, m->volo().aereo().stato().y, 8000.0, 1);
        r.v = &m->volo();
    } else {
        r.volo = in_volo(lat, lon, sul_terreno, 0.0, k.tensione < 0.0, k.ora_h, k.regola, true, k.tensione, !k.radar_di_prima);
        r.v = r.volo.get();
    }
    VoloProva& v = *r.v;
    v.prova_luci(k.luci);
    if (k.esercitazione != 0) v.prova_esercitazione(k.esercitazione);
    if (k.visibilita_m > 0.0) v.prova_visibilita(k.visibilita_m);
    bool tempi_messi = false, radio_fatta = false, ripensato = false, codice_mandato = false, fotografato_segnale = false;
    int luci_pista_da = -1, radio_da = -1, radio_n = -1000;
    bool quota_bassa_presa = false;
    int lento_da = -1, circuito_fase = 0;
    double circuito_lato = 0.0;
    if (!k.finestra) v.imposta_corridoi({}, 5.0);
    const auto passa = [&](const ComandiBanco& q) {
        const ComandiBanco pulito = RegistroComandi::puliti(q);
        if (m) m->passo(pulito, DT);
        else v.passo(pulito, DT);
        if (reg) {
            reg->aggiungi(pulito, v.ultimo_brandeggio());
            if (reg->passi() % RegistroComandi::PASSI_CONTROLLO == 0) reg->controllo(v.impronta());
        }
    };
    bool rallentato = false, a_mano = false, formazione = false, fotografato1 = false, fotografato3 = false, fotografato_sotto = false, carrello_giu = false, carrello_su = false, finale = false, tocca = false, traccianti_messi = false, finita = false;
    int dondola_da = -1, luci_da = -1, dopo = 0, serie_viste = 0, carrello_da = 0, frena = 0;
    double prua0 = 0.0, quota0 = 0.0, becc_prima = 0.0, assetto_sentiero = -99.0;
    const int limite = da ? static_cast<int>(da->passi()) : static_cast<int>(k.al_massimo_min * 3600.0);
    for (int n = 0; n < limite && !v.schiantato(); ++n) {
        if (da) {
            v.passo(da->al_passo(static_cast<std::size_t>(n)), DT);
            if ((n + 1) % RegistroComandi::PASSI_CONTROLLO == 0) r.controlli.push_back(v.impronta());
            continue;
        }
        if (k.traccianti >= 0 && !traccianti_messi && v.reazione_per_prova()) traccianti_messi = true, v.reazione_per_prova()->numeri_segnali_prova().p_senza_traccianti = k.traccianti == 0 ? 1.0 : 0.0;
        if (!tempi_messi && v.reazione_per_prova()) {
            tempi_messi = true;
            v.reazione_per_prova()->prova_tempi_arrivo(k.tempi_arrivo);
            if (k.faro_gradi > 0.0) v.reazione_per_prova()->numeri_segnali_prova().faro_gradi = k.faro_gradi;
        }
        const ReazioneAerea::Caccia* c = della_coppia(v, k.patto, true);
        const ReazioneAerea::Caccia* g = della_coppia(v, k.patto, false);
        const auto& s = v.aereo().stato();
        const bool accanto = c && c->fase == ReazioneAerea::Fase::scorta;
        ComandiBanco q;
        if (accanto) {
            r.arrivato = true;
            r.capo_v_min = std::min(r.capo_v_min, c->v);
            if (c->lento) r.capo_lento = true, r.capo_lento_v_min = std::min(r.capo_lento_v_min, c->v);
            if (c->serie1 < serie_viste) serie_viste = 0;   // il caccia ricomincia la serie 1 (un altro campo, un ripensamento)
            const double dc = std::hypot(std::hypot(c->x - s.x, c->y - s.y), c->z - s.z);
            r.capo_minimo_m = std::min(r.capo_minimo_m, dc);
            if (c->atto == Atto::fase2 && c->sul_posto) r.fase2_minimo_m = std::min(r.fase2_minimo_m, dc);
            const auto vel = v.aereo().verso_mondo({s.u, s.v, s.w});
            const double pr = std::atan2(vel[0], vel[1]), ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
            // le posizioni in fase I, quando il capo è sul posto
            if (c->atto == Atto::fase1 && c->sul_posto) {
                r.capo_avanti_m = (c->x - s.x) * ax + (c->y - s.y) * ay, r.capo_lato_m = (c->x - s.x) * dx + (c->y - s.y) * dy, r.capo_su_m = c->z - s.z;
                if (g && g->fase == ReazioneAerea::Fase::scorta) r.gregario_dietro_m = -((g->x - s.x) * ax + (g->y - s.y) * ay), r.gregario_su_m = g->z - s.z;
            }
            if (c->atto == Atto::sotto && c->sul_posto) r.sotto_m = c->z - s.z;
            if (c->atto == Atto::altro_lato && c->sul_posto) r.altro_lato_m = (c->x - s.x) * dx + (c->y - s.y) * dy;
            if (k.foto_sotto && !fotografato_sotto && c->atto == Atto::sotto && c->sul_posto) {
                fotografato_sotto = true;
                foto_da(v, k.foto_sotto, accanto_a(s.x, s.y, s.z, v.aereo().prua(), 55.0, 40.0, -85.0), {s.x, s.y, s.z - 25.0});
            }
            if ((c->atto == Atto::dondola || c->atto == Atto::attesa) && c->serie1 > serie_viste) {
                // la serie 1 è cominciata: da qui si pilota a mano
                serie_viste = c->serie1;
                r.serie1 = true;
                if (!a_mano) {
                    a_mano = true, quota0 = s.z;
                    prua0 = k.fugge ? v.aereo().prua() + 150.0 : v.aereo().prua();
                }
                if ((k.dondola || ripensato) && dondola_da < 0) dondola_da = n + 180;   // tre secondi per accorgersene
                if (k.luci_gesto != 0 && luci_da == -1) luci_da = n + 180;
                if (k.radio_seguendo && radio_da < 0 && !radio_fatta) radio_da = n + 60 * 14;   // finito il dondolio del caccia, mentre aspetta la risposta
            }
            if (k.foto_serie1 && !fotografato1 && c->atto == Atto::dondola && std::abs(c->rollio_gesto) > 30.0 && (k.ora_h < 20.0 || c->luci)) {
                fotografato1 = true;
                foto_cabina(v, std::string(k.foto_serie1) + "_dalla_cabina");
                foto_da(v, k.foto_serie1, accanto_a(s.x, s.y, s.z, v.aereo().prua(), 42.0, 20.0, 12.0), {(c->x + s.x) * 0.5, (c->y + s.y) * 0.5, (c->z + s.z) * 0.5});
                // e da vicino, dalla parte del caccia: lui in primo piano che dondola, il Prizrak dietro a destra
                foto_da(v, std::string(k.foto_serie1) + "_da_vicino", accanto_a(c->x, c->y, c->z, c->prua, -28.0, -22.0, 6.0), {(c->x * 3.0 + s.x) * 0.25, (c->y * 3.0 + s.y) * 0.25, (c->z * 3.0 + s.z) * 0.25});
            }
            if (k.foto_serie3 && !fotografato3 && c->atto == Atto::circuito && c->carrello && c->sorvolo) {
                // nell'istante del sorvolo: il caccia col carrello giù sopra la pista, visto da dietro e da sopra, con la pista sotto
                fotografato3 = true;
                foto_da(v, k.foto_serie3, accanto_a(c->x, c->y, c->z, c->prua, 40.0, -24.0, 16.0), {c->x, c->y, c->z - 6.0});
                foto_da(v, std::string(k.foto_serie3) + "_di_fianco", accanto_a(c->x, c->y, c->z, c->prua, -6.0, -34.0, -3.0), {c->x, c->y, c->z - 1.0});
            }
        }
        if (a_mano) {
            const bool guida = accanto && (c->atto == Atto::guida || c->atto == Atto::circuito);
            // dove sta andando: se segue, dietro al caccia; se no, dritto
            if ((k.segue || ripensato) && accanto && guida && c->lento && c->atto == Atto::guida) {
                // 0.84.2: il caccia non può stargli davanti (fa i circuiti a ippodromo): seguirlo è prendere la rotta verso il campo che indica
                const Campo* campo = nullptr;
                for (const Campo& b : v.reazione()->campi())
                    if (b.nome == "Köthen" && b.vera) campo = &b;
                REQUIRE(campo);
                q = verso(v, std::atan2(campo->x - s.x, campo->y - s.y) / G, quota0);
            } else if ((k.segue || ripensato) && accanto && guida) {
                // verso il campo si rallenta: il carrello non si abbassa oltre i 500 km/h
                const bool lento = c->atto == Atto::circuito;
                if (lento) rallentato = true;
                q = segui(v, *c, lento ? 125.0 : rallentato ? 170.0 : -1.0);
                if (lento && c->carrello && !carrello_giu && v.aereo().velocita_indicata() < 135.0) q.carrello = true, carrello_giu = true, carrello_da = n;
                if (k.serie4 && c->sorvolo && carrello_giu && !carrello_su) {
                    // la serie 4 va fatta come dice la tavola: sopra la pista, fra 300 e 600 m sul campo. Il pilota lascia la coda del caccia, passa
                    // sul centro della pista a 450 m e lì rialza il carrello
                    const Campo* campo = nullptr;
                    double meglio = 1e18;
                    for (const Campo& b : v.reazione()->campi())
                        if (const double d = std::hypot(b.x - c->x, b.y - c->y); b.vera && d < meglio) meglio = d, campo = &b;
                    const double dal_centro = std::hypot(campo->x - s.x, campo->y - s.y), alto = s.z - campo->z;
                    q = verso(v, std::atan2(campo->x - s.x, campo->y - s.y) / G, campo->z + 450.0, 125.0);
                    if (dal_centro < 1200.0 && alto > 320.0 && alto < 580.0 && v.configurazione().carrello_fuori() && n - carrello_da > 300) q.carrello = true, carrello_su = true;
                }
                if (k.serie4 && carrello_su && !v.configurazione().carrello_fuori() && c->atto != Atto::circuito) carrello_giu = carrello_su = false;   // per il secondo campo
            } else {
                // chi non segue: tiene la sua prua finché il caccia fa il segnale; quando quello vira verso il campo, lui prende la sua strada
                if (k.prua_dopo >= 0.0 && accanto && c->atto != Atto::dondola && c->atto != Atto::attesa && c->atto != Atto::davanti) prua0 = k.prua_dopo;
                // (0.84.2: chi ha già rallentato per il circuito tiene la quota e la velocità che ha: tornare su ai 3000 m senza manetta era uno stallo)
                if (rallentato && !quota_bassa_presa) quota_bassa_presa = true, quota0 = s.z, prua0 = v.aereo().prua();
                q = verso(v, prua0, quota0, rallentato ? 130.0 : -1.0);
            }
            if (dondola_da >= 0 && n >= dondola_da) {
                // l'ala a 30° da una parte e dall'altra, un secondo e mezzo per parte, quattro volte
                const int da_n = n - dondola_da;
                q.volo.cloche_x = dondolio(v, da_n, k.dondolio_passi);
                r.rollio_min = std::min(r.rollio_min, v.aereo().rollio()), r.rollio_max = std::max(r.rollio_max, v.aereo().rollio());
                if (da_n == 0) ++r.dondolii;
                if (da_n >= k.dondolio_passi * 4) dondola_da = -1;
            }
            if (luci_da >= 0 && n >= luci_da) {
                // le luci di formazione, accese e spente: a ritmo regolare un secondo e un secondo; irregolare come viene
                const int da_n = n - luci_da;
                static const int IRREGOLARE[10] = {0, 20, 110, 130, 250, 280, 320, 440, 460, 560};
                bool cambia = false;
                if (k.luci_gesto == 5) cambia = da_n % 60 == 0 && da_n < 60 * 10;
                else
                    for (const int w : IRREGOLARE) cambia = cambia || da_n == w;
                if (cambia) formazione = !formazione, v.prova_luci_formazione(formazione);
                if (da_n > 60 * 11) luci_da = -2;
            }
            // --- 0.84.2 ---
            // la cabina con la riga del segnale riconosciuto
            if (k.foto_segnale && !fotografato_segnale && nel_registro(v, "SEGNALE: NON POSSO ESEGUIRE")) fotografato_segnale = true, foto_cabina(v, k.foto_segnale);
            // la risposta a voce: la leva SILENZIO giù, e il tasto 5 delle manette. Nessun tasto nuovo
            if ((k.radio_seguendo && radio_da >= 0 && n >= radio_da && !radio_fatta) || (k.radio_dopo_luci && luci_da == -2 && !radio_fatta)) {
                radio_fatta = true, radio_n = n;
                v.radio_leve(true, false, 2);
                v.prova_leva_soccorso(k.leva_soccorso);   // 0.84.3: è la leva SOCCORSO a dire dove parla il tasto
                if (k.foto_pronta) foto_cabina(v, k.foto_pronta);
                ComandiBanco z;
                v.prova_comando("man_radio", z);
            }
            // il ripensamento: ha ignorato la serie 1; alla prima raffica che vede dondola, e da lì segue
            // (quando il caccia gli è tornato accanto: da più d'un chilometro un dondolio non si legge)
            if (k.ripensa && !ripensato && n % 30 == 0 && accanto && std::hypot(c->x - s.x, c->y - s.y) < 400.0 && nel_registro(v, "TRACCIANTI DAVANTI A NOI")) ripensato = true, dondola_da = n + 60;
            // serie 4 di notte: passa sopra la pista a 450 m e lì lampeggia le luci di formazione (il carrello di notte non si vede)
            if (k.luci_sulla_pista && accanto && c->sorvolo) {
                const Campo* campo = nullptr;
                double meglio = 1e18;
                for (const Campo& b : v.reazione()->campi())
                    if (const double d = std::hypot(b.x - c->x, b.y - c->y); b.patto == k.patto && d < meglio) meglio = d, campo = &b;
                const double dal_centro = std::hypot(campo->x - s.x, campo->y - s.y), alto = s.z - campo->z;
                if (luci_pista_da == -1) {
                    q = verso(v, std::atan2(campo->x - s.x, campo->y - s.y) / G, campo->z + 450.0, 125.0);
                    if (dal_centro < 1500.0 && alto > 320.0 && alto < 580.0) luci_pista_da = n;
                } else if (luci_pista_da >= 0) {
                    q = verso(v, v.aereo().prua(), campo->z + 450.0, 125.0);
                    if ((n - luci_pista_da) % 30 == 0) formazione = !formazione, v.prova_luci_formazione(formazione);
                    if (n - luci_pista_da > 30 * 9) luci_pista_da = -2;
                }
            }
            // 0.84.2: il circuito volato davvero. Visto il caccia sorvolare la pista col carrello giù, il pilota vola il suo circuito a vista: il
            // sottovento fino a 8 km dalla soglia e 3 km di lato, la virata base, l'asse della pista preso a 45°, e da lì il finale coi comandi
            // di sempre. Nessuno lo mette sul finale
            if (k.atterra && k.circuito_vero && accanto && c->sorvolo && carrello_giu && !finale && n - carrello_da > 300) {
                if (circuito_fase == 0) {
                    const Campo* campo = nullptr;
                    double meglio = 1e18;
                    for (const Campo& b : v.reazione()->campi())
                        if (const double d = std::hypot(b.x - c->x, b.y - c->y); b.vera && d < meglio) meglio = d, campo = &b;
                    REQUIRE(campo);
                    r.campo = campo->nome;
                    v.guida_su(campo->nome);
                    circuito_fase = 1;
                }
                const PistaGuida p = v.guida().pista();
                const double ux = std::sin(p.prua * G), uy = std::cos(p.prua * G);
                const double sx = p.x - ux * p.lunghezza / 2.0, sy = p.y - uy * p.lunghezza / 2.0;
                const double lungo = (s.x - sx) * ux + (s.y - sy) * uy, lato = (s.x - sx) * uy - (s.y - sy) * ux;   // lato: positivo a destra dell'asse, guardando nel senso d'atterraggio
                if (circuito_lato == 0.0) circuito_lato = lato >= 0.0 ? 1.0 : -1.0;
                const double quota = p.z + 450.0;
                if (circuito_fase == 1) {
                    const double px = sx - ux * 8000.0 + uy * circuito_lato * 3000.0, py = sy - uy * 8000.0 - ux * circuito_lato * 3000.0;
                    q = verso(v, std::atan2(px - s.x, py - s.y) / G, quota, 115.0, 35.0);
                    if (std::hypot(px - s.x, py - s.y) < 1300.0) circuito_fase = 2;
                } else {
                    q = verso(v, p.prua - std::clamp(lato * 0.03, -45.0, 45.0), quota, 100.0, 35.0);
                    if (std::abs(lato) < 150.0 && std::abs(std::remainder(v.aereo().prua() - p.prua, 360.0)) < 10.0 && lungo < -3000.0) {
                        finale = true;
                        r.finale_da_m = -lungo;
                        for (int i = 0; i < 3; ++i) {
                            ComandiBanco f = q;
                            f.flap_giu = true;
                            passa(f);
                        }
                    }
                }
            }
            // l'atterraggio: dopo la serie 3 il pilota della prova è messo sul finale di quella pista a 8 km (la prova salta il circuito a vista,
            // che non è materia dei segnali) e atterra coi comandi veri, come in prove_suolo.cpp
            if (k.atterra && !k.circuito_vero && accanto && c->sorvolo && carrello_giu && !finale && n - carrello_da > 600) {
                finale = true;
                const Campo* campo = nullptr;
                double meglio = 1e18;
                for (const Campo& b : v.reazione()->campi())
                    if (const double d = std::hypot(b.x - c->x, b.y - c->y); b.vera && d < meglio) meglio = d, campo = &b;
                REQUIRE(campo);
                r.campo = campo->nome;
                v.guida_su(campo->nome);
                const PistaGuida p = v.guida().pista();
                const double ux = std::sin(p.prua * G), uy = std::cos(p.prua * G);
                const double sx = p.x - ux * p.lunghezza / 2.0, sy = p.y - uy * p.lunghezza / 2.0, d0 = 8000.0;
                v.aereo_prova().inizia(sx - ux * d0, sy - uy * d0, p.z + 15.0 + d0 * std::tan(GuidaAtterraggio::SENTIERO * G), p.prua, 290.0 / 3.6, 2500.0);
                v.guida_su(campo->nome);
                for (int i = 0; i < 3; ++i) {
                    ComandiBanco f;
                    f.flap_giu = true;
                    passa(f);
                }
            }
            if (finale) {
                const PistaGuida p = v.guida().pista();
                const LetturaGuida l = v.guida().leggi(s.x, s.y, s.z);
                const double h = s.z - p.z, scende = -v.aereo().verso_mondo({s.u, s.v, s.w})[2], kmh = v.aereo().velocita_indicata() * 3.6;
                q = {};
                q.volo.cloche_analogica = q.volo.manetta_analogica = true;
                if (!tocca) {
                    double voluta = std::sin(GuidaAtterraggio::SENTIERO * G) * s.u;
                    if (h > 20.0) voluta += std::clamp(l.sentiero * 8.0, -3.0, 3.0);
                    if (h < 9.0) voluta = std::max(0.9, 0.2 * h + 0.5);
                    q.volo.cloche_y = std::clamp((scende - voluta) * 0.12 + (v.aereo().nz() < 1.0 ? 0.05 : 0.0), -0.4, 0.4);
                    if (h < 9.0) {
                        if (assetto_sentiero < -90.0) assetto_sentiero = v.aereo().beccheggio();
                        const double voluto = assetto_sentiero + std::min((9.0 - h) * 0.6, 4.0);
                        q.volo.cloche_y = std::clamp((voluto - v.aereo().beccheggio()) * 0.08 - (v.aereo().beccheggio() - becc_prima) / DT * 0.06, -0.4, 0.4);
                    }
                    q.volo.cloche_x = std::clamp(-l.lato * 0.002 - v.aereo().rollio() * 0.03 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.02, -0.5, 0.5);
                    q.aerofreno = h > 2.0;
                    q.volo.manetta = h < 9.0 ? 0.0 : std::clamp(0.35 + (290.0 - kmh) * 0.03, 0.0, 1.0);
                    if (v.a_terra()) tocca = true;
                } else {
                    q.volo.manetta = 0.0;
                    q.volo.cloche_y = kmh < 200.0 ? -0.3 : 0.0;
                    q.volo.pedaliera = std::clamp(-l.lato * 0.02 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.1, -1.0, 1.0);
                    q.aerofreno = true;
                    q.freni = ++frena > 180;
                }
                becc_prima = v.aereo().beccheggio();
            }
        }
        // --- 0.84.3 ---
        // col caccia accanto, prima che faccia la serie 1: leva SOCCORSO su trasmissione, SILENZIO giù, e il tasto 5 delle manette
        if (k.radio_all_arrivo && !radio_fatta && accanto && c->serie1 < 1 && c->sul_posto) {
            if (radio_da < 0) radio_da = n + 180;
            if (n >= radio_da) {
                radio_fatta = true, radio_n = n;
                v.radio_leve(true, false, 2);
                v.prova_leva_soccorso(k.leva_soccorso);
                if (k.foto_pronta) foto_cabina(v, k.foto_pronta);
                ComandiBanco z;
                v.prova_comando("man_radio", z);
            }
        }
        if (k.radio_due_volte && radio_fatta && n == radio_n + 300) {
            ComandiBanco z;
            v.prova_comando("man_radio", z);
        }
        // --- 0.84.2 ---
        // il codice giusto mandato col caccia accanto, quando i nostri lo richiedono di nuovo
        if (k.codice_accanto && accanto && !codice_mandato && v.autenticazione().in_richiesta()) {
            codice_mandato = true;
            v.ruote_prova(v.autenticazione().atteso(k.ora_h + n / 216000.0));
            q.autentica = true;
        }
        // un Prizrak lento, sotto la velocità minima dei caccia: flap a 20 e manetta
        if (k.v_ms > 0.0 && !finale && (accanto || lento_da >= 0)) {
            if (lento_da < 0) lento_da = n;
            if (n - lento_da < 2) q.flap_giu = true;
            q.volo.manetta_analogica = true;
            q.volo.manetta = std::clamp(0.5 + (k.v_ms - v.aereo().velocita()) * 0.05, 0.0, 1.0);
            q.aerofreno = v.aereo().velocita() > k.v_ms + 10.0;
        }
        passa(q);
        if (std::getenv("PRIZRAK_SEGNALI_DEBUG") && n % 300 == 0 && (r.arrivato || (c && std::hypot(c->x - s.x, c->y - s.y) < 8000.0)))
            std::printf("    t %.0f  capo %s fase %d atto %d d %.0f  prua %.0f/%.0f  v %.0f/%.0f  z %.0f/%.0f roll %.0f carrello %d/%d faro %d radar %d\n", n / 60.0, c ? c->nominativo.c_str() : "-", c ? static_cast<int>(c->fase) : -1,
                        c ? static_cast<int>(c->atto) : -1, c ? std::hypot(c->x - s.x, c->y - s.y) : 0.0, c ? c->prua : 0.0, v.aereo().prua(), c ? c->v : 0.0, v.aereo().velocita(), c ? c->z : 0.0, s.z, v.aereo().rollio(),
                        c ? static_cast<int>(c->carrello) : -1, static_cast<int>(v.configurazione().carrello_fuori()), c ? static_cast<int>(c->faro) : -1, c ? static_cast<int>(c->contatto_radar) : -1);
        if (n % 60 == 0)
            for (const auto& f : v.sentite())
                if (r.sentite.find(f.testo) == std::string::npos) r.sentite += f.testo + " | ";
        r.riconosciuto = r.riconosciuto || v.protezione_patto().riconosciuto;
        if (v.patto() && !v.patto()->armi().fuoco().empty()) r.sparato = true;
        if (v.fermo() != VoloProva::Fermo::no) r.a_terra = true, r.fermo = v.fermo();
        if (k.fino_a && n % 60 == 0 && !finita) finita = nel_verbale(v, k.fino_a);
        if (k.dopo_radio_s > 0.0 && radio_fatta && n > radio_n + static_cast<int>(k.dopo_radio_s * 60.0)) break;
        // dopo la fine (il richiamo, il primo colpo, l'atterraggio, la riga cercata), ancora un poco e basta
        if ((!k.fino_a && (r.riconosciuto || r.sparato)) || r.a_terra || finita) {
            if (++dopo > static_cast<int>(k.dopo_s * 60.0)) break;
        }
    }
    r.schiantato = v.schiantato();
    r.visto_dondolio = nel_verbale(v, "Prizrak: dondola le ali", "l'ha visto e capito");
    r.riferito = nel_verbale(v, "riferisce a terra");
    r.richiamo = nella_storia(v, "è dei nostri");
    r.serie2 = nel_verbale(v, "serie 2");
    r.serie3 = nel_verbale(v, "serie 3");
    r.raffica = nella_storia(v, "raffica d'avvertimento");
    r.ordine = nella_storia(v, "ordine di fuoco");
    r.rientrati = true;
    if (const ReazioneAerea* re = v.reazione())
        for (const auto& c : re->caccia())
            if (c->patto == k.patto && c->pratica >= 0 && re->per_il_prizrak(c->pratica) && c->fase != ReazioneAerea::Fase::in_attesa) r.rientrati = r.rientrati && c->fase == ReazioneAerea::Fase::rientro;
    r.storia = storia(v), r.verbale = verbale(v), r.riga = v.riga_segnali();
    r.impronta = v.impronta();
    return r;
}

}  // namespace

TEST_CASE("segnali nel volo, Patto, di giorno: le tre fasi, la serie 1, il dondolio e il seguire; la terra trova chi sa, serie 2, nessun colpo. Il nastro si rigioca fedele") {
    Copione k;
    k.foto_serie1 = "patto_serie1_giorno";
    k.dopo_s = 60.0;
    RegistroComandi reg;
    reg.testa.versione = PRIZRAK_VERSIONE;
    reg.testa.missione = "porta_aperta";
    const Esito r = scambio(k, nullptr, &reg);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto di giorno, risponde e segue:%s\n  %s\n", r.verbale.c_str(), r.riga.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    // fase I: il capo a sinistra, un po' sopra e davanti, a non meno di 300 m; il gregario sopra e dietro
    CHECK(r.capo_lato_m < -250.0);
    CHECK(r.capo_lato_m > -400.0);
    CHECK(r.capo_avanti_m > 0.0);
    CHECK(r.capo_su_m > 0.0);
    CHECK(r.gregario_dietro_m > 300.0);
    CHECK(r.gregario_su_m > 80.0);
    CHECK(r.capo_minimo_m > 60.0);   // non stringe più di quanto serve
    CHECK(nel_verbale(*r.v, "fase I"));
    CHECK(r.serie1);
    CHECK(nel_verbale(*r.v, "serie 1: davanti a sinistra, dondola le ali", "Si vedeva dalla cabina"));
    CHECK(r.dondolii >= 1);
    CHECK(r.visto_dondolio);
    CHECK(r.riferito);
    CHECK(r.richiamo);
    CHECK(r.serie2);
    CHECK(r.riconosciuto);
    CHECK(r.rientrati);
    CHECK_FALSE(r.raffica);
    CHECK_FALSE(r.ordine);
    CHECK_FALSE(r.sparato);
    CHECK(nel_registro(*r.v, "DONDOLA LE ALI"));
    CHECK(nel_registro(*r.v, "SI STACCA IN SALITA"));
    // non c'è più il «sette su dieci»: decide la terra, uno o tre minuti dopo che il caccia ha riferito
    const double riferito = quando_verbale(*r.v, "riferisce a terra"), lasciato = quando_verbale(*r.v, "serie 2");
    CHECK(lasciato - riferito >= 60.0);
    CHECK(lasciato - riferito <= 181.0);
    // il verbale è nel sommario del debriefing
    CHECK(r.riga.find("Intercettazione:") != std::string::npos);
    // determinismo: lo stesso nastro, passato per i byte del file e rigiocato, dà gli stessi controlli
    const RegistroComandi letto = RegistroComandi::da_byte(reg.in_byte());
    REQUIRE(letto.passi() == reg.passi());
    const Esito b = scambio(k, nullptr, nullptr, &letto);
    REQUIRE(letto.controlli().size() == b.controlli.size());
    CHECK(b.controlli.size() >= 60);
    CHECK(letto.controlli() == b.controlli);
    CHECK(b.impronta == r.impronta);
    CHECK(b.verbale == r.verbale);
    MESSAGE("un'intercettazione completa del Patto rigiocata dal nastro: " << letto.passi() << " passi, " << b.controlli.size() << " controlli, impronta " << b.impronta);
}

TEST_CASE("segnali nel volo, Patto, di giorno: dondola ma non segue: riferito come risposta falsa, due raffiche davanti al muso, l'ordine e le armi vere; il verbale nel debriefing") {
    // dentro una missione di pace, per avere il debriefing vero: «Occhio spento», col volo spostato a nord di Halle e l'ora di partenza
    // portata alle undici del mattino (una copia del file, fuori dai dati)
    std::string missione;
    {
        std::ifstream f(DATI + "/missioni/occhio_spento.toml");
        std::stringstream b;
        b << f.rdbuf();
        missione = b.str();
        const std::string notte = "ora_partenza = [23, 10, 0]";
        const auto dove = missione.find(notte);
        REQUIRE(dove != std::string::npos);
        missione.replace(dove, notte.size(), "ora_partenza = [11, 0, 0]");
    }
    const std::string file = (std::filesystem::temp_directory_path() / "prizrak_prova_segnali_0841.toml").string();
    {
        std::ofstream f(file);
        f << missione;
    }
    ScenaMissione m(DATI, file);
    m.imposta_gradino(Gradino::guerra_fredda);   // 0.85: «Occhio spento» è di guerra limitata; questa prova è nata in pace, e in pace resta
    regole_di_prova(m.opzioni_gioco().regole, true);
    ComandiBanco via;
    via.conferma = true;
    m.passo(via, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    Copione k;
    k.segue = false;
    k.dopo_s = 20.0;
    const Esito r = scambio(k, &m);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto di giorno, dondola e non segue:%s\n  %s\n", r.verbale.c_str(), r.riga.c_str());
    {
        std::string tutto;
        for (const auto& f : m.volo().fatti_cielo()) tutto += "\n    " + std::to_string(static_cast<int>(f.t)) + " s  " + f.chi + ": " + f.testo;
        INFO("schiantato " << m.volo().schiantato() << ", abbattuto " << m.volo().abbattuto() << ", quota " << m.volo().aereo().stato().z << ", v " << m.volo().aereo().velocita() << ", ultime righe: "
                           << (m.volo().registro().empty() ? std::string() : m.volo().registro().back().testo));
        INFO("fase " << static_cast<int>(m.fase()) << ", tempo " << m.volo().tempo() << " s, respinto " << m.volo().autenticazione().respinto() << ", nel piano " << m.volo().nel_piano_patto() << ", regola caccia "
                     << m.volo().regole().caccia << ", firma " << m.volo().regole().firma << "; il cielo:" << tutto);
        CHECK(r.arrivato);
    }
    REQUIRE(r.arrivato);
    CHECK(r.serie1);
    CHECK(r.visto_dondolio);
    CHECK(nel_verbale(*r.v, "ha risposto col dondolio e non segue: riferito come risposta falsa"));
    CHECK_FALSE(r.richiamo);
    CHECK_FALSE(r.riconosciuto);
    CHECK(r.raffica);
    CHECK(nella_storia(*r.v, "seconda raffica"));
    CHECK_FALSE(nella_storia(*r.v, "razzi"));   // S5: per un caccia il primo avviso è il cannone, non i razzi
    CHECK(nel_registro(*r.v, "TRACCIANTI DAVANTI A NOI"));
    CHECK(r.ordine);
    CHECK(r.sparato);
    REQUIRE(r.v->patto());
    REQUIRE_FALSE(r.v->patto()->armi().fuoco().empty());
    CHECK(r.v->patto()->armi().fuoco().front().perche.find("segnali e raffiche ignorati") != std::string::npos);
    // l'ordine dei passi: serie 1, risposta falsa, prima raffica, seconda, ordine
    const double s1 = quando_verbale(*r.v, "serie 1"), falsa = quando_verbale(*r.v, "risposta falsa"), r1 = quando_verbale(*r.v, "raffica d'avvertimento"), r2 = quando_verbale(*r.v, "seconda raffica"), ordine = quando_verbale(*r.v, "ordine di fuoco");
    CHECK(s1 < falsa);
    CHECK(falsa < r1);
    CHECK(r1 + 29.0 < r2);
    CHECK(r2 + 29.0 < ordine);
    // --- il debriefing: il verbale ha la sua pagina, riga per riga, e il sommario dice quanti segnali ---
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    for (int i = 0; i < 600 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    bool nel_sommario = false;
    for (const std::string& o : m.missione().osservazioni()) nel_sommario = nel_sommario || o.find("Intercettazione:") != std::string::npos;
    CHECK(nel_sommario);
    int righe = 0;
    for (const auto& e : m.missione().cronologia(m.volo()))
        if (e.testo.rfind("Verbale. ", 0) == 0) ++righe;
    CHECK(righe == static_cast<int>(m.volo().verbale_segnali().size()));
    CHECK(righe >= 8);
    m.pagina_debriefing(ScenaMissione::PAGINE_DEBRIEFING - 1);
    Tela t;
    m.disegna(t, 0.0, {});
    if (const char* dove = std::getenv("PRIZRAK_FOTO_0841")) {
        t.salva_bmp(std::string(dove) + "/debriefing_verbale.bmp", m.palette());
        m.pagina_debriefing(0);
        m.disegna(t, 0.0, {});
        t.salva_bmp(std::string(dove) + "/debriefing_sommario.bmp", m.palette());
    }
}

TEST_CASE("segnali nel volo, Patto, di giorno: la serie 1 ignorata virando via è letta come fuga: avvisi e ordine") {
    Copione k;
    k.dondola = false, k.segue = false, k.fugge = true;
    k.fino_a = "raffica d'avvertimento";
    k.dopo_s = 5.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto di giorno, vira via:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    CHECK(r.serie1);
    CHECK_FALSE(r.visto_dondolio);
    // S4, la causa più frequente: la manovra dell'intercettato letta come fuga (1978, 1983)
    CHECK(nel_verbale(*r.v, "vira via", "letto come fuga"));
    CHECK(r.raffica);
    CHECK_FALSE(r.richiamo);
}

TEST_CASE("segnali nel volo, Patto, fuori dalla finestra della sortita: la terra non trova chi sa, serie 3 col carrello sopra la pista di Köthen, e si atterra") {
    Copione k;
    k.finestra = false, k.atterra = true;
    k.foto_serie3 = "patto_serie3_carrello_sulla_pista";
    k.dopo_s = 15.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto, fino alla serie 3 e all'atterraggio:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.riferito);
    CHECK_FALSE(r.richiamo);
    CHECK(nel_verbale(*r.v, "la terra non trova chi sa", "portarlo a terra a Köthen"));
    CHECK(r.serie3);
    CHECK(nel_verbale(*r.v, "serie 3: col carrello giù sorvola la pista di Köthen"));
    CHECK(nel_verbale(*r.v, "Prizrak: abbassa il carrello", "capito, atterro"));
    CHECK(r.campo == "Köthen");
    CHECK(r.a_terra);
    CHECK(r.fermo == VoloProva::Fermo::pista_amica);
    CHECK(nel_verbale(*r.v, "il Prizrak è a terra"));
    CHECK_FALSE(r.raffica);
    CHECK_FALSE(r.sparato);
    // l'aereo che non esiste è su un campo dove nessuno doveva vederlo: le prove sono dei nostri
    CHECK(r.v->prove().ha(5, ParteProva::patto));
    CHECK(r.v->prove().ha_chiave("est_segnali:verbale"));
}

TEST_CASE("segnali nel volo, Patto: la serie 4 sopra la pista (carrello su) è «campo inadatto»: il caccia rialza il suo e rifà la serie 1 verso un altro campo") {
    Copione k;
    k.finestra = false, k.serie4 = true;
    k.fino_a = "campo inadatto";
    k.dopo_s = 75.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto, serie 4:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.serie3);
    CHECK(nel_verbale(*r.v, "Prizrak: rialza il carrello", "Letto come «campo inadatto» (serie 4)"));
    // e la serie 1 rifatta dopo, verso l'altro campo
    const double s4 = quando_verbale(*r.v, "campo inadatto");
    bool rifatta = false;
    for (const RigaVerbale& q : r.v->verbale_segnali()) rifatta = rifatta || (q.t > s4 && q.gesto.find("serie 1") != std::string::npos);
    CHECK(rifatta);
    CHECK_FALSE(r.raffica);
}

TEST_CASE("segnali nel volo, Patto: le luci a ritmo regolare sono «non posso eseguire»: riferito a terra, non ferma niente, allunga i tempi") {
    Copione k;
    k.dondola = false, k.segue = false, k.luci_gesto = 5, k.prua_dopo = 200.0;
    k.fino_a = "raffica d'avvertimento";
    k.dopo_s = 5.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto, serie 5:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    CHECK(nel_verbale(*r.v, "ritmo regolare (serie 5)", "Letto come «non posso eseguire»"));
    CHECK((nel_verbale(*r.v, "letto come rifiuto") || nel_verbale(*r.v, "letto come fuga") || nel_verbale(*r.v, "riferito a terra come fuga")));
    CHECK(r.raffica);
    // senza il «non posso» la prima raffica può venire 22–50 s dopo l'inizio della virata; col «non posso», almeno un minuto e mezzo più tardi
    const double guida = quando_verbale(*r.v, "comincia lo stesso la virata lenta"), raffica = quando_verbale(*r.v, "raffica d'avvertimento");
    REQUIRE(guida > 0.0);
    CHECK(raffica - guida > 90.0);
    // le luci accese per rispondere sono una prova in più, in mano ai nostri
    CHECK(r.v->prove().ha_chiave("est_segnali:luci"));
}

TEST_CASE("segnali nel volo, Patto: il lampeggio irregolare è «emergenza»: accompagnato al campo più vicino, con pazienza, fino alla serie 3") {
    Copione k;
    k.dondola = false, k.luci_gesto = 6;
    k.fino_a = "serie 3";
    k.dopo_s = 5.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto, serie 6:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(nel_verbale(*r.v, "ritmo irregolare (serie 6)", "Letto come «emergenza»"));
    CHECK(nel_verbale(*r.v, "accompagnarlo al campo più vicino"));
    CHECK(r.serie3);
    CHECK_FALSE(r.richiamo);   // chi segnala emergenza non viene lasciato: lo si porta a terra e si guarda dopo
    CHECK_FALSE(r.raffica);
}

TEST_CASE("segnali nel volo, Patto, di notte a luci accese: la serie 1 con le luci, il dondolio visto dalle luci, la terra richiama") {
    Copione k;
    k.ora_h = 23.0, k.luci = 2;
    k.foto_serie1 = "patto_serie1_notte";
    k.dopo_s = 10.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto di notte a luci accese:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(nel_verbale(*r.v, "dondola le ali e lampeggia le luci a intervalli irregolari"));
    CHECK(nella_storia(*r.v, "di notte vede le luci e una sagoma"));
    // di notte, visto, è letto giusto «spesso»: o è capito e la terra richiama, o no e il verbale dice perché
    if (r.visto_dondolio) {
        CHECK(r.richiamo);
        CHECK(r.serie2);
        CHECK_FALSE(r.sparato);
    } else {
        CHECK(nel_verbale(*r.v, "Prizrak: dondola le ali", "non ha capito"));
    }
    MESSAGE("di notte a luci accese il dondolio è stato " << (r.visto_dondolio ? "visto e capito" : "visto e non capito"));
}

TEST_CASE("segnali nel volo, Patto, di notte a luci spente: il caccia col solo contatto radar accende il faro e si avvicina; il dondolio non si vede; la raffica senza traccianti nemmeno") {
    Copione k;
    k.ora_h = 23.0, k.luci = 0, k.segue = false, k.traccianti = 0, k.prua_dopo = 200.0;
    k.fino_a = "raffica d'avvertimento";
    k.dopo_s = 5.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  Patto di notte a luci spente:%s\n", r.verbale.c_str());
    // D63: alla 0.84.0 di notte a luci spente il caccia non faceva niente. Ora ha il contatto radar, lo riferisce, accende il faro e si avvicina
    CHECK(nella_storia(*r.v, "ha il contatto radar e non lo vede: accende il faro"));
    REQUIRE(r.arrivato);
    CHECK(nella_storia(*r.v, "nel fascio del faro, una sagoma"));
    CHECK(r.serie1);
    CHECK(r.dondolii >= 1);
    CHECK_FALSE(r.visto_dondolio);
    CHECK(nel_verbale(*r.v, "Prizrak: dondola le ali", "di notte, a luci spente, non si vede"));
    // S5: la raffica di notte senza traccianti: a verbale c'è, dalla cabina non si è visto niente
    CHECK(r.raffica);
    CHECK(nel_verbale(*r.v, "raffica d'avvertimento davanti al muso", "senza traccianti, i colpi non si vedono"));
    CHECK_FALSE(nel_registro(*r.v, "TRACCIANTI DAVANTI A NOI"));
    CHECK(r.riga.find("non vist") != std::string::npos);
}

TEST_CASE("segnali nel volo, NATO, di giorno: da dietro e dal basso, a sinistra, sotto a fotografare, l'altro lato, la serie 1 e FOLLOW; rifiutata, scorta fino al confine e lì la serie 2") {
    Copione k;
    k.patto = false, k.dondola = false, k.segue = false, k.prua_dopo = 80.0;
    k.foto_sotto = "nato_fotografa_da_sotto";
    k.fino_a = "serie 2";
    k.dopo_s = 12.0;
    k.al_massimo_min = 60.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  NATO di giorno, rifiuta e va a est:%s\n  %s\n", r.verbale.c_str(), r.riga.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.capo_lato_m < -250.0);
    CHECK(r.capo_avanti_m > 0.0);
    CHECK(r.gregario_dietro_m > 300.0);
    CHECK(r.gregario_su_m > 80.0);
    CHECK(nella_storia(*r.v, "legge quel che c'è da leggere e lo fotografa"));
    CHECK(r.sotto_m < -30.0);
    CHECK(nella_storia(*r.v, "gli passa sotto e fotografa il ventre"));
    CHECK(r.altro_lato_m > 80.0);
    CHECK(nel_verbale(*r.v, "cambia lato"));
    CHECK(r.serie1);
    CHECK(nel_verbale(*r.v, "serie 1", "FOLLOW, FOLLOW"));
    CHECK(nel_verbale(*r.v, "Non insiste: lo scorta fino al confine"));
    CHECK(nella_storia(*r.v, "oltre il confine: non lo segue"));
    CHECK(r.serie2);
    CHECK_FALSE(r.sparato);
    // S8: le frasi della tavola sul canale di soccorso, dette due volte
    INFO("in cuffia: " << r.sentite);
    CHECK(r.sentite.find("CALL SIGN, CALL SIGN") != std::string::npos);
    CHECK(r.sentite.find("FOLLOW, FOLLOW") != std::string::npos);
    // S10: di giorno, da vicino, la fotografia del tipo e quella del ventre sono prove alte in mano alla NATO
    CHECK(r.v->prove().ha(6, ParteProva::nato));
    CHECK(r.v->prove().ha_chiave("foto:caccia:ventre"));
}

TEST_CASE("segnali nel volo, NATO, di notte a luci spente: non stringe, accende un faro, prende solo una sagoma; poi la serie 1 con le luci") {
    Copione k;
    k.patto = false, k.ora_h = 23.0, k.dondola = false, k.segue = false;
    k.fino_a = "serie 1";
    k.dopo_s = 30.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  NATO di notte a luci spente:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    // D63 vale per le due parti: col solo contatto radar si avvicina in coda col faro
    CHECK(nella_storia(*r.v, "ha il contatto radar e non lo vede: accende il faro"));
    // di notte la NATO prende solo il tipo (AIM 1986), e qui il tipo non c'è: una sagoma. Niente fotografia, niente passaggio sotto
    CHECK(nella_storia(*r.v, "nel fascio del faro, una sagoma"));
    CHECK_FALSE(nella_storia(*r.v, "lo fotografa"));
    CHECK_FALSE(nella_storia(*r.v, "gli passa sotto"));
    CHECK(r.fase2_minimo_m > 250.0);   // in fase II resta a 300 m: di notte non stringe
    CHECK(r.fase2_minimo_m < 400.0);
    CHECK(r.serie1);
    CHECK(nel_verbale(*r.v, "dondola le ali e lampeggia le luci a intervalli irregolari"));
    // le prove in mano alla NATO sono basse: una sagoma di notte, non una fotografia
    CHECK_FALSE(r.v->prove().ha_chiave("foto:caccia"));
    CHECK(r.v->prove().ha_chiave("occhi:caccia:notte"));
}

TEST_CASE("segnali nel volo, NATO: seguire il caccia fino a una base occidentale e atterrarci è consegnare l'aereo") {
    Copione k;
    k.patto = false, k.atterra = true;
    k.dopo_s = 10.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  NATO, seguito fino alla base:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.visto_dondolio);
    CHECK(r.serie3);
    CHECK(nel_verbale(*r.v, "serie 3", "YOU LAND, YOU LAND"));
    INFO("in cuffia: " << r.sentite);
    CHECK(r.sentite.find("DESCEND, DESCEND") != std::string::npos);
    CHECK(r.sentite.find("YOU LAND, YOU LAND") != std::string::npos);
    CHECK(r.a_terra);
    CHECK(r.fermo == VoloProva::Fermo::pista_nemica);
    CHECK(nel_verbale(*r.v, "l'aereo è consegnato"));
    // il livello massimo di prova: l'aereo intero e il pilota
    CHECK(r.v->prove().ha(8, ParteProva::nato));
    CHECK(r.v->prove().ha(9, ParteProva::nato));
    CHECK_FALSE(r.sparato);
}

TEST_CASE("segnali nel volo, il caso inverso (S9): il Prizrak va a vedere un altro aereo; di giorno il tipo sotto i 500 m e le marche sotto i 100, di notte solo il tipo e solo da vicino") {
    for (const double ora : {11.0, 23.0}) {
        auto vp = in_volo(50.81, 10.84, 3000.0, 270.0, true, ora, true, false);
        VoloProva& v = *vp;
        // un aereo militare della NATO (di prova) due chilometri e mezzo avanti, 60 m a destra, più lento: il Prizrak lo raggiunge e lo supera
        const auto& s = v.aereo().stato();
        double lat = 0.0, lon = 0.0;
        v.terreno().gradi(s.x - 2500.0, s.y + 60.0, lat, lon);
        v.prova_intruso_nato(lat, lon, s.z + 15.0, 270.0, 150.0);
        int primo_tipo_m = -1, livello = 0;
        for (int n = 0; n < 60 * 100 && !v.schiantato(); ++n) {
            v.passo({}, DT);
            for (const auto& o : v.osservati())
                if (o.livello > livello) {
                    livello = o.livello;
                    if (o.livello == 2) primo_tipo_m = static_cast<int>(o.distanza_m);
                }
        }
        INFO(std::string(ora < 12.0 ? "giorno" : "notte") << "; il verbale:" << verbale(v));
        REQUIRE_FALSE(v.osservati().empty());
        if (ora < 12.0) {
            CHECK(livello == 3);
            CHECK(primo_tipo_m > 300);
            CHECK(primo_tipo_m <= 500);
            CHECK(nel_verbale(v, "identifica a vista", "marche lette"));
            CHECK(nel_registro(v, "MARCHE LETTE"));
        } else {
            CHECK(livello == 2);   // di notte le marche non si leggono
            CHECK(primo_tipo_m <= 300);
            CHECK(nel_verbale(v, "identifica a vista", "di notte"));
        }
        // non può pretendere niente: è scritto, e nessun caccia si muove per questo
        CHECK(nel_verbale(v, "non gli può chiedere niente"));
    }
}

TEST_CASE("segnali nel volo, senza radio sopra casa (S11, proposta di gioco): passando sulla pista della Sosna dondolando le ali la torre accende le luci; di notte solo se si vedono le luci dell'aereo") {
    for (int caso = 0; caso < 3; ++caso) {
        // 0: di giorno; 1: di notte a luci spente; 2: di notte a luci accese
        auto vp = in_volo(50.8048, 10.8259, 300.0, 60.0, true, caso == 0 ? 11.0 : 23.0, true, false);
        VoloProva& v = *vp;
        v.prova_luci(caso == 2 ? 2 : 0);
        double a_destra = 0.0, a_sinistra = 0.0;
        for (int n = 0; n < 60 * 12; ++n) {
            ComandiBanco q = verso(v, 60.0, v.aereo().stato().z);
            if (n > 120) q.volo.cloche_x = dondolio(v, n - 120);
            v.passo(q, DT);
            a_destra = std::max(a_destra, v.aereo().rollio()), a_sinistra = std::min(a_sinistra, v.aereo().rollio());
        }
        INFO("rollio fra " << a_sinistra << " e " << a_destra << ", quota sul suolo " << v.aereo().stato().z - v.terreno().quota(v.aereo().stato().x, v.aereo().stato().y));
        INFO("caso " << caso << ": ultimo dondolio riconosciuto a " << v.gesti().t_dondolio() << " s, segnali attivi " << v.segnali_attivi());
        CHECK(v.torre_ha_visto() == (caso != 1));
        CHECK(nel_registro(v, "LUCI DI PISTA ACCESE") == (caso != 1));
    }
}

TEST_CASE("segnali nel volo, i caccia del Patto contro un intruso della NATO in pace (D61): identificazione, serie 1, due raffiche, e il fuoco non autorizzato: lo accompagnano al confine") {
    // il Prizrak gira sopra casa, dentro il piano: nessuno lo cerca. Un aereo militare della NATO (di prova) entra da est di Wittenberg verso ovest
    auto vp = in_volo(50.81, 10.84, 900.0, 0.0, true, 11.0);
    VoloProva& v = *vp;
    v.aereo_prova().sau_circuito(v.aereo().stato().x + 3000.0, v.aereo().stato().y, 3000.0, 1);
    v.prova_intruso_nato(51.85, 13.70, 3000.0, 262.0, 115.0);
    const int id = 950;
    bool fine = false;
    int dopo = 0;
    for (int n = 0; n < 60 * 60 * 32 && !v.schiantato(); ++n) {
        v.passo({}, DT);
        if (n % 60 == 0 && !fine) fine = nella_storia(v, "fuoco non autorizzato", id);
        if (fine && ++dopo > 60 * 20) break;
    }
    INFO("la storia dell'intruso:" << storia(v, id));
    std::printf("  Patto contro un intruso della NATO, in pace:%s\n", storia(v, id).c_str());
    CHECK(nella_storia(v, "un aereo militare della NATO: lo riferisce", id));
    CHECK(nella_storia(v, "serie 1", id));
    CHECK(nella_storia(v, "raffica d'avvertimento", id));
    CHECK(nella_storia(v, "seconda raffica", id));
    CHECK(nella_storia(v, "fuoco non autorizzato", id));
    CHECK_FALSE(nella_storia(v, "ordine di fuoco", id));
    // nessuno ha sparato davvero, né all'intruso né al Prizrak
    if (v.patto_contro_nato()) CHECK(v.patto_contro_nato()->armi().fuoco().empty());
    CHECK(v.patto()->armi().fuoco().empty());
    CHECK(v.intruso_in_volo());
    // i segnali fatti a un altro non entrano nel verbale del Prizrak
    for (const RigaVerbale& q : v.verbale_segnali()) CHECK(q.chi == "Prizrak");
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// Correzione 0.84.2 (regola segnali_0842): ciò che mancava. Le prove nuove accorciano la catena fino al decollo dei caccia (l'età della
// traccia, l'ordine, la prontezza: ReazioneAerea::prova_tempi_arrivo), che non è materia loro: lo scambio ha i suoi tempi veri
// ---------------------------------------------------------------------------------------------------------------------------------------
namespace {
constexpr double IN_FRETTA = 0.05;
// le righe del registro di bordo che contengono quel pezzo, con l'ora
std::string registro_con(const VoloProva& v, const std::string& pezzo) {
    std::string s;
    for (const auto& r : v.registro())
        if (r.testo.find(pezzo) != std::string::npos) s += "\n    " + std::to_string(static_cast<int>(r.t)) + " s  " + r.testo;
    return s;
}
}  // namespace

TEST_CASE("segnali 0.84.2 nel volo, il dondolio: l'uscita da una virata col pilota automatico, una correzione brusca a mano e una S di rotta non sono segnali; un dondolio vero sì, e la cabina lo dice") {
    auto vp = in_volo(51.42, 11.70, 3000.0, 0.0, true, 11.0, true, false);
    VoloProva& v = *vp;
    REQUIRE(v.regole().segnali_0842);
    double sinistra = 0.0, destra = 0.0;
    int n = 0;
    const auto vola = [&](int passi, const std::function<ComandiBanco(int)>& pilota) {
        sinistra = destra = 0.0;
        for (int i = 0; i < passi && !v.schiantato(); ++i, ++n) {
            v.passo(pilota(i), DT);
            sinistra = std::min(sinistra, v.aereo().rollio()), destra = std::max(destra, v.aereo().rollio());
        }
    };
    // --- il pilota automatico: mezzo minuto in cerchio, poi dritto verso un punto dall'altra parte: esce dalla virata e ne comincia un'altra ---
    v.aereo_prova().sau_circuito(v.aereo().stato().x + 4000.0, v.aereo().stato().y, 4000.0, 1);
    vola(60 * 30, [](int) { return ComandiBanco{}; });
    const double in_virata = std::max(-sinistra, destra);
    {
        const auto& s = v.aereo().stato();
        const double pr = (v.aereo().prua() - 90.0) * G;
        v.aereo_prova().sau_rotta(s.x + std::sin(pr) * 40000.0, s.y + std::cos(pr) * 40000.0);
    }
    vola(60 * 40, [](int) { return ComandiBanco{}; });
    INFO("col pilota automatico: in virata " << in_virata << "°, poi fra " << sinistra << "° e " << destra << "°");
    CHECK(in_virata > 20.0);
    CHECK(v.gesti().t_dondolio() < 0.0);
    CHECK_FALSE(nel_registro(v, "SEGNALE: DONDOLIO"));
    // --- a mano, una correzione brusca: l'ala giù a sinistra di 40°, poi dall'altra parte per rimetterla, poi le ali in piano ---
    vola(60 * 10, [&](int) { return verso(v, v.aereo().prua(), v.aereo().stato().z); });   // prima, dritto e in piano
    const double prua0 = v.aereo().prua(), quota0 = v.aereo().stato().z;
    vola(60 * 12, [&](int i) {
        ComandiBanco q = verso(v, v.aereo().prua(), quota0);
        if (i < 150) q.volo.cloche_x = std::clamp(((i < 60 ? -40.0 : 40.0) - v.aereo().rollio()) / 20.0, -1.0, 1.0);
        return q;
    });
    INFO("la correzione brusca: fra " << sinistra << "° e " << destra << "°");
    CHECK(sinistra < -20.0);   // è andata davvero da una parte e dall'altra
    CHECK(destra > 20.0);
    CHECK(v.gesti().t_dondolio() < 0.0);
    // --- una S di rotta: 35° di prua a destra, a sinistra, a destra, e di nuovo sulla rotta ---
    vola(60 * 50, [&](int i) { return verso(v, prua0 + (i < 600 ? 35.0 : i < 1500 ? -35.0 : i < 2300 ? 35.0 : 0.0), quota0); });
    INFO("la S di rotta: fra " << sinistra << "° e " << destra << "°");
    CHECK(sinistra < -20.0);
    CHECK(destra > 20.0);
    CHECK(v.gesti().t_dondolio() < 0.0);
    CHECK_FALSE(nel_registro(v, "SEGNALE: DONDOLIO"));
    vola(60 * 8, [&](int) { return verso(v, prua0, quota0); });
    // --- un dondolio vero: l'ala a 30° da una parte e dall'altra, un secondo e mezzo per parte, e poi in piano ---
    const double t_prima = v.tempo();
    vola(60 * 14, [&](int i) {
        ComandiBanco q = verso(v, prua0, quota0);
        if (i < 90 * 4) q.volo.cloche_x = dondolio(v, i);
        return q;
    });
    INFO("il dondolio: fra " << sinistra << "° e " << destra << "°");
    CHECK(v.gesti().t_dondolio() > t_prima);
    CHECK(nel_registro(v, "SEGNALE: DONDOLIO DELLE ALI"));
    // --- e fatto male: ampiezze e tempi diversi (25° per un secondo, 40° per due e mezzo, 25° per un secondo e mezzo) ---
    const double t_secondo = v.tempo();
    vola(60 * 14, [&](int i) {
        ComandiBanco q = verso(v, prua0, quota0);
        const double voluta = i < 70 ? 27.0 : i < 220 ? -40.0 : i < 320 ? 27.0 : 0.0;
        if (i < 320) q.volo.cloche_x = std::clamp((voluta - v.aereo().rollio()) / 25.0, -0.8, 0.8);
        return q;
    });
    INFO("il dondolio fatto male: fra " << sinistra << "° e " << destra << "°");
    CHECK(v.gesti().t_dondolio() > t_secondo);
    REQUIRE_FALSE(v.schiantato());
}

TEST_CASE("segnali 0.84.2 nel volo, Patto: chi segue senza dondolare è riferito com'è, «non risponde, mi segue», e la terra ci mette il doppio a richiamare") {
    Copione k;
    k.dondola = false, k.tempi_arrivo = IN_FRETTA;
    k.dopo_s = 10.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, Patto, segue senza rispondere:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.dondolii == 0);
    CHECK_FALSE(r.visto_dondolio);
    CHECK(nel_verbale(*r.v, "nessuna risposta alla serie 1"));
    CHECK(nel_verbale(*r.v, "riferisce a terra com'è: «non risponde ai segnali, mi segue»", "ci mette di più"));
    // «UN CACCIA CI HA VISTO» non compare più quando il pilota non può saperlo: qui il caccia lo vede da cinque chilometri, da dietro
    CHECK(nella_storia(*r.v, "lo vede a"));
    CHECK_FALSE(nel_registro(*r.v, "UN CACCIA CI HA VISTO"));
    // e i caccia di Köthen decollano dalla pista disegnata: con la regola accesa la base del calendario sta dove dicono i luoghi, a 79,8°
    REQUIRE(r.v->calendario_cielo());
    for (const BaseMilitare& b : r.v->calendario_cielo()->basi())
        if (b.id == "KOETHEN") {
            CHECK(b.pista_deg == doctest::Approx(79.8));
            CHECK(b.corretta);
            CHECK(std::hypot(b.x - b.x_0, b.y - b.y_0) > 500.0);   // prima stava a più di mezzo chilometro dalla pista
        }
    // resta permesso: nessun avviso, e la terra, dentro la finestra della sortita, richiama. Ma ci mette il doppio: 120–360 s invece di 60–180
    CHECK(r.richiamo);
    CHECK(r.serie2);
    CHECK_FALSE(r.raffica);
    CHECK_FALSE(r.sparato);
    CHECK(nel_verbale(*r.v, "serie 2", "Ha seguito senza rispondere"));
    const double riferito = quando_verbale(*r.v, "riferisce a terra"), lasciato = quando_verbale(*r.v, "serie 2");
    CHECK(lasciato - riferito >= 120.0);
    CHECK(lasciato - riferito <= 361.0);
}

TEST_CASE("segnali 0.84.2 nel volo, Patto: «non posso» con le luci, la cabina dice che cosa ha riconosciuto; poi il tasto della radio dice CAN NOT su 121,5: il caccia del Patto non lo sente, chi ascolta a ovest sì") {
    // dentro una missione di pace, per avere il debriefing vero (come la prova della 0.84.1): «Occhio spento» con l'ora di partenza alle undici
    std::string missione;
    {
        std::ifstream f(DATI + "/missioni/occhio_spento.toml");
        std::stringstream b;
        b << f.rdbuf();
        missione = b.str();
        const std::string notte = "ora_partenza = [23, 10, 0]";
        const auto dove = missione.find(notte);
        REQUIRE(dove != std::string::npos);
        missione.replace(dove, notte.size(), "ora_partenza = [11, 0, 0]");
    }
    const std::string file = (std::filesystem::temp_directory_path() / "prizrak_prova_segnali_0842.toml").string();
    {
        std::ofstream f(file);
        f << missione;
    }
    ScenaMissione m(DATI, file);
    m.imposta_gradino(Gradino::guerra_fredda);   // 0.85: «Occhio spento» è di guerra limitata; questa prova è nata in pace, e in pace resta
    regole_di_prova(m.opzioni_gioco().regole, true);
    ComandiBanco via;
    via.conferma = true;
    m.passo(via, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    Copione k;
    k.dondola = false, k.segue = false, k.luci_gesto = 5, k.radio_dopo_luci = true, k.prua_dopo = 200.0, k.tempi_arrivo = IN_FRETTA;
    k.foto_segnale = "cabina_segnale_riconosciuto";
    k.fino_a = "risponde per radio";
    k.dopo_s = 8.0;
    const Esito r = scambio(k, &m);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, Patto, non posso e CAN NOT:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    // la riga in cabina: il gioco dice al pilota che cosa ha riconosciuto (nessuna scritta nuova sui pannelli: è un avviso come gli altri)
    CHECK(nel_registro(*r.v, "SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)"));
    CHECK(nel_verbale(*r.v, "ritmo regolare (serie 5)", "Letto come «non posso eseguire»"));
    // la frase per radio: quella che la situazione chiede, sul canale di soccorso, col tasto che c'è
    CHECK(nel_registro(*r.v, "RADIO 121,5: CAN NOT, CAN NOT"));
    CHECK(nel_verbale(*r.v, "risponde per radio su 121,5: «CAN NOT, CAN NOT»", "non l'ha sentito: i caccia del Patto non ascoltano 121,5"));
    // è un'emissione: le stazioni della frequenza d'emergenza, a ovest, la registrano
    CHECK(r.v->prove().ha_chiave("radio:soccorso"));
    CHECK_FALSE(r.v->prove().ha_chiave("est_segnali:radio"));
    // --- il debriefing: la pagina VERBALE con la risposta per radio, e perché non è arrivata ---
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    for (int i = 0; i < 600 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    bool nel_verbale_del_debriefing = false;
    for (const auto& e : m.missione().cronologia(m.volo())) nel_verbale_del_debriefing = nel_verbale_del_debriefing || (e.testo.rfind("Verbale. ", 0) == 0 && e.testo.find("CAN NOT, CAN NOT") != std::string::npos);
    CHECK(nel_verbale_del_debriefing);
    m.pagina_debriefing(ScenaMissione::PAGINE_DEBRIEFING - 1);
    Tela t;
    m.disegna(t, 0.0, {});
    if (const char* dove = cartella_foto()) t.salva_bmp(std::string(dove) + "/debriefing_verbale_risposta_per_radio.bmp", m.palette());
}

TEST_CASE("segnali 0.84.2 nel volo, NATO: le luci a ritmo regolare e irregolare (serie 5 e 6): il caccia non insiste, torna al fianco e scorta") {
    for (const int serie : {5, 6}) {
        Copione k;
        k.patto = false, k.dondola = false, k.segue = false, k.luci_gesto = serie, k.tempi_arrivo = IN_FRETTA;
        k.fino_a = serie == 5 ? "Letto come «non posso eseguire» (serie 5)" : "Letto come «emergenza» (serie 6)";
        k.dopo_s = 20.0;
        const Esito r = scambio(k);
        INFO("serie " << serie << "; la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
        std::printf("  0.84.2, NATO, serie %d:%s\n", serie, r.verbale.c_str());
        REQUIRE(r.arrivato);
        REQUIRE_FALSE(r.schiantato);
        CHECK(r.serie1);
        CHECK(nel_registro(*r.v, serie == 5 ? "SEGNALE: NON POSSO ESEGUIRE" : "SEGNALE: EMERGENZA"));
        if (serie == 5) CHECK(nel_verbale(*r.v, "ritmo regolare (serie 5)", "Non insiste: lo scorta e riferisce"));
        else CHECK(nel_verbale(*r.v, "ritmo irregolare (serie 6)", "Non lo costringe: lo scorta e riferisce"));
        // torna al fianco: non guida più, non fa altri segnali
        const ReazioneAerea::Caccia* c = della_coppia(*r.v, false, true);
        REQUIRE(c);
        CHECK(c->atto == Atto::fianco);
        CHECK(r.v->prove().ha_chiave("segnali:luci"));
        CHECK_FALSE(r.sparato);
    }
}

TEST_CASE("segnali 0.84.2 nel volo, Patto: il ripensamento: ignorata la serie 1, alla prima raffica dondola: il caccia torna davanti, rifà la serie 1, e chi adesso segue non viene toccato") {
    Copione k;
    k.dondola = false, k.segue = false, k.ripensa = true, k.traccianti = 1, k.prua_dopo = 200.0, k.tempi_arrivo = IN_FRETTA;
    k.fino_a = "riferisce a terra: «risponde ai segnali";
    k.dopo_s = 20.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, Patto, il ripensamento:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.raffica);
    CHECK(nel_registro(*r.v, "TRACCIANTI DAVANTI A NOI"));
    CHECK(nel_verbale(*r.v, "Prizrak: dondola le ali", "Dopo l'avviso risponde: il caccia torna davanti e rifà la serie 1"));
    const double ripensa = quando_verbale(*r.v, "Dopo l'avviso risponde");
    bool rifatta = false;
    for (const RigaVerbale& q : r.v->verbale_segnali()) rifatta = rifatta || (q.t > ripensa && q.del_caccia && q.gesto.find("serie 1") != std::string::npos);
    CHECK(rifatta);
    // e da lì è uno scambio come gli altri: segue, è riferito, nessuna seconda raffica, nessun ordine
    CHECK(nel_verbale(*r.v, "riferisce a terra: «risponde ai segnali, mi segue»"));
    CHECK_FALSE(nella_storia(*r.v, "seconda raffica"));
    CHECK_FALSE(r.ordine);
    CHECK_FALSE(r.sparato);
}

TEST_CASE("segnali 0.84.2 nel volo, Patto: il codice giusto mandato col caccia accanto: la terra richiama, e il capo lo lascia con la serie 2") {
    Copione k;
    k.finestra = false, k.codice_accanto = true, k.tempi_arrivo = 0.33;   // i caccia arrivano mentre i nostri, cinque minuti dopo averlo respinto, richiedono il codice
    k.dopo_s = 15.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, Patto, il codice accettato col caccia accanto:%s\n  l'autenticazione nel registro di bordo:%s\n", r.verbale.c_str(), registro_con(*r.v, "AUTENT").c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(nel_registro(*r.v, "AUTENTICATO"));
    CHECK(r.riconosciuto);
    CHECK(r.richiamo);
    CHECK(nel_verbale(*r.v, "serie 2: stacco brusco in salita", "Da terra: «è dei nostri»"));
    CHECK(nel_registro(*r.v, "IL CACCIA SI STACCA IN SALITA"));
    CHECK(r.rientrati);
    CHECK_FALSE(r.sparato);
}

TEST_CASE("segnali 0.84.2 nel volo, NATO: WILCO per radio su 121,5 vale come il dondolio: il caccia lo sente e guida, e la voce è una prova") {
    Copione k;
    k.patto = false, k.dondola = false, k.radio_seguendo = true, k.tempi_arrivo = IN_FRETTA;
    k.fino_a = "risponde per radio";
    k.dopo_s = 45.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale << "\n  in cuffia: " << r.sentite);
    std::printf("  0.84.2, NATO, WILCO per radio:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.dondolii == 0);
    // il tasto della radio, con l'ascolto di soccorso inserito e il caccia che ha fatto la serie 1: la frase che la situazione chiede
    CHECK(nel_registro(*r.v, "RADIO 121,5: WILCO, WILCO"));
    CHECK(nel_verbale(*r.v, "Prizrak: risponde per radio su 121,5: «WILCO, WILCO»", "l'ha sentito"));
    CHECK(nel_verbale(*r.v, "Vale come il dondolio"));
    // vale come la risposta: il caccia comincia a guidare senza aspettare oltre, e chi lo segue non è un rifiuto
    CHECK_FALSE(nel_verbale(*r.v, "nessuna risposta alla serie 1"));
    CHECK_FALSE(nel_verbale(*r.v, "Non insiste"));
    const ReazioneAerea::Caccia* c = della_coppia(*r.v, false, true);
    REQUIRE(c);
    CHECK((c->atto == Atto::guida || c->atto == Atto::circuito));
    // è un'emissione: il caccia l'ha sentita, e le stazioni a terra l'hanno registrata
    CHECK(r.v->prove().ha_chiave("segnali:radio"));
    CHECK(r.v->prove().ha_chiave("radio:soccorso"));
    CHECK(r.v->prove().ha(4, ParteProva::nato));
}

TEST_CASE("segnali 0.84.2 nel volo, NATO: la serie 4 sopra la pista (carrello su): il caccia rialza il suo e rifà la serie 1 verso un altro campo") {
    Copione k;
    k.patto = false, k.serie4 = true, k.tempi_arrivo = IN_FRETTA;
    // 0.102.1 (regola portata_01012): coi radar d'oggi sull'Hunsrück, oltre lo schermo dei PAR (100 km), il centro vede il Prizrak a 185 s invece
    // che a 76; Bitburg è già partita per un'eco falsa e tocca a Wildenrath. Alla 0.102.1 la prima coppia non arrivava (D91): accanto a 1682 s,
    // verso Finthen, e il copione volava coi radar d'allora. Dalla 0.102.2 (regola allarme_01022) la coppia di Wildenrath è in fase I a 925 s
    // (a 484 coi radar d'allora), guida verso Pferdsfeld e il copione fa la serie 4 coi radar d'oggi (la serie 3 a 1272 s, la serie 4 a 1284 s)
    k.fino_a = "campo inadatto";
    k.dopo_s = 75.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, NATO, serie 4:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.serie3);
    CHECK(nel_verbale(*r.v, "Prizrak: rialza il carrello", "Letto come «campo inadatto» (serie 4)"));
    const double s4 = quando_verbale(*r.v, "campo inadatto");
    bool rifatta = false;
    for (const RigaVerbale& q : r.v->verbale_segnali()) rifatta = rifatta || (q.t > s4 && q.del_caccia && q.gesto.find("serie 1") != std::string::npos);
    CHECK(rifatta);
    CHECK_FALSE(r.sparato);
}

TEST_CASE("segnali 0.84.2 nel volo, Patto, di notte a luci accese: la serie 3 coi fari accesi fissi, e la serie 4 fatta con le luci sopra la pista") {
    Copione k;
    k.ora_h = 23.0, k.luci = 2, k.finestra = false, k.luci_sulla_pista = true, k.tempi_arrivo = IN_FRETTA;
    k.fino_a = "campo inadatto";
    k.dopo_s = 10.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, Patto di notte, serie 3 e 4:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(nel_verbale(*r.v, "serie 3: col carrello giù sorvola la pista di", "nel senso d'atterraggio, coi fari accesi fissi"));
    // di notte il carrello non si vede: la serie 4 si fa lampeggiando le luci sopra la pista, alla quota del circuito (la tavola: «qualunque altra luce»)
    CHECK(nel_verbale(*r.v, "Prizrak: accende e spegne le luci", "Letto come «campo inadatto» (serie 4)"));
    CHECK_FALSE(r.raffica);
}

TEST_CASE("segnali 0.84.2 nel volo, di notte a luci spente con poca visibilità: il faro non arriva, il caccia col solo radar non si mette addosso a un aereo che non vede, lo riferisce, e alla terza rinuncia") {
    Copione k;
    k.ora_h = 23.0, k.luci = 0, k.dondola = false, k.segue = false, k.tempi_arrivo = IN_FRETTA;
    k.fino_a = "con questa visibilità il faro non arriva";
    k.dopo_s = 60.0;
    // la visibilità con cui guardano i caccia: 800 m. Il faro arriva al 15%: 120 m, e in coda a un aereo spento non ci si mette sotto i 150
    k.visibilita_m = 800.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, di notte a luci spente, poca visibilità:%s\n", r.verbale.c_str());
    CHECK(nella_storia(*r.v, "con questa visibilità il faro non arriva a un aereo spento"));
    CHECK(nel_verbale(*r.v, "di notte, ha il contatto radar, ma con questa visibilità"));
    // non ha acceso il faro e non si è messo in coda: un minuto dopo è ancora sotto la guida da terra, a faro spento, e non ha visto niente
    CHECK_FALSE(nella_storia(*r.v, "accende il faro, si avvicina in coda"));
    CHECK_FALSE(r.arrivato);
    CHECK_FALSE(r.serie1);
    const ReazioneAerea::Caccia* c = della_coppia(*r.v, true, true);
    REQUIRE(c);
    CHECK(c->fase == ReazioneAerea::Fase::vettore);
    CHECK_FALSE(c->faro);
    CHECK(c->radar_tentativi >= 1);
}

TEST_CASE("segnali 0.84.2 nel volo, di notte a luci spente: in coda col solo radar il caccia ha due minuti per trovarlo nel fascio del faro; se non lo trova lo riferisce, torna alla guida da terra e riprova") {
    Copione k;
    k.ora_h = 23.0, k.luci = 0, k.dondola = false, k.segue = false, k.tempi_arrivo = IN_FRETTA;
    k.fino_a = "torna alla guida da terra";
    k.dopo_s = 5.0;
    // un fascio strettissimo (mezzo grado invece di 30°: numero forzato, solo per la prova) perché il tentativo fallisca: il bersaglio gira in
    // cerchio e non ci resta dentro. Il tentativo finisce in uno dei due modi: scade il tempo, oppure, prima, il radar perde il contatto (in
    // coda, alla stessa velocità del bersaglio, l'eco finisce fra quelli fermi: è la fisica del radar che c'era già)
    k.faro_gradi = 0.5;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.2, di notte a luci spente, il tentativo che fallisce:%s\n", r.verbale.c_str());
    CHECK(nella_storia(*r.v, "ha il contatto radar e non lo vede: accende il faro"));
    const bool scaduto = nella_storia(*r.v, "in coda col solo radar da due minuti senza trovarlo nel fascio del faro"), perso = nella_storia(*r.v, "ha perso il contatto radar mentre si avvicinava in coda");
    CHECK((scaduto || perso));
    MESSAGE("il tentativo in coda col solo radar è finito perché " << (scaduto ? "è scaduto il tempo" : "il radar ha perso il contatto"));
    const double acceso = quando_verbale(*r.v, "accende il faro e si avvicina in coda"), fallito = quando_verbale(*r.v, "torna alla guida da terra");
    CHECK(fallito - acceso >= 8.0);
    CHECK(fallito - acceso <= 135.0);
    CHECK_FALSE(r.arrivato);
    // fallito il tentativo, il faro è spento e il capo è tornato alla guida da terra
    const ReazioneAerea::Caccia* c = della_coppia(*r.v, true, true);
    REQUIRE(c);
    CHECK(c->fase == ReazioneAerea::Fase::vettore);
    CHECK_FALSE(c->faro);
}

TEST_CASE("segnali 0.84.2 nel volo, Patto: un Prizrak più lento della velocità minima dei caccia: il capo non gli sta accanto fermo, fa i circuiti a ippodromo e dondola le ali a ogni passaggio") {
    Copione k;
    k.v_ms = 78.0, k.dondola = false, k.tempi_arrivo = IN_FRETTA;   // non dondola (a 280 km/h, coi flap, l'aereo rolla piano): prende la rotta che gli si indica
    k.dopo_s = 10.0;
    k.al_massimo_min = 40.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale << "\n  capo: minima in scorta " << r.capo_v_min << " m/s, a ippodromo " << r.capo_lento_v_min << " m/s; Prizrak a " << r.v->aereo().velocita() << " m/s; nel suo dondolio l'ala fra " << r.rollio_min << "° e " << r.rollio_max << "°; i segnali in cabina:" << registro_con(*r.v, "SEGNALE"));
    std::printf("  0.84.2, Patto, il Prizrak lento:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.capo_lento);
    // mai sotto la sua velocità minima (90 m/s, STIMA), mentre il Prizrak vola a meno di 80
    CHECK(r.capo_lento_v_min >= 89.9);
    CHECK(nel_verbale(*r.v, "fase I", "comincia i circuiti a ippodromo"));
    CHECK(nel_verbale(*r.v, "serie 1: passandogli accanto a sinistra (circuito a ippodromo"));
    CHECK(r.capo_minimo_m > 60.0);   // gli passa accanto, non addosso
    CHECK(nel_verbale(*r.v, "riferisce a terra com'è: «non risponde ai segnali, mi segue»"));   // «seguire», qui, è prendere la rotta dei suoi passaggi
    CHECK(r.riferito);
    CHECK(r.richiamo);
    CHECK_FALSE(r.raffica);
}

TEST_CASE("segnali 0.84.2 nel volo, in esercitazione e in crisi la terra non trova chi sa, anche dentro la finestra della sortita: «portalo a terra»") {
    for (const int caso : {0, 1}) {
        Copione k;
        k.tempi_arrivo = IN_FRETTA;
        if (caso == 0) k.esercitazione = 1;
        else k.tensione = 1.0;
        k.fino_a = "la terra non trova chi sa";
        k.dopo_s = 5.0;
        const Esito r = scambio(k);
        INFO((caso == 0 ? "esercitazione" : "crisi") << "; la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
        std::printf("  0.84.2, Patto, %s:%s\n", caso == 0 ? "in esercitazione" : "in crisi", r.verbale.c_str());
        REQUIRE(r.arrivato);
        CHECK(r.riferito);
        CHECK(nel_verbale(*r.v, "la terra non trova chi sa", "portarlo a terra a"));
        CHECK_FALSE(r.richiamo);
        CHECK_FALSE(r.serie2);
    }
}

TEST_CASE("segnali 0.84.2 nel volo, Patto: il circuito dietro al caccia volato davvero: dalla serie 3 il sottovento, la virata base, il finale e l'atterraggio, senza essere messi sul finale") {
    Copione k;
    k.finestra = false, k.atterra = true, k.circuito_vero = true, k.tempi_arrivo = IN_FRETTA;
    // 0.102.1 (regola portata_01012): col secondario entro la portata lo scambio è lo stesso fino alla serie 3 (982 s), spostato d'un secondo
    // (il dondolio a 774 s invece che a 773), e il pilota del copione, che vola il circuito a tempi fissi dietro al caccia, arriva corto sul
    // finale e tocca il suolo a 94 m di quota e 80 m/s. Il copione è tarato sui tempi di prima: vola coi radar d'allora
    k.radar_di_prima = true;
    k.dopo_s = 10.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale << "\n  finale preso a " << r.finale_da_m << " m dalla soglia; quota " << r.v->aereo().stato().z << ", velocità " << r.v->aereo().velocita());
    std::printf("  0.84.2, Patto, il circuito volato fino a terra (finale preso a %.0f m dalla soglia):%s\n", r.finale_da_m, r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.serie3);
    CHECK(r.finale_da_m > 3000.0);    // il finale l'ha preso volando, lontano dalla soglia
    CHECK(r.finale_da_m < 12000.0);
    CHECK(r.a_terra);
    CHECK(r.fermo == VoloProva::Fermo::pista_amica);
    CHECK(nel_verbale(*r.v, "il Prizrak è a terra"));
    // ci ha messo meno dei sette minuti dopo i quali il caccia, vedendolo girare e non atterrare, lo prende per un rifiuto
    CHECK_FALSE(nel_verbale(*r.v, "gira sul campo e non atterra"));
    CHECK_FALSE(r.raffica);
    CHECK_FALSE(r.sparato);
}

// Correzione 0.84.3 (regola radio_0843): la radio di soccorso sul pannello, coi caccia accanto. La leva SOCCORSO su trasmissione e il tasto 5
// delle manette: la frase la sceglie il gioco, e fuori dai tre casi della 0.84.2 è MAYDAY. Le prove senza intercettori, la leva e la cabina
// stanno in prove_radio_0843.cpp
TEST_CASE("radio 0.84.3 nel volo, NATO: MAYDAY per radio col caccia accanto, prima della serie 1: lo sente, vale come «emergenza»; il tasto premuto due volte lo dice una volta") {
    Copione k;
    k.patto = false, k.dondola = false, k.segue = false, k.radio_all_arrivo = true, k.radio_due_volte = true, k.tempi_arrivo = IN_FRETTA;
    k.foto_pronta = "cabina_frase_pronta_mayday";
    k.dopo_radio_s = 60.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale << "\n  in cuffia: " << r.sentite);
    std::printf("  0.84.3, NATO, MAYDAY per radio:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    REQUIRE(r.v->regole().radio_0843);
    // nessun segnale dato e nessuna serie 1 da seguire: la frase è MAYDAY
    CHECK(nel_registro(*r.v, "RADIO 121,5: MAYDAY, MAYDAY"));
    CHECK(nel_verbale(*r.v, "Prizrak: risponde per radio su 121,5: «MAYDAY, MAYDAY»", "l'ha sentito"));
    // la seconda volta non si ridice: una riga sola nel verbale, e la cabina lo dice
    CHECK(nel_registro(*r.v, "RADIO 121,5: «MAYDAY, MAYDAY» GIÀ DETTO"));
    int dette = 0;
    for (const RigaVerbale& q : r.v->verbale_segnali()) dette += q.testo().find("«MAYDAY, MAYDAY»") != std::string::npos;
    CHECK(dette == 1);
    // è un'emissione: il caccia l'ha sentita, e le stazioni a terra l'hanno registrata. Chi la sente e che cosa ne segue: come nella 0.84.2
    CHECK(r.v->prove().ha_chiave("radio:soccorso"));
    CHECK(r.v->prove().ha(4, ParteProva::nato));
    CHECK_FALSE(r.sparato);
}

TEST_CASE("radio 0.84.3 nel volo, NATO: con la leva SOCCORSO su ascolto e il caccia accanto il tasto 5 parla sul canale scelto: su 121,5 non esce niente, e il caccia non ha una risposta") {
    Copione k;
    k.patto = false, k.dondola = false, k.radio_seguendo = true, k.leva_soccorso = 1, k.tempi_arrivo = IN_FRETTA;
    k.dopo_radio_s = 40.0;
    const Esito r = scambio(k);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale << "\n  in cuffia: " << r.sentite);
    std::printf("  0.84.3, NATO, leva su ascolto:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    REQUIRE_FALSE(r.schiantato);
    CHECK(r.serie1);
    // nella 0.84.2, qui, il tasto avrebbe detto WILCO su 121,5 (la condizione nascosta): ora decide la leva
    CHECK_FALSE(nel_registro(*r.v, "RADIO 121,5"));
    CHECK_FALSE(nel_verbale(*r.v, "risponde per radio"));
    CHECK_FALSE(r.v->prove().ha_chiave("radio:soccorso"));
    CHECK_FALSE(r.v->prove().ha_chiave("segnali:radio"));
    CHECK(r.v->frase_pronta_hud().empty());
    // e il tasto ha emesso lo stesso, sul canale scelto: la spia TRASMISSIONE si è accesa
    CHECK(r.v->radio_leva_soccorso() == 1);
}

TEST_CASE("radio 0.84.3 nel volo, NATO, dentro una missione: WILCO per radio col caccia che guida, e la pagina VERBALE del debriefing lo dice sentito") {
    // «Occhio spento» con l'ora di partenza alle undici, il volo spostato sull'Hunsrück: la prova che nella 0.84.2 non finiva
    std::string missione;
    {
        std::ifstream f(DATI + "/missioni/occhio_spento.toml");
        std::stringstream b;
        b << f.rdbuf();
        missione = b.str();
        const std::string notte = "ora_partenza = [23, 10, 0]";
        const auto dove = missione.find(notte);
        REQUIRE(dove != std::string::npos);
        missione.replace(dove, notte.size(), "ora_partenza = [11, 0, 0]");
    }
    const std::string file = (std::filesystem::temp_directory_path() / "prizrak_prova_radio_0843.toml").string();
    {
        std::ofstream f(file);
        f << missione;
    }
    ScenaMissione m(DATI, file);
    m.imposta_gradino(Gradino::guerra_fredda);   // 0.85: «Occhio spento» è di guerra limitata; questa prova è nata in pace, e in pace resta
    regole_di_prova(m.opzioni_gioco().regole, true);
    ComandiBanco via;
    via.conferma = true;
    m.passo(via, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    Copione k;
    k.patto = false, k.dondola = false, k.radio_seguendo = true, k.tempi_arrivo = IN_FRETTA;
    k.foto_pronta = "cabina_frase_pronta";
    k.fino_a = "risponde per radio";
    k.dopo_s = 20.0;
    const Esito r = scambio(k, &m);
    INFO("la storia dei caccia:" << r.storia << "\n  il verbale:" << r.verbale);
    std::printf("  0.84.3, NATO in missione, WILCO:%s\n", r.verbale.c_str());
    REQUIRE(r.arrivato);
    CHECK(nel_registro(*r.v, "RADIO 121,5: WILCO, WILCO"));
    CHECK(nel_verbale(*r.v, "Prizrak: risponde per radio su 121,5: «WILCO, WILCO»", "l'ha sentito"));
    CHECK(nel_verbale(*r.v, "Vale come il dondolio"));
    CHECK(r.v->prove().ha_chiave("radio:soccorso"));
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    for (int i = 0; i < 600 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo({}, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    bool nel_verbale_del_debriefing = false;
    for (const auto& e : m.missione().cronologia(m.volo())) nel_verbale_del_debriefing = nel_verbale_del_debriefing || (e.testo.rfind("Verbale. ", 0) == 0 && e.testo.find("WILCO, WILCO") != std::string::npos && e.testo.find("l'ha sentito") != std::string::npos);
    CHECK(nel_verbale_del_debriefing);
    m.pagina_debriefing(ScenaMissione::PAGINE_DEBRIEFING - 1);
    Tela t;
    m.disegna(t, 0.0, {});
    if (const char* dove = cartella_foto()) t.salva_bmp(std::string(dove) + "/debriefing_verbale_wilco_sentito.bmp", m.palette());
}
