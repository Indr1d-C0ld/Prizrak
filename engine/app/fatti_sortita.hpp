#pragma once
// I fatti di una sortita (nodo 117; docs/17_progetto_obiettivi_e_statistiche.md §2.2 e §4.2): quello che il libretto scrive di un volo finito. Un campo,
// un accessore: niente si legge dai testi degli eventi. Tutto si prende da oggetti `const`, a volo finito, più i secondi che `ContaVolo` somma mentre
// si vola. Un campo senza valore è assente: il sistema non era a bordo, la regola era spenta o la missione non lo usa. Assente non è zero.

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "libretto.hpp"
#include "missione.hpp"
#include "tavolo_luminoso.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

class VoloProva;

// --- i numeri della traccia ---

// Quelli che il SOMMARIO del debriefing e il libretto leggono dagli stessi campioni, uno al secondo: una formula sola
struct NumeriTraccia {
    int campioni = 0;
    double km = 0.0, somma_agl = 0.0, min_agl = 1e9, v_max = 0.0, mach_max = 0.0, g_max = 0.0, g_min = 9.0;
    double sotto300 = 0.0, sotto150 = 0.0, in_traccia = 0.0;   // secondi
    // solo per il libretto
    double quota_max = -1e9;             // sul mare
    double alto_s = 0.0;                 // sopra 7000 m
    double basso_fila_s = 0.0;           // il tratto più lungo di fila sotto 150 m, in aria
    double illuminato_s = 0.0;
    double ultima_traccia_t = -1.0;      // l'ultimo secondo in traccia, dal via; −1 mai
};
NumeriTraccia numeri_traccia(const std::vector<CampioneVolo>& tel);

// --- il contatore ---

// I secondi che la telemetria non ha. La scena lo chiama dopo ogni passo della missione; conta un passo ogni 60, negli stessi istanti dei campioni della
// telemetria. Legge soltanto: non entra nell'impronta, non chiede numeri a caso e non cambia niente del volo
class ContaVolo {
public:
    // A ogni decollo. Il confine interno si legge qui, una volta: `VoloProva::a_est_del_confine` rilegge rete.toml dal disco a ogni chiamata finché non
    // scoppia la prima bomba, un paio di millisecondi l'una
    void azzera(const std::string& dati, const Terreno& terreno);
    void raccolta(bool si) { accesa_ = si; }   // per le prove e le misure: spenta non guarda niente
    bool accesa() const { return accesa_; }
    void passo(const Missione& m, const VoloProva& v) {
        if (accesa_ && passi_++ % 60 == 0) campione(m, v);
    }
    void campione(const Missione& m, const VoloProva& v);

    int campioni = 0;
    double emesso_oltre_s = 0.0, baie_s = 0.0, laser_s = 0.0, notte_s = 0.0, buio_s = 0.0, cella_s = 0.0, segue_suolo_s = 0.0, uno_spento_s = 0.0, spenti_s = 0.0, eclissi_s = 0.0;
    double oltre_s = 0.0, ombra_bassa_s = 0.0;   // a ovest del confine interno; e lì, sotto 150 m e senza una traccia
    double awacs_vicino_m = -1.0, awacs_traccia_s = 0.0;   // −1: nessun E-3 in orbita
    std::vector<double> radar_vicino_m;   // per radar della difesa: quanto ci si è passati vicino mentre era acceso; −1 mai, o non è occidentale
    std::map<std::string, double> tipo_traccia_s;   // per tipo di radar, E-3 compresi: i secondi con almeno uno di quel tipo che ci ha in traccia

private:
    ConfineInterno confine_;
    std::size_t passi_ = 0;
    bool accesa_ = true;
};

// --- i fatti ---

