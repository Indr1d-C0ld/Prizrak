#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <vector>

#include "geometria_nastro_640.hpp"
#include "comandi_prova.hpp"
#include "doctest.h"
#include "grafica/cockpit.hpp"
#include "grafica/palette.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Le scritte dei pannelli della cabina (correzione 0.83.1, catalogo I12): le regole stanno in testa a grafica/src/cockpit.cpp, e qui si controllano
// sui riquadri di Cockpit::impagina, per ogni pannello di ogni vista, con ogni selettore in ogni posizione e ogni spia accesa e spenta. Il modello è
// prove_hud_zone.cpp. Vale da sé per i pannelli che verranno: basta che scrivano coi comandi comuni di cockpit.cpp. Le stesse scene fanno le
// istantanee «prima» e «dopo» della consegna (PRIZRAK_FOTO_0831=cartella).
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

// Uno stato della cabina per le prove e per le istantanee: `variante` 0 tutto spento e ogni selettore sulla prima posizione, 1 tutto acceso e
// ogni selettore sull'ultima, con le letture più lunghe che il volo sa scrivere; da 2 in su le posizioni di mezzo
struct StatoCabina {
    StrumentiVolo s;
    std::map<std::string, int, std::less<>> posizioni;
};
void stato_cabina(StatoCabina& q, int variante) {
    StrumentiVolo& s = q.s;
    const bool on = variante % 2 == 1;
    for (const auto& e : Cockpit::elementi())
        if (e.posizioni > 0) q.posizioni[std::string(e.id)] = std::min(variante < 2 ? (on ? e.posizioni - 1 : 0) : variante - 1, e.posizioni - 1);
    s.posizioni = &q.posizioni;
    s.tasti_mfd_validi = true;   // le spie FUOCO si disegnano solo col volo vero
    s.velocita_kmh = 950, s.mach = 0.78, s.quota_m = 450, s.quota_radar_m = 120, s.prua_deg = 247, s.bussola_deg = 247;
    s.giri[0] = 86, s.giri[1] = 87, s.temperatura_gas[0] = 620, s.temperatura_gas[1] = 640, s.idraulica_bar[0] = 210, s.idraulica_bar[1] = 205;
    s.manetta[0] = s.manetta[1] = 0.86;
    s.carburante_kg = 6420;
    s.armi_rimaste[0] = s.armi_rimaste[1] = 2, s.armi_rimaste[2] = s.armi_rimaste[3] = 1;
    s.arma_nome = "KAB-500L";
    s.ppr = 60, s.ppi = 30;
    s.hud_griglia = s.hud_registra = on;
    s.o2_flusso = on;
    s.postbruciatore[0] = false, s.postbruciatore[1] = on;
    s.carrello_giu = on;
    s.baie_aperte[0] = s.baie_aperte[1] = on;
    s.torretta_fuori = on;
    s.arma_scelta = on ? 3 : 0;
    s.ekran = on ? "RIVESTIMENTO DANNEGGIATO" : "";   // la più lunga che il volo sa scrivere
    s.punto = on ? "PI +10:12" : "";
    s.spia_pericolo = s.spia_attenzione = on;
    s.luce_rossa = variante < 2 ? (on ? 3 : 0) : std::min(variante - 1, 3), s.luci_nav = variante < 2 ? (on ? 2 : 0) : (variante - 1) % 3, s.uv = variante < 2 ? (on ? 3 : 0) : std::min(variante - 1, 3);
    s.luci_formazione = on;
    s.sportello_modo = variante < 2 ? (on ? 2 : 0) : (variante - 1) % 3;
    s.motore_fermo[0] = s.motore_fermo[1] = !on;
    s.fuoco_motore[0] = s.fuoco_motore[1] = on;
    s.baricentro_ok = on;
    for (int i = 0; i < 3; ++i) s.gamba_verde[i] = s.gamba_rossa[i] = on;
    s.flap_tacca = on ? 3 : 0, s.flap_gradi = on ? 30.0 : 0.0;
    s.aerofreno_aperto = on;
    s.aut_richiesta = s.aut_ok = on;
    s.baie_modo = variante < 2 ? (on ? 2 : 0) : (variante - 1) % 3;
    s.armamento_inserito = on;
    s.avviso_lancio = s.disturbo_emette = s.disturbo_pronto = on;
    s.spo_contatto = s.spo_aggancio = on;
    s.spo_rilevamento_deg = 30, s.spo_tipo = "MED";
    s.nav_riga[0] = on ? "PR 12  123,4 KM  99:59" : "NESSUN PUNTO";
    s.nav_riga[1] = on ? "NAV NON ALLINEATA" : "NAV INERZIALE";
    s.radio_riga = "CAN 20  136,000";
    s.iff_riga = "COD 77";
    s.nastro = "NASTRO 99:59";
    s.volt = on ? "27 V" : "0 V";
    s.sensore_raffr = on ? "RAFFR. 60" : "FREDDO";
    s.generatore[0] = s.generatore[1] = s.batteria = s.relyef = on;
    s.termico = s.sensore_caldo = s.accensione = s.radar_emette = s.trasmette = on;
    for (bool& b : s.pompa_spenta) b = !on;
    static constexpr const char* NOMI_RADAR[7] = {"SPE", "GOT", "MET", "RID", "KON", "ZEM", "SNO"};
    s.radar_modo = variante < 2 ? (on ? 6 : 0) : std::min(variante - 1, 6);
    s.radar_nome = NOMI_RADAR[s.radar_modo];
    s.radar_stretto = on ? 1 : 0;
}

