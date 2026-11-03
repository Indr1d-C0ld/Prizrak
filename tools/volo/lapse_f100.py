"""Costruisce le tabelle di lapse del motore «izdeliye 99S» per data/aerei/prizrak/aereo.toml.

Uso: python3 -I tools/volo/lapse_f100.py      (stampa il blocco TOML da incollare in [motore])

Metodo (dossier 09 §4.2 e §4.3):
1. Forma: tabelle normalizzate MilThrust e AugThrust del motore F100 di JSBSim, file engine/F100-PW-229.xml
   (generato da Aero-Matic v0.8), https://github.com/JSBSim-Team/jsbsim/blob/master/engine/F100-PW-229.xml ,
   progetto JSBSim, licenza GNU LGPL 2.1. Qui si riportano solo i numeri delle due tabelle. [A] come file,
   [B] come rappresentazione dell'AL-31F.
2. Riscalatura sull'AL-31F: le tabelle sono normalizzate (1,00 al suolo fermo) e si moltiplicano per la spinta al
   banco del 99S (7600 / 12 500 kgf). Il rapporto postbruciatore/secco dell'F100 (1,58 in Stevens & Lewis, 1,63
   nel file) è quasi quello dell'AL-31F (1,61): la forma si riusa senza correzioni. [A] il confronto, [B] l'uso.
3. Quote: le colonne del file sono quote di densità in piedi; qui in km (in ISA quota di densità = quota).
   La colonna a 60 000 ft (18,3 km) del file vale 0: è un segnaposto di Aero-Matic, ma si tiene così com'è. Dà la
   tangenza col postbruciatore della §7.1 (16,6 km contro ~17). Scalando invece il valore a 50 000 ft col
   rapporto delle densità ISA la tangenza salirebbe a 18,4 km, quanto il Su-27 (18,5 km), che ha però presa
   diritta e K minore: troppo per il Prizrak. [B]
4. Mach: la tabella MilThrust del file finisce a M 1,4 e JSBSim la blocca all'ultimo valore; qui lo stesso
   (valori di M 1,4 ripetuti fino a M 2,0). AugThrust arriva a M 2,6: si usa fino a M 2,0.
5. Presa a S fissa (§4.3): recupero 0,95 in subsonico, 0,94 a M 1,4, 0,90 a M 1,7, 0,80 a M 2,0, lineare in mezzo.
   Spinta × (1 − 1,2·(1 − recupero)), con la sensibilità di −1,2% di spinta per −1% di recupero [B]. Le tabelle
   del file si prendono come spinta con presa ideale: è l'ipotesi con cui il dossier ha calcolato la §7.1.
   La perdita sta dentro la lapse perché il formato di aereo.toml non ha una tabella della presa: al suolo fermo
   la lapse vale quindi 0,94, non 1,00.
"""
# --- dati del file F100-PW-229.xml di JSBSim (LGPL 2.1) ---
QUOTE_FT = [-10000, 0, 10000, 20000, 30000, 40000, 50000, 60000]
MIL_MACH = [0.0, 0.2, 0.4, 0.6, 0.8, 1.0, 1.2, 1.4]
MIL = [
    [1.2600, 1.0000, 0.7400, 0.5340, 0.3720, 0.2410, 0.1490, 0.0],
    [1.1710, 0.9340, 0.6970, 0.5060, 0.3550, 0.2310, 0.1430, 0.0],
    [1.1500, 0.9210, 0.6920, 0.5060, 0.3570, 0.2330, 0.1450, 0.0],
    [1.1810, 0.9510, 0.7210, 0.5320, 0.3780, 0.2480, 0.1540, 0.0],
    [1.2580, 1.0200, 0.7820, 0.5820, 0.4170, 0.2750, 0.1700, 0.0],
    [1.3690, 1.1200, 0.8710, 0.6510, 0.4750, 0.3150, 0.1950, 0.0],
    [1.4850, 1.2300, 0.9750, 0.7440, 0.5450, 0.3640, 0.2250, 0.0],
    [1.5941, 1.3400, 1.0860, 0.8450, 0.6280, 0.4240, 0.2630, 0.0],
]
AUG_MACH = [0.0, 0.2, 0.4, 0.6, 0.8, 1.0, 1.2, 1.4, 1.6, 1.8, 2.0, 2.2, 2.4, 2.6]
AUG = [
    [1.1816, 1.0000, 0.8184, 0.6627, 0.5280, 0.3756, 0.2327, 0.0],
    [1.1308, 0.9599, 0.7890, 0.6406, 0.5116, 0.3645, 0.2258, 0.0],
    [1.1150, 0.9474, 0.7798, 0.6340, 0.5070, 0.3615, 0.2240, 0.0],
    [1.1284, 0.9589, 0.7894, 0.6420, 0.5134, 0.3661, 0.2268, 0.0],
    [1.1707, 0.9942, 0.8177, 0.6647, 0.5309, 0.3784, 0.2345, 0.0],
    [1.2411, 1.0529, 0.8648, 0.7017, 0.5596, 0.3983, 0.2467, 0.0],
    [1.3287, 1.1254, 0.9221, 0.7462, 0.5936, 0.4219, 0.2614, 0.0],
    [1.4365, 1.2149, 0.9933, 0.8021, 0.6360, 0.4509, 0.2794, 0.0],
    [1.5711, 1.3260, 1.0809, 0.8700, 0.6874, 0.4860, 0.3011, 0.0],
    [1.7301, 1.4579, 1.1857, 0.9512, 0.7495, 0.5289, 0.3277, 0.0],
    [1.8314, 1.5700, 1.3086, 1.0474, 0.8216, 0.5786, 0.3585, 0.0],
    [1.9700, 1.6900, 1.4100, 1.2400, 0.9100, 0.6359, 0.3940, 0.0],
    [2.0700, 1.8000, 1.5300, 1.3400, 1.0000, 0.7200, 0.4600, 0.0],
    [2.2000, 1.9200, 1.6400, 1.4400, 1.1000, 0.8000, 0.5200, 0.0],
]