struct FattiSortita {
    template <class T> using C = std::optional<T>;
    // il volo
    C<std::string> chiave, versione, quando, genere, missione, gradino, avversario;
    C<bool> regole_std, ripreso;
    C<int> macchina;
    // com'è finita
    C<int> esito;
    C<std::string> fine;
    C<int> voto;
    C<std::string> negabilita;
    C<bool> guerra, aereo_perso;
    C<std::string> ricerca;
    C<int> indizi_nato;
    C<std::string> visti;
    C<int> civili, protetti, non_assegnati, scoppi_fuori;
    // la traccia
    C<double> durata_s, km, g_max, g_min, quota_max_m, agl_media_m, agl_min_m, sotto300_s, sotto150_s, ias_max_ms, mach_max;
    C<double> alto_s, basso_fila_s, oltre_s, ombra_bassa_s, traccia_s, ultima_traccia_t, illuminato_s;
    // i secondi di ContaVolo
    C<double> emesso_oltre_s, baie_s, laser_s, notte_s, buio_s, cella_s, segue_suolo_s, uno_spento_s, spenti_s, mai_visto_m, awacs_vicino_m, awacs_traccia_s;
    C<std::vector<VoceLibretto>> radar;   // tipo : secondi con almeno uno di quel tipo in traccia : il passaggio più vicino, in metri, a uno che non ci ha mai avuti
    C<double> scia_s, sconosciuto_s;
    C<int> battute_nascoste;
    C<double> eclissi_s;
    C<std::string> regime;
    C<bool> nebbia;
    // il ritorno
    C<double> contatto_ms, contatto_m;
    C<std::string> fermo;
    C<int> pancia, gomme, danni;
    C<double> carburante_kg;
    C<bool> torre;
    // la rotta
    C<bool> punti_tutti;
    C<double> scarto_rotta_s, scarto_punto_s, scarto_b_s;
    C<int> fix;
    // le armi
    C<int> primari, primari_tot, lasciate, imbarcate;
    C<double> scarto_min_m;
    C<std::string> armi_a_segno;
    C<std::vector<VoceLibretto>> armi;    // arma : sganciate : a segno : gli scarti dal primario di ogni impatto, in metri. Senza il cannone
    C<int> lanci_aria, aria_abbattuti, aria_danneggiati, colpi, raffiche, mezzi_cannone, aerei_cannone, raffiche_notate, bengala, chaff, sedotti, agganci_rotti, fuoco_subito;
    C<std::vector<VoceLibretto>> fuoco;   // arma : quante volte ci ha sparato : quante ci ha colpito
    // la ricognizione, il tavolo, il fascicolo
    C<double> ric_parte;
    C<int> eei_coperti, eei_tot, eei_smentiti, esche_dette;
    C<bool> tavolo_chiuso, tavolo_solo;
    C<int> dich_piene, dich_non_lui;
    C<double> dich_lontana_m;
    C<int> fkp_identificati, pellicola, strisce_buone, ellissi_buone;
    // il rifornimento
    C<int> tentativi, prese;
    C<double> kg_presi;
    C<int> frasi_rif;
    // gli altri: chi guardava, gli ordini, i segnali
    C<int> osservatori, accanto;
    C<bool> scorta_notata;
    C<int> ordini_eseguiti;
    C<bool> annullata, attesa_tenuta, falso_ignorato, lampada;
    C<double> risposta_s;
    C<int> osservati_tipo;
    C<bool> intercettato;
    C<int> saluti;
    // l'esercizio
    C<int> es_n, es_voto;
    C<bool> es_fasi_5;
    C<std::string> nastro;

    bool operator==(const FattiSortita&) const = default;
};

