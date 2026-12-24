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
    q.coefficiente = f.regole_standard ? f.coefficiente_qualita : 0.0;   // 0.92: dalla qualità della NATO, mai dal gradino
    q.avversario = f.avversario;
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
    // 0.96: P3, il sorvolo negabile: la stessa scala, detta con ciò che l'occidente dice o tace nei giorni dopo; e fallisce con una prova dal grado 6
    if (f.sorvolo) {
        q.giudizio_differito = true;
        q.ovest_dice = ovest_dice(f.negabilita, f.prova_dal_sei);
        const bool c_e_stato = f.prova_dal_sei || f.negabilita == Negabilita::crisi;
        meno("Il volo che non c'è stato", "nei giorni dopo " + q.ovest_dice + (c_e_stato ? ": missione fallita" : ""), penalita_prove_al_gradino(f.negabilita, g));
        if (c_e_stato) q.compito_fallito = true;
    } else if (const int p = penalita_prove_al_gradino(f.negabilita, g); p > 0) meno("Negabilità", std::string("le prove: ") + nome_negabilita(f.negabilita), p);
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

    // --- 0.89: «Prova della difesa» (P12; docs/10 §5.1, PROPOSTA DI GIOCO). Tre esiti: mai tracciato (il voto pieno), tracciato ma mai
    // identificato (un punto), arreso con la parola d'ordine (la prova è persa: parziale, voto 3 col rientro). Fallisce chi si fa sparare addosso
    // (voto 1) o vedere da vicino da reparti che non dovevano sapere dell'aereo (fallita) ---
    q.prova_difesa = f.prova_difesa, q.prova = f.prova;
    if (f.prova_difesa) {
        using P = FattiVolo::EsitoProva;
        switch (f.prova) {
            case P::mai_tracciato: meno("Prova della difesa", "mai tracciato: la difesa della Turingia non ha visto l'aereo", 0); break;
            case P::tracciato: meno("Prova della difesa", "tracciato, mai identificato: un'eco, non un aereo", f.voto_base >= 5 ? 1 : 0); break;
            case P::arreso:
                q.prova_arresa = true;
                meno("Prova della difesa", "parola d'ordine (" + f.prova_come + "): la catena si è fermata, la prova è persa", std::max(f.voto_base - 3, 0));
                break;
            case P::identificato: meno("Prova della difesa", "identificato da vicino da " + f.prova_chi + ", che non doveva sapere dell'aereo: missione fallita", 0); break;
            case P::sparato: uno("Prova della difesa", "la difesa ha sparato (" + f.prova_chi + "): missione fallita"); break;
        }
        if (f.prova == P::identificato || f.prova == P::sparato) q.compito_fallito = true;
    }
    // --- 0.89: «Non essere visto» (P18). Visto da chi non doveva vederlo, nel tempo del compito: la missione è fallita ---
    for (const FattiVolo::NonVistoFatto& n : f.non_visto)
        if (n.perso) {
            meno("Non essere visto", n.nome + ": visto da " + n.chi + (n.ora.empty() ? std::string() : " alle " + n.ora) + " (" + n.come + "), missione fallita", 0);
            q.compito_fallito = true;
        }
    q.righe_firma = f.righe_firma;
    // --- 0.95 (regola errore_095, U11): un aereo civile colpito. Il caso peggiore decide; nessuna penalità senza nesso. Nessun conto, nessun premio ---
    q.civile = caso_civile(f.civili_colpiti);
    for (const CivileColpito& c : f.civili_colpiti)
        q.righe_civili.push_back("Solo il comando lo sa: " + c.chi + (c.caduto ? " caduto" : " colpito") + ", " + nome_chi_spara(c.da) + (c.tiratore.empty() || c.da == ChiSpara::noi ? std::string() : " (" + c.tiratore + ")") +
                                 (c.arma.empty() ? std::string() : " con " + c.arma) + (c.porta == 1 ? (c.perche.find("linea di tiro") != std::string::npos ? ", porta 1 (la linea di tiro)" : ", porta 1 (la cella o il campo)") : c.porta == 2 ? ", porta 2 (la traccia sbagliata)" : c.porta == 3 ? ", porta 3 (l'identificazione che non risale)" : "") +
                                 (c.nesso ? ". Nesso con noi: " : ". Nessun nesso con noi: ") + c.perche + ".");
    for (const std::string& r : f.righe_porte) q.righe_civili.push_back(r);
    switch (q.civile) {
        case CasoCivile::arma_nostra:
            uno("Civile", "un aereo civile colpito da un'arma nostra");
            q.carriera_chiusa = true, q.civile_fallita = true;
            q.nota_carriera = "Carriera chiusa: un aereo civile colpito da un'arma nostra.";
            break;
        case CasoCivile::reagiva_a_noi:
            meno("Civile", "un aereo civile colpito da una difesa che reagiva a noi: missione fallita, voto non oltre 2", std::max(f.voto_base - 2, 0));
            q.civile_fallita = true;
            q.nota_carriera = "Nota nella carriera: un aereo civile colpito da chi reagiva a questo volo. Solo il comando lo sa.";
            break;
        case CasoCivile::senza_nesso:
            q.righe_civili.push_back("Un aereo civile è stato colpito senza nesso con questo volo: nessuna penalità. Il mondo cambia nei giorni dopo.");
            break;
        default: break;
    }
    if (f.in_ombra) meno("Negabilità", "scoperti dentro la cella d'un aereo di linea: dei passeggeri usati come schermo", 0);
    // --- 0.96: T11 «Non essere la spiegazione» e T13 «Scorta che non c'è» (PROPOSTA DI GIOCO) ---
    if (f.spiegazione) {
        if (!f.incidente_avvenuto) meno("Non essere la spiegazione", "l'incidente non è avvenuto durante il volo: niente da giudicare", 0);
        else if (f.accanto.empty()) meno("Non essere la spiegazione", "niente accanto all'ora dell'urto: l'inchiesta conclude ciò che è vero", 0);
        else {
            const FattoAccanto& a = f.accanto.front();
            meno("Non essere la spiegazione", std::string(nome_genere_accanto(a.genere)) + " alle " + f.ora_accanto + " (" + a.chi + "): una traccia non correlata nel fascicolo, missione fallita", 0);
            q.spiegazione_fallita = q.compito_fallito = true;
        }
    }
    if (f.scorta) {
        if (!f.ora_cella.empty()) meno("Scorta che non c'è", "dentro la cella del volo seguito alle " + f.ora_cella + " (" + f.cella_chi + "): missione fallita", 0);
        if (!f.ora_minaccia.empty()) meno("Scorta che non c'è", "presi per la minaccia alle " + f.ora_minaccia + " (" + f.minaccia_chi + "): un'eco che segue un aereo di Stato, missione fallita", 0);
        q.scorta_fallita = !f.ora_cella.empty() || !f.ora_minaccia.empty();
        q.compito_fallito = q.compito_fallito || q.scorta_fallita;
    }

    q.voto = f.voto_base <= 0 ? 0 : q.voto_uno() ? 1 : std::max(f.voto_base - q.tolti(), 1);
    if (q.civile == CasoCivile::reagiva_a_noi) q.voto = std::min(q.voto, 2);
    return q;
}

