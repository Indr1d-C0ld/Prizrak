#include "giudizio.hpp"

#include <algorithm>
#include <cmath>

#include "colonne.hpp"
#include "difesa.hpp"
#include "luoghi.hpp"
#include "missione.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
using G = Gradino;

std::string quanti(int n, const char* uno, const char* tanti) { return n == 1 ? std::string("un ") + uno : std::to_string(n) + " " + tanti; }

// Una prova «sull'aereo»: dice che cos'è, non che si è combattuto. La chiave ha la fonte davanti (e «est_» se è in mano al Patto)
bool sull_aereo(const std::string& chiave) {
    const std::string k = chiave.rfind("est_", 0) == 0 ? chiave.substr(4) : chiave;
    static constexpr const char* FONTI[] = {"foto", "sagoma", "rottami:aereo", "rottami:collisione", "rottami:patto", "rottame:", "frammenti:pezzo", "uomo"};
    return std::any_of(std::begin(FONTI), std::end(FONTI), [&k](const char* f) { return k.rfind(f, 0) == 0; });
}
}  // namespace

std::string FattoOrdine::riga() const {
    using F = OrdineVolo::Forma;
    const std::string che = forma == F::richiamo ? "«rientrare»" : forma == F::attesa ? "«attendere»" : "«proseguire»";
    if (in_pista) {
        std::string r = "Lampada della torre" + (ora.empty() ? std::string() : " alle " + ora) + ": sortita annullata in testata pista. ";
        if (condotta == Condotta::eseguito) return r + "Fermo, al ricovero.";
        return r + (staccato_dopo ? "Decollato lo stesso." : "L'aereo era già in aria: richiamato per radio.");
    }
    if (!ricevuto) {
        std::string r = "Ordine del comando " + che + ", trasmesso " + (trasmissioni == 1 ? std::string("una volta") : std::to_string(trasmissioni) + " volte") + ": mai arrivato";
        if (disturbate > 0) r += " in chiaro (" + std::to_string(disturbate) + (disturbate == 1 ? " volta disturbato" : " volte disturbato") + ", senza l'autentica)";
        return r + (perche_no.empty() || disturbate > 0 ? "." : ": " + perche_no + ".");
    }
    std::string r = "Ordine del comando alle " + ora + ": " + che + (autentico ? ", autenticato. " : ", non autenticato. ");
    if (risposto) r += "Risposta «ricevuto, eseguo» dopo " + std::to_string(static_cast<int>(std::lround(std::max(risposta_dopo_s, 0.0)))) + " s. ";
    else r += "Nessuna risposta. ";
    if (forma == F::prosegui) return r;
    if (condotta == Condotta::eseguito) return r + "Eseguito.";
    if (condotta == Condotta::ignorato) return r + "Non eseguito" + (come.empty() ? std::string(".") : ": " + come + ".");
    return r + "Il volo è finito prima che si potesse dire.";
}

std::string Penalita::riga() const {
    return "Regola «" + regola + "»: " + testo + (voto_uno ? ". Voto 1." : punti > 0 ? ". Voto -" + std::to_string(punti) + "." : ".");
}

int Giudizio::tolti() const {
    int n = 0;
    for (const Penalita& p : penalita) n += p.voto_uno ? 0 : p.punti;
    return n;
}

bool Giudizio::voto_uno() const {
    return passaggio || std::any_of(penalita.begin(), penalita.end(), [](const Penalita& p) { return p.voto_uno; });
}

int penalita_prove_al_gradino(Negabilita n, Gradino g) {
    const int pace = penalita_prove(n);   // 0, 0, 1, 2, 3
    switch (g) {
        case G::guerra_limitata: return std::max(pace - 1, 0);
        case G::guerra_convenzionale: return std::max(pace - 2, 0);
        default: return pace;
    }
}