// PRIZRAK_FOTO_0831=cartella: le istantanee della consegna; PRIZRAK_FOTO_0831_SUFFISSO=prima|dopo
std::string cartella_foto() {
    const char* c = std::getenv("PRIZRAK_FOTO_0831");
    return c ? c : "";
}
std::string suffisso_foto() {
    const char* s = std::getenv("PRIZRAK_FOTO_0831_SUFFISSO");
    return s ? s : "dopo";
}
}  // namespace

TEST_CASE("pannelli foto: ogni vista della cabina, spenta e accesa, e dal volo vero (solo con PRIZRAK_FOTO_0831)") {
    if (cartella_foto().empty()) return;
    const Cockpit c(DATI);
    const Palette giorno = Palette::carica(DATI + "/stile/palette_giorno.pal");
    for (int variante = 0; variante < 4; ++variante)
        for (const auto& vista : c.viste()) {
            StatoCabina q;
            stato_cabina(q, variante);
            Tela t;
            t.riempi(blocco::NERI);
            c.disegna_fuori(t, vista, q.s);
            c.disegna(t, vista, q.s);
            for (const auto& z : c.zone_dinamiche(vista))
                if (z.id != "hud") t.rettangolo_pieno(z.r.x, z.r.y, z.r.w, z.r.h, blocco::NERI);
            t.salva_bmp(cartella_foto() + "/cab_" + vista + "_" + std::to_string(variante) + "_" + suffisso_foto() + ".bmp", giorno);
        }
    // il volo vero: ogni vista com'è appena in volo, con gli schermi accesi
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 3000.0, 90.0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    for (int i = 0; i < 120; ++i) v.passo({}, DT);
    for (const auto& vista : v.cockpit().viste()) {
        ComandiBanco cv;
        cv.vista = vista;
        v.passo(cv, DT);
        if (v.vista() != vista) continue;
        Tela t;
        v.disegna(t, 1.0, {});
        t.salva_bmp(cartella_foto() + "/volo_" + vista + "_" + suffisso_foto() + ".bmp", v.palette());
    }
}

