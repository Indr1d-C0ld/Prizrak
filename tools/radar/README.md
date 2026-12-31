# tools/radar — dati radar e verifica del modello

Strumenti per controllare i dati del nodo 4 («il nemico che vede») prima che li legga il motore C++. Il formato dei file è
in [data/radar/FORMATO.md](../../data/radar/FORMATO.md). Riferimenti:
- dossier 06 §1.9, §2.1, §3.4, §4.4 e §9.2 per il modello;
- dossier 04 §2.3 e §6.4 per i radar;
- dossier 01 §7.9 per la firma;
- dossier 02 §4.1 per la Beryoza.

```bash
python3 -I tools/radar/verifica.py
```

```bash
python3 -I tools/radar/genera_firma.py
```

| File | Che cosa fa |
|---|---|
| `modello.py` | le formule qui sotto; le usano gli altri due script |
| `genera_firma.py` | rifà `data/aerei/prizrak/firma.toml` dalla tabella del dossier 01 §7.9 e lo confronta. Il file è generato: si cambia lo script, si guarda la differenza e si scrive con `--scrivi aerei/prizrak/firma.toml` |
| `verifica.py` | legge `data/radar/*.toml`, `firma.toml` e `data/sensori/spo15.toml` e stampa la tabella atteso / calcolato / scarto / tolleranza / esito. Esce con 1 se una prova non passa |

## Formule (il C++ deve riprodurle uguali)

### Costante del radar, calibrata (§1.9)

    SNR_req(Pd, Pfa, SW) = S/N che dà Pd (sotto); per SW1: ln(Pfa)/ln(Pd) − 1
    K_r = SNR_req(pd_rif, pfa, swerling_rif) · (r_rif_km·1000)⁴ / sigma_rif_m2        [m²]
    SNR = K_r · σ / R⁴                                                                 (R in m, σ in m²)

Un solo S/N per scansione, già integrato. Qui non ci sono perdite variabili: niente pioggia né multipath. Il motore ha la
pioggia dal nodo 39 (attenuazione a due vie ed eco della pioggia, `CampoPioggia` e `snr_nella_pioggia` in
`engine/nucleo/src/radar.cpp`); queste prove sono in aria secca, e lì le due cose coincidono. Il multipath non c'è neanche nel motore.

### Pd per scansione (§1.4, forme chiuse)

