#pragma once
// Come cede allo scoppio un corpo del mondo (data/danni/corpi.toml), con la sua massa e il suo volume (Modello::massa_kg, volume_m3). Niente qui è casuale se non il seme del chiamante.

#include <string>
#include <vector>

namespace prizrak {

struct ClasseCorpo {
    std::string nome;
    std::vector<std::string> nomi;
    std::string categoria;
    double densita_min = 0.0, densita_max = 1e18, massa_min = 0.0, alto_max = 1e18;
    bool snello = false;
    double lieve = 1e5, grave = 1e5, crollo = 1e5;   // kPa
};

struct CorpoFisico {
    std::string nome, categoria;
    double massa_kg = 0.0, volume_m3 = 0.0, alto_m = 0.0, largo_m = 0.0;   // largo: l'ingombro in pianta dal centro
};

enum class StatoCorpo : unsigned char { integro, lieve, grave, crollato };

struct EsitoCorpo {
    StatoCorpo stato = StatoCorpo::integro;
    double parte = 0.0;   // la parte del volume che viene giù, da 0 a 1
};

class DanniCorpi {
public:
    static DanniCorpi carica(const std::string& percorso);   // lancia std::runtime_error; senza file nessuna classe, e nessun danno
    const ClasseCorpo* classe(const CorpoFisico& c) const;
    // W in kg di TNT, d in m dal centro del corpo; var: moltiplica le soglie, per non far cedere tutti alla stessa distanza
    static EsitoCorpo esito(const ClasseCorpo& k, const CorpoFisico& c, double W_kg, double d_m, double var);
    bool vuoto() const { return classi_.empty(); }

private:
    std::vector<ClasseCorpo> classi_;
};

}  // namespace prizrak