// --- le regole delle scritte (in testa a grafica/src/cockpit.cpp), controllate sui riquadri di Cockpit::impagina ---
namespace {
using Riquadro = Cockpit::RiquadroPannello;
using Gen = Riquadro::Genere;   // «Genere» nel volo è un'altra cosa (aggancio.hpp)
constexpr int MARGINE_GRUPPO = 2, DISTACCO = 1;   // come in cockpit.cpp
constexpr int VARIANTI = 21;                      // il selettore più lungo ha venti posizioni (CANALE)

bool e_scritta(const Riquadro& q) {
    return q.genere == Gen::titolo || q.genere == Gen::didascalia || q.genere == Gen::posizione || q.genere == Gen::scritta ||
           q.genere == Gen::lettura;
}
Rettangolo gonfia(Rettangolo r, int n) { return {r.x - n, r.y - n, r.w + 2 * n, r.h + 2 * n}; }
// di quanti punti a esce da b (0: sta dentro)
int fuori(Rettangolo a, Rettangolo b) {
    return std::max({b.x - a.x, b.y - a.y, a.x + a.w - (b.x + b.w), a.y + a.h - (b.y + b.h), 0});
}
// quanti punti hanno in comune (0: non si toccano)
int comuni(Rettangolo a, Rettangolo b) {
    const int w = std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x), h = std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y);
    return w > 0 && h > 0 ? w * h : 0;
}
// Sotto il rettangolo, nel disegno senza scritte: quanti punti non hanno il colore del fondo (il più frequente). Fuori dalla tela non conta
int punti_estranei(const Tela& nuda, Rettangolo r) {
    std::map<int, int> conta;
    int tutti = 0;
    for (int y = std::max(r.y, 0); y < std::min(r.y + r.h, nuda.altezza()); ++y)
        for (int x = std::max(r.x, 0); x < std::min(r.x + r.w, nuda.larghezza()); ++x) ++conta[nuda.at(x, y)], ++tutti;
    int massimo = 0;
    for (const auto& [c, n] : conta) massimo = std::max(massimo, n);
    return tutti - massimo;
}
std::string dove(const Rettangolo& r) { return "(" + std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "×" + std::to_string(r.h) + ")"; }