- SW1: `Pd = Pfa^(1/(1+SNR))`, esatta. È quella usata ovunque, perché `firma.toml` ha `swerling = 1`.
- SW3: `T = ln(1/Pfa)`, `a = 1 + SNR/2`, `Pd = exp(−T/a)·(1 + (SNR/2)·T/a²)`.
- SW0, approssimazione di North: `Pd = ½·erfc(√ln(1/Pfa) − √(SNR + ½))`.
- Con SNR = 0 (bersaglio nel notch, sotto l'orizzonte, fuori copertura): Pd = 0. I falsi allarmi da rumore non fanno
  tracce (§1.6).

### Conferme (§1.6)

- **M su N**: probabilità di almeno M rivelazioni nelle ultime N scansioni, ognuna con la sua Pd (binomiale di Poisson).
  `m_di_n = [2, 3]` per tutti i radar della slice.
- **Distanza di traccia** (riga «Traccia 2/3» del §9.2): la prima distanza, venendo da lontano, in cui le ultime 3
  scansioni (a d, d + Δ, d + 2Δ, con Δ = v·60/giri_min) danno P(≥ 2) ≥ 0,9.
- **Cumulativa**: `P_c = 1 − Π(1 − Pd_i)`, prima scansione all'orizzonte.

### Orizzonte e geometria (§2.1)

- `ka = 4/3 · 6 371 km`.
- `d_oriz = √(2·ka·h_r + h_r²) + √(2·ka·h_t + h_t²)`. Il dossier scrive ≈ 4,12·(√h_r + √h_t) km.
- Radar e bersaglio stanno su una sfera di raggio ka, a distanza al suolo d. R è la corda tra i due punti.
- Le elevazioni si misurano rispetto all'orizzontale locale di ciascun punto:
  - quella del bersaglio vista dal radar va confrontata con `el_min_deg … el_max_deg`;
  - quella del radar vista dal bersaglio, che è negativa se il radar è sotto, è l'`el` della firma.

### Doppler: notch e MTI (§3.2, §3.4; dossier 04 §6.2)

    v_r = v · cos(az) · cos(el)          velocità del bersaglio lungo la linea di vista, rispetto al terreno
    elaborazione ≠ "nessuna"  e  |v_r| < v_min_ms   →   SNR = 0

Mti, pd e cw usano la stessa regola a soglia. Il notch è largo `asin(v_min/v)` attorno al traverso: a 250 m/s fa ±3,4°
con 15 m/s (CWAR, HPI) e ±4,6° con 20 m/s (PAR, TPS-43E). La risposta continua `|H|²` dell'MTI e le velocità cieche
richiedono la PRF, che il formato non ha.

### RCS del bersaglio (§4.4; il formato è in `firma.toml`)

Prima si piega l'azimut, `az = |((az + 180) mod 360) − 180|`, con `el` positiva quando il radar vede l'aereo da sopra.
Poi, in ciascuna banda b della tabella:

1. **Base.** In ogni riga di elevazione: Catmull-Rom sul passo di 10°, con estensione speculare
   (v(−10) = v(10), v(190) = v(170)):

       p(t) = ½·(2p1 + (−p0 + p2)t + (2p0 − 5p1 + 4p2 − p3)t² + (−p0 + 3p1 − 3p2 + p3)t³)

   Tra le due righe di elevazione: lineare. Tutto in dBsm.
2. **Picchi.** Si sommano in potenza: `σ_b = 10^(base/10) + Σ 10^(dbsm_b/10) · exp(−½((az − az_k)/larghezza)²) ·
   exp(−½(el/el_larghezza)²)`.
3. **Configurazioni.** Per ogni configurazione attiva vale la **prima** riga con quel nome che contiene (az, el),
   estremi inclusi: `σ_b ×= 10^(db_b/10)`. Le righe di una configurazione sono disgiunte, salvo i bordi: sul bordo fra
   due righe vale solo la prima. Il motore fa lo stesso dalla 0.72.7 (`FirmaRadar::sigma_banda`); fino alla 0.72.6 le
   applicava tutte, e a 30° esatti con le baie aperte dava ×550 invece di ×10.
4. **Frequenza.** Si prendono le due bande vicine i e j, con `t = log10(f/f_i)/log10(f_j/f_i)`; fuori dalla tabella
   vale la banda estrema. Si interpola in dB: `σ = 10^(((1 − t)·dB(σ_i) + t·dB(σ_j))/10)`.

Come è costruita la tabella: è scritto nei commenti di `firma.toml` e in `genera_firma.py`.

### Beryoza (dossier 06 §6.1)

    R_i = √( P_t · G_t · G_i · λ² / ((4π)² · S_min · L_i) )

- `P_t` = `potenza_picco_kw`.
- `G_t` = `guadagno_dbi`; fuori dal fascio si aggiunge `lobi_laterali_db`.
- `S_min` = `sensibilita_cw_dbm` per i radar con `elaborazione = "cw"`, altrimenti `sensibilita_dbm`.
- Il radar si sente solo se `f_ghz` sta in `banda_ghz`, estremi inclusi.

## Scelte da sapere

- **Bande della firma**: 0,15; 0,75; 1,3; 3,0; 5,5; 10; 15 GHz. La banda di 0,75 GHz è interpolata in dB e log f tra il
  VHF e la L. Le altre frequenze, come i 3,1 GHz dell'E-3, si interpolano nel motore. La prova a 3,1 GHz lo verifica.
- **Laterale = az 75°**: è il centro del settore 60–120°, lontano dai picchi. **Traverso = az 90°**, con il picco.
- **Distanze delle prove**: sono distanze al suolo d, non oblique. A 3000 m e 40 km la differenza vale lo 0,3%.
- **Pd a 3000 m al traverso**: è calcolata senza MTI, come fa il dossier. Con l'MTI il PAR non vede il traverso esatto
  (|v_r| = 0). La verifica lo mostra anche per il TPS-43E.
- **HPI**: 99 km su 3 m². Di fronte vede il Prizrak a 31,7 km; il dossier 04 §1.5 dice ~33 km, ma usa 0,035 m² e 100 km.
- **Il motore interpola con Catmull-Rom** in azimut, come questo script e come chiede il dossier 06 §4.4
  (`FirmaRadar::sigma_banda`, `engine/nucleo/src/radar.cpp`; riletto alla 0.104.1). Quando questo README fu scritto
  (3/11) il motore interpolava ancora linearmente: sulla griglia e nei settori costanti dava lo stesso valore, nei
  raccordi meno di 0,3 dB di differenza.
- **Chiave nuova `guadagno_dbi`** nei radar. Non è in FORMATO.md e serve solo alla portata d'intercettazione della
  Beryoza. I valori sono STIME [B] ricavate dai fasci.
- **Chiave nuova `sensibilita_cw_dbm`** nella Beryoza: −60 dBm contro −45 dBm per gli impulsi, STIMA [B]. È spiegata in
  `spo15.toml`.

## Che cosa non è verificato

- **Multipath** (§2.3): il motore non lo modella. Le righe «terreno» e «mare» del caso di prova 1 sono escluse; restano
  solo lo spazio libero e l'orizzonte 4/3.
- **Terreno**: mascheramento del DEM (§2.2), clutter (§3.1), pioggia (§2.5), disturbo (§6).
- **Caso 2** (E-3) e **caso 3** (Patriot): i loro radar sono nel gioco (l'E-3 dal nodo 72, `data/radar/apy2.toml`; il
  Patriot dal nodo 82, `an_mpq53.toml` e `an_mpq53_guida.toml`), ma `verifica.py` non li prova: c'è solo la firma a 3,1 GHz.
- **La cartuccia della Beryoza** (`[[cartuccia]]` di `spo15.toml`, dalla 0.104.1: la sigla del pannello per ogni radar) non
  ha prove qui: la prova è nel motore (`engine/test/prove_d93_01041.cpp`).
