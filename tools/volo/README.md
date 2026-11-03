# tools/volo — dati e prestazioni del modello di volo

Strumenti per controllare `data/aerei/prizrak/aereo.toml` prima che lo legga il modello a 6 gradi di libertà del
motore C++ (`engine/nucleo/volo`). Riferimento: dossier 09 (`docs/ricerca/09_aerodinamica_e_modello_di_volo.md`).

```bash
python3 -I tools/volo/prestazioni.py
```

```bash
python3 -I tools/volo/lapse_f100.py
```

## prestazioni.py

Modello a punto-massa: legge `aereo.toml` con `tomllib` e calcola ogni riga `[[prestazioni]]`. Stampa valore
atteso, calcolato, scarto, tolleranza ed ESITO; esce con codice 1 se una prova non passa o ha un nome sconosciuto.
Un altro file si passa come argomento.

- **Atmosfera**: ISA della §1.5, fino a 20 km.
- **Aerodinamica**: CL(α)·fattore(M); CD = cd0 + dcd_onda(M) + K(CL, M)·CL². K è a tratti fino a M 0,95 e segue
  Raymer da M 1,05, lineare in mezzo, come in `engine/nucleo/src/volo.cpp`. La formula è scritta in testa a
  `[aero.resistenza]`.
- **Motore**: spinta = numero × spinta al banco × lapse(quota, Mach). Consumo con la forma di Mattingly della §4.2,
  scritta in fondo a `[motore]`.
- **Massa**: `masse.massa_prova_kg` (21 650 kg, §7.1); se manca, vuoto + pilota + carico + metà carburante.
- **Limiti d'esercizio**: q ≤ 73,8 kPa, M ≤ 1,70, n ≤ 7 g, α ≤ 24°. Sono costanti in testa allo script, perché
  `comandi_volo.toml` per ora non ha né q né Mach massimi.

Come si calcola ogni prova (il nome della prova dice che cosa calcolare):

| Nome | Calcolo |
|---|---|
| `velocita_massima[_secco]_<suolo\|NNNNm>_<kmh\|mach>` | il primo Mach, accelerando in volo livellato, dove spinta = resistenza, poi il minimo con i limiti di q e di Mach; la nota dice che cosa limita |
| `velocita_spinta[_secco]_...` | come sopra, ma senza i limiti di q e di Mach: dice fin dove arriverebbe la spinta |
| `rateo_salita[_secco]_<quota>_ms` | energia specifica Ps = (T − D)·V/W massima fino a M 1,70 |
| `tangenza_<secco\|postbruciatore>_m` | quota dove la Ps massima scende a 5 m/s |
| `virata_sostenuta[_secco]_<quota>_gradi_s` | per ogni Mach, il CL che spende tutta la spinta (limitato da CL a 24° e da 7 g), poi il rateo massimo |
| `consumo_crociera_<quota>_kg_km` | volo livellato a 100 m e M 0,69 o a 11 000 m e M 0,85 (§7.1), consumo a secco al regime di spinta = resistenza |

Senza `_secco` le prove usano il postbruciatore pieno. È un controllo delle tabelle, non del modello C++: niente
resistenza di equilibramento, niente transitori, e virata coordinata ideale. Il C++ dovrebbe restare entro qualche
per cento da questi numeri. Quando mancano di più, il primo sospetto è una polare letta in modo diverso.

## lapse_f100.py

Stampa `quote_km`, `lapse_mach`, `lapse_secco` e `lapse_postbruciatore` da incollare in `[motore]`. Forma delle
curve: motore F100 di JSBSim (file `engine/F100-PW-229.xml`, licenza GNU LGPL 2.1), riscalato sull'AL-31F con le
spinte al banco. In più ci mette la perdita della presa a S della §4.3. Le scelte sono scritte nel commento in testa.

## Risultato al 3/11/2026

Le 19 prove passano. Le più vicine al bordo sono la virata a 1000 m (16,2 °/s contro 17,5 ± 9%: la limita il
limitatore di 7 g) e il rateo di salita (220 contro 230 m/s ± 10%). Se il modello C++ viene più lento in virata,
il primo parametro da tarare è K (§2.4), entro 0,121–0,14 per `k_subsonico`.