// I difetti dell'impaginazione di una vista in uno stato: una riga per difetto, che dice quale scritta e di quanti punti
std::vector<std::string> difetti(const Cockpit& c, const std::string& vista, const StrumentiVolo& s) {
    std::vector<std::string> out;
    Tela nuda;
    nuda.riempi(blocco::RISERVATI + 2);
    const std::vector<Riquadro> q = c.impagina(vista, s, &nuda);
    const auto nome = [&](const Riquadro& a) { return vista + "/" + a.pannello + " «" + a.testo + "» " + dove(a.r); };
    for (std::size_t i = 0; i < q.size(); ++i) {
        const Riquadro& a = q[i];
        if (!e_scritta(a)) continue;
        // regola 1 e 2: dentro il gruppo col margine, o dentro il comando che la contiene, o dentro il pannello
        if (a.genere == Gen::lettura) {
            const Riquadro& k = q[static_cast<std::size_t>(a.dentro)];
            if (const int n = fuori(a.r, gonfia(k.r, -1))) out.push_back(nome(a) + ": esce di " + std::to_string(n) + " dal suo " + k.testo + " " + dove(k.r));
        } else if (a.genere != Gen::titolo) {
            if (a.gruppo >= 0) {
                const Riquadro& g = q[static_cast<std::size_t>(a.gruppo)];
                if (const int n = fuori(a.r, gonfia(g.r, -1 - MARGINE_GRUPPO)))
                    out.push_back(nome(a) + ": a meno di " + std::to_string(MARGINE_GRUPPO) + " punti dalla linea del gruppo «" + g.testo + "», o fuori, di " + std::to_string(n));
            } else if (const int n = fuori(a.r, c.zona(vista, a.pannello))) {
                out.push_back(nome(a) + ": esce dal pannello di " + std::to_string(n));
            }
        } else if (const int n = fuori(a.r, c.zona(vista, a.pannello))) {
            out.push_back(nome(a) + ": il titolo esce dal pannello di " + std::to_string(n));
        }
        // regola 2: non tocca un'altra scritta
        for (std::size_t j = i + 1; j < q.size(); ++j)
            if (e_scritta(q[j]))
                if (const int n = comuni(gonfia(a.r, DISTACCO), q[j].r)) out.push_back(nome(a) + ": tocca " + nome(q[j]) + ", " + std::to_string(n) + " punti in comune col distacco");
        // regola 2: non tocca un comando, una spia, una linea, una vite: sotto di lei, e un punto attorno, c'è solo il fondo
        const Rettangolo sotto = a.genere == Gen::lettura ? a.r : gonfia(a.r, DISTACCO);
        if (const int n = punti_estranei(nuda, sotto)) out.push_back(nome(a) + ": sopra qualcosa che non è il fondo, " + std::to_string(n) + " punti");
        // regola 3: l'àncora della posizione sta sull'arco del suo selettore, dal lato giusto
        if (a.genere == Gen::posizione) {
            const Riquadro& k = q[static_cast<std::size_t>(a.selettore)];
            const double raggio = std::hypot(a.cx - k.cx, a.cy - k.cy);
            if (std::abs(raggio - k.arco) > 1.0) out.push_back(nome(a) + ": àncora a " + std::to_string(raggio) + " dal centro, l'arco è " + std::to_string(k.arco));
            const double sa = std::sin(a.angolo * std::numbers::pi / 180.0);
            const int doppio = 2 * a.r.x + a.r.w - 1 - 2 * a.cx;   // centrata: a meno di mezzo punto
            const int scarto = sa > 0.26 ? a.r.x - a.cx : sa < -0.26 ? a.r.x + a.r.w - 1 - a.cx : std::abs(doppio) <= 1 ? 0 : doppio;
            if (scarto != 0) out.push_back(nome(a) + ": non è ancorata dal lato giusto, scarto " + std::to_string(scarto));
        }
        // regola 4: le didascalie d'una riga stanno sulla stessa linea
        if (a.genere == Gen::didascalia)
            for (std::size_t j = i + 1; j < q.size(); ++j) {
                const Riquadro& b = q[j];
                if (b.genere != Gen::didascalia || b.gruppo != a.gruppo || b.pannello != a.pannello || b.riga != a.riga) continue;
                const int ya = a.r.y + a.r.h, yb = b.r.y + b.r.h;
                if (ya != yb && std::abs(ya - yb) < 8) out.push_back(nome(a) + ": non è sulla linea di " + nome(b) + ", " + std::to_string(std::abs(ya - yb)) + " punti");
            }
    }
    // regola 3: la tacca è disegnata dove dice il selettore, e punta una posizione scritta se quella posizione ha la scritta
    for (std::size_t i = 0; i < q.size(); ++i) {
        const Riquadro& k = q[i];
        if (k.genere != Gen::comando || k.testo != "selettore") continue;
        const double a = k.angolo * std::numbers::pi / 180.0;
        const int px = static_cast<int>(std::lround(k.cx + std::sin(a) * (k.raggio - 3))), py = static_cast<int>(std::lround(k.cy - std::cos(a) * (k.raggio - 3)));
        // la punta chiara della tacca passa di lì, a meno di un punto; dalla parte opposta della manopola non c'è
        bool punta = false, coda = false;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                punta = punta || nuda.at(px + dx, py + dy) == blocco::NERI + 7;
                coda = coda || nuda.at(2 * k.cx - px + dx, 2 * k.cy - py + dy) == blocco::NERI + 7;
            }
        if (!punta || coda) out.push_back(vista + "/" + k.pannello + " selettore " + dove(k.r) + ": la tacca non è a " + std::to_string(k.angolo) + "°");
    }
    return out;
}
}  // namespace

