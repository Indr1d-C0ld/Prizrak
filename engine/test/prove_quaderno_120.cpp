// Nodo 120 (1.14.0): il quaderno del pilota. I conti e le sortite da cui vengono, i libretti strani, i nascosti che restano nascosti, il giudizio aperto che non si
// anticipa, i cartoncini, la pausa, il segno in volo, e la simulazione che non se ne accorge.
//
// Le cartelle provvisorie hanno il numero del processo: due giri insieme non si pestano i piedi. I costi si misurano sul tempo di CPU.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "doctest.h"
#include "fogli.hpp"
#include "libretto.hpp"
#include "miscelatore.hpp"
#include "obiettivi.hpp"
#include "opzioni.hpp"
#include "orologio_cpu.hpp"
#include "pilota_prova.hpp"
#include "quaderno.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "segno_volo.hpp"
#include "spia_fogli.hpp"
#include "statistiche.hpp"
#include "stato_teatro.hpp"

#ifdef __linux__
#include <unistd.h>
#endif

using namespace prizrak;
namespace fs = std::filesystem;

namespace {
const std::string DATI = PRIZRAK_DATI, ESEMPIO = DATI + "/../engine/test/libretti_esempio/libretti", TESTA = "PRIZRAK LIBRETTO 1\n";
constexpr double DT = 1.0 / 60.0;
using Q = Quaderno;

struct Cartella {   // dei replay, tutta di una prova; se ne va con lei
    std::string c;
    explicit Cartella(const std::string& nome) {
#ifdef __linux__
        const std::string mio = std::to_string(getpid());
#else
        const std::string mio = "x";
#endif
        c = (fs::temp_directory_path() / ("prizrak_prove_120_" + mio + "_" + nome)).string();
        togli();
        fs::create_directories(c + "/libretti");
    }
    ~Cartella() { togli(); }
    void togli() const {
        std::error_code e;
        fs::permissions(c + "/libretti", fs::perms::owner_all, e);
        fs::remove_all(c, e);
    }
    void scrivi(const std::string& numero, const std::string& testo) const { std::ofstream(c + "/libretti/" + numero + ".txt", std::ios::binary) << testo; }
    void esempi() const {
        for (const auto& e : fs::directory_iterator(ESEMPIO)) fs::copy_file(e.path(), c + "/libretti/" + e.path().filename().string());
    }
    std::map<std::string, std::string> tutto() const {   // ogni file, byte per byte
        std::map<std::string, std::string> m;
        for (const auto& e : fs::recursive_directory_iterator(c))
            if (e.is_regular_file()) {
                std::ifstream f(e.path(), std::ios::binary);
                m[fs::relative(e.path(), c).string()] = {std::istreambuf_iterator<char>(f), {}};
            }
        return m;
    }
};

struct Servizi final : ServiziIngressi {
    std::string testo;
    std::string nome_tasto(int sc) const override { return "T" + std::to_string(sc); }
    std::vector<StatoDispositivo> dispositivi() const override { return {}; }
    void applica(const Comandi&) override {}
    void cattura(bool) override {}
    int tasto_catturato() override { return -1; }
    bool salva(const Comandi&, const std::string&) override { return true; }
    bool carica(const std::string&, Comandi&) override { return false; }
    std::string scritto() override { return std::exchange(testo, {}); }
};

ComandiBanco tasto(int k) {
    ComandiBanco c;
    c.mfd_tasto = k;
    return c;
}
ComandiBanco laser() {
    ComandiBanco c;
    c.laser = true;
    return c;
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
ComandiBanco esc() {
    ComandiBanco c;
    c.indietro = true;
    return c;
}
ComandiBanco clic(int x, int y, ClicSchermo::Tipo t = ClicSchermo::Tipo::sinistro) {
    ComandiBanco c;
    c.clic = {t, x, y};
    return c;
}
ComandiBanco clic(const Rettangolo& r) { return clic(mezzo_x(r), mezzo_y(r)); }
ComandiBanco freccia(int dx, int dy) {
    ComandiBanco c;
    c.volo.dir_x = dx, c.volo.dir_y = dy;
    return c;
}
void fa(Scena& s, const ComandiBanco& c) { s.passo(c, DT), s.passo({}, DT); }

const Catalogo& catalogo() {
    static const Catalogo c = Catalogo::carica(DATI + "/obiettivi");
    return c;
}

// il gioco sulla scheda degli ordini, coi libretti di una cartella
std::unique_ptr<ScenaMissione> gioco(const Cartella& c, Servizi* s = nullptr, const std::string& in_uso = {}) {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
    m->salva_replay_in(c.c);   // prima: la scheda degli ordini legge da lì le opzioni e lo stato del teatro
    m->apri_scelta();
    static const Comandi serie = Comandi::predefiniti();
    if (s) m->usa_comandi(s, serie, serie);
    m->opzioni_gioco().libretto = in_uso;
    return m;
}

// dall'ordine già scelto al volo: gli ordini, il briefing, il decollo
void parti(ScenaMissione& m) {
    fa(m, invio());
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    fa(m, invio());
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
}

void controlla(Scena& s, const std::string& nome, std::vector<std::string>* testi = nullptr) {
    std::vector<std::string> difetti;
    const int male = scritte_fuori_posto(s, nome, difetti, testi);
    for (std::size_t i = 0; i < difetti.size() && i < 6; ++i) MESSAGE(difetti[i]);
    CHECK_MESSAGE(male == 0, nome << ": " << male << " scritte fuori posto");
}

// Ogni pagina del quaderno aperto: le sezioni coi loro fogli, filtri e categorie, ogni numero e ogni genere di sortita. `f` la guarda
void ogni_pagina(ScenaMissione& m, const std::function<void(const std::string&)>& f, bool a_fondo = true) {
    Q& q = m.quaderno();
    for (const bool tutti : {false, true}) {
        if (tutti && q.archivio().piloti.size() < 2) break;
        q.vai(Q::Sezione::libretto), f("libretto");
        q.vai(Q::Sezione::statistiche);
        q.tutti_i_libretti(tutti);
        for (int g = 0; g < q.fogli_statistiche(); ++g)
            for (int k = 0; k < (a_fondo ? N_FILTRI_SORTITE : 1); ++k) {
                q.vai(Q::Sezione::statistiche, g), q.filtro(static_cast<FiltroSortite>(k));
                f("statistiche " + std::to_string(g + 1) + ", filtro " + std::to_string(k) + (tutti ? ", tutti" : ""));
            }
        q.filtro(FiltroSortite::tutte);
        q.vai(Q::Sezione::telemetria), f("telemetria");   // 1.15.0: qui i nastri non ci sono, è il foglio che lo dice
        q.vai(Q::Sezione::obiettivi);
        q.tutti_i_libretti(tutti);
        for (int k = -1; k < static_cast<int>(catalogo().categorie.size()); ++k)
            for (int s = 0; s < (a_fondo || k < 0 ? 4 : 1); ++s) {
                q.categoria(k), q.mostra(static_cast<Q::Mostra>(s));
                f("obiettivi, categoria " + std::to_string(k) + ", " + std::to_string(s) + (tutti ? ", tutti" : ""));
            }
        q.categoria(-1), q.mostra(Q::Mostra::tutti), q.tutti_i_libretti(false);
    }
    q.vai(Q::Sezione::libretto);
    for (int i = 0; i < static_cast<int>(q.archivio().sortite.size()); i += a_fondo ? 1 : 7) q.apri_sortita(i), f("scheda " + std::to_string(i)), fa(m, esc());
    q.apri_titolare(), f("titolare"), fa(m, esc());
}

std::string sortita(const std::string& chiave, const std::string& campi) { return "S|chiave=" + chiave + (campi.empty() ? "" : "|" + campi) + "\n"; }
}  // namespace

// --- la simulazione non se ne accorge ---

TEST_CASE("nodo 120: il volo, il nastro e la riga sono gli stessi col quaderno aperto o mai, il segno acceso o spento, i cartoncini accesi o spenti") {
    struct Volo {
        std::uint64_t impronta;
        std::string nastro, riga;
    };
    const auto vola = [](const std::string& nome, bool quaderno, bool segno, bool cartoncini) {
        const Cartella c(nome);
        c.esempi();
        auto m = gioco(c, nullptr, "001");
        m->opzioni_gioco().segno_in_volo = segno, m->opzioni_gioco().cartoncini = cartoncini;
        const auto sfoglia = [&] {
            fa(*m, laser());
            REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
            for (const int k : {1, 2, 3, 0}) fa(*m, tasto(k)), fa(*m, freccia(0, 1)), fa(*m, invio());
            Tela t;
            m->disegna(t, 1.0, {});
            fa(*m, laser());
        };
        if (quaderno) {
            sfoglia();
            CHECK(m->fase() == ScenaMissione::Fase::scelta);
        }
        parti(*m);
        PilotaProva pilota;
        Tela t;
        for (int i = 0; i < 60 * 20; ++i) {
            m->passo(pilota.comandi(m->volo(), m->missione()), DT);
            if (i % 120 == 0) m->disegna(t, 1.0, {});
        }
        ComandiBanco fine;
        fine.fine_missione = true;
        m->passo(fine, DT);
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        const std::uint64_t h = m->impronta();
        if (quaderno) {
            sfoglia();
            CHECK(m->fase() == ScenaMissione::Fase::debriefing);
            CHECK(m->impronta() == h);
        }
        m->registro().salva(c.c + "/volo.prz");
        FattiSortita f = m->fatti_sortita();
        f.quando.reset(), f.nastro.reset();
        return Volo{h, c.tutto().at("volo.prz"), in_riga(f).in_testo()};
    };
    const Volo mai = vola("mai", false, false, true), aperto = vola("aperto", true, true, true), senza = vola("senza", true, false, false);
    CHECK(mai.impronta == aperto.impronta);
    CHECK(mai.impronta == senza.impronta);
    CHECK(mai.nastro == aperto.nastro);
    CHECK(mai.nastro == senza.nastro);
    CHECK(mai.riga == aperto.riga);
    CHECK(mai.riga == senza.riga);
}

// --- i conti ---

TEST_CASE("nodo 120: ogni numero è fatto delle sortite che apre, e la somma dei libretti è la somma dei piloti") {
    const Archivio a = archivio(libretti(ESEMPIO));
    REQUIRE(a.piloti.size() == 3u);
    REQUIRE(a.sortite.size() > 30u);
    std::set<std::string> chiavi;
    for (const SortitaArchivio& s : a.sortite) CHECK(chiavi.insert(*s.f.chiave).second);

    const auto raccogli_numeri = [&](const std::vector<int>& s) {
        std::vector<Numero> v;
        const auto metti = [&](const std::vector<Numero>& n) { v.insert(v.end(), n.begin(), n.end()); };
        for (const auto& r : ore_del_libretto(a, s)) v.insert(v.end(), r.colonne.begin(), r.colonne.end());
        metti(conti_del_libretto(a, s)), metti(in_fondo_alla_pagina(a, s)), metti(negabilita_dei_voli(a, s)), metti(quanto_ci_hanno_visti(a, s));
        for (const auto& g : volo_e_mezzo(a, s)) metti(g.numeri);
        for (const auto& g : cannone_e_contromisure(a, s)) metti(g.numeri);
        return v;
    };
    int guardati = 0;
    for (int f = 0; f < N_FILTRI_SORTITE; ++f) {
        const std::vector<int> tutte = scelte(a, static_cast<FiltroSortite>(f));
        std::vector<std::vector<Numero>> per_pilota;
        for (int p = 0; p < 3; ++p) per_pilota.push_back(raccogli_numeri(scelte(a, static_cast<FiltroSortite>(f), p)));
        const std::vector<Numero> globali = raccogli_numeri(tutte);
        for (std::size_t i = 0; i < globali.size(); ++i) {
            const Numero& n = globali[i];
            ++guardati;
            for (const Contributo& c : n.voci) CHECK(std::find(tutte.begin(), tutte.end(), c.sortita) != tutte.end());
            if (n.modo == Numero::Modo::somma && n.valore()) {
                double fatto = 0.0;
                for (const Contributo& c : n.elenco()) fatto += c.valore;
                CHECK_MESSAGE(*n.valore() == doctest::Approx(fatto), n.nome);
            }
            if (n.modo == Numero::Modo::conta && n.valore()) CHECK_MESSAGE(*n.valore() == static_cast<double>(n.elenco().size()), n.nome);
            if (n.modo == Numero::Modo::somma || n.modo == Numero::Modo::conta) {
                double somma = 0.0;
                int mancano = 0;
                for (const auto& p : per_pilota) somma += p[i].valore().value_or(0.0), mancano += p[i].mancano;
                CHECK_MESSAGE(n.valore().value_or(0.0) == doctest::Approx(somma), n.nome);
                CHECK_MESSAGE(n.mancano == mancano, n.nome);
            }
        }
    }
    CHECK(guardati > 300);

    // gli stessi numeri di `prizrak --libretto`
    for (int p = 0; p < 3; ++p) {
        const TotaliLibretto t = totali(Libretto::leggi(file_del_libretto(ESEMPIO, a.piloti[static_cast<std::size_t>(p)].numero)));
        const std::vector<RigaOre> ore = ore_del_libretto(a, scelte(a, FiltroSortite::tutte, p));
        double giorno_e_notte = 0.0;
        CHECK(ore.front().colonne[3].valore().value_or(0.0) == doctest::Approx(t.tutti.ore));
        for (const RigaOre& r : ore)
            if (r.nome == "DI GIORNO" || r.nome == "DI NOTTE") giorno_e_notte += r.colonne[3].valore().value_or(0.0);
        CHECK(giorno_e_notte == doctest::Approx(t.tutti.giorno + t.tutti.notte));
        CHECK(static_cast<int>(scelte(a, FiltroSortite::tutte, p).size()) == t.tutti.sortite);
        CHECK(static_cast<int>(scelte(a, FiltroSortite::regole_cambiate, p).size()) == t.regole_cambiate);
        for (const RigaMissione& r : missioni_volate(a, scelte(a, FiltroSortite::tutte, p))) {
            const auto q = std::find_if(t.per_missione.begin(), t.per_missione.end(), [&](const TotaliMissione& x) { return x.missione == r.missione && x.genere == r.genere; });
            REQUIRE(q != t.per_missione.end());
            CHECK(r.voli.valore().value_or(0.0) == q->voli.sortite);
            CHECK(r.ore.valore().value_or(0.0) == doctest::Approx(q->voli.ore));
            CHECK(static_cast<int>(r.voto.valore().value_or(0.0)) == q->voto_migliore);
        }
    }
}

TEST_CASE("nodo 120: un campo assente non è zero, una chiave vale una volta, un volo ripreso sta a parte") {
    const Cartella c("assenti");
    c.scrivi("001", TESTA + sortita("A", "genere=missione|missione=lauda|durata_s=600|km=10") + sortita("B", "genere=missione|missione=lauda|km=0") + sortita("C", "genere=missione|missione=lauda|durata_s=60|ripreso=1") + "S|voto=3\n");
    c.scrivi("002", TESTA + sortita("A", "genere=missione|missione=lauda|durata_s=600") + sortita("D", "genere=missione|durata_s=1200"));
    const Archivio a = archivio(libretti(c.c + "/libretti"));
    CHECK(a.sortite.size() == 4u);   // la A del secondo libretto è lo stesso volo; la riga senza chiave non è una sortita
    const std::vector<int> s = scelte(a, FiltroSortite::tutte);
    CHECK(s.size() == 3u);           // senza quella ripresa
    const Numero ore = ore_del_libretto(a, s).front().colonne[3];
    REQUIRE(ore.valore());
    CHECK(*ore.valore() == doctest::Approx(0.5));
    CHECK(ore.guardate == 2);
    CHECK(ore.mancano == 1);
    CHECK(voli_ripresi(a, 0).front().valore().value_or(0.0) == 1.0);
    // nessuno dice i civili: né zero né una sortita a cui portare
    for (const Numero& n : in_fondo_alla_pagina(a, s)) {
        CHECK_FALSE(n.valore());
        CHECK(n.testo() == "—");
        CHECK(n.mancano == 3);
        CHECK(n.elenco().empty());
    }
    // «Poligono in casa» volato in guerra: i suoi quattro «primari» sono tratti di rotta, e senza sganciare né sparare non si distrugge niente
    const Cartella g("primari");
    const std::string in_guerra = "genere=missione|gradino=guerra_convenzionale|colpi=0|";
    g.scrivi("001", TESTA + sortita("A", in_guerra + "missione=poligono_in_casa|primari=4|primari_tot=4|lasciate=0") + sortita("B", in_guerra + "missione=waldheide|primari=1|primari_tot=1|lasciate=1"));
    const Archivio b = archivio(libretti(g.c + "/libretti"));
    const Numero primari = cannone_e_contromisure(b, scelte(b, FiltroSortite::tutte)).at(2).numeri.at(2);
    CHECK(primari.nome == "PRIMARI DISTRUTTI");
    CHECK(primari.testo() == "1");
    // quello di «Poligono in casa» si sa, e sta fuori dal conto: non è un campo mancante
    CHECK(primari.guardate == 1);
    CHECK(primari.mancano == 0);
    CHECK(primari.fuori == 1);
    // lo schianto non fa il primato del carico: 64,5 g sono dell'urto
    const Cartella u("urto");
    u.scrivi("001", TESTA + sortita("A", "genere=missione|missione=lauda|aereo_perso=1|g_max=64.5|g_min=-6.7") + sortita("B", "genere=missione|missione=misura|aereo_perso=0|g_max=4.2|g_min=-1.5") + sortita("C", "genere=missione|missione=misura|aereo_perso=0"));
    const Archivio d = archivio(libretti(u.c + "/libretti"));
    int visti = 0;
    for (const GruppoNumeri& q : volo_e_mezzo(d, scelte(d, FiltroSortite::tutte)))
        for (const Numero& n : q.numeri)
            if (n.nome.starts_with("CARICO")) {
                ++visti;
                CHECK(n.valore().value_or(0.0) == doctest::Approx(n.nome == "CARICO MASSIMO" ? 4.2 : -1.5));
                CHECK(n.fuori == 1);
                CHECK(n.mancano == 1);
                CHECK_FALSE(n.perche_fuori.empty());
            }
    CHECK(visti == 2);
}

TEST_CASE("nodo 120: la scheda di una sortita ha ogni campo della riga, e quel che la riga non dice resta non detto") {
    std::set<std::string> campi;
    FattiSortita vuota;
    per_ogni_campo(vuota, [&](const char* nome, const auto&) {
        campi.insert(nome);
        CHECK_MESSAGE(campo_della_scheda(nome) != nullptr, nome);
    });
    CHECK(campi_della_scheda().size() == campi.size());
    SortitaArchivio s;
    for (const GruppoScheda& g : scheda_della_sortita(s)) CHECK(g.vuoto());
    const Archivio a = archivio(libretti(ESEMPIO));
    for (const SortitaArchivio& q : a.sortite)
        for (const GruppoScheda& g : scheda_della_sortita(q))
            for (const VoceScheda& v : g.voci) CHECK_MESSAGE(v.valore.empty() == (q.riga.testo(v.campo) == nullptr || q.riga.testo(v.campo)->empty()), v.campo);
}

// --- sfogliare ---

TEST_CASE("nodo 120: ogni scritta sta nel suo foglio, coi libretti d'esempio, con tutti gli obiettivi presi e con nessuno") {
    {
        const Cartella c("esempi");
        c.esempi();
        auto m = gioco(c, nullptr, "001");
        fa(*m, laser());
        REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
        ogni_pagina(*m, [&](const std::string& n) { controlla(*m, n); });
        // ogni numero di ogni foglio apre le sue sortite, e il conto torna con quello scritto
        Q& q = m->quaderno();
        for (int g = 0; g < q.fogli_statistiche(); ++g) {
            q.vai(Q::Sezione::statistiche, g);
            const std::vector<Numero> n = q.numeri();
            REQUIRE_FALSE(n.empty());
            for (const Numero& k : n) {
                if (k.elenco().empty()) continue;
                q.apri_numero(k);
                CHECK(q.vista() == Q::Vista::elenco);
                controlla(*m, "elenco di " + k.nome);
                fa(*m, esc());
            }
        }
    }
    {
        const Cartella c("tutti");
        std::string t = TESTA + "N|nome=ЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩ\n" + sortita("A", "genere=missione|missione=porta_aperta|quando=20261226_120000|durata_s=479.6|esito=1|voto=5");
        for (const Obiettivo& o : catalogo().obiettivi)
            for (std::size_t g = 0; g < o.gradi.size(); ++g) t += "O|obiettivo=" + o.id + "|grado=" + std::to_string(g + 1) + "|chiave=A|quando=20261226_120000\n";
        c.scrivi("001", t);
        auto m = gioco(c);
        fa(*m, laser());
        ogni_pagina(*m, [&](const std::string& n) { controlla(*m, "tutti presi, " + n); }, false);
        Q& q = m->quaderno();
        for (const Obiettivo& o : catalogo().obiettivi) {
            q.apri_obiettivo(o.id);
            std::vector<std::string> testi;
            controlla(*m, o.id, &testi);
            CHECK(q.obiettivo_scelto() == o.id);
        }
        const Valutazione* v = q.valutazione(q.pilota());
        REQUIRE(v);
        int gradi = 0;
        for (const StatoObiettivo& x : v->stati) gradi += x.presi();
        CHECK(gradi == 184);
    }
    {
        const Cartella c("nessuno");
        auto m = gioco(c);
        fa(*m, laser());
        ogni_pagina(*m, [&](const std::string& n) { controlla(*m, "vuoto, " + n); }, false);
        for (const Obiettivo& o : catalogo().obiettivi) m->quaderno().apri_obiettivo(o.id), controlla(*m, "da prendere, " + o.id);
        CHECK(c.tutto().empty());
    }
}

TEST_CASE("nodo 120: le macchine vengono dal teatro, le loro sortite e ore dalle righe") {
    const Cartella c("macchine");
    c.scrivi("001", TESTA + sortita("A", "genere=missione|missione=lauda|macchina=2|durata_s=3600") + sortita("B", "genere=missione|missione=lauda|macchina=2|durata_s=1800") + sortita("C", "genere=esercizio|missione=es01_decollo|durata_s=600"));
    StatoTeatro st;
    st.sortite = 2, st.ora_h = 30.0;
    for (int i = 1; i <= 4; ++i) {
        StatoTeatro::Macchina m;
        m.numero = i;
        if (i == 1) m.persa = true;
        if (i == 2) m.pronta_h = 39.5, m.fatica = 0.12, m.sigma = 1.18;
        st.flotta.push_back(m);
    }
    const Archivio a = archivio(libretti(c.c + "/libretti"));
    const std::vector<RigaMacchina> r = macchine_del_reparto(a, scelte(a, FiltroSortite::tutte), st);
    REQUIRE(r.size() == 4u);
    CHECK(r[0].persa);
    CHECK_FALSE(r[1].pronta);
    CHECK(r[1].pronta_fra_h == doctest::Approx(9.5));
    CHECK(r[1].sortite.testo() == "2");
    CHECK(r[1].ore.valore().value_or(0.0) == doctest::Approx(1.5));
    CHECK(r[3].pronta);
    std::ofstream(c.c + "/teatro.txt") << PRIZRAK_VERSIONE << '\n' << st.in_testo();
    auto m = gioco(c);
    fa(*m, laser());
    m->quaderno().vai(Q::Sezione::statistiche, 0);
    std::vector<std::string> testi, difetti;
    CHECK(scritte_fuori_posto(*m, "macchine", difetti, &testi) == 0);
    for (const std::string& d : difetti) MESSAGE(d);
    CHECK(std::find(testi.begin(), testi.end(), "PERSA") != testi.end());
    CHECK(std::find(testi.begin(), testi.end(), "IN OFFICINA, 9:30 ORE") != testi.end());
}

TEST_CASE("nodo 120: i nascosti non presi non compaiono in nessuna pagina") {
    const Cartella c("nascosti");
    c.esempi();
    auto m = gioco(c, nullptr, "001");
    fa(*m, laser());
    Q& q = m->quaderno();
    std::vector<const Obiettivo*> coperti;
    std::vector<Valutazione> v;
    for (int p = 0; p < 3; ++p) v.push_back(valuta(catalogo(), Libretto::leggi(file_del_libretto(ESEMPIO, "00" + std::to_string(p + 1)))));
    int nascosti = 0;
    for (std::size_t i = 0; i < catalogo().obiettivi.size(); ++i) {
        const Obiettivo& o = catalogo().obiettivi[i];
        nascosti += o.nascosto;
        if (o.nascosto && std::none_of(v.begin(), v.end(), [&](const Valutazione& x) { return x.stati[i].presi() > 0; })) coperti.push_back(&o);
    }
    CHECK(nascosti == 20);
    REQUIRE_FALSE(coperti.empty());
    std::set<std::string> missioni;   // «Porta aperta» è anche il nome di una missione, che non è un segreto: di quell'obiettivo si cerca solo la condizione
    for (const auto& e : fs::directory_iterator(DATI + "/missioni"))
        if (e.path().extension() == ".toml") missioni.insert(e.path().stem().string());
    const auto cerca = [&](const std::string& dove) {
        std::vector<std::string> testi;
        std::vector<std::string> difetti;
        scritte_fuori_posto(*m, dove, difetti, &testi);
        std::string insieme;
        for (const std::string& t : testi) insieme += t + " ";
        for (const Obiettivo* o : coperti) {
            const std::string nome = fogli::maiuscole(o->nome), condizione = fogli::maiuscole(o->testo);   // com'è scritto; su più righe si legge lo stesso
            if (!missioni.contains(o->id)) CHECK_MESSAGE(insieme.find(nome) == std::string::npos, dove << ": «" << o->nome << "»");
            CHECK_MESSAGE(insieme.find(condizione) == std::string::npos, dove << ": «" << o->testo << "»");
            CHECK_MESSAGE(insieme.find(o->testo) == std::string::npos, dove << ": «" << o->testo << "»");
        }
    };
    ogni_pagina(*m, cerca);
    for (const Obiettivo* o : coperti) q.apri_obiettivo(o->id), cerca("scheda di " + o->id);
}

TEST_CASE("nodo 120: sfogliare a caso con tasti e mouse non cambia un byte") {
    const Cartella c("a_caso");
    c.esempi();
    std::ofstream(c.c + "/opzioni.txt") << "libretto=002\n";
    const auto prima = c.tutto();
    auto m = gioco(c, nullptr, "002");
    std::mt19937 caso(120);
    fa(*m, laser());
    Tela t;
    int schede = 0;
    for (int i = 0; i < 2500; ++i) {
        ComandiBanco k;
        switch (caso() % 10) {
            case 0: k = tasto(static_cast<int>(caso() % 7)); break;
            case 1: k = freccia(static_cast<int>(caso() % 3) - 1, 0); break;
            case 2: case 3: k = freccia(0, static_cast<int>(caso() % 3) - 1); break;
            case 4: k = invio(); break;
            case 5: k.bersaglio = caso() % 2 ? 1 : -1; break;
            case 6: k = clic(static_cast<int>(caso() % 960), static_cast<int>(caso() % 540), caso() % 2 ? ClicSchermo::Tipo::ingrandisci : ClicSchermo::Tipo::riduci); break;
            case 7: if (m->quaderno().vista() != Q::Vista::sezione) k = esc(); break;
            default: k = clic(static_cast<int>(caso() % 960), static_cast<int>(caso() % 540)); break;
        }
        // «usa questo» cambia le opzioni, ed è voluto: qui non si prova
        if (m->quaderno().vista() == Q::Vista::titolare) k = esc();
        fa(*m, k);
        if (m->fase() == ScenaMissione::Fase::scelta) fa(*m, laser());
        if (m->fase() == ScenaMissione::Fase::replay) fa(*m, esc());
        REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
        schede += m->quaderno().vista() == Q::Vista::scheda;
        if (i % 25 == 0) m->disegna(t, 1.0, {});
    }
    CHECK(schede > 20);
    CHECK(c.tutto() == prima);
}

TEST_CASE("nodo 120: cambiare pilota cambia solo la riga libretto= delle opzioni, e dare un nome aggiunge solo la riga N") {
    const Cartella c("pilota");
    c.esempi();
    c.scrivi("004", TESTA + sortita("Z", "genere=missione|missione=lauda|durata_s=600"));
    std::ofstream(c.c + "/opzioni.txt") << "volume_radio=0.5\nlibretto=001\nuna_riga_nostra=si\n";
    Servizi s;
    auto m = gioco(c, &s, "001");
    fa(*m, laser());
    Q& q = m->quaderno();
    const auto prima = c.tutto();
    const auto cella = [&](Q::Che che, int a) {
        for (const Q::Cella& k : q.celle())
            if (k.che == che && (a < 0 || k.a == a)) return std::optional<Q::Cella>(k);
        return std::optional<Q::Cella>();
    };
    q.apri_titolare();
    REQUIRE(cella(Q::Che::pilota, 3));
    fa(*m, clic(cella(Q::Che::pilota, 3)->r));
    REQUIRE(cella(Q::Che::usa, -1));
    fa(*m, clic(cella(Q::Che::usa, -1)->r));
    auto dopo = c.tutto();
    CHECK(m->opzioni_gioco().libretto == "004");
    CHECK(dopo.at("opzioni.txt").find("libretto=004") != std::string::npos);
    CHECK(dopo.at("opzioni.txt").find("una_riga_nostra=si") != std::string::npos);
    CHECK(dopo.at("opzioni.txt").size() == prima.at("opzioni.txt").size());
    for (const auto& [f, testo] : prima)
        if (f != "opzioni.txt") CHECK_MESSAGE(dopo.at(f) == testo, f);
    // il nome: sbagliato si dice e non si scrive, giusto è una riga in fondo
    if (q.vista() != Q::Vista::titolare && !q.scrive()) q.apri_titolare();
    if (!q.scrive()) {
        if (!cella(Q::Che::nomina, -1)) fa(*m, clic(cella(Q::Che::pilota, 3)->r));
        REQUIRE(cella(Q::Che::nomina, -1));
        fa(*m, clic(cella(Q::Che::nomina, -1)->r));
    }
    REQUIRE(q.scrive());
    s.testo = "Pilota degli attacchi\n";   // c'è già
    m->passo({}, DT);
    CHECK(q.scrive());
    CHECK(c.tutto() == dopo);
    {   // il biglietto è posato sul libro, e copre quello che ha sotto: conta solo quello che ci sta scritto sopra
        std::vector<std::string> difetti, testi;
        scritte_fuori_posto(*m, "nome già preso", difetti, &testi);
        std::vector<std::string> sotto;
        for (const std::string& d : difetti)
            if (const auto k = d.find(" taglia "); k != std::string::npos) sotto.push_back(d.substr(k + 8));
        for (const std::string& d : difetti) CHECK_MESSAGE((d.find(" taglia ") != std::string::npos || std::any_of(sotto.begin(), sotto.end(), [&](const std::string& x) { return d.find(x) != std::string::npos; })), d);
        CHECK(std::any_of(testi.begin(), testi.end(), [](const std::string& t) { return t.find("È GIÀ IL NOME DEL LIBRETTO 001") != std::string::npos; }));
    }
    s.testo = std::string(30, '\b') + "Жанна Дюпон\n";
    m->passo({}, DT);
    CHECK_FALSE(q.scrive());
    const auto ora = c.tutto();
    CHECK(ora.at("libretti/004.txt") == dopo.at("libretti/004.txt") + "N|nome=Жанна Дюпон\n");
    for (const auto& [f, testo] : dopo)
        if (f != "libretti/004.txt") CHECK_MESSAGE(ora.at(f) == testo, f);
}

TEST_CASE("nodo 120: i libretti strani si dicono e non si toccano; un nome valido si legge per intero") {
    const Cartella c("strani");
    std::string molte = TESTA, venti = TESTA;
    for (int i = 0; i < 200; ++i) molte += sortita("M" + std::to_string(i), "genere=missione|missione=lauda|durata_s=" + std::to_string(600 + i) + "|voto=" + std::to_string(1 + i % 5) + "|esito=" + std::to_string(1 + i % 3));
    for (int i = 0; i < 20; ++i) venti += sortita("V" + std::to_string(i), "genere=esercizio|missione=es01_decollo|durata_s=100");
    c.scrivi("001", "");
    c.scrivi("002", TESTA + sortita("U", "genere=missione|missione=lauda|durata_s=600"));
    c.scrivi("003", venti + "N|nome=ЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩ\n");
    c.scrivi("004", molte + "N|nome=WWWWWWWWWWWWWWWWWWWWWWWW\n");
    c.scrivi("005", "PRIZRAK LIBRETTO 7\nN|nome=Domani\nS|chiave=F|durata_s=60|voto=3\n");
    c.scrivi("006", "cara mamma\n");
    c.scrivi("007", TESTA + sortita("T", "durata_s=60") + "S|chiave=T2|durata_s=9");   // lasciato a metà
    c.scrivi("008", TESTA + "N|nome=Çelik Ångström Łódź\n");
    c.scrivi("009", TESTA + "N|nome=Нина Ёлкина\n" + sortita("R", "genere=missione|missione=lauda|durata_s=60"));
    c.scrivi("010", TESTA + sortita("P", "genere=missione|missione=../../fuori|durata_s=nan|voto=99|esito=-4|visti=boh|armi=:::;;x|radar=|quando=ieri|campo_di_domani=7"));
    const auto prima = c.tutto();
    const Carattere penna = Carattere::carica(DATI + "/stile/caratteri/gost_b10i.fnt");
    for (const std::string n : {"ЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩЩ", "Çelik Ångström Łódź", "Нина Ёлкина"}) CHECK(penna.sa_scrivere(n));
    std::error_code e;
    fs::permissions(c.c + "/libretti", fs::perms::owner_read | fs::perms::owner_exec, e);   // sola lettura
    for (int i = 1; i <= 10; ++i) {
        const std::string n = (i < 10 ? "00" : "0") + std::to_string(i);
        auto m = gioco(c, nullptr, n);
        fa(*m, laser());
        REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
        Q& q = m->quaderno();
        CHECK(q.archivio().piloti.size() >= 1u);
        int k = 0;
        for (const Q::Sezione s : {Q::Sezione::libretto, Q::Sezione::statistiche, Q::Sezione::telemetria, Q::Sezione::obiettivi}) q.vai(s), controlla(*m, n + ", sezione " + std::to_string(k++));
        q.apri_titolare();
        controlla(*m, n + ", titolare");
        fa(*m, esc());
        q.vai(Q::Sezione::statistiche), q.tutti_i_libretti(true);
        for (int g = 0; g < q.fogli_statistiche(); ++g) q.vai(Q::Sezione::statistiche, g), controlla(*m, n + ", tutti, foglio " + std::to_string(g));
        if (!q.archivio().sortite.empty()) q.apri_sortita(static_cast<int>(q.archivio().sortite.size()) - 1), controlla(*m, n + ", ultima scheda");
    }
    fs::permissions(c.c + "/libretti", fs::perms::owner_all, e);
    CHECK(c.tutto() == prima);
}

// --- la verità non si anticipa ---

TEST_CASE("nodo 120: col giudizio aperto il quaderno non dice né l'esito né gli obiettivi di quel volo") {
    const Libretto l = Libretto::leggi(file_del_libretto(ESEMPIO, "003"));
    REQUIRE_FALSE(l.sortite().empty());
    const std::string chiave = *l.sortite().back().testo("chiave");
    Q::Contesto k;
    k.cartella = ESEMPIO, k.in_uso = "003", k.aperta = chiave;
    Q q(DATI, &catalogo(), std::vector<std::uint8_t>(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA, 100));
    q.apri(k);
    int i = -1;
    for (std::size_t n = 0; n < q.archivio().sortite.size(); ++n)
        if (q.archivio().sortite[n].f.chiave == chiave) i = static_cast<int>(n);
    REQUIRE(i >= 0);
    CHECK(q.archivio().sortite[static_cast<std::size_t>(i)].aperta);
    const std::vector<int> s = scelte(q.archivio(), FiltroSortite::tutte);
    CHECK(std::find(s.begin(), s.end(), i) == s.end());
    q.apri_sortita(i);
    Tela t;
    SpiaScritte spia;
    q.disegna(t);   // la pagina si compone senza spia; poi si guarda quel che c'è scritto
    spia_scritte = &spia;
    q.messaggio("");
    q.disegna(t);
    spia_scritte = nullptr;
    int guardate = 0;
    for (const auto& x : spia.scritte)
        if (x.y > quaderno::Y_TITOLO) ++guardate;
    CHECK(guardate > 30);
    for (const auto& x : spia.scritte)
        for (const char* no : {"RIUSCITA", "PARZIALE", "FALLITA", "PIENA", "DUBBI", "SOSPETTO", "ATTRIBUITA", "CRISI"}) CHECK_MESSAGE(x.testo != no, x.testo);
    CHECK(q.vista() == Q::Vista::sezione);   // la scheda di quel volo non si apre
    const Valutazione* v = q.valutazione(q.pilota());
    REQUIRE(v);
    for (const StatoObiettivo& o : v->stati)
        for (const auto& g : o.gradi)
            if (g) CHECK(g->chiave != chiave);
}

TEST_CASE("nodo 120: in volo si usa solo ciò che il pilota può sapere") {
    for (const char* no : {"traccia_s", "sconosciuto_s", "ultima_traccia_t", "mai_visto_m", "esito", "voto", "negabilita", "visti", "indizi_nato", "radar"}) CHECK_MESSAGE(!noto_in_volo(no), no);
    for (const char* si : {"durata_s", "km", "g_max", "agl_min_m", "oltre_s"}) CHECK_MESSAGE(noto_in_volo(si), si);
    // due voli diversi solo in ciò che il pilota non sa danno la stessa pausa
    const Archivio a = archivio(libretti(ESEMPIO));
    const Valutazione vuota = valuta(catalogo(), Libretto{});
    int confronti = 0;
    for (const SortitaArchivio& s : a.sortite) {
        FattiSortita f = s.f, g = s.f;
        g.traccia_s = 999.0, g.sconosciuto_s = 0.0, g.esito = 3, g.voto = 1;
        const auto x = possibili_in_volo(catalogo(), vuota, f), y = possibili_in_volo(catalogo(), vuota, g);
        REQUIRE(x.size() == y.size());
        for (std::size_t i = 0; i < x.size(); ++i) {
            CHECK(x[i].obiettivo == y[i].obiettivo);
            CHECK(x[i].regge == y[i].regge);
            CHECK(x[i].manca == y[i].manca);
            CHECK_FALSE(catalogo().obiettivi[static_cast<std::size_t>(x[i].obiettivo)].nascosto);
            if (x[i].regge)
                for (const Condizione& c : catalogo().obiettivi[static_cast<std::size_t>(x[i].obiettivo)].condizioni)
                    for (const Confronto& q : c.uno_di) CHECK(noto_in_volo(campi_obiettivi()[static_cast<std::size_t>(q.campo)].nome));
            ++confronti;
        }
    }
    CHECK(confronti > 300);
}

TEST_CASE("nodo 120: il segno in volo aspetta la calma, dura quattro secondi e viene una volta sola") {
    PossibileInVolo p;
    p.obiettivo = 7, p.regge = false;
    PossibileInVolo gia = p;
    gia.obiettivo = 3, gia.regge = true;
    SegnoInVolo s;
    s.valuta({p, gia});   // al via: quello che regge già non è una notizia
    for (int i = 0; i < 2000; ++i) s.passo(false, 1000.0);
    CHECK(s.in_vista() == nullptr);
    p.regge = true;
    s.valuta({p, gia});
    for (int i = 0; i < 700; ++i) {
        s.passo(true, 1000.0);
        REQUIRE(s.in_vista() == nullptr);
    }    // sotto minaccia
    for (int i = 0; i < 700; ++i) {
        s.passo(false, 200.0);
        REQUIRE(s.in_vista() == nullptr);
    }    // vicino al suolo
    int prima = 0, durata = 0;
    for (; prima < 5000 && !s.in_vista(); ++prima) s.passo(false, 1000.0);
    CHECK(prima <= SegnoInVolo::CALMA_PASSI + 1);
    REQUIRE(s.in_vista());
    CHECK(s.in_vista()->obiettivo == 7);
    for (; s.in_vista() && durata < 5000; ++durata) s.passo(false, 1000.0);
    CHECK(durata == SegnoInVolo::DURATA_PASSI);
    s.valuta({p, gia});
    for (int i = 0; i < 2000; ++i) {
        s.passo(false, 1000.0);
        REQUIRE(s.in_vista() == nullptr);
    }
    // due insieme: dal primo al secondo passano altri dieci secondi
    PossibileInVolo q = p, r = p;
    q.obiettivo = 8, r.obiettivo = 9;
    s.valuta({p, gia, q, r});
    std::vector<int> in_vista, vuoti;
    int vuoto = 0;
    for (int i = 0; i < 5000; ++i) {
        s.passo(false, 1000.0);
        if (!s.in_vista()) ++vuoto;
        else if (in_vista.empty() || in_vista.back() != s.in_vista()->obiettivo) in_vista.push_back(s.in_vista()->obiettivo), vuoti.push_back(std::exchange(vuoto, 0));
    }
    CHECK(in_vista == std::vector<int>{8, 9});
    REQUIRE(vuoti.size() == 2u);
    CHECK(vuoti[1] >= SegnoInVolo::CALMA_PASSI - 1);
}

TEST_CASE("nodo 120: i fatti che il pilota sa si raccolgono in un attimo, e sono quelli del giudizio intero") {
    auto m = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/misura.toml");
    fa(*m, invio());   // senza la scheda degli ordini si è già al briefing
    for (int i = 0; i < 60 * 40; ++i) m->passo({}, DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    CHECK(m->fatti_del_pilota() == solo_noti(m->fatti_adesso()));
    // la firma, rifatta a ogni richiesta, costava 0,7 s a cinque minuti di volo e 5,6 s a quaranta: col segno acceso il gioco si fermava ogni due secondi
    const auto t0 = OrologioCpu::now();
    for (int i = 0; i < 100; ++i) m->fatti_del_pilota();
    const double ms = std::chrono::duration<double, std::milli>(OrologioCpu::now() - t0).count() / 100.0;
    MESSAGE("i fatti del pilota: ", ms, " ms");
    CHECK(ms < 3.0);
}

// --- al debriefing ---

TEST_CASE("nodo 120: i cartoncini al debriefing, dal cartoncino alla spilla, e il quaderno chiuso quando non ce ne sono") {
    const Cartella c("cartoncini");
    // un libretto a cui mancano dieci secondi per le dieci ore: il prossimo volo prende «Ore di volo», bronzo. Righe di prova, scritte apposta
    c.scrivi("001", TESTA + sortita("PRIMA", "genere=missione|missione=lauda|regole_std=1|ripreso=0|guerra=0|aereo_perso=0|esito=2|voto=3|durata_s=35990"));
    const auto vola = [&](bool accesi) {
        auto m = gioco(c);
        m->opzioni_gioco().cartoncini = accesi;
        parti(*m);
        for (int i = 0; i < 60 * 20; ++i) m->passo({}, DT);
        ComandiBanco p;
        p.pausa = true;
        fa(*m, p);
        SpiaScritte spia;   // la lastra è posata sull'abitacolo: contano le scritte dal suo titolo in poi
        Tela t;
        spia_scritte = &spia;
        m->disegna(t, 1.0, {});
        spia_scritte = nullptr;
        const auto da = std::find_if(spia.scritte.begin(), spia.scritte.end(), [](const auto& q) { return q.testo.find("OBIETTIVI ANCORA POSSIBILI") != std::string::npos; });
        REQUIRE(da != spia.scritte.end());
        CHECK(spia.scritte.end() - da >= 4);
        const Rettangolo& l = pausa::OBIETTIVI;
        for (auto q = da; q != spia.scritte.end(); ++q) {
            CHECK_MESSAGE((q->x > l.x && q->y > l.y && q->x + q->w < destra(l) && q->y + q->h < fondo(l)), q->testo);
            for (auto k = da; k != q; ++k) CHECK_MESSAGE((k->y != q->y || k->x + k->w < q->x || q->x + q->w < k->x), q->testo);
        }
        fa(*m, p);
        ComandiBanco fine;
        fine.fine_missione = true;
        m->passo(fine, DT);
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        return m;
    };
    auto m = vola(true);
    controlla(*m, "debriefing");
    const auto prima = c.tutto();
    CHECK(prima.count("libretti/001.txt") == 1);
    StatoSuoni s;
    m->passo({}, DT);
    m->suoni(s);
    const bool carta = std::any_of(s.eventi.begin(), s.eventi.end(), [](const EventoSuono& e) { return e.id == "fruscio"; });
    const Libretto l = Libretto::leggi(c.c + "/libretti/001.txt");
    const int presi = static_cast<int>(std::count_if(l.righe.begin(), l.righe.end(), [](const RigaLibretto& r) { return r.genere == "O"; }));
    REQUIRE(presi > 0);
    CHECK(carta);
    {
        std::vector<std::string> testi, difetti;
        scritte_fuori_posto(*m, "", difetti, &testi);
        CHECK(std::any_of(testi.begin(), testi.end(), [](const std::string& t) { return t.find("BRONZO") != std::string::npos; }));
    }
    fa(*m, clic(foglio_debriefing::POSTO_QUADERNO));
    REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
    CHECK(m->quaderno().sezione() == Q::Sezione::obiettivi);
    fa(*m, laser());
    CHECK(m->fase() == ScenaMissione::Fase::debriefing);
    CHECK(c.tutto() == prima);
    auto n = vola(false);
    controlla(*n, "debriefing senza cartoncini");
    std::vector<std::string> testi, difetti;
    scritte_fuori_posto(*n, "", difetti, &testi);
    CHECK(std::find(testi.begin(), testi.end(), "КНИЖКА") != testi.end());
}

TEST_CASE("nodo 120: dalla scheda di una sortita al suo replay, e ritorno alla scheda") {
    const Cartella c("replay");
    auto m = gioco(c);
    parti(*m);
    for (int i = 0; i < 60 * 8; ++i) m->passo({}, DT);
    ComandiBanco fine;
    fine.fine_missione = true;
    m->passo(fine, DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    m->apri_scelta();
    fa(*m, laser());
    Q& q = m->quaderno();
    REQUIRE(q.archivio().sortite.size() == 1u);
    q.apri_sortita(0);
    ComandiBanco r;
    r.volo.riparti = true;
    fa(*m, r);
    REQUIRE(m->fase() == ScenaMissione::Fase::replay);
    for (int i = 0; i < 5000 && m->fase() == ScenaMissione::Fase::replay; ++i) fa(*m, esc());
    REQUIRE(m->fase() == ScenaMissione::Fase::quaderno);
    CHECK(m->quaderno().vista() == Q::Vista::scheda);
    // il nastro non c'è più: si dice, e si resta lì
    for (const auto& e : fs::directory_iterator(c.c))
        if (e.path().extension() == ".prz") fs::remove(e.path());
    fa(*m, laser()), fa(*m, laser());
    m->quaderno().apri_sortita(0);
    fa(*m, r);
    CHECK(m->fase() == ScenaMissione::Fase::quaderno);
    controlla(*m, "senza nastro");
}

TEST_CASE("nodo 120: le due opzioni si scrivono e si rileggono, coi valori di serie giusti") {
    const Opzioni serie;
    CHECK(serie.cartoncini);
    CHECK_FALSE(serie.segno_in_volo);
    const Cartella c("opzioni");
    Opzioni o;
    o.cartoncini = false, o.segno_in_volo = true;
    o.scrivi(c.c + "/opzioni.txt");
    CHECK(Opzioni::leggi(c.c + "/opzioni.txt", {}) == o);
}

// --- i costi ---

TEST_CASE("nodo 120: mille sortite si leggono, si contano e si valutano in un attimo, e ogni pagina sta in un fotogramma") {
    const Cartella c("costo");
    std::string t = TESTA;
    const std::vector<RigaLibretto> vere = Libretto::leggi(file_del_libretto(ESEMPIO, "001")).sortite();
    REQUIRE(vere.size() >= 20u);
    for (int i = 0; i < 1000; ++i) {
        RigaLibretto r = vere[static_cast<std::size_t>(i) % vere.size()];
        r.metti("chiave", "K" + std::to_string(i)), r.metti("regole_std", i % 3 ? "1" : "0");
        t += r.in_testo() + "\n";
    }
    c.scrivi("001", t);
    const auto ms = [](const std::function<void()>& f) {   // il migliore di cinque: quello che costa il lavoro, non chi altro usa la macchina
        double m = 1e9;
        for (int k = 0; k < 5; ++k) {
            const auto da = OrologioCpu::now();
            f();
            m = std::min(m, std::chrono::duration<double, std::milli>(OrologioCpu::now() - da).count());
        }
        return m;
    };
    const std::string cartella = c.c + "/libretti";
    const double leggere = ms([&] { CHECK(archivio(libretti(cartella)).sortite.size() == 1000u); });
    const Libretto l = Libretto::leggi(cartella + "/001.txt");
    const double valutare = ms([&] { CHECK(valuta(catalogo(), l).stati.size() == catalogo().obiettivi.size()); });
    MESSAGE("1000 sortite: archivio " << leggere << " ms, obiettivi " << valutare << " ms");
    CHECK(leggere + valutare < 400.0);
    auto m = gioco(c);
    fa(*m, laser());
    Q& q = m->quaderno();
    Tela tela;
    for (int s = 0; s < 4; ++s)
        for (int g = 0; g < (s == 1 ? 3 : 1); ++g) {
            const double rifatta = ms([&] { q.vai(static_cast<Q::Sezione>(s), g), q.messaggio(""), q.disegna(tela); });
            const double copiata = ms([&] { q.disegna(tela); });
            MESSAGE("sezione " << s << ", foglio " << g << ": rifatta " << rifatta << " ms, copiata " << copiata << " ms");
            controlla(*m, "mille sortite, sezione " + std::to_string(s) + ", foglio " + std::to_string(g));
            CHECK(copiata < 16.7);
            CHECK(rifatta < 100.0);
        }
}