// L'elenco dei nomi, uno solo, nell'ordine della riga: `f(nome, campo)` per ogni campo
template <class S, class F> void per_ogni_campo(S& s, F&& f) {
#define CAMPO(x) f(#x, s.x)
    CAMPO(chiave), CAMPO(versione), CAMPO(quando), CAMPO(genere), CAMPO(missione), CAMPO(gradino), CAMPO(avversario), CAMPO(regole_std), CAMPO(ripreso);
    CAMPO(macchina);
    CAMPO(esito), CAMPO(fine), CAMPO(voto), CAMPO(negabilita), CAMPO(guerra), CAMPO(aereo_perso), CAMPO(ricerca), CAMPO(indizi_nato), CAMPO(visti);
    CAMPO(civili), CAMPO(protetti), CAMPO(non_assegnati), CAMPO(scoppi_fuori);
    CAMPO(durata_s), CAMPO(km), CAMPO(g_max), CAMPO(g_min), CAMPO(quota_max_m), CAMPO(agl_media_m), CAMPO(agl_min_m), CAMPO(sotto300_s), CAMPO(sotto150_s);
    CAMPO(ias_max_ms), CAMPO(mach_max), CAMPO(alto_s), CAMPO(basso_fila_s), CAMPO(oltre_s), CAMPO(ombra_bassa_s), CAMPO(traccia_s);
    CAMPO(ultima_traccia_t), CAMPO(illuminato_s), CAMPO(emesso_oltre_s), CAMPO(baie_s), CAMPO(laser_s), CAMPO(notte_s), CAMPO(buio_s), CAMPO(cella_s);
    CAMPO(segue_suolo_s), CAMPO(uno_spento_s), CAMPO(spenti_s), CAMPO(mai_visto_m), CAMPO(awacs_vicino_m), CAMPO(awacs_traccia_s), CAMPO(radar), CAMPO(scia_s);
    CAMPO(sconosciuto_s), CAMPO(battute_nascoste), CAMPO(eclissi_s), CAMPO(regime), CAMPO(nebbia);
    CAMPO(contatto_ms), CAMPO(contatto_m), CAMPO(fermo), CAMPO(pancia), CAMPO(gomme), CAMPO(danni), CAMPO(carburante_kg), CAMPO(torre);
    CAMPO(punti_tutti), CAMPO(scarto_rotta_s), CAMPO(scarto_punto_s), CAMPO(scarto_b_s), CAMPO(fix);
    CAMPO(primari), CAMPO(primari_tot), CAMPO(lasciate), CAMPO(imbarcate), CAMPO(scarto_min_m), CAMPO(armi_a_segno), CAMPO(armi), CAMPO(lanci_aria);
    CAMPO(aria_abbattuti), CAMPO(aria_danneggiati), CAMPO(colpi), CAMPO(raffiche), CAMPO(mezzi_cannone), CAMPO(aerei_cannone), CAMPO(raffiche_notate);
    CAMPO(bengala), CAMPO(chaff), CAMPO(sedotti), CAMPO(agganci_rotti), CAMPO(fuoco_subito), CAMPO(fuoco);
    CAMPO(ric_parte), CAMPO(eei_coperti), CAMPO(eei_tot), CAMPO(eei_smentiti), CAMPO(esche_dette), CAMPO(tavolo_chiuso), CAMPO(tavolo_solo);
    CAMPO(dich_piene), CAMPO(dich_non_lui), CAMPO(dich_lontana_m), CAMPO(fkp_identificati), CAMPO(pellicola), CAMPO(strisce_buone), CAMPO(ellissi_buone);
    CAMPO(tentativi), CAMPO(prese), CAMPO(kg_presi), CAMPO(frasi_rif), CAMPO(osservatori), CAMPO(accanto), CAMPO(scorta_notata);
    CAMPO(ordini_eseguiti), CAMPO(annullata), CAMPO(attesa_tenuta), CAMPO(falso_ignorato), CAMPO(lampada), CAMPO(risposta_s);
    CAMPO(osservati_tipo), CAMPO(intercettato), CAMPO(saluti), CAMPO(es_n), CAMPO(es_voto), CAMPO(es_fasi_5), CAMPO(nastro);
#undef CAMPO
}

// Quello che la missione e il volo da soli non sanno: lo dice la scena
struct ContestoSortita {
    std::string chiave, versione, quando, genere, missione, nastro;   // nastro: il nome del file, senza cartella; vuoto se non si è potuto salvare
    bool ripreso = false;
    bool conflitto = false, qualita = false;        // il gradino e la qualità dell'avversario valgono in questo volo
    Gradino gradino = Gradino::guerra_fredda;       // com'era prima di chiudere la sortita
    Visti visti = Visti::no;
    const FattiVolo* fatti = nullptr;               // quelli del giudizio secondo il gradino, se c'è stato
    std::optional<Negabilita> negabilita;           // 1.10.0: a volo non ancora finito, quella delle prove di adesso; se no la dice la missione
    const LavoroTavolo* tavolo = nullptr;           // il lavoro del tavolo, se c'è pellicola da leggere
};
// Quel che il tavolo luminoso può cambiare a volo finito: l'esito, il voto, la ricognizione. Serve alla riga S e alla V
void raccogli_tavolo(FattiSortita& f, const Missione& m, const LavoroTavolo* tavolo);
FattiSortita raccogli_sortita(const Missione& m, const VoloProva& v, const ContaVolo& conta, const ContestoSortita& c);

// La riga del libretto: solo i campi che ci sono; e ritorno (le prove)
RigaLibretto in_riga(const FattiSortita& f, const std::string& genere = "S");
FattiSortita da_riga(const RigaLibretto& r);
// La chiave di un volo: l'impronta finale, i passi, il seme e la missione
std::string chiave_sortita(std::uint64_t impronta, std::uint64_t passi, std::uint64_t seme, const std::string& missione);

}  // namespace prizrak