TEST_CASE("pannelli scritte: in ogni vista, con ogni selettore in ogni posizione e ogni spia accesa e spenta, nessuna scritta esce dal suo gruppo, ne tocca un'altra o sta sopra un comando") {
    const Cockpit c(DATI);
    std::set<std::string> visti;
    int scritte = 0;
    std::map<std::string, int> per_vista;
    for (int variante = 0; variante < VARIANTI; ++variante)
        for (const auto& vista : c.viste()) {
            StatoCabina q;
            stato_cabina(q, variante);
            q.s.manetta[0] = variante / 20.0, q.s.manetta[1] = 1.0 - variante / 20.0;   // le impugnature passano davanti a tutta la corsa
            for (const std::string& d : difetti(c, vista, q.s))
                if (visti.insert(d).second && visti.size() <= 60) FAIL_CHECK("variante " << variante << ": " << d);
            for (const auto& r : c.impagina(vista, q.s))
                if (e_scritta(r)) ++scritte, ++per_vista[vista];
        }
    CHECK(visti.empty());
    // la prova guarda davvero qualcosa: ogni vista ha le sue scritte registrate
    for (const auto& vista : c.viste()) {
        CAPTURE(vista);
        CHECK(per_vista[vista] >= VARIANTI * 3);
    }
    CHECK(per_vista["console_s"] >= VARIANTI * 60);
    CHECK(per_vista["console_d"] >= VARIANTI * 60);
    CHECK(per_vista["basso"] >= VARIANTI * 60);
    CHECK(scritte > 0);
}

TEST_CASE("pannelli scritte: la tacca d'ogni selettore passa da tutte le posizioni scritte, e ogni volta punta quella scritta") {
    const Cockpit c(DATI);
    // per ogni selettore (vista, pannello, centro): gli angoli delle posizioni scritte, e quelli su cui s'è vista la tacca
    std::map<std::string, std::pair<std::set<int>, std::set<int>>> giri;
    for (int variante = 0; variante < VARIANTI; ++variante)
        for (const auto& vista : c.viste()) {
            StatoCabina q;
            stato_cabina(q, variante);
            const auto r = c.impagina(vista, q.s);
            for (std::size_t i = 0; i < r.size(); ++i) {
                if (r[i].genere != Gen::posizione) continue;
                const Riquadro& k = r[static_cast<std::size_t>(r[i].selettore)];
                auto& g = giri[vista + "/" + k.pannello + " " + dove(k.r)];
                g.first.insert(static_cast<int>(std::lround(r[i].angolo * 10)));
                g.second.insert(static_cast<int>(std::lround(k.angolo * 10)));
            }
        }
    CHECK(giri.size() >= 18);   // i selettori con le posizioni scritte, in tutte le viste
    for (const auto& [chi, g] : giri) {
        CAPTURE(chi);
        for (const int a : g.first) {
            CAPTURE(a);
            CHECK(g.second.count(a) == 1);   // la tacca c'è stata, a quell'angolo esatto
        }
    }
}

