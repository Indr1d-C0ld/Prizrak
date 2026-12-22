#include "regole.hpp"

#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace prizrak {

namespace {
bool numero_in(const std::string& t, double min, double max, double& v) {
    char* fine = nullptr;
    const double q = std::strtod(t.c_str(), &fine);
    if (fine == t.c_str() || *fine != '\0' || !(q >= min && q <= max)) return false;
    v = q;
    return true;
}
std::string corto(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%g", v);
    return b;
}
}  // namespace

std::string RegoleVolo::in_testo() const {
    std::ostringstream o;
    o << "r_spinta=" << spinta << "\nr_resistenza=" << resistenza << "\nr_consumo=" << consumo << "\nr_nz_max=" << nz_max << "\nr_alfa_max=" << alfa_max << "\nr_danni=" << danni << "\nr_schianto=" << schianto
      << "\nr_fine_al_punto=" << fine_al_punto << "\nr_fisiologia=" << fisiologia << "\nr_partenza_in_volo=" << partenza_in_volo << "\nr_motori_stadi=" << motori_stadi << "\nr_struttura=" << struttura << "\nr_res_struttura=" << resistenza_struttura << "\nr_fatica=" << fatica << "\nr_cricche=" << velocita_cricche << "\nr_flutter=" << margine_flutter << "\nr_guasti_avionica=" << guasti_avionica << "\nr_vento=" << vento << "\nr_ghiaccio=" << ghiaccio << "\nr_appannamento=" << appannamento << "\nr_scie=" << scie << "\nr_temporali=" << temporali
      << "\nr_turbolenza=" << turbolenza << "\nr_firma=" << firma << "\nr_allerta=" << allerta << "\nr_altri_siti=" << altri_siti << "\nr_traffico_militare=" << traffico_militare << "\nr_caccia=" << caccia << "\nr_traffico=" << traffico << "\nr_traffico_aereo=" << traffico_aereo << "\nr_imprevisti=" << imprevisti << "\nr_fuoco_fronte=" << fuoco_fronte
      << "\nr_strade_interrotte=" << strade_interrotte << "\nr_rifornimento_aiuto=" << rifornimento_aiuto << "\nr_nome_automatico=" << nome_automatico;
    if (fascicolo_esatto) o << "\nr_fascicolo_esatto=1";   // 1.4.0: solo quando è accesa, così le regole scritte prima restano uguali
    o << '\n';
    return o.str();
}

bool RegoleVolo::leggi_riga(const std::string& k, const std::string& t) {
    double v = 0.0;
    const auto num = [&](const char* nome, double min, double max, double& campo) {
        if (k != nome) return false;
        numero_in(t, min, max, campo);
        return true;
    };
    const auto si = [&](const char* nome, bool& campo) {
        if (k != nome) return false;
        if (numero_in(t, 0, 1, v)) campo = v != 0.0;
        return true;
    };
    if (k == "r_fisiologia") {
        if (numero_in(t, 0, 2, v)) fisiologia = static_cast<int>(v);
        return true;
    }
    if (k == "r_struttura") {
        if (numero_in(t, 0, 2, v)) struttura = static_cast<int>(v);
        return true;
    }
    if (k == "r_danni") {
        if (numero_in(t, 0, 2, v)) danni = static_cast<int>(v);
        return true;
    }
    return num("r_res_struttura", 0.5, 3.0, resistenza_struttura) || num("r_fatica", 0.0, 100.0, fatica) || num("r_cricche", 0.0, 10.0, velocita_cricche) || num("r_flutter", 0.5, 3.0, margine_flutter) ||
           num("r_spinta", 0.1, 3.0, spinta) || num("r_resistenza", 0.1, 3.0, resistenza) || num("r_consumo", 0.0, 5.0, consumo) || num("r_nz_max", 2.0, 15.0, nz_max) || num("r_alfa_max", 5.0, 60.0, alfa_max) ||
           si("r_schianto", schianto) || si("r_fine_al_punto", fine_al_punto) || si("r_partenza_in_volo", partenza_in_volo) || si("r_motori_stadi", motori_stadi) || si("r_guasti_avionica", guasti_avionica) || si("r_vento", vento) || si("r_ghiaccio", ghiaccio) || si("r_appannamento", appannamento) || si("r_scie", scie) ||
           si("r_temporali", temporali) || num("r_turbolenza", 0.0, 5.0, turbolenza) || num("r_firma", 0.01, 100.0, firma) || num("r_allerta", 0.1, 20.0, allerta) || si("r_altri_siti", altri_siti) ||
           num("r_traffico", 0.0, 5.0, traffico) || num("r_traffico_aereo", 0.0, 3.0, traffico_aereo) || num("r_imprevisti", 0.0, 100.0, imprevisti) || num("r_traffico_militare", 0.0, 3.0, traffico_militare) || si("r_caccia", caccia) || si("r_fuoco_fronte", fuoco_fronte) || si("r_strade_interrotte", strade_interrotte) ||
           si("r_rifornimento_aiuto", rifornimento_aiuto) || si("r_nome_automatico", nome_automatico) || si("r_fascicolo_esatto", fascicolo_esatto);
}