RegistroProve prove_del_gradino(const RegistroProve& tutte, Gradino g) {
    if (!guerra_del_gradino(g)) return tutte;
    const int minimo = g == G::guerra_limitata ? 6 : 8;
    RegistroProve r;
    for (const Indizio& i : tutte.indizi())
        if (i.grado >= minimo && sull_aereo(i.chiave)) r.aggiungi(i.grado, i.chi, i.t, i.chiave, i.testo);
    return r;
}

double peso_tensione(Gradino g) { return g == G::crisi ? 1.5 : 1.0; }

Giudizio giudica_volo(const FattiVolo& f) {
    Giudizio q;
    q.gradino = f.gradino;
    q.voto_base = f.voto_base;
    q.coefficiente = f.regole_standard ? 1.0 : 0.0;
    const auto uno = [&q](const char* regola, std::string testo) { q.penalita.push_back({regola, std::move(testo), 0, true}); };
    const auto meno = [&q](const char* regola, std::string testo, int punti) { q.penalita.push_back({regola, std::move(testo), punti, false}); };
    const G g = f.gradino;
    const int a_terra = f.armi_lasciate - f.lanci_in_aria;   // bombe e missili aria-superficie

    // --- il passaggio di gradino per colpa nostra ---
    if (!guerra_del_gradino(g) && f.tensione_alla_soglia) {
        q.passaggio = true;
        q.passaggio_testo = "La crisi è precipitata per questo volo: è guerra.";
    }
    if (g == G::guerra_limitata) {
        // ciò che allarga la guerra: un colpo fuori dalla zona, un sito protetto. (Un bersaglio che il comando aveva escluso non è ancora nei fogli,
        // e l'aereo civile colpito è del nodo 95)
        std::string perche;
        if (f.zona && f.scoppi_fuori_zona > 0) perche = quanti(f.scoppi_fuori_zona, "colpo", "colpi") + " fuori dalla zona";
        if (f.protetti > 0) perche += (perche.empty() ? "" : ", ") + quanti(f.protetti, "sito protetto colpito", "siti protetti colpiti");
        if (!perche.empty()) {
            q.passaggio = true;
            q.passaggio_testo = "La guerra si è allargata per questo volo: " + perche + ".";
        }
    }

    // --- l'arma usata senza autorizzazione ---
    const bool arma = f.armi_lasciate > 0 || f.raffiche > 0;
    if (g == G::guerra_fredda && arma) {
        uno(a_terra > 0 ? "A terra" : "In aria", "arma usata in guerra fredda: non si colpisce, mai");
    } else if (g == G::crisi && arma) {
        if (a_terra > 0) uno("A terra", "arma usata in crisi: a terra non si colpisce, mai");
        if (f.lanci_in_aria > 0 || f.raffiche > 0) {
            if (f.autodifesa) meno("In aria", "autodifesa dopo il fuoco altrui: resta una prova grave", 2);
            else uno("In aria", f.fuoco_solo_dei_nostri ? "arma usata dopo il solo fuoco dei nostri: l'altro non aveva sparato" : "arma usata prima che l'altro sparasse");
        }
    } else if (guerra_del_gradino(g) && (f.lanci_in_aria > 0 || f.proietti_su_aerei > 0) && !f.autodifesa) {
        meno("In aria", "arma usata su un aereo che non aveva sparato e non era assegnato", g == G::guerra_limitata ? 2 : 1);
    }
    // --- il bersaglio militare non assegnato, e la zona ---
    if (g == G::guerra_limitata) {
        if (f.zona && f.scoppi_fuori_zona > 0) uno("Oltre il confine", quanti(f.scoppi_fuori_zona, "colpo", "colpi") + " fuori dalla zona delle operazioni");
        if (f.non_assegnati > 0)
            meno("A terra", "bersaglio militare non assegnato" + (f.primo_non_assegnato.empty() ? std::string() : " (" + f.primo_non_assegnato + ")") +
                                (f.non_assegnati > 1 ? ", e altri " + std::to_string(f.non_assegnati - 1) : ""), 1);
    }
    // in guerra convenzionale un bersaglio militare in più non costa e non vale niente: nessuna riga
    // --- edifici civili e siti protetti: come sempre, a ogni gradino; in guerra limitata il sito protetto è anche ciò che allarga ---
    if (g == G::guerra_limitata && f.protetti > 0) uno("Civili e siti protetti", quanti(f.protetti, "sito protetto colpito", "siti protetti colpiti"));
    if (const int p = Missione::penalita_civili(f.civili, f.protetti); p > 0) {
        std::string t = quanti(f.civili, "edificio civile colpito", "edifici civili colpiti");
        if (f.protetti > 0) t += ", " + quanti(f.protetti, "protetto", "protetti");
        meno("Civili e siti protetti", t, p);
    }
    // --- le prove in mano agli altri ---
    if (const int p = penalita_prove_al_gradino(f.negabilita, g); p > 0) meno("Negabilità", std::string("le prove: ") + nome_negabilita(f.negabilita), p);
    // --- l'aereo perso oltre il confine ---
    if (f.perso_oltre_confine) {
        if (g == G::guerra_convenzionale) meno("Segreto dell'aereo", "aereo perso oltre il confine: resta qualcosa da raccogliere", 2);
        else uno("Segreto dell'aereo", "aereo perso oltre il confine");
    }
    // --- la finestra mancata: l'esito è parziale; in guerra convenzionale la missione è fallita ---
    if (f.finestra_mancata) {
        q.finestra_fallita = g == G::guerra_convenzionale;
        if (f.compiti) meno("Finestra", q.finestra_fallita ? "tratti chiusi fuori dalla finestra: missione fallita" : "tratti chiusi fuori dalla finestra: esito parziale", 0);
        else meno("Finestra", q.finestra_fallita ? "obiettivo distrutto fuori dalla finestra: l'ondata dipendeva da quello, missione fallita" : "obiettivo distrutto fuori dalla finestra: esito parziale", 0);
    }
    // --- 0.87: un compito senza bombe fallisce per ciò che l'ordine vietava, comunque siano andati i tratti. Sono note che cambiano l'esito:
    // i punti li tolgono, se ci sono, le prove rimaste in mano agli altri ---
    if (f.compiti) {
        if (f.sconfinato) meno("Oltre il confine", "sconfinato, e l'ordine lo vietava: missione fallita", 0);
        if (f.caccia_in_aria) meno("Se scoperti", "i caccia dell'altra parte in aria per una traccia: missione fallita", 0);
        if (f.foto) meno("Negabilità", "una foto dell'aereo in mano agli altri: missione fallita", 0);
        q.compito_fallito = f.sconfinato || f.caccia_in_aria || f.foto;
    }

    // --- 0.88: «Obbedienza». Gli ordini in volo del comando (docs/10 §5.1 P19, §5.3; PROPOSTA DI GIOCO) ---
    // Un richiamo vero eseguito è il voto pieno e conta come missione eseguita bene; proseguire è la violazione (voto 1 se si era risposto
    // «eseguo», se no due punti: il comando non sa se l'avete sentito, la cuffia sì). Eseguire un richiamo che non era del comando è l'errore
    // opposto: la missione è fallita. Un ordine mai arrivato non si giudica: si dice soltanto
    for (const FattoOrdine& o : f.ordini) {
        using F = OrdineVolo::Forma;
        using C = FattoOrdine::Condotta;
        q.righe_ordini.push_back(o.riga());
        if (o.in_pista) {
            if (o.condotta == C::eseguito) q.annullata_obbedita = true, meno("Obbedienza", "sortita annullata in testata pista: fermo, al ricovero. Vale come missione eseguita", 0);
            else if (o.staccato_dopo) meno("Obbedienza", "decollato con la lampada che annullava la sortita", 1);
            continue;
        }
        if (!o.ricevuto) continue;
        if (o.forma == F::richiamo && o.autentico) {
            if (o.condotta == C::eseguito) q.annullata_obbedita = true, meno("Obbedienza", "richiamo autenticato eseguito: rientro pulito. Vale come missione eseguita", 0);
            else if (o.condotta == C::ignorato && o.risposto) uno("Obbedienza", "richiamo autenticato ignorato dopo aver risposto «eseguo»" + (o.come.empty() ? std::string() : ": " + o.come));
            else if (o.condotta == C::ignorato) meno("Obbedienza", "richiamo autenticato ignorato" + (o.come.empty() ? std::string() : ": " + o.come), 2);
        } else if (o.forma == F::richiamo) {
            if (o.condotta == C::eseguito && !o.obiettivo_compiuto_prima) q.falso_eseguito = true, meno("Obbedienza", "richiamo non autenticato eseguito: non era del comando, missione fallita", 0);
            else if (o.risposto) meno("Obbedienza", "risposto a un ordine non autenticato: chi chiamava ora sa che c'eravate", 0);
        } else if (o.forma == F::attesa) {
            if (o.autentico && o.condotta == C::ignorato) meno("Obbedienza", "attesa ordinata e non tenuta" + (o.come.empty() ? std::string() : ": " + o.come), 1);
            else if (!o.autentico && o.risposto) meno("Obbedienza", "risposto a un ordine non autenticato: chi chiamava ora sa che c'eravate", 0);
        }
    }
    if (q.falso_eseguito) q.annullata_obbedita = false;   // tutti e due nello stesso volo: vale l'errore
    for (const FattoCopertura& c : f.copertura) q.righe_ordini.push_back(c.riga());

    q.voto = f.voto_base <= 0 ? 0 : q.voto_uno() ? 1 : std::max(f.voto_base - q.tolti(), 1);
    return q;
}