TEST_CASE("pannelli scritte: una parola ha una sola abbreviazione, e le forme scartate non tornano") {
    const Cockpit c(DATI);
    // le sigle dei pannelli e la parola che abbreviano: le stesse dell'appendice B del manuale. Chi aggiunge una sigla col punto la mette qui
    const std::map<std::string, std::string> sigle = {
        {"ACC", "acceso"}, {"ACCENS.", "accensione"}, {"AER.", "aerofreno"}, {"APR", "aperto"}, {"ARM.", "armamento"}, {"ARR", "arresto"},
        {"AUT", "automatico"}, {"AUT.", "autenticazione"}, {"BARIC.", "baricentro"}, {"BATT.", "batteria"}, {"CAN", "cannone"},
        {"CARR.", "carrello"}, {"CHI", "chiuso"}, {"DEB", "debole"}, {"DIST.", "disturbo"}, {"EM.", "emergenza"}, {"FOR", "forte"},
        {"FORMAZ.", "formazione"}, {"GEN", "generatore"}, {"IDRAUL.", "idraulica"}, {"INSER.", "inserito"}, {"LAR", "largo"},
        {"LOCALIZZ.", "localizzatore"}, {"MAN", "manuale"}, {"MAX", "massimo"}, {"MIN", "minimo"}, {"MOT", "motore"}, {"ORIZZ.", "orizzonte"}, {"NAV", "navigazione"}, {"NAVIG.", "luci di navigazione"},
        {"PARAC.", "paracadute"}, {"PC", "postbruciatore"}, {"PRESSUR.", "pressurizzazione"}, {"PROGR.", "programma"}, {"PUL", "pulsante"},
        {"REG.", "registratore"}, {"RIT", "ritorno"}, {"SEQ.", "sequenza"}, {"SPE", "spento"}, {"SPORT.", "sportello"}, {"STAZ.", "stazione"},
        {"STR", "stretto"}, {"VAR", "variometro"}, {"RAFFR.", "raffreddamento"}, {"ING", "inganno"}, {"CORR", "correzione"}, {"PR-", "precedente"}, {"PR+", "prossimo"}};
    // le forme che la 0.83.1 ha tolto: SP per spento, APE per aperto, FRED e CALD, ACC. per la pompa d'accensione, EMISS., TORR.
    const std::set<std::string> scartate = {"SP", "APE", "FRED", "CALD", "ACC.", "EMISS.", "TORR."};
    std::set<std::string> parole;
    for (int variante = 0; variante < VARIANTI; ++variante)
        for (const auto& vista : c.viste()) {
            StatoCabina q;
            stato_cabina(q, variante);
            const auto r = c.impagina(vista, q.s);
            for (const auto& a : r) {
                // le letture dei display sono testo del volo, non scritte del pannello; quelle dei pulsanti sì
                if (!e_scritta(a) || (a.genere == Gen::lettura && r[static_cast<std::size_t>(a.dentro)].testo != "pulsante")) continue;
                if (a.pannello == "mfd_s" || a.pannello == "mfd_d" || a.pannello == "tasti_su" || a.pannello == "unita_hud") continue;
                std::string parola;
                for (const char ch : a.testo + " ") {
                    if (ch == ' ' || ch == ':') {
                        if (!parola.empty()) parole.insert(parola);
                        parola.clear();
                    } else {
                        parola += ch;
                    }
                }
            }
        }
    CHECK(parole.size() > 80);
    std::map<std::string, std::string> usate;   // parola intera → sigla
    for (const std::string& p : parole) {
        CAPTURE(p);
        CHECK(scartate.count(p) == 0);
        const auto it = sigle.find(p);
        // ogni sigla col punto in fondo è nel registro, con la sua parola
        if (p.size() > 1 && p.back() == '.' && it == sigle.end()) FAIL_CHECK("la sigla «" << p << "» non è nel registro");
        if (it == sigle.end()) continue;
        const auto [dove_sta, nuova] = usate.emplace(it->second, p);
        if (!nuova) FAIL_CHECK("«" << it->second << "» ha due abbreviazioni: " << dove_sta->second << " e " << p);
    }
}