RegoleVolo RegoleVolo::da_testo(const std::string& testo) {
    RegoleVolo r;
    std::istringstream in(testo);
    for (std::string riga; std::getline(in, riga);) {
        const std::size_t u = riga.find('=');
        if (u != std::string::npos) r.leggi_riga(riga.substr(0, u), riga.substr(u + 1));
    }
    return r;
}

std::string RegoleVolo::differenze() const {
    const RegoleVolo s;
    std::string r;
    const auto voce = [&r](const std::string& t) { r += (r.empty() ? "" : ", ") + t; };
    if (spinta != s.spinta) voce("SPINTA X" + corto(spinta));
    if (resistenza != s.resistenza) voce("RESISTENZA X" + corto(resistenza));
    if (consumo != s.consumo) voce("CONSUMO X" + corto(consumo));
    if (nz_max != s.nz_max) voce("LIMITE " + corto(nz_max) + " G");
    if (alfa_max != s.alfa_max) voce("INCIDENZA " + corto(alfa_max) + " GRADI");
    if (fisiologia == 1) voce("PILOTA: SOLO LA VISTA");
    if (fisiologia == 2) voce("PILOTA: SPENTO");
    if (fine_al_punto) voce("FINE ALL'ULTIMO PUNTO");
    if (partenza_in_volo) voce("PARTENZA IN VOLO");
    if (!motori_stadi) voce("MOTORI E SERBATOI SEMPLIFICATI");
    if (struttura == 1) voce("STRUTTURA INDULGENTE");
    if (struttura == 2) voce("STRUTTURA INDISTRUTTIBILE");
    if (resistenza_struttura != 1.0 || fatica != 1.0 || velocita_cricche != 1.0 || margine_flutter != 1.0) voce("STRUTTURA REGOLATA");
    if (danni == 1) voce("NON TI ABBATTONO");
    if (danni == 2) voce("NESSUN DANNO");
    if (!schianto) voce("NIENTE SCHIANTI");
    if (!guasti_avionica) voce("NIENTE GUASTI ALL'AVIONICA");
    if (!vento) voce("NIENTE VENTO");
    if (!ghiaccio) voce("NIENTE GHIACCIO");
    if (!appannamento) voce("NIENTE APPANNAMENTO");
    if (!scie) voce("NIENTE SCIE");
    if (!temporali) voce("NIENTE TEMPORALI");
    if (turbolenza != s.turbolenza) voce("TURBOLENZA X" + corto(turbolenza));
    if (firma != s.firma) voce("FIRMA X" + corto(firma));
    if (allerta != s.allerta) voce("ALLERTA X" + corto(allerta));
    if (altri_siti) voce("TUTTE LE BATTERIE ACCESE");
    if (traffico != s.traffico) voce("TRAFFICO X" + corto(traffico));
    if (traffico_aereo != s.traffico_aereo) voce("VOLI CIVILI X" + corto(traffico_aereo));
    if (imprevisti != s.imprevisti) voce("IMPREVISTI X" + corto(imprevisti));
    if (traffico_militare != s.traffico_militare) voce("VOLI MILITARI X" + corto(traffico_militare));
    if (caccia != s.caccia) voce("NESSUN CACCIA D'ALLARME");
    if (!fuoco_fronte) voce("FUOCO FERMO");
    if (!strade_interrotte) voce("STRADE SEMPRE APERTE");
    if (rifornimento_aiuto) voce("CONTATTO COL CESTELLO INDULGENTE");
    return r;
}

std::string RegoleVolo::avviso() const {
    const std::string d = differenze();
    return d.empty() ? std::string{} : "REGOLE NON STANDARD: " + d;
}

}  // namespace prizrak
