#pragma once
// Come cede allo scoppio un corpo del mondo (data/danni/corpi.toml), con la sua massa e il suo volume (Modello::massa_kg, volume_m3). Niente qui è casuale se non il seme del chiamante.

#include <cmath>
#include <string>
#include <vector>

#include "danno_componenti.hpp"

namespace prizrak {

struct Modello;

struct ClasseCorpo {
    std::string nome;
    std::vector<std::string> nomi;
    std::string categoria;
    double densita_min = 0.0, densita_max = 1e18, massa_min = 0.0, alto_max = 1e18;
    bool snello = false;
    double lieve = 1e5, grave = 1e5, crollo = 1e5;   // kPa
    bool schegge = false, brucia = false;
};

// Chi ha dentro munizioni o carburante: finché brucia continua a scoppiare (dossier 16 §5.9)
struct CotturaCorpo {
    std::vector<std::string> nomi;
    double kg = 0.0, ritmo_s = 10.0;
    int scoppi = 0;
};

struct CorpoFisico {
    std::string nome, categoria;
    double massa_kg = 0.0, volume_m3 = 0.0, alto_m = 0.0, largo_m = 0.0;   // largo: l'ingombro in pianta dal centro
};

// Il corpo fisico di un modello: nome, categoria, massa, volume, ingombro
CorpoFisico corpo_del_modello(const Modello& m);
// Quanta materia presenta alle schegge, in m²: dal volume, non dall'ingombro. Un'antenna a rete occupa molto e non ha quasi niente da rompere; un camion da 35 m³ fa i 10 m² del dossier 16 §2.7
double sagoma_di(const CorpoFisico& c);

// Ciò che può stare in mezzo fra uno scoppio e un bersaglio: un muro, un terrapieno. Lo scoppio gira attorno agli spigoli, le schegge no (dossier 16 §2.5)
struct Schermo {
    float x = 0, y = 0, raggio = 0, cima = 0;   // la cima è una quota sul mare
};
bool schermato(const std::vector<Schermo>& schermi, double ax, double ay, double az, double bx, double by, double bz);

enum class StatoCorpo : unsigned char { integro, lieve, grave, crollato };

struct EsitoCorpo {
    StatoCorpo stato = StatoCorpo::integro;
    double parte = 0.0;   // la parte del volume che viene giù, da 0 a 1
};

// Il colpo del nodo 74 su un corpo: il soffio (o la nube del combustibile-aria), poi le schegge sulla sua sagoma a componenti
struct EsitoColpo {
    EsitoCorpo soffio;
    EsitoComponenti componenti;
    bool fuori_uso() const { return soffio.stato == StatoCorpo::grave || soffio.stato == StatoCorpo::crollato || componenti.distrutto || componenti.fuori_uso; }
    bool toccato() const { return soffio.stato != StatoCorpo::integro || componenti.danneggiato; }
};

class DanniCorpi {
public:
    static DanniCorpi carica(const std::string& percorso);   // lancia std::runtime_error; senza file nessuna classe, e nessun danno
    const ClasseCorpo* classe(const CorpoFisico& c) const;
    // W in kg di TNT, d in m dal centro del corpo; var: moltiplica le soglie, per non far cedere tutti alla stessa distanza
    static EsitoCorpo esito(const ClasseCorpo& k, const CorpoFisico& c, double W_kg, double d_m, double var);
    // Dal nodo 74: la pressione data (la nube del combustibile-aria, uguale dentro) invece della carica; tutto il corpo ci sta dentro
    static EsitoCorpo esito_pressione(const ClasseCorpo& k, double p_kpa, double var);
    // Il colpo intero del nodo 74 sul corpo in (bx, by, bz): soffio dalla testata, schegge sulla sagoma `g` (nullptr: niente schegge), stati per
    // componente che restano al chiamante. var e riparo come per esito; seme, oggetto ed evento fanno le estrazioni
    static EsitoColpo valuta(const ScoppioSchegge& s, const ClasseCorpo& k, const CorpoFisico& c, double bx, double by, double bz, double var, bool riparo,
                             const Sagome& sagome, const Sagoma* g, std::vector<StatoComponente>& stati, std::uint64_t seme, std::uint64_t oggetto, std::uint64_t evento);
    const CotturaCorpo* cottura(const std::string& nome) const;
    // La probabilità che le schegge mettano fuori uso un corpo con quella sagoma esposta, a quella distanza: dossier 16 §2.7, tarata sulla KAB-500L. STIMA [B] per l'effetto del colpo
    static double p_schegge(double W_kg, double d_m, double sagoma_m2);
    // Il diametro del cratere di uno scoppio al suolo, secondo il terreno (f da 0,5 a 1,4): dossier 16 §6.1
    static double diametro_cratere(double W_kg, double f_terreno) { return 0.8 * std::cbrt(W_kg * 1.25) * f_terreno; }
    // Dal nodo 74: dal W del cratere (C·RE, 16 §2.2) e dalla profondità dello scoppio sotto la superficie, col modello del 16 §6.1 (STIMA [B]):
    // λ = profondità / W^(1/3); k = 0,8 al contatto, sale fino a 1,35 a λ = 0,45, poi cala; oltre λ = 1 il camouflet, senza conca (0)
    static double diametro_cratere_profondo(double W_cratere_kg, double profondita_m, double f_terreno);
    bool vuoto() const { return classi_.empty(); }

private:
    std::vector<ClasseCorpo> classi_;
    std::vector<CotturaCorpo> cotture_;
};

// Il genere di una struttura del catalogo dei luoghi per i danni, dal file del modello: «ponte», «serbatoio», «edificio»…; vuoto: non si rompe
std::string genere_struttura(const std::string& modello);

}  // namespace prizrak