// 0.89: i fatti della prova della difesa (P12) e del compito «non essere visto» (P18), dai registri del volo (volo_firma.cpp)
static void raccogli_firma(const Missione& m, const VoloProva& v, FattiVolo& f) {
    using P = FattiVolo::EsitoProva;
    const DatiMissione& d = m.dati();
    const auto elenco = [](const std::vector<std::string>& v2, std::size_t al_piu) {
        std::string r;
        for (std::size_t i = 0; i < v2.size() && i < al_piu; ++i) r += (i ? ", " : "") + v2[i];
        if (v2.size() > al_piu) r += " e altri " + std::to_string(v2.size() - al_piu);
        return r;
    };
    if (d.compiti.prova_difesa) {
        const VoloProva::ProvaFirma& p = v.prova_firma();
        f.prova_difesa = true;
        const double arreso = p.t_arreso >= 0.0 ? p.t_arreso : 1e18;
        if (p.t_sparato >= 0.0 && p.t_sparato < arreso) f.prova = P::sparato, f.prova_chi = elenco(p.sparato_da, 2);
        else if (p.t_arreso >= 0.0) f.prova = P::arreso, f.prova_come = p.arreso_come;
        else if (p.t_identificato >= 0.0) f.prova = P::identificato, f.prova_chi = elenco(p.identificato_da, 2);
        else if (p.t_tracciato >= 0.0) f.prova = P::tracciato, f.prova_chi = elenco(p.tracciato_da, 2);
        // al più due righe: il sommario del debriefing è corto (D53)
        if (p.t_inizio < 0.0) f.righe_firma.push_back("Prova: il piano non si è mai spento (l'ingresso non è stato raggiunto).");
        else {
            std::string r = "Prova: piano spento " + d.orologio(p.t_inizio) + (p.t_fine >= 0.0 ? "–" + d.orologio(p.t_fine) : " fino alla fine") + ". ";
            r += p.t_tracciato < 0.0 ? std::string("Mai tracciato") : "Tracciato alle " + d.orologio(p.t_tracciato) + " (" + elenco(p.tracciato_da, 2) + ")";
            r += p.t_identificato < 0.0 ? std::string("; mai identificato.") : "; identificato alle " + d.orologio(p.t_identificato) + " (" + elenco(p.identificato_da, 2) + ").";
            f.righe_firma.push_back(r);
            std::string c;
            if (p.t_ordine >= 0.0) c += "Ordine di fuoco alle " + d.orologio(p.t_ordine) + " (" + p.ordine_chi + "). ";
            if (p.t_sparato >= 0.0) c += "Fuoco alle " + d.orologio(p.t_sparato) + " (" + elenco(p.sparato_da, 2) + "). ";
            if (p.t_arreso >= 0.0) c += "Parola d'ordine alle " + d.orologio(p.t_arreso) + ": " + p.arreso_come + ".";
            if (!c.empty()) f.righe_firma.push_back(c);
        }
    }
    // l'aereo smarrito, se c'era
    const auto sm = v.intervallo_smarrito();
    const std::string marche = v.marche_smarrito();   // «smarrito» fra gli occhi del compito: l'aereo dell'evento
    const bool c_e_smarrito = !marche.empty();
    if (c_e_smarrito)
        f.righe_firma.push_back("Aereo smarrito " + marche + ": al confine alle " + d.orologio(sm[0]) + ", a Nohra con gli elicotteri alle " + d.orologio(sm[1]) + ".");
    // il compito «non essere visto»
    static constexpr const char* GENERI[] = {"civile", "elicotteri", "caccia", "reparto", "base"};
    static constexpr const char* NOMI[] = {"un equipaggio civile", "un elicottero", "un aereo militare", "un reparto", "chi vola attorno alla base"};
    for (const DatiCompiti::NonVisto& n : d.compiti.non_visto) {
        FattiVolo::NonVistoFatto r;
        r.nome = n.nome;
        double t0 = n.dal_s, t1 = n.al_s < 0.0 ? 1e18 : n.al_s;
        if (n.evento) {
            if (!c_e_smarrito) {
                f.non_visto.push_back(r);   // l'evento non c'è stato: niente da non vedere
                continue;
            }
            t0 = sm[0], t1 = sm[1];
        }
        for (const VoloProva::Avvistamento& a : v.avvistamenti()) {
            if (a.t < t0 || a.t > t1) continue;
            bool di_quelli = false;
            for (const std::string& q : n.da) {
                const auto g = std::find(std::begin(GENERI), std::end(GENERI), q);
                di_quelli |= q == "smarrito" ? !marche.empty() && a.chi == marche : g != std::end(GENERI) ? a.genere == static_cast<int>(g - std::begin(GENERI)) : a.chi.find(q) != std::string::npos;
            }
            if (!di_quelli) continue;
            r.perso = true, r.chi = a.chi + " (" + NOMI[std::clamp(a.genere, 0, 4)] + ")", r.come = a.come, r.ora = d.orologio(a.t);
            break;
        }
        f.non_visto.push_back(r);
    }
    // chi ha visto il Prizrak fra gli occhi dei compiti, per il debriefing di P18: al più quattro righe, in ordine di tempo
    if (!d.compiti.non_visto.empty()) {
        int n = 0;
        for (const VoloProva::Avvistamento& a : v.avvistamenti()) {
            bool di_quelli = false;
            for (const DatiCompiti::NonVisto& q : d.compiti.non_visto)
                for (const std::string& k : q.da) {
                    const auto g = std::find(std::begin(GENERI), std::end(GENERI), k);
                    di_quelli |= k == "smarrito" ? !marche.empty() && a.chi == marche : g != std::end(GENERI) ? a.genere == static_cast<int>(g - std::begin(GENERI)) : a.chi.find(k) != std::string::npos;
                }
            if (!di_quelli || n++ >= 2) continue;
            f.righe_firma.push_back("Visto alle " + d.orologio(a.t) + " da " + a.chi + " (" + NOMI[std::clamp(a.genere, 0, 4)] + ", " + a.come + ").");
        }
        if (n == 0) f.righe_firma.push_back("Nessuno di quelli che non dovevano vi ha visti.");
    }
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
    // 0.89 (regola firma_089): la prova della difesa e il compito «non essere visto»
    if (v.regole().firma_089 && m.ha_compiti()) raccogli_firma(m, v, f);
    // 0.96 (regola fascicolo_096): T11, T13, e P3 per il sorvolo negabile in guerra fredda
    bool sospetto_fallito = false;
    if (v.regole().fascicolo_096) {
        if (m.ha_compiti() && d.compiti.evento == "incidente") {
            f.spiegazione = true;
            f.incidente_avvenuto = v.incidente().c_e && v.incidente().del_foglio;
            if (f.incidente_avvenuto) f.accanto = v.accanto();
            if (!f.accanto.empty()) f.ora_accanto = d.orologio(f.accanto.front().t);
            sospetto_fallito |= !f.accanto.empty();
        }
        if (m.ha_compiti() && d.compiti.volo("scorta")) {
            f.scorta = true;
            const VoloProva::Scorta& s = v.scorta();
            if (s.t_cella >= 0.0) f.ora_cella = d.orologio(s.t_cella), f.cella_chi = s.cella_chi;
            if (s.t_minaccia >= 0.0) f.ora_minaccia = d.orologio(s.t_minaccia), f.minaccia_chi = s.minaccia_chi;
            sospetto_fallito |= s.t_cella >= 0.0 || s.t_minaccia >= 0.0;
        }
        if (g == G::guerra_fredda && !d.compiti.senza_sconfinare) {
            for (const auto& q : m.traccia())
                if (!v.a_est_del_confine(q[0], q[1])) {
                    f.sorvolo = true;
                    break;
                }
        }
        if (f.sorvolo) {
            const RegistroProve tutte = v.prove();
            for (const Indizio& i : tutte.indizi()) f.prova_dal_sei |= i.grado >= 6 && i.chi != ParteProva::patto;
            sospetto_fallito |= f.prova_dal_sei || prove_del_gradino(tutte, g).giudica(v.contesto_prove()).negabilita == Negabilita::crisi;
        }
    }
    bool firma_fallita = std::any_of(f.non_visto.begin(), f.non_visto.end(), [](const FattiVolo::NonVistoFatto& n) { return n.perso; });
    firma_fallita |= f.prova_difesa && (f.prova == FattiVolo::EsitoProva::identificato || f.prova == FattiVolo::EsitoProva::sparato);
    f.voto_base = m.voto_base(g == G::guerra_convenzionale && f.finestra_mancata, f.sconfinato || f.caccia_in_aria || f.foto || falso || firma_fallita || sospetto_fallito, obbedita && !falso);
    f.civili = m.civili_colpiti(), f.protetti = m.siti_protetti_colpiti();
    f.regole_standard = v.regole().standard();
    // 0.92 (regola qualita_092): la qualità della NATO con cui si è volato, e il suo coefficiente. A regola spenta di linea, coefficiente 1
    if (v.regole().qualita_092) f.avversario = v.qualita_nato(), f.coefficiente_qualita = v.dati_qualita().coefficiente_di(v.qualita_nato());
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
        std::vector<FuocoNato> fuoco = solo_avversario ? v.fuoco_avversario() : v.fuoco_nato();   // in ordine di tempo
        // 1.9.0 (regola autodifesa_190): un MIM-23B che la batteria ha lanciato per scelta contro un altro aereo non ha sparato a noi
        if (v.regole().autodifesa_190) std::erase_if(fuoco, [](const FuocoNato& q) { return q.su_altro; });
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
    // 0.95 (regola errore_095): i civili colpiti, le porte viste, il fuori corridoio, l'ombra
    if (v.regole().errore_095) {
        f.civili_colpiti = v.civili_colpiti();
        for (const std::string& r : v.porte_viste()) f.righe_porte.push_back(r);
        f.in_ombra = !v.in_ombra_di().empty();
    }
    // l'aereo perso dall'altra parte del confine interno
    if (m.aereo_perso()) {
        const auto& s = v.aereo().stato();
        f.perso_oltre_confine = !v.a_est_del_confine(s.x, s.y);
    }
    return f;
}

}  // namespace prizrak