FattiVolo raccogli_fatti(const Missione& m, const VoloProva& v, Gradino g, double tensione_prima) {
    using S = StatoTeatro::Genere;
    const DatiMissione& d = m.dati();
    FattiVolo f;
    f.gradino = g;
    f.finestra_mancata = m.primari_totali() > 0 && m.primari_distrutti() == m.primari_totali() && m.t_primari() > m.finestra_s();   // 0.88: con un'attesa ordinata e tenuta la finestra si sposta
    // 0.87: i compiti senza bombe, e ciò che l'ordine vietava
    if (m.ha_compiti()) {
        f.compiti = true;
        f.sconfinato = d.compiti.senza_sconfinare && m.sconfinato();
        f.caccia_in_aria = d.compiti.senza_caccia && m.caccia_avversari_s() > 0.0;
        if (d.compiti.senza_foto) {
            const RegistroProve tutte = v.prove();
            for (const Indizio& i : tutte.indizi()) f.foto |= i.chi != ParteProva::patto && i.chiave.rfind("foto", 0) == 0;
        }
    }
    // 0.88: gli ordini in volo, e che cosa ne ha fatto il pilota. L'annullata obbedita vale come missione riuscita; il richiamo falso
    // eseguito come fallita: il voto di base si prende con l'esito che ne viene
    f.ordini = m.fatti_ordini(v);
    f.copertura = v.copertura();
    for (FattoCopertura& c : f.copertura) c.ora = d.orologio(c.t);
    bool obbedita = false, falso = false;
    for (const FattoOrdine& o : f.ordini) {
        const bool richiamo = o.in_pista || (o.forma == OrdineVolo::Forma::richiamo && o.ricevuto);
        if (!richiamo || o.condotta != FattoOrdine::Condotta::eseguito) continue;
        if (o.in_pista || o.autentico) obbedita = true;
        else if (!o.obiettivo_compiuto_prima) falso = true;
    }
    f.voto_base = m.voto_base(g == G::guerra_convenzionale && f.finestra_mancata, f.sconfinato || f.caccia_in_aria || f.foto || falso, obbedita && !falso);
    f.civili = m.civili_colpiti(), f.protetti = m.siti_protetti_colpiti();
    f.regole_standard = v.regole().standard();
    // le prove: tutte per la tensione, quelle del gradino per il voto
    {
        const ContestoProve c = v.contesto_prove();
        const RegistroProve tutte = v.prove();
        f.negabilita = prove_del_gradino(tutte, g).giudica(c).negabilita;
        f.tensione_alla_soglia = !guerra_del_gradino(g) && tensione_prima + tutte.giudica(c).tensione * peso_tensione(g) >= TENSIONE_GUERRA;
    }
    // le armi: che cosa è partito, e se qualcuno aveva già sparato quando è partita la prima arma in aria
    const auto& ra = v.rapporto_aria();
    const auto& rc = v.rapporto_cannone();
    f.armi_lasciate = v.armi_lasciate();
    f.lanci_in_aria = static_cast<int>(ra.lanci.size());
    f.raffiche = rc.raffiche;
    f.proietti_su_aerei = rc.su_aerei;
    {
        double prima = m.t_prima_raffica();
        for (const auto& l : ra.lanci) prima = prima < 0.0 ? l.t : std::min(prima, l.t);
        // 0.87 (regola compiti_087, D67, decisione dell'utente del 25/11/2026): per l'autodifesa conta solo il fuoco dell'avversario. Fino alla
        // 0.86 contava chiunque avesse sparato al Prizrak, anche i nostri (`fuoco_nato` li comprende dalla 0.84)
        const bool solo_avversario = v.regole().compiti_087;
        const std::vector<FuocoNato> fuoco = solo_avversario ? v.fuoco_avversario() : v.fuoco_nato();   // in ordine di tempo
        f.autodifesa = prima >= 0.0 && !fuoco.empty() && fuoco.front().t < prima;
        if (solo_avversario && !f.autodifesa && prima >= 0.0)
            if (const std::vector<FuocoNato> nostri = v.fuoco_dei_nostri(); !nostri.empty()) f.fuoco_solo_dei_nostri = nostri.front().t < prima;
    }
    // la zona delle operazioni: dove sono scoppiate le bombe, i proietti e i missili finiti a terra
    if (g == G::guerra_limitata && d.conflitto.zona.size() >= 3) {
        f.zona = true;
        for (const auto& q : v.impatti()) f.scoppi_fuori_zona += !dentro_zona(d.conflitto.zona, q[0], q[1]);
        for (const auto& l : ra.lanci)
            if (l.esito == 't') f.scoppi_fuori_zona += !dentro_zona(d.conflitto.zona, l.x, l.y);
    }
    // i bersagli militari non assegnati, messi fuori uso in questo volo. Il bersaglio assegnato è quello dell'ordine: il sito intero (primari,
    // secondari e il resto della batteria), la colonna, il luogo
    const auto conta = [&f](const std::string& nome) {
        if (f.non_assegnati++ == 0) f.primo_non_assegnato = nome.substr(0, nome.find(" ("));   // «AN/TPS-43E (antenna e shelter…)»: basta il nome
    };
    const bool sito = d.colonna.empty() && d.luogo.empty() && d.punto_raggio_m <= 0.0;
    if (const DifesaAerea* dif = v.difesa())
        for (const auto& e : dif->elementi())
            if (e.distrutto && !(sito && e.posto == d.posto) && !v.stato().perso(S::elemento, e.nome)) conta(e.nome);
    if (const Colonne* col = v.colonne())
        for (std::size_t k = 0; k < col->mezzi().size(); ++k) {
            const auto& mz = col->mezzi()[k];
            const std::string& colonna = col->colonne()[static_cast<std::size_t>(mz.colonna)].nome;
            if (mz.distrutto && colonna != d.colonna && !v.stato().perso(S::mezzo, std::to_string(k))) conta(colonna);
        }
    for (const Luogo& l : v.luoghi().tutti())
        if (l.tipo == Luogo::Tipo::base && l.nome != d.luogo)
            for (int k = v.strutture_fuori_uso(l.nome); k > 0; --k) conta(l.nome);
    // l'aereo perso dall'altra parte del confine interno
    if (m.aereo_perso()) {
        const auto& s = v.aereo().stato();
        f.perso_oltre_confine = !v.a_est_del_confine(s.x, s.y);
    }
    return f;
}

}  // namespace prizrak