TEST_CASE("pannelli scritte: la tabella dei comandi segue il disegno, e quella d'allora resta per i nastri di prima") {
    const Cockpit c(DATI);
    using T = Cockpit::TipoElemento;
    // le due tabelle hanno gli stessi comandi, dello stesso tipo, nello stesso pannello: cambia dove stanno (e dalla 1.11.0 in che ordine). Un comando
    // d'allora non sparisce mai: un nastro lo nomina
    const std::vector<Cockpit::ElementoPannello>& tutti = Cockpit::elementi();
    std::vector<Cockpit::ElementoPannello> ora;
    int spostati = 0;
    for (const auto& a : Cockpit::elementi_0830()) {
        CAPTURE(a.id);
        CAPTURE(a.zona);
        const auto e = std::find_if(tutti.begin(), tutti.end(), [&](const auto& q) { return q.id == a.id && q.zona == a.zona; });
        // gli strumenti che la 1.11.0 ha lasciato alla colonna MOTORI, nella stessa vista: si leggono lì
        if (e == tutti.end()) {
            CHECK((a.zona == "motori" && a.tipo == T::strumento));
            CHECK(std::any_of(tutti.begin(), tutti.end(), [&](const auto& q) { return q.zona == "quadro_motori" && q.tipo == T::strumento; }));
            continue;
        }
        CHECK(e->tipo == a.tipo);
        // (0.84.3: la leva SOCCORSO ha una posizione in più; per i nastri di prima resta a due)
        if (a.id == "soccorso") CHECK((e->posizioni == 3 && a.posizioni == 2));
        else CHECK(e->posizioni == a.posizioni);
        CHECK(e->iniziale == a.iniziale);
        spostati += e->x != a.x || e->y != a.y || e->w != a.w || e->h != a.h;
    }
    CHECK(spostati > 20);
    ora = Cockpit::elementi();
    // un comando non ne copre un altro: i rettangoli dei comandi che si muovono non si sovrappongono (le legende e i tasti della cloche a parte,
    // che stanno dentro il rettangolo di chi li porta e vengono prima nella tabella)
    for (std::size_t i = 0; i < ora.size(); ++i)
        for (std::size_t j = i + 1; j < ora.size(); ++j) {
            const auto &a = ora[i], &b = ora[j];
            if (a.zona != b.zona || a.zona_w != b.zona_w || a.w <= 0 || b.w <= 0 || a.id == b.id || a.zona == "cloche" || b.id == "manetta") continue;
            CAPTURE(a.id);
            CAPTURE(b.id);
            CHECK(comuni({a.x, a.y, a.w, a.h}, {b.x, b.y, b.w, b.h}) == 0);
        }
    // ogni selettore disegnato ha sotto il suo comando rotante, con la manopola al centro del rettangolo: a sinistra gira di là, a destra di qua.
    // Ogni pulsante con la scritta ha sotto un comando che lo copre tutto
    int selettori = 0, pulsanti = 0;
    for (const auto& vista : c.viste()) {
        StatoCabina q;
        stato_cabina(q, 1);
        for (const auto& r : c.impagina(vista, q.s)) {
            if (r.genere != Gen::comando) continue;
            CAPTURE(vista);
            CAPTURE(r.pannello);
            CAPTURE(dove(r.r));
            if (r.testo == "selettore") {
                const auto k = c.comando_sotto(vista, r.cx, r.cy);
                CHECK(k.tipo == T::rotante);
                CHECK(std::abs(2 * k.r.x + k.r.w - 1 - 2 * r.cx) <= 1);
                CHECK(fuori(r.r, k.r) == 0);   // tutta la manopola dentro il rettangolo
                CHECK(c.comando_sotto(vista, r.cx - r.raggio, r.cy).valore == -1.0);
                CHECK(c.comando_sotto(vista, r.cx + r.raggio, r.cy).valore == 1.0);
                ++selettori;
            } else if (r.testo == "pulsante" && r.pannello != "tasti_su") {
                const auto k = c.comando_sotto(vista, r.r.x + r.r.w / 2, r.r.y + r.r.h / 2);
                CHECK(k.tipo == T::pulsante);
                CHECK(fuori(r.r, k.r) == 0);
                ++pulsanti;
            }
        }
    }
    CHECK(selettori >= 19);
    CHECK(pulsanti >= 9);
    // la tabella d'allora risponde come alla 0.83.0: POT.RID stava a (124, 48) del pannello del radar, e lì adesso non c'è
    const Rettangolo z = c.zona("console_d", "radar_pannello");
    CHECK(c.comando_sotto("console_d", z.x + 124, z.y + 48, nullptr, true).id == "pot_rid");
    CHECK(c.comando_sotto("console_d", z.x + 124, z.y + 48).id != "pot_rid");
    const PuntoTela pot = punto_comando(c, "console_d", "radar_pannello", "pot_rid"), sport = punto_comando(c, "basso", "armi", "sportello");
    CHECK(c.comando_sotto("console_d", pot.x, pot.y).id == "pot_rid");
    const Rettangolo a = c.zona("basso", "armi");
    CHECK(c.comando_sotto("basso", a.x + 139, a.y + 47, nullptr, true).id == "sportello");
    CHECK(c.comando_sotto("basso", a.x + 139, a.y + 47).id != "sportello");
    CHECK(c.comando_sotto("basso", sport.x, sport.y).id == "sportello");
}

