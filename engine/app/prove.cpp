#include "prove.hpp"

#include <algorithm>
#include <cmath>
#include <set>

namespace prizrak {

namespace {
double caso(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}
// quanto vale ciascun grado per dire di chi è: STIMA, nell'ordine della scala del §4.8
double peso_attribuito(int grado) {
    switch (grado) {
        case 4: return 0.15;   // un'emissione: si sa che cos'è, non chi ce l'ha
        case 6: return 0.35;   // una foto: una forma che non è in nessun libro
        case 7: return 0.55;   // la sagoma letta da vicino, i frammenti di una bomba
        case 8: return 0.9;    // i rottami
        case 9: return 1.0;    // un uomo
        default: return 0.0;
    }
}
constexpr int SERIE_COMANDO = 3;              // punti sulla carta nello stesso settore perché salga al comando: STIMA, §8.2
constexpr double P_FOTO_MOSTRATA = 0.25;      // di solito costa di più: §4.8. STIMA
constexpr double P_INCIDENTE_ORA = 0.002;     // un caccia ogni 500 ore di allarme vero: STIMA, §4.2: ×10 sui tassi di pace, perché è decollato di fretta
}  // namespace

const char* nome_negabilita(Negabilita n) {
    switch (n) {
        case Negabilita::piena: return "nessuno ha niente";
        case Negabilita::dubbi: return "qualcuno ha visto qualcosa";
        case Negabilita::sospetto: return "sospettano";
        case Negabilita::attribuita: return "sanno chi è stato";
        case Negabilita::crisi: return "crisi: c'è una prova a terra";
    }
    return "?";
}

int penalita_prove(Negabilita n) {
    switch (n) {
        case Negabilita::piena: case Negabilita::dubbi: return 0;
        case Negabilita::sospetto: return 1;
        case Negabilita::attribuita: return 2;
        case Negabilita::crisi: return 3;
    }
    return 0;
}

bool RegistroProve::aggiungi(int grado, ParteProva chi, double t, const std::string& chiave, const std::string& testo) {
    for (const Indizio& i : indizi_)
        if (i.chiave == chiave) return false;
    indizi_.push_back({grado, chi, t, chiave, testo});
    return true;
}

bool RegistroProve::alza(const std::string& chiave, int grado, const std::string& testo) {
    for (Indizio& i : indizi_)
        if (i.chiave == chiave) {
            if (i.grado >= grado) return false;
            i.grado = grado, i.testo = testo;
            return true;
        }
    return false;
}

bool RegistroProve::ha(int grado, ParteProva chi) const {
    return std::any_of(indizi_.begin(), indizi_.end(), [&](const Indizio& i) { return i.grado == grado && i.chi == chi; });
}

bool RegistroProve::ha_chiave(const std::string& prefisso) const {
    return std::any_of(indizi_.begin(), indizi_.end(), [&](const Indizio& i) { return i.chiave.rfind(prefisso, 0) == 0; });
}

QuattroValori RegistroProve::valori(ParteProva chi) const {
    QuattroValori q;
    std::set<std::string> fonti;
    double non_attribuito = 1.0;
    int massimo = 0;
    bool attacco = false, uomo = false;
    for (const Indizio& i : indizi_) {
        const bool mio = i.chi == chi || (chi == ParteProva::nato && i.chi == ParteProva::civili);
        if (!mio) continue;
        massimo = std::max(massimo, i.grado);
        fonti.insert(i.chiave.substr(0, i.chiave.find(':')));
        non_attribuito *= 1.0 - peso_attribuito(i.grado);
        if (i.chiave.rfind("attacco", 0) == 0) attacco = true;
        if (i.grado == 9) uomo = true;
    }
    static constexpr double RILEVATO[10] = {0.0, 0.2, 0.5, 0.7, 0.7, 0.8, 1.0, 1.0, 1.0, 1.0};
    q.rilevato = RILEVATO[std::clamp(massimo, 0, 9)];
    if (attacco) q.rilevato = 1.0;
    // correlato: è un aereo e sta lì. Due sensori diversi, o qualcuno che l'ha visto da vicino
    const std::size_t n = fonti.size();
    q.correlato = massimo >= 6 ? 1.0 : n >= 3 ? 1.0 : n == 2 ? 0.7 : n == 1 ? 0.3 : 0.0;
    q.attribuito = 1.0 - non_attribuito;
    // intenzione: un attacco dice che era voluto; un uomo lo racconta. La reiterazione la aggiunge chi giudica
    q.intenzione = uomo ? 0.8 : attacco ? 0.5 : 0.0;
    return q;
}

const char* nome_tensione(double t) {
    // le soglie 1 e 2 sono quelle con cui i caccia si fanno più pronti (caccia.cpp)
    return t < 0.5 ? "calma" : t < 1.0 ? "qualche domanda" : t < 2.0 ? "allerta" : t < TENSIONE_GUERRA ? "crisi" : "guerra";
}

void RegistroProve::attribuisci_al_civile(ParteProva chi, double t0, double t1) {
    for (Indizio& i : indizi_)
        if (i.chi == chi && i.t >= t0 && i.t <= t1 && i.grado <= 4) i.grado = 1, i.testo += " (attribuita al volo fuori corridoio)";
}

EsitoProve RegistroProve::giudica(const ContestoProve& c) const {
    EsitoProve e;
    e.nato = valori(ParteProva::nato);
    e.patto = valori(ParteProva::patto);
    // 0.96: ogni riga porta la chiave della prova da cui nasce (la prima con quel prefisso), per il fascicolo. Il giudizio non la guarda
    std::string fonte;
    const auto dopo = [&](double g, const std::string& chi, const std::string& testo) { e.dopo.push_back({g, chi, testo, fonte, {}}); };
    const auto da = [&](const std::string& prefisso) {
        fonte.clear();
        for (const Indizio& i : indizi_)
            if (i.chiave.rfind(prefisso, 0) == 0) return void(fonte = i.chiave);
    };
    const auto da_grado = [&](int grado) {
        fonte.clear();
        for (const Indizio& i : indizi_)
            if (i.grado == grado && i.chi != ParteProva::patto) return void(fonte = i.chiave);
    };
    const std::uint64_t s = c.seme;
    const bool ha_traccia = ha_chiave("traccia"), ha_scramble = ha_chiave("caccia"), ha_foto = ha(6, ParteProva::nato), ha_sagoma = ha_chiave("sagoma");
    const bool a_terra = ha(8, ParteProva::nato) || ha(8, ParteProva::civili) || ha(9, ParteProva::nato) || ha(9, ParteProva::civili);
    // --- La NATO, e i civili che le passano quel che hanno ---
    if (a_terra) {
        da_grado(9);
        if (fonte.empty()) da_grado(8);
        // il caso peggiore: non l'abbattimento, ma lasciare un pezzo o qualcuno
        dopo(0.2, "Bundeswehr", "militari sul posto: la zona è chiusa");
        dopo(1.0, "Bonn", "l'ambasciatore sovietico è convocato");
        dopo(1.5, "Mosca", "smentita: nessun aereo sovietico è mancante");
        dopo(4.0, "Specialisti", "la forma e il rivestimento sono all'esame, da 1 a 7 giorni");
        dopo(7.0, "4ATAF", "allerta rinforzata: CAP di giorno, E-3 in più");
        e.tensione += 2.0;
    }
    if (ha_chiave("teste")) {
        da("teste");
        dopo(1.0, "BFS", "un equipaggio ha fatto rapporto: un aereo senza piano, molto vicino");
        dopo(2.0, "Stampa locale", "«quasi collisione»: se ne parla");
        e.tensione += 0.2;
    }
    if (ha_chiave("radio")) {
        da("radio");
        // un canale di sicurezza civile: ai governi in pochi giorni. Marzo 1962
        dopo(1.0, "BFS", "il nastro: qualcuno ha premuto il tasto sulla frequenza. Si confronta col SIGINT");
        dopo(3.0, "BASC", "una protesta sulla sicurezza dei voli civili");
        dopo(4.0, "Mosca", "smentita speculare");
        e.tensione += 0.5;
    }
    if (ha_chiave("elint")) {
        da("elint");
        // chi lo sa non lo dice: rivelerebbe come l'ha saputo
        dopo(3.0, "NATO", "un'emissione nuova nella libreria. Nessuno ne parla");
        e.tensione += 0.1;
    }
    if (ha_scramble) {
        da("caccia");
        dopo(1.0, "Settore", "un Alpha reale nel registro: il rapporto sale");
        dopo(3.0, "4ATAF", "cambiati i codici IFF; più coppie pronte per qualche giorno");
        e.tensione += 0.3;
    }
    if (ha_foto || ha_sagoma) {
        if (ha_foto) da_grado(6);
        else da("sagoma");
        dopo(3.0, "Intelligence", "la foto di un caccia: una sagoma nuova nei fascicoli");
        if (caso(s, 11) < P_FOTO_MOSTRATA) {
            dopo(6.0, "Washington", "la foto è mostrata agli alleati: si chiede a Mosca che cosa sia");
            e.tensione += 0.5;
        } else {
            dopo(6.0, "Washington", "la foto resta chiusa: mostrarla costa più che tacere");
        }
        e.tensione += 0.3;
    }
    if (ha_chiave("attacco")) {
        da("attacco");
        dopo(0.5, "Stampa", "scoppi a un sito militare: ufficialmente un incidente");
        if (ha_chiave("frammenti")) {
            da("frammenti");
            dopo(2.0, "Bonn", "protesta formale: frammenti di una bomba di fabbricazione sovietica");
            dopo(3.0, "Mosca", "smentita: una provocazione");
            e.tensione += 0.5;
        } else {
            dopo(2.0, "Indagine", "nessuno può dire che cosa è stato");
        }
        e.tensione += 0.5;
    }
    if (c.civili > 0 || c.protetti > 0) {
        fonte.clear();
        dopo(0.5, "Stampa", std::to_string(c.civili) + (c.civili == 1 ? " edificio colpito" : " edifici colpiti") + (c.protetti > 0 ? ", anche un luogo protetto" : ""));
        e.tensione += c.protetti > 0 ? 0.5 : 0.2;
    }
    if (ha_traccia) {
        da("traccia");
        dopo(1.0, "CRC", "rapporto TRACER: una traccia senza piano, un punto sulla carta");
        e.serie = 1;
        // Un punto solo non è niente. Più punti nello stesso settore sì
        if (c.serie + e.serie >= SERIE_COMANDO) {
            dopo(3.0, "4ATAF", "una serie nello stesso settore: il comando chiede conto");
            dopo(5.0, "V Corpo", "uno Skyguard e un OP in più, e una ricognizione d'attenzione per settimane");
            e.tensione += 0.5;
            e.nato.intenzione = std::max(e.nato.intenzione, 0.3);
        }
    }
    // Il caso più bello: nessuno ti accusa, ma un caccia decollato per colpa tua ha un incidente
    if (c.ore_caccia > 0.0 && caso(s, 13) < c.ore_caccia * P_INCIDENTE_ORA) {
        da("caccia");
        dopo(0.2, "Stampa", "un caccia d'allarme è caduto al rientro: l'equipaggio si è eiettato");
        dopo(3.0, "Settore", "commissione d'inchiesta: perché era in aria? La traccia torna fuori");
        e.tensione += 0.4;
    }
    // --- Dall'altra parte il Prizrak non esiste: chi l'ha visto ha un problema ---
    if (ha(8, ParteProva::patto)) {
        da("est_rottami");
        dopo(0.1, "Gruppo di forze", "un Mi-8 sul posto; la zona è chiusa. Il rottame è nostro, e nessuno ne parla");
        dopo(2.0, "Mosca", "una commissione: come mai era lì");
    }
    if (ha_chiave("spari")) {
        da("spari");
        dopo(1.0, "Wünsdorf", "hanno sparato a un aereo che per loro non esiste: indagine interna");
        dopo(4.0, "Wünsdorf", "l'ufficiale di turno del posto comando paga per tutti");
        e.capro_espiatorio = true;
    } else if (ha_chiave("est_caccia")) {
        da("est_caccia");
        dopo(1.0, "Wünsdorf", "un numero di combattimento senza esito: rapporto al comando");
        dopo(4.0, "Wünsdorf", "il controllore di turno è deferito");
        e.capro_espiatorio = true;
    } else if (ha_chiave("est_traccia")) {
        da("est_traccia");
        dopo(2.0, "ZGS", "una traccia ignota: scritta come disturbo");
    }
    std::stable_sort(e.dopo.begin(), e.dopo.end(), [](const Conseguenza& a, const Conseguenza& b) { return a.giorno < b.giorno; });
    fonte.clear();
    if (e.dopo.empty()) dopo(1.0, "", "nessuno ha niente in mano");
    // --- Quanto si può ancora negare ---
    const double reiterata = c.serie + e.serie >= SERIE_COMANDO ? 0.2 : 0.0;
    e.nato.intenzione = std::min(e.nato.intenzione + reiterata, 1.0);
    // 0.95 (regola errore_095, T7): scoperti dentro la cella d'un aereo di linea. Non uno sconfinamento: aver usato dei passeggeri come schermo.
    // La prova è d'una specie a parte, e la negabilità cade al livello più basso. La chiave nasce solo a regola accesa
    if (a_terra || ha_chiave("schermo:") || ha_chiave("est_schermo:")) e.negabilita = Negabilita::crisi;
    else if (e.nato.attribuito >= 0.6) e.negabilita = Negabilita::attribuita;
    else if (e.nato.attribuito >= 0.25 || e.nato.intenzione >= 0.4) e.negabilita = Negabilita::sospetto;
    else if (e.nato.rilevato >= 0.5) e.negabilita = Negabilita::dubbi;
    return e;
}

}  // namespace prizrak
