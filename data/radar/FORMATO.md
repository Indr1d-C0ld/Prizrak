# Formato dei radar e delle firme

## Radar (`data/radar/<nome>.toml`), modello comune del dossier 04 §6.1 e dossier 06 §1.9, §9.5

```toml
nome = "AN/MPQ-50 PAR"
banda = "UHF"                    # nome della banda (per la Beryoza e il manuale)
f_ghz = 0.75                     # frequenza centrale
# calibrazione: portata di riferimento contro una RCS, con la Pd per scansione e il modello di fluttuazione
r_rif_km = 96.0
sigma_rif_m2 = 3.0
pd_rif = 0.5
pfa = 1.0e-6
swerling_rif = 1
# scansione
tipo = "rotante"                 # rotante, settore, inseguimento (illuminatore che punta un bersaglio)
giri_min = 20.0                  # per rotante; per settore: scansioni al minuto
settore_deg = 360.0
el_min_deg = -1.0                # copertura in elevazione
el_max_deg = 30.0
fascio_az_deg = 3.0
# elaborazione: nessuna, mti, pd (Doppler a impulsi), cw (onda continua)
elaborazione = "mti"
v_min_ms = 20.0                  # velocità radiale minima rilevabile (notch Doppler o velocità cieca MTI)
h_antenna_m = 4.0                # altezza dell'antenna sul terreno
m_di_n = [2, 3]                  # conferme per aprire una traccia
risoluzione_m = 1000.0           # la cella in distanza: dentro, più aerei fanno un'eco sola (a onda continua non conta)
fascio_el_deg = 0.0              # solo i 3D: la cella in elevazione. 0: 2D, non separa in quota
interrogatore = "icao"           # «sovietico»: Kremniy o Parol': gli occidentali non rispondono
falsi_per_ora = 4.0              # echi che nascono da soli e fanno traccia, se il radar ha davanti il traffico: STIMA
ssr_km = 0.0                     # portata dell'interrogatore SSR/IFF; chi ha il transponder risponde senza contare l'eco. 0: non ne ha
ssr_portata_km = 0.0             # 0.102.1, regola portata_01012: la portata dell'interrogatore dalla fonte, al posto di ssr_km per il codice. 0: vale ssr_km
portata_strumentale_km = 0.0     # 0.102.1, regola portata_01012: lo schermo; oltre, nessuna eco (dossier 04 §0). 0: nessun limite
potenza_picco_kw = 450.0         # per la portata a cui una Beryoza lo sente (dossier 02 §4.1, dossier 06 §6.1)
lobi_laterali_db = -30.0
fonti = ["dossier 04 §2.3", "…"]
```

## Firma radar del Prizrak (`data/aerei/prizrak/firma.toml`), dossier 01 §7.9 e dossier 06 §4.4

```toml
bande_ghz = [0.15, 0.75, 1.3, 3.1, 5.5, 9.5, 16.0]
az_deg = [0.0, 10.0, ..., 180.0]        # 0 = di fronte; simmetria destra-sinistra
el_deg = [-90.0, -60.0, -30.0, -20.0, -10.0, 0.0, 10.0, 20.0, 30.0, 60.0, 90.0]   # positivo = visto da sopra
# base in dBsm: base_dbsm[banda][el][az]
base_dbsm = [[[...]]]
swerling = 1

# picchi sommati in potenza: σ += σ_k · exp(−½((az − az_k)/w_k)²) · g(el)
[[picchi]]
az_deg = 90.0
larghezza_deg = 1.5
el_larghezza_deg = 8.0           # attenuazione gaussiana in elevazione
dbsm = [..]                      # uno per banda

# configurazioni: fattori in dB su settori, applicati in potenza
[[configurazioni]]
nome = "baie_aperte"
az_deg = [0.0, 180.0]
el_deg = [-90.0, 0.0]
db = [..]                        # uno per banda
```

## Avvisatore radar (`data/sensori/spo15.toml`), dossier 02 §4.1

Bande coperte (GHz), sensibilità (dBm), settori e precisione, tempi; quali radar della slice vede.

## Il Relyef e chi lo ascolta (`data/sensori/relyef.toml`, `[[ascolto]]` e `[allerta_esm]` dello scenario), dossier 06 §6.1

Il Relyef emette finché il Prizrak segue il suolo. Ogni ascoltatore lo riceve con la formula a una via, con la sua sensibilità, il suo guadagno e la linea di vista sul terreno, una volta al secondo. Dopo `identifica_s` secondi sentiti l'ha identificato. Un'identificazione mette la batteria in allerta, dopo `ritardo_s`, con `valutazione_s` e `lancio_dopo_aggancio_s` ridotti per `durata_s`. Due ascoltatori che sentono insieme danno un punto: la batteria punta l'HPI da lì anche senza scoperta di PAR e CWAR.