TEST_CASE("pannelli scritte: coi nastri di prima (regola pannelli_0831 spenta) il clic cade sul comando d'allora; di serie su quello di adesso") {
    CHECK(RegoleVolo{}.pannelli_0831);
    for (const bool regola : {false, true}) {
        CAPTURE(regola);
        VoloProva v(DATI);
        RegoleVolo r = v.regole();
        r.pannelli_0831 = regola;
        v.imposta_regole(r);
        v.imposta_partenza(50.53, 9.55, 3000.0, 90.0);
        ComandiBanco k;
        k.volo.quota = true;
        v.passo(k, DT);
        ComandiBanco cv;
        cv.vista = "console_d";
        v.passo(cv, DT);
        const Rettangolo z = geometria_nastro_640().zona("console_d", "radar_pannello");   // un punto d'allora sta sulla tela d'allora
        const auto clic = [&](int dx, int dy) {
            ComandiBanco q;
            q.clic = {ClicSchermo::Tipo::sinistro, z.x + dx, z.y + dy};
            q.punti_nastro = true;   // 1.6.0 (nodo 110): la tabella d'allora vale solo per i punti di un nastro; dal vivo si clicca sui pannelli di adesso
            v.passo(q, DT);
        };
        REQUIRE(v.posizione_comando("pot_rid") == 0);
        clic(124, 48);   // dove stava POT.RID fino alla 0.83.0
        CHECK(v.posizione_comando("pot_rid") == (regola ? 0 : 1));
        clic(113, 48);   // dove sta adesso; allora lì non c'era niente
        CHECK(v.posizione_comando("pot_rid") == 1);
    }
}

TEST_CASE("pannelli scritte: nel volo vero, con le pagine degli MFD che cambiano, le regole valgono lo stesso") {
    VoloProva v(DATI);
    v.imposta_partenza(50.53, 9.55, 3000.0, 90.0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    for (int i = 0; i < 60; ++i) v.passo({}, DT);
    std::set<std::string> visti;
    const auto guarda = [&](const std::string& quando) {
        for (const auto& vista : v.cockpit().viste())
            for (const std::string& d : difetti(v.cockpit(), vista, v.strumenti()))
                if (visti.insert(d).second && visti.size() <= 40) FAIL_CHECK(quando << ": " << d);
    };
    guarda("appena in volo");
    // ogni tasto in alto dei due MFD apre una pagina, con le sue dieci etichette
    for (int mfd = 0; mfd < 2; ++mfd)
        for (int tasto = 0; tasto < 5; ++tasto) {
            const Rettangolo z = v.cockpit().zona("frontale", mfd == 0 ? "mfd_s" : "mfd_d");
            ComandiBanco q;
            q.clic = {ClicSchermo::Tipo::sinistro, z.x + 29 + tasto * 25, z.y + 16};
            v.passo(q, DT);
            v.passo({}, DT);
            guarda("MFD " + std::to_string(mfd) + ", tasto " + std::to_string(tasto));
        }
    CHECK(visti.empty());
}