MACH = [0.0, 0.2, 0.4, 0.6, 0.8, 1.0, 1.2, 1.4, 1.6, 1.8, 2.0]
# recupero di pressione totale della presa del Prizrak (§4.3) e sensibilità della spinta
PRESA_MACH = [0.0, 1.0, 1.4, 1.7, 2.0]
PRESA_RECUPERO = [0.95, 0.95, 0.94, 0.90, 0.80]
SENSIBILITA = 1.2


def interp(x, xs, ys):
    if x <= xs[0]:
        return ys[0]
    if x >= xs[-1]:
        return ys[-1]
    for i in range(len(xs) - 1):
        if x <= xs[i + 1]:
            t = (x - xs[i]) / (xs[i + 1] - xs[i])
            return ys[i] + t * (ys[i + 1] - ys[i])
    return ys[-1]


def fattore_presa(mach):
    return 1.0 - SENSIBILITA * (1.0 - interp(mach, PRESA_MACH, PRESA_RECUPERO))


def tabella(dati, dati_mach):
    righe = []
    for h_i in range(len(QUOTE_FT)):
        riga = []
        for m in MACH:
            colonna = [r[h_i] for r in dati]
            riga.append(interp(m, dati_mach, colonna) * fattore_presa(m))
        righe.append(riga)
    return righe


def stampa(nome, righe):
    print(f"{nome} = [")
    for riga in righe:
        print("  [" + ", ".join(f"{v:.3f}" for v in riga) + "],")
    print("]")


def main():
    quote_km = [ft * 0.3048 / 1000.0 for ft in QUOTE_FT]
    print("quote_km = [" + ", ".join(f"{q:.3f}" for q in quote_km) + "]")
    print("lapse_mach = [" + ", ".join(f"{m:.1f}" for m in MACH) + "]")
    stampa("lapse_secco", tabella(MIL, MIL_MACH))
    stampa("lapse_postbruciatore", tabella(AUG, AUG_MACH))


if __name__ == "__main__":
    main()
