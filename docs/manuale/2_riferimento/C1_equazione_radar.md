# C1 — Equazione radar e probabilità di scoperta

*Volume 2, riferimento tecnico. Per l'uso in volo: volume 1, capitolo 6 (§6.1, §6.2, §6.4.1, §6.7) e capitolo 15
(§15.2, la bolla). La propagazione, il terreno e il notch sono nel C2; la firma del Prizrak nel C3; l'SPO-15 e il
disturbo nel C5; le catene d'ingaggio, il quadro radar e i caccia nell'E4.*

## C1.1 Cosa simula

Ogni radar del gioco, a terra o in volo, decide a ogni passaggio del fascio se vi ha visto. Non lo decide con una soglia
fissa: calcola quanto eco gli tornate rispetto al rumore e ne ricava una **probabilità**, poi estrae. Per aprire una
traccia servono più passaggi buoni di seguito. Lo stesso modello vale per tutti i radar, dalla batteria HAWK all'E-3, dai
caccia d'allarme ai radar civili, e per tutti i bersagli, voi compresi.

## C1.2 Stato

*Nel gioco*, scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026). È entrato a pezzi:

| Che cosa | Nodo, versione |
|---|---|
| Equazione calibrata, Pd di Swerling 1, traccia M su N, estrazioni a contatore | nodo 4 (3/11/2026) |
| `Radar::stima` separata da `valuta`, `Radar::bolla` per il replay | nodo 8 |
| Pioggia nel bilancio (attenuazione ed eco di volume, nel C2) | nodi 39 e 40, 0.39.0 e 0.40.0 |
| Più bersagli con la loro firma, transponder e SSR, cella di risoluzione, battuta con l'errore | nodo 49, 0.49.0 |
| Echi falsi | nodo 50, 0.50.0 |
| Radar dei caccia d'allarme e dei SAM dell'est | nodi 53 e 54 |
| Il radar che vola: l'APY-2 dell'E-3 | nodo 72, 0.72.0 |
| APQ-120 e AWG-12 sugli F-4 al posto dell'APG-63 | correzione 0.72.6 |
| Quota del modo C solo a chi interroga quel risponditore: a est (regola `modo_c_0982`), poi anche a ovest (`radar_01011`) | 0.98.2; 0.101.1 |
| Portata dell'interrogatore e portata strumentale, lo schermo (regola `portata_01012`) | 0.102.1 |
| Il disturbo di rumore dei Mi-8PPA nella SNR dei radar di scoperta: SNR/(1 + J/N) (`Radar::disturbo_verso`; C5, §C5.3.11) | nodo 101, 0.101.0, regola `fronte_101` |

Le regole di compatibilità per i nastri vecchi (`RegoleVolo`, `engine/app/regole.hpp`) che toccano questo capitolo:
- `awacs` (0.72): spenta per i nastri < 0.72, l'E-3 non c'è;
- `correzioni_072` (0.72.6): spenta per i nastri < 0.72.6, gli F-4 tornano all'APG-63 (chiave `radar_fino_alla_0_72_5`
  in `data/traffico_aereo/militari.toml`, `ReazioneAerea::carica` in `engine/app/caccia.cpp:44–64`);
- `firma` (dal nodo 47): moltiplica la σ del Prizrak; è una regola delle opzioni, non di compatibilità (C3).

Il disturbo d'inganno del Prizrak (dalla 0.83.0) non passa da questa equazione: è una macchina a stati sul radar che
aggancia (C5, §C5.3.8; D4). Non ci sono: il modello di Swerling 3 vicino ai picchi della firma, le perdite variabili diverse dalla
pioggia (§C1.6).

## C1.3 Il modello

Tutto il codice di questa sezione è in `engine/nucleo/src/radar.cpp` e `engine/nucleo/include/nucleo/radar.hpp`. Le
stesse formule sono in Python in `tools/radar/modello.py`, che `tools/radar/verifica.py` controlla sui casi di prova del
dossier 06 (§C1.4.4).

### C1.3.1 L'equazione calibrata

L'equazione radar completa (dossier 06 §1.1) chiede potenza, guadagno, perdite, cifra di rumore: dati che per i radar
militari dell'epoca restano in gran parte riservati. Le fonti aperte danno invece una **portata contro una σ nota**. Il
gioco, come propone il dossier 06 §1.9, raccoglie tutto in una costante e la **calibra** su quella portata:

    SNR = K_r · σ / R⁴
    K_r = SNR_req(Pd_rif, Pfa) · R_rif⁴ / σ_rif

- `SNR`: rapporto segnale/rumore di un passaggio del fascio, già integrato sugli impulsi, adimensionale;
- `σ`: la firma radar (RCS) del bersaglio verso quel radar, in m² (C3);
- `R`: distanza obliqua fra antenna e bersaglio, in m, calcolata nel piano locale del teatro (`Radar::stima`,
  `radar.cpp:391–392`, mai sotto 1 m);
- `K_r`: costante del radar, in m² (`DatiRadar::k_r`, `radar.cpp:115–118`), calcolata una volta alla costruzione;
- `R_rif`, `σ_rif`, `Pd_rif`, `Pfa`: dal file del radar (`r_rif_km`, `sigma_rif_m2`, `pd_rif`, `pfa`);
- `SNR_req`: la SNR che dà la `Pd_rif` (§C1.3.2).

La conseguenza è la legge della radice quarta: la portata a Pd 0,5 contro una σ qualunque è

    R_50(σ) = R_rif · (σ / σ_rif)^¼        (con Pd_rif = 0,5)

Dimezzare la firma accorcia la portata del 16% (0,5^¼ = 0,84); dividerla per 16 la dimezza. La calibrazione è legittima
perché le portate pubblicate del PAR dell'HAWK contro 3,0, 2,4 e 1,0 m² (96, 91 e 73 km) seguono questa legge entro 1 km
(dossier 06 §1.9, [A]; riga «PAR calibrato» della tabella di §C1.4.4).

A questa SNR si toglie soltanto la pioggia (attenuazione ed eco di volume, `snr_nella_pioggia`, `radar.cpp:100–110`;
C2). Multipath, gas atmosferici, perdite di fascio e CFAR non ci sono (§C1.6).

### C1.3.2 Dalla SNR alla probabilità: Swerling 1

L'eco di un aereo fluttua: è la somma di tanti riflessi che cambiano fase appena cambia l'aspetto. Il modello di
**Swerling 1** (SW1, dossier 06 §1.5) la tratta come costante durante un passaggio e indipendente da un passaggio
all'altro. Per un solo «colpo», già integrato, la probabilità di scoperta ha una forma chiusa esatta (dossier 06 §1.4,
[A]):

    Pd = Pfa^(1 / (1 + SNR))                    (pd_sw1, radar.cpp:113; Pd = 0 se SNR ≤ 0)
    SNR_req(Pd, Pfa) = ln(Pfa) / ln(Pd) − 1      (snr_richiesto_sw1, radar.cpp:63)

- `Pfa`: probabilità di falso allarme per cella, 10⁻⁶ per tutti i radar del gioco;
- `Pd`: probabilità di scoperta di quel passaggio (glossario).

Con Pfa = 10⁻⁶: SNR_req vale 18,9 (12,8 dB) per Pd 0,5 e 130 (21,1 dB) per Pd 0,9. Servono 8,4 dB in più per passare da
metà a nove decimi: per questo un aereo ai limiti della portata si vede «a sprazzi». In distanza, dato che la SNR va con
R⁻⁴, la Pd dipende solo dal rapporto fra la distanza e la portata a Pd 0,5 (CALCOLO a mano con le formule sopra):

| R / R_50 | 0,5 | 0,62 | 0,7 | 0,8 | 0,9 | 1,0 | 1,1 | 1,2 | 1,5 | 2,0 |
|---|---|---|---|---|---|---|---|---|---|---|
| SNR (dB) | 24,8 | 21,1 | 19,0 | 16,6 | 14,6 | 12,8 | 11,1 | 9,6 | 5,7 | 0,7 |
| Pd per passaggio | 0,96 | 0,90 | 0,84 | 0,75 | 0,63 | 0,50 | 0,37 | 0,26 | 0,05 | 0,002 |
| Traccia 2 su 3, Pd uguale nei tre passaggi | 0,99 | 0,97 | 0,93 | 0,84 | 0,69 | 0,50 | 0,31 | 0,16 | 0,01 | 0 |

Il motore usa **solo SW1**. I file hanno le chiavi `swerling_rif` (radar) e `swerling` (firma), ma `DatiRadar::carica`
e `FirmaRadar::carica` non le leggono: le formule di Swerling 0 e 3 sono solo in `tools/radar/modello.py`, per la verifica
(§C1.6).

### C1.3.3 Il passaggio del fascio

`Radar::passo` (`radar.cpp:641–675`) avanza l'antenna a ogni passo della simulazione (60 al secondo) e chiama `valuta`
per ogni bersaglio su cui il fascio è appena passato. Il fascio è una linea: un bersaglio è valutato **una volta per
giro**, quando l'azimut dell'antenna supera il suo rilevamento; la larghezza `fascio_az` serve alla cella e all'errore
della battuta (§C1.3.6), non al numero di valutazioni.

| Tipo (`tipo`) | Come gira | Quando valuta | Esempi |
|---|---|---|---|
| `rotante` | 360° · giri_min / 60 al secondo | una volta per giro | PAR, CWAR, TPS-43E, APY-2, radar civili e dell'est |
| `settore` | come il rotante: `giri_min` sono le passate al minuto | solo se il bersaglio sta entro ±settore/2 dalla prua del radar (il naso del caccia) | APG-63, APQ-120, AWG-12, RP-21, Sapfir-23 |
| `inseguimento` | 4 giri al secondo, fissi | solo il bersaglio puntato con `insegui`, 4 volte al secondo | HPI, 1S91, 1S32 |

L'antenna parte da una fase diversa per ogni radar, `id · 47°` (`radar.cpp:290`), così due radar dello stesso sito non
passano insieme. Un radar spento (`accendi(false)`, distrutto o fuori servizio) non valuta e non ha tracce
(`Radar::traccia`, `radar.cpp:345–349`). Per gli illuminatori, `giri_min` e `settore_deg` del file descrivono la ricerca
d'acquisizione, che il motore non simula: chi punta l'HPI e quando è affare della catena dell'E4.

### C1.3.4 L'estrazione a contatore

`Radar::valuta` (`radar.cpp:547–581`) fa, nell'ordine:
1. conta il passaggio: `n_scansione` è il numero di volte che quel radar ha valutato quel bersaglio;
2. calcola il passaggio con `stima` (§C1.3.8): visibilità, σ, notch, SNR, Pd;
3. estrae: **scoperto se u < Pd**, con

       u = uniforme(seme, id_radar, id_bersaglio, n_scansione)      (radar.cpp:40–49)

   un mescolatore a 64 bit (due giri del tipo splitmix) che dà un numero in [0, 1) con 53 bit;
4. se scoperto e il bersaglio non risponde all'IFF, guarda se un'eco più forte nella stessa cella lo copre (§C1.3.7);
5. aggiorna la logica M su N (§C1.3.5), tiene il passaggio nella storia (fino a 20 000, solo per chi ha `con_storia`:
   il Prizrak sì, il traffico no) e, se scoperto, fa la battuta (§C1.3.6).

Il numero estratto dipende solo dalla quaterna, non dall'ordine in cui il motore valuta radar e bersagli, né da quanti
altri bersagli ci sono: è la richiesta del dossier 06 §1.9 punto 7, e rende il replay fedele. Le altre estrazioni dello
stesso radar usano contatori spostati (2⁴⁰ per il «ghost», 2⁴¹ e oltre per gli errori della battuta, 2⁵⁰ per gli echi
falsi), per non riusare gli stessi numeri.

Il `seme` è quello dello scenario per la difesa e per l'E-3 (`seme = 1986` in `data/scenari/slice_fulda.toml`,
`DifesaAerea::seme`); per il radar di un caccia è il seme della reazione aerea combinato con l'id del caccia
(`caccia.cpp:624`). Come si sceglie il seme di una missione è nell'E5.

### C1.3.5 La traccia: M su N

`Radar::aggiorna_esiti` (`radar.cpp:583–589`) tiene gli esiti degli ultimi N passaggi:
- la traccia **si apre** quando almeno M degli ultimi N sono scoperte;
- **si chiude** quando nessuno degli ultimi N lo è, cioè dopo N passaggi mancati di fila.

Tutti i radar del gioco hanno `m_di_n = [2, 3]`. La probabilità di aprire la traccia con Pd costante è la binomiale del
dossier 06 §1.6, `P = Σ_{k=M..N} C(N,k)·Pd^k·(1−Pd)^(N−k)` (0,50 con Pd 0,5; 0,78 con 0,7; 0,22 con 0,3): il motore non la
calcola, la produce estraendo. La logica premia i bersagli forti e punisce quelli deboli: un bersaglio stealth al limite
lampeggia ma non diventa traccia.

| Radar | Un passaggio ogni | Traccia aperta dopo (2 su 3) | Traccia chiusa dopo 3 mancati |
|---|---|---|---|
| PAR, CWAR (20 giri/min) | 3 s | 6–9 s | 9 s |
| TPS-43E, APY-2, P-18, P-19, P-37 (6 giri/min) | 10 s | 20–30 s | 30 s |
| GRS 3100 (5,1 giri/min), AVIA-B (5) | 11,8 s, 12 s | 24–35 s, 24–36 s | 35 s, 36 s |
| Radar dei caccia (12 passate/min) | 5 s | 10–15 s | 15 s |
| HPI, 1S91, 1S32 (inseguimento) | 0,25 s | 0,5–0,75 s | 0,75 s |

`Radar::traccia(id)` è ciò che leggono le catene d'ingaggio, i quadri e il debriefing (E4).

### C1.3.6 La battuta

Una scoperta lascia una **battuta**: dove il radar crede che siate (`Radar::battuta`, `radar.cpp:591–606`). L'errore è
uniforme entro un quarto di cella:
- in azimut ±¼ · `fascio_az`; in distanza ±¼ · `risoluzione_m`;
- l'incertezza dichiarata è il più grande dei due, in metri: a 200 km un fascio di 1,1° sbaglia di più di 900 m;
- la quota la conosce solo chi la riceve dal modo C del transponder o un radar 3D (`fascio_el` > 0: il TPS-43E, e dalla
  0.84.0 il 9S18M1 e il PRV-13), con ±¼ · `fascio_el` · R d'errore. Dalla 0.98.2 (regola `modo_c_0982`) un radar con
  l'interrogatore sovietico riceve il modo C solo da chi gli risponde; dalla 0.101.1 (regola `radar_01011`) vale lo stesso
  per gli interrogatori occidentali;
- la velocità viene dalle battute successive, con un filtro che pesa la nuova metà.

Chi la legge (quadro, centro, caccia) non sa chi siete: vede la battuta. È materia dell'E4.

### C1.3.7 Chi risponde, la cella, gli echi falsi

Tre regole del nodo 49 e 50 che stanno nel radar e che il quadro dell'E4 usa:
- **Il secondario.** Chi ha il transponder acceso e risponde a quell'interrogatore, entro `ssr_km` e con la vista
  libera, ha **Pd ≥ 0,98** (STIMA) anche nel notch e oltre la portata del primario (`radar.cpp:412–414`; dossier 23 §6.7).
  Gli interrogatori `sovietico` (P-18, P-19, P-37, RP-21, Sapfir-23, 1S91, 1S32) ascoltano il Parol', gli altri l'SSR
  civile e l'IFF NATO. Il Prizrak risponde solo ai sovietici, e solo col Parol' acceso (`VoloProva::bersaglio`,
  `volo_prova.cpp:3008`). Dalla 0.102.1 (regola `portata_01012`) la risposta arriva solo entro la portata
  dell'interrogatore (`ssr_portata_km`, se no `ssr_km`); PAR e CWAR dell'I-HAWK usano l'interrogatore comune della
  batteria, 370 km (`Radar::iff_da`). Con la stessa regola un radar con `portata_strumentale_km` non mostra niente oltre
  quella distanza, né eco né risposta: il PAR 100 km, il TPS-43E 450, il Patriot 170, il TTR del Nike 183
  (`Radar::oltre_lo_schermo`).
- **La cella.** Se un'eco più forte sta nella stessa cella (stesso fascio, entro `risoluzione_m`, entro `fascio_el` per i
  3D; per i Doppler e a onda continua anche entro 10 m/s di velocità radiale, senza guardare la distanza), la vostra non
  esce, salvo il 7,5% di «ghost» (STIMA, dossier 23 §6.14; `Radar::chi_copre`, `radar.cpp:528–545`). Vale solo per chi non
  risponde.
- **Gli echi falsi.** Con il traffico davanti, un radar rotante genera da solo `falsi_per_ora` echi l'ora (4 di serie, 2
  per l'APY-2, 0 per caccia e SAM; STIMA): nascono fra 15 km e il 70% di `r_rif_km`, fra 500 e 6500 m, vanno a 15–50 m/s,
  durano 30–180 s ed escono al 70% per giro (`Radar::passo_falsi`, `radar.cpp:608–639`; dossier 23 §6.7).

### C1.3.8 `stima` e `valuta`

`Radar::stima` (`radar.cpp:387–418`) è la fisica di un passaggio **senza estrazione e senza toccare lo stato**: visibilità
(C2), aspetto e σ (C3), notch (C2), SNR, pioggia (C2), Pd, secondario. `valuta` è `stima` più l'estrazione e la memoria.
Così chi deve solo sapere usa la stessa fisica del passaggio vero:
- la **carta F3** e la pagina **CART** disegnano per ogni radar acceso il cerchio a Pd 0,5 nell'aspetto di adesso:
  `R_50 = (K_r · σ / SNR_req(0,5))^¼` con la σ di `stima`, **senza terreno e senza notch** (`volo_mfd.cpp:1179–1192`,
  `volo_prova.cpp:4848`, `3838`; volume 1, §6.7);
- la **pagina RCS** e l'indicatore di firma (C3);
- il pannello della **vista divina** scrive per ogni radar SPENTO, NASCOSTO (non visibile), NOTCH o la Pd, e la
  probabilità cumulata `1 − Π(1 − Pd_i)` sui passaggi della storia (`vista_divina.cpp:424–439`).

### C1.3.9 La bolla di scoperta

`Radar::bolla` e `Radar::raggio_bolla` (`radar.cpp:420–526`) rispondono alla domanda del replay: *se il Prizrak fosse
lì, alla stessa quota assoluta, con gli stessi assi, la stessa velocità e le stesse configurazioni, il radar lo vedrebbe
con Pd ≥ 0,5?* La vista divina ne chiede **72 raggi**, uno ogni 5° (`vista_divina.cpp:132`), e li rifà 16 a fotogramma.
Per ogni raggio:
1. **settore**: un radar a settore fuori dal suo settore dà un raggio vuoto;
2. **notch**: si guarda la velocità radiale a 20 km su quel rilevamento; se è nel notch il raggio è vuoto e segnato
   `notch` (il notch dipende dalla direzione, quasi non dalla distanza);
3. **SNR**: la distanza a cui la SNR scende a `SNR_req(0,5)` si trova raddoppiando da 2 km (fino a 800 km) e poi con 9
   bisezioni, cioè a meno dello 0,2%. La σ cambia con il rilevamento, perché cambia l'aspetto: per questo la bolla ha
   **lobi**;
4. **elevazione**: con la quota costante, i limiti `el_min`, `el_max` tagliano un intervallo di distanze uguale in tutte
   le direzioni: il cono di silenzio sopra il radar, e sotto di lui se il bersaglio vola più basso (C2);
5. **terreno**: 12 campioni di linea di vista fra il bordo interno e quello esterno; vale il primo tratto visibile da
   vicino verso fuori, coi due bordi raffinati da 5 e 6 bisezioni; se il tratto finisce prima della portata il raggio è
   segnato `mascherato`.

Il risultato è un tratto «da–a» per raggio (`RaggioBolla`: `dentro`, `r`, `notch`, `mascherato`).

### C1.3.10 I radar ai ruoli

Il motore non conosce i radar per nome: chi li usa dice quale file caricare.

| Chi | Dove si dice | Radar | Codice |
|---|---|---|---|
| Elementi dei siti della difesa NATO, per ruolo `par`, `cwar`, `hpi`, `tps43e` | `[radar_per_ruolo]` in `data/scenari/slice_fulda.toml` | `an_mpq50_par`, `an_mpq55_cwar`, `an_mpq57_hpi`, `an_tps43e` | `DifesaAerea`, `difesa.cpp:230–235`; passo a `difesa.cpp:1176–1179` |
| E-3 in orbita | `data/sensori/awacs.toml` | `apy2` | `volo_awacs.cpp:100–105`: `posiziona` a ogni passo, acceso solo in orbita |
| Caccia d'allarme | `[[allarme]]` in `data/traffico_aereo/militari.toml` | `apg63` (F-15), `apq120` (F-4F), `awg12` (Phantom FGR.2), `sapfir23` (MiG-23), `rp21` (MiG-21) | `ReazioneAerea::passo`, `caccia.cpp:618–624`: sul naso, acceso entro 150 km dalla traccia |
| SAM dell'est | `[[sam]]` in `militari.toml` | `1s91` (Kub), `1s32` (Krug) | `ReazioneAerea::passo_sam` |
| Centri civili e dell'est | `[[radar]]` in `data/traffico_aereo/rete.toml` | `grs_3100`, `avia_b`, `p37`, `p18`, `p19` | `QuadroRadar` (E4) |

Dalla 0.82.0 i reparti NATO e dalla 0.84.0 le difese amiche hanno i loro radar (§C1.4.2). Che cosa ciascuno fa della
traccia (catene d'ingaggio, centro di Lauda, quadri, scramble) è nell'E4.

### C1.3.11 Il radar di bordo del Prizrak

*Dalla 0.80.0 (regola `radar_080`). Codice: `app/radar_bordo.{hpp,cpp}` (il radar, senza volo e senza disegno), `app/volo_radar_bordo.cpp`
(nel volo: comandi, pagina, HUD, emissione). Dati: `data/radar/prizrak_radar.toml`. Prove: `engine/test/prove_radar_bordo.cpp`.*

Il radar aria-aria del Prizrak, sul modello dell'N010, usa **la stessa equazione calibrata** dei radar del mondo (§C1.3.1, §C1.3.2): il
suo file ha in testa le righe del formato comune e lo legge anche `DatiRadar::carica`. `K_r` viene da 80 km su 3 m² a Pd 0,5 con Pfa
10⁻⁶; la probabilità per passata è quella di Swerling 1; la linea di vista è `Radar::linea_di_vista`; la pioggia è `gamma_pioggia_db_km`
sulla linea, andata e ritorno. Sopra l'equazione ci sono quattro fattori sulla SNR, tutti alla quarta potenza del fattore di portata:

    SNR = K_r · σ / R⁴ · f_coda⁴ · f_basso⁴ · f_guasto⁴ · f_potenza

| Fattore | Vale | Quando |
|---|---|---|
| `f_coda` | 0,5 | il bersaglio si allontana lungo la linea di vista (velocità radiale rispetto al terreno positiva) |
| `f_basso` | da 1 a 0,6 | la linea di vista scende sotto l'orizzonte: 1 a 0°, 0,6 da −2° in giù, in linea retta fra i due |
| `f_guasto` | 0,7 | il radar è «a tratti» |
| `f_potenza` | 1/3 (sulla SNR, non alla quarta) | leva POT.RID |

**La tacca Doppler** è quella del §C2 e del dossier 06 §3.4: se la velocità del bersaglio lungo la linea di vista, rispetto al terreno, è
sotto `v_min_ms` (25 m/s) non c'è eco, a nessuna distanza. A 250 m/s sono ±5,7° attorno al traverso.

**La scansione.** Il settore è largo quanto scelto (20°, 50°, 120°) e alto `(barre − 1) · 2,5° + 3,5°`, attorno al centro della ricerca,
stretto dentro i limiti dell'antenna (±90°, −40°…+56°). Il fascio fa una barra per corsa, avanti e indietro, dal basso in alto, a 60°/s
con 0,15 s a ogni inversione: il quadro dura `barre · (settore / 60 + 0,15)` secondi. Un bersaglio si valuta **quando il fascio gli passa
sopra**: la fase del quadro in cui tocca a lui è `(barra + posizione nella corsa) / barre`. Lì si estrae un numero dal generatore a
contatore (seme della sortita, id del bersaglio, numero del quadro): se è sotto Pd c'è la battuta. Il risultato non dipende dall'ordine
in cui si guardano i bersagli.

**Echi e tracce.** In ОБЗ una battuta è un'eco (`StatoTraccia::cerca`) che vive fino alla fine del quadro dopo. In СНП chi ha due battute
negli ultimi tre quadri apre una traccia (`insegue`); ce ne stanno dieci, e quando sono piene entra solo chi è più pericoloso della meno
pericolosa (il tempo che manca, distanza su velocità d'avvicinamento; chi non si avvicina, per distanza). Una traccia non rivista va in
`memoria`, e con tre quadri vuoti si toglie. La velocità di una traccia viene da due battute. L'errore di misura è fisso per traccia
(150 m e 1° nella scoperta, 10 m e ¼ di grado in РНП), dal seme.

**L'aggancio.** Una richiesta ha una direzione, un raggio e un tempo. Allo scadere prende il bersaglio più vicino alla direzione fra
quelli con SNR almeno `1 / 0,7⁴` volte quella di scoperta (cioè dentro il 70% della portata). Poi, a ogni passo, il bersaglio si tiene se
si vede (SNR di scoperta), se non è nella tacca, se la linea di mira non corre oltre 60°/s. Se no, memoria per 3 s, e poi perso. Dalla
memoria si riprende solo entro un fascio da dove lo si teneva.

**Le portate misurate nel gioco** (dalle prove, su 3 m², a 5000 m):

| Caso | Scoperta | Aggancio |
|---|---|---|
| Incontro, contro il cielo | 80,0 km | 56,0 km |
| In coda | 40,0 km | 28,0 km |
| Incontro, 3° sotto l'orizzonte | 48,0 km | 33,6 km |
| Incontro, potenza ridotta | 60,8 km | 42,6 km |
| Incontro, a tratti | 56,0 km | 39,2 km |
| F-15 (25 m²), incontro | 135,9 km | 95,1 km |

**L'emissione** è nel capitolo C5, §C5.3.6.

**Limiti.** Niente echi falsi; niente cella di risoluzione (due aerei vicini fanno due echi); la tacca vale anche guardando in alto; il
passaggio fra «incontro» e «coda» è un gradino, nascosto dentro la tacca; un F-15 a 136 km è oltre ogni scala del quadro, che arriva a
80 km: l'eco c'è ma sta sul bordo. L'N010 vero aveva modi contro terra che qui non ci sono.

**Dalla 0.81.0 (catalogo D45, regola `aria_aria_081`) la scansione è stabilizzata.** Fino alla 0.80.1 il settore di ricerca era riferito
all'asse dell'aereo: a 10 000 m, col muso 6–7° sopra l'orizzonte, un aereo alla stessa quota stava sotto le quattro barre (±5,5°) e si
perdeva avvicinandosi, e il centro andava abbassato a mano. Ora l'azimut del settore si misura dalla prua, in pianta, e l'elevazione
dall'orizzonte (`angoli_scansione` in `radar_bordo.cpp`): il centro che il pilota comanda è un angolo sopra o sotto l'orizzonte e resta
lì col muso su e in virata. I limiti meccanici dell'antenna restano dall'asse (±90°, −40°…+56°, in `RadarBordo::vede`): quel che esce
da lì non si vede comunque. ВС (la fascia verticale) e l'aggancio restano riferiti all'asse. Col muso quasi verticale la prua non è
definita, e si torna agli angoli dall'asse. Caso di prova: «il radar stabilizzato (D45)» in `prove_aria_aria.cpp`, e la prova del cielo
vero in `prove_radar_d42.cpp`, che non abbassa più il centro.

## C1.4 Parametri

### C1.4.1 Le costanti del modello

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Legge di scoperta | SW1, forma chiusa | — | `pd_sw1`, `radar.cpp:113` | dossier 06 §1.4, §1.5 | [A] formula, [B] la scelta di SW1 ovunque |
| Calibrazione | Pd_rif 0,5, Pfa 10⁻⁶ per tutti | — | `data/radar/*.toml` | dossier 06 §9.2 (interpretazione delle portate pubblicate) | [B] |
| Logica di traccia | 2 su 3 per tutti | — | `m_di_n` | dossier 06 §1.6, dossier 04 §6.1 | [M] |
| Valutazioni dell'inseguitore | 4 al secondo | 1/s | `radar.cpp:645–647` | — | STIMA |
| Pd del secondario | 0,98 | — | `PD_SSR`, `radar.cpp:413` | dossier 23 §6.7 | STIMA |
| Due echi nella stessa cella | 7,5% per giro | — | `PD_DUE_ECHI`, `radar.cpp:566` | dossier 23 §6.14 (5–10%) | STIMA |
| Cella Doppler | 10 | m/s | `CELLA_DOPPLER_MS`, `radar.cpp:530` | — | STIMA |
| Echi falsi | 15–50 m/s, 30–180 s, 70% per giro | — | `radar.cpp:611` | dossier 23 §6.7 | STIMA |
| Errore della battuta | ¼ di fascio, ¼ di cella | — | `radar.cpp:594` | — | STIMA |
| Raggi della bolla | 72, Pd 0,5 | — | `vista_divina.cpp:132` | — | scelta di disegno |

### C1.4.2 La tabella dei radar: calibrazione e scansione

*Da `data/radar/*.toml`, versione 0.72.6, scritta a mano.* `K_r` in dB(m²) è un CALCOLO con `tools/radar/modello.py`. La
confidenza è quella dei commenti dei file: quasi tutto è STIMA, perché le portate pubblicate non dicono la Pd né la σ.

| File | Radar | Banda, f (GHz) | R_rif su σ_rif | K_r (dB) | Tipo, passate/min | Settore | Fascio az | Antenna sul suolo | Cella | SSR | Conf. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `an_mpq50_par` | AN/MPQ-50 PAR (I-HAWK) | UHF, 0,75 | 96 km su 3 m² | 207,3 | rotante, 20 | 360° | 4,1° | 4 m | 500 m | 100 km | [M] portata (Jane's), [B] Pd |
| `an_mpq55_cwar` | AN/MPQ-55 CWAR (I-HAWK) | J (X), 10 | 69 km su 3 m² | 201,6 | rotante, 20 | 360° | 2,0° | 3 m | — (CW) | — | [B] |
| `an_mpq57_hpi` | AN/MPQ-57 HPI (I-HAWK) | J (X), 10 | 99 km su 3 m² | 207,8 | inseguimento | — | 1,7° | 3 m | — (CW) | — | [B] |
| `an_tps43e` | AN/TPS-43E (USAF, 3D) | S, 3,0 | 400 km su 5 m² | 229,9 | rotante, 6 | 360° | 1,1° (el 3,0°) | 8 m | 1000 m | 400 km | STIMA (dossier 04 §1.5) |
| `apy2` | AN/APY-2 (E-3A), PDNES | S, 3,1 | 400 km su 5 m² | 229,9 | rotante, 6 | 360° | 0,9° | in volo, 9150 m | 300 m | 400 km | [M] portata, [B] 5 m² |
| `apg63` | APG-63 (F-15) | X, 9,7 | 150 km su 5 m² | 212,8 | settore, 12 | 120° | 2,5° | sul naso | 150 m | 100 km | STIMA |
| `apq120` | APQ-120 (F-4F) | X, 9,0 | 50 km su 5 m² | 193,7 | settore, 12 | 120° | 3,5° | sul naso | 300 m | 60 km | STIMA [B] |
| `awg12` | AWG-12 (Phantom FGR.2) | X, 9,5 | 75 km su 5 m² | 200,8 | settore, 12 | 120° | 3,0° | sul naso | 150 m | 100 km | STIMA [B] |
| `sapfir23` | Sapfir-23ML (MiG-23) | X, 9,0 | 55 km su 5 m² | 195,4 | settore, 12 | 120° | 3,0° | sul naso | 300 m | 60 km | [B] portata, σ STIMA |
| `rp21` | RP-21 Sapfir-21 (MiG-21) | X, 9,0 | 30 km su 5 m² | 184,9 | settore, 12 | 60° | 4,0° | sul naso | 400 m | 30 km | STIMA |
| `1s91` | 1S91 (2K12 Kub) | G, 8,0 | 60 km su 5 m² | 196,9 | inseguimento | — | 2,0° | 6 m | 150 m | 60 km | STIMA |
| `1s32` | 1S32 (2K11 Krug) | H, 6,5 | 90 km su 5 m² | 204,0 | inseguimento | — | 1,5° | 6 m | 200 m | 80 km | STIMA |
| `p18` | P-18 Terek | VHF, 0,16 | 250 km su 5 m² | 221,7 | rotante, 6 | 360° | 6,0° | 10 m | 2000 m | 200 km | [M] portata, σ STIMA |
| `p19` | P-19 Dunay | UHF, 0,85 | 160 km su 5 m² | 213,9 | rotante, 6 | 360° | 5,0° | 8 m | 1500 m | 150 km | [M] portata, σ STIMA |
| `p37` | P-37 Bar Lock | S, 3,0 | 350 km su 5 m² | 227,5 | rotante, 6 | 360° | 1,0° | 12 m | 1500 m | 300 km | [M] portata, σ STIMA |
| `grs_3100` | GRS 3100 (civile, RFT) | L, 1,3 | 222 km su 8 m² | 217,6 | rotante, 5,1 | 360° | 1,5° | 30 m | 1000 m | 370 km | [M] portata, accoppiata STIMA |
| `avia_b` | AVIA-B (civile, RDT) | S, 2,8 | 220 km su 5 m² | 219,5 | rotante, 5 | 360° | 1,5° | 30 m | 1000 m | 300 km | [M] banda, resto STIMA |

Tutti: Pd_rif 0,5, Pfa 10⁻⁶, M su N 2 su 3. Elaborazione, velocità minima e limiti di elevazione sono nella tabella del
C2 (§C2.4). Le chiavi `potenza_picco_kw`, `guadagno_dbi` e `lobi_laterali_db` servono a chi ascolta (C5), non alla
scoperta.

Dopo la 0.72.6 la cartella ha altri venti file, con lo stesso formato e la stessa calibrazione (Pd_rif 0,5, Pfa 10⁻⁶,
2 su 3), che la tabella non riporta: il radar di bordo del Prizrak, `prizrak_radar` (0.80.0, §C1.3.11); i radar dei
reparti NATO (0.82.0: `an_mpq49_faar`, `an_mpq53` e `an_mpq53_guida` del Patriot, `gepard_mpdr12` e `gepard_tiro`,
`roland_ricerca` e `roland_tiro`, `nike_hipar` e `nike_ttr`); quelli delle difese amiche (0.84.0: `9s18m1`, `9s35`,
`9s86`, `land_roll_ricerca` e `land_roll_tiro`, `rpk2_ricerca` e `rpk2`, `snr75`, `p40`, `prv13`). Chi li usa è
nell'E4; i numeri sono nei file.

### C1.4.3 Che cosa vede ciascuno del Prizrak

CALCOLO con `tools/radar/modello.py` (lo stesso modello del motore): portata a **Pd 0,5 per passaggio**, in spazio libero
(senza orizzonte, terreno, notch e pioggia, che toglie il C2), con la σ del Prizrak pulito nella banda di ciascun radar,
vista alla stessa quota (el 0°) o da sotto (el −60°). Le σ sono quelle del C3.

| Radar | Di fronte (az 0°) | Di fianco (az 75°) | Al traverso esatto (az 90°) | Da sotto (el −60°) |
|---|---|---|---|---|
| PAR | 0,27 m² → 53 km | 2,3 m² → 90 km | 20 m² → 155 km | 1,5 m² → 81 km |
| CWAR | 0,032 → 22 km | 0,55 → 45 km | 14 → 102 km | 0,17 → 34 km |
| HPI | 0,032 → 32 km | 0,55 → 65 km | 14 → 146 km | 0,17 → 49 km |
| TPS-43E | 0,071 → 138 km | 1,0 → 268 km | 17 → 546 km | 0,39 → 211 km |
| APY-2 (E-3) | 0,069 → 137 km | 0,97 → 265 km | 17 → 544 km | 0,38 → 210 km |
| APG-63 | 0,032 → 43 km | 0,55 → 86 km | 14 → 195 km | 0,18 → 65 km |
| AWG-12 | 0,032 → 21 km | 0,55 → 43 km | 14 → 97 km | 0,18 → 33 km |
| APQ-120 | 0,033 → 14 km | 0,55 → 29 km | 14 → 65 km | 0,18 → 22 km |
| Sapfir-23 | 0,033 → 16 km | 0,55 → 32 km | 14 → 71 km | 0,18 → 24 km |
| RP-21 | 0,033 → 9 km | 0,55 → 17 km | 14 → 39 km | 0,18 → 13 km |
| 1S91 | 0,035 → 17 km | 0,55 → 35 km | 14 → 78 km | 0,19 → 27 km |
| 1S32 | 0,039 → 27 km | 0,55 → 52 km | 14 → 117 km | 0,21 → 41 km |
| P-18 | 0,95 → 165 km | 5,3 → 254 km | 31 → 395 km | 5,2 → 253 km |
| P-19 | 0,25 → 75 km | 2,2 → 130 km | 20 → 225 km | 1,3 → 115 km |
| P-37 | 0,071 → 121 km | 1,0 → 234 km | 17 → 478 km | 0,39 → 185 km |
| GRS 3100 | 0,17 → 85 km | 1,7 → 152 km | 17 → 269 km | 0,95 → 130 km |
| AVIA-B | 0,076 → 77 km | 1,05 → 149 km | 17 → 300 km | 0,42 → 118 km |

Al traverso esatto quasi tutti questi radar non vi vedono comunque: è il notch (C2). La colonna dice quanto pesa
sbagliarlo.

### C1.4.4 La verifica del modello

Lo script `tools/radar/verifica.py` legge `data/radar/*.toml`, `data/aerei/prizrak/firma.toml` e
`data/sensori/spo15.toml`, rifà i casi di prova del dossier 06 e stampa atteso, calcolato, scarto, tolleranza ed esito.
Non scrive file. Comando: `python3 -I tools/radar/verifica.py`. Il risultato qui sotto è il suo, così com'è (coi punti
decimali dello script), alla versione 0.72.6:

<!-- generato: verifica_radar -->
```text
Prova                                                             Atteso   Calcolato     Scarto       Toll.  Esito
------------------------------------------------------------------------------------------------------------------

[Formule (dossier 06 §1.4, §1.6, §2.1, §9.6)]
S/N richiesto SW1, Pd 0,5, Pfa 1e-6 (esatto)                     12.8 dB    12.77 dB    -0.0281        ±0.1     OK
S/N richiesto SW1, Pd 0,9, Pfa 1e-6 (esatto)                     21.1 dB    21.14 dB    +0.0436        ±0.1     OK
S/N richiesto SW0, Pd 0,5 (North; Albersheim 11,2)               11.2 dB    11.24 dB    +0.0436        ±0.3     OK
S/N richiesto SW3, Pd 0,9 (Shnidman 17,2)                        17.2 dB     17.3 dB     +0.096        ±0.3     OK
M su N: Pd 0.5, 2 su 3                                               0.5         0.5         +0      ±0.005     OK
M su N: Pd 0.5, 3 su 5                                               0.5         0.5         +0      ±0.005     OK
M su N: Pd 0.7, 2 su 3                                              0.78       0.784     +0.004      ±0.005     OK
M su N: Pd 0.7, 3 su 5                                              0.84      0.8369   -0.00308      ±0.005     OK
M su N: Pd 0.3, 2 su 3                                              0.22       0.216     -0.004      ±0.005     OK
M su N: Pd 0.3, 3 su 5                                              0.16      0.1631   +0.00308      ±0.005     OK
Orizzonte 4/3: antenna 4 m, bersaglio 100 m                      49.5 km    49.46 km      -0.1%         ±1%     OK
Orizzonte 4/3: antenna 4 m, bersaglio 3000 m                      234 km      234 km      +0.0%         ±1%     OK
Orizzonte 4/3: 9000 m, bersaglio 100 m                            432 km    432.4 km      +0.1%         ±1%     OK
PAR calibrato: portata su 3 m² (Jane's)                            96 km       96 km         +0          ±1     OK
PAR calibrato: portata su 2.4 m² (Jane's)                          91 km    90.79 km     -0.209          ±1     OK
PAR calibrato: portata su 1 m² (Jane's)                            73 km    72.94 km    -0.0558          ±1     OK
K_r di AN/TPS-43E: Pd a 400 km su 5 m²                               0.5         0.5         +0      ±0.001     OK
K_r di AN/MPQ-50 PAR: Pd a 96 km su 3 m²                             0.5         0.5         +0      ±0.001     OK
K_r di AN/MPQ-55 CWAR: Pd a 69 km su 3 m²                            0.5         0.5         +0      ±0.001     OK
K_r di AN/MPQ-57 HPI: Pd a 99 km su 3 m²                             0.5         0.5  -1.11e-16      ±0.001     OK

[Firma del Prizrak (dossier 06 §4.4, dossier 01 §7.9)]
RCS a 0.75 GHz, frontale (az 0°, el 0)                           0.27 m²    0.271 m²      +0.4%         ±5%     OK
RCS a 0.75 GHz, laterale (az 75°, el 0)                           2.3 m²    2.323 m²      +1.0%         ±5%     OK
RCS a 0.75 GHz, traverso (az 90°, el 0)                            20 m²    20.19 m²      +0.9%         ±5%     OK
RCS a 3.1 GHz, frontale (az 0°, el 0)                            0.07 m²  0.06871 m²      -1.8%         ±5%     OK
RCS a 3.1 GHz, laterale (az 75°, el 0)                              1 m²    0.968 m²      -3.2%         ±5%     OK
RCS a 3.1 GHz, traverso (az 90°, el 0)                             17 m²    17.14 m²      +0.8%         ±5%     OK
RCS a 5.5 GHz, frontale (az 0°, el 0)                           0.042 m²  0.04246 m²      +1.1%         ±5%     OK
RCS a 5.5 GHz, laterale (az 75°, el 0)                           0.55 m²   0.5483 m²      -0.3%         ±5%     OK
RCS a 5.5 GHz, traverso (az 90°, el 0)                             14 m²    14.13 m²      +0.9%         ±5%     OK
0.15 GHz: da sotto (el −60°) / frontale, «×3–10»                    3–10        5.48             intervallo     OK
3 GHz: da sotto (el −60°) / frontale, «×3–10»                       3–10        5.48             intervallo     OK
10 GHz: da sotto (el −60°) / frontale, «×3–10»                      3–10        5.48             intervallo     OK
S: baie_aperte, az 0° el 0°: fattore                            9.9–10.1          10             intervallo     OK
S: baie_aperte, az 75° el 0°: fattore                           29.7–101        54.8             intervallo     OK
S: baie_aperte, az 0° el -45°: fattore                          29.7–101        54.8             intervallo     OK
S: carrello, az 0° el 0°: fattore                               29.7–101        54.8             intervallo     OK
S: torretta_fuori, az 0° el -45°: fattore                      4.95–5.05           5             intervallo     OK
S: torretta_fuori, az 75° el 0°: fattore                     1.485–1.515         1.5             intervallo     OK

[Caso di prova 1: PAR contro il Prizrak, spazio libero (dossier 06 §9.2)]
PAR: portata frontale, Pd 0,5                                    52.6 km    52.63 km      +0.1%         ±5%     OK
PAR: portata laterale, Pd 0,5                                      90 km    90.05 km      +0.1%         ±5%     OK
PAR: portata traverso, Pd 0,5                                     155 km    154.6 km      -0.2%         ±5%     OK
PAR: Pd per scansione, 100 m, frontale, 15 km                          1      0.9952    -0.0048       ±0.03     OK
PAR: Pd per scansione, 100 m, frontale, 20 km                       0.98      0.9849   +0.00491       ±0.03     OK
PAR: Pd per scansione, 100 m, frontale, 25 km                       0.96      0.9636   +0.00362       ±0.03     OK
PAR: Pd per scansione, 100 m, frontale, 30 km                       0.93      0.9262   -0.00375       ±0.03     OK
PAR: Pd per scansione, 100 m, frontale, 35 km                       0.87      0.8683   -0.00174       ±0.03     OK
PAR: Pd per scansione, 100 m, frontale, 40 km                       0.79      0.7872    -0.0028       ±0.03     OK
PAR: Pd per scansione, 100 m, frontale, 45 km                       0.68      0.6843   +0.00434       ±0.03     OK
PAR: Pd per scansione, 3000 m, frontale, 40 km                      0.79       0.785     -0.005       ±0.03     OK
PAR: Pd per scansione, 3000 m, frontale, 60 km                      0.32      0.3206  +0.000604       ±0.03     OK
PAR: Pd per scansione, 3000 m, frontale, 80 km                      0.05      0.0475    -0.0025       ±0.03     OK
PAR: Pd per scansione, 3000 m, frontale, 100 km                        0    0.003548   +0.00355       ±0.03     OK
PAR: Pd per scansione, 3000 m, frontale, 120 km                        0   0.0002944  +0.000294       ±0.03     OK
PAR: Pd per scansione, 3000 m, frontale, 150 km                        0   2.169e-05  +2.17e-05       ±0.03     OK
PAR: Pd per scansione, 3000 m, laterale, 40 km                      0.97      0.9717   +0.00172       ±0.03     OK
PAR: Pd per scansione, 3000 m, laterale, 60 km                      0.87      0.8666   -0.00337       ±0.03     OK
PAR: Pd per scansione, 3000 m, laterale, 80 km                      0.64       0.643   +0.00303       ±0.03     OK
PAR: Pd per scansione, 3000 m, laterale, 100 km                     0.36      0.3572   -0.00284       ±0.03     OK
PAR: Pd per scansione, 3000 m, laterale, 120 km                     0.14      0.1386   -0.00135       ±0.03     OK
PAR: Pd per scansione, 3000 m, laterale, 150 km                     0.02     0.01835   -0.00165       ±0.03     OK
PAR: Pd per scansione, 3000 m, traverso, 40 km (senza MTI)             1      0.9964    -0.0036       ±0.03     OK
PAR: Pd per scansione, 3000 m, traverso, 60 km (senza MTI)          0.98      0.9828   +0.00283       ±0.03     OK
PAR: Pd per scansione, 3000 m, traverso, 80 km (senza MTI)          0.95      0.9478   -0.00223       ±0.03     OK
PAR: Pd per scansione, 3000 m, traverso, 100 km (senza MTI)         0.88      0.8788   -0.00119       ±0.03     OK
PAR: Pd per scansione, 3000 m, traverso, 120 km (senza MTI)         0.77      0.7679    -0.0021       ±0.03     OK
PAR: Pd per scansione, 3000 m, traverso, 150 km (senza MTI)         0.54       0.535   -0.00501       ±0.03     OK
PAR: traccia 2 su 3 al 90%, frontale, 100 m                        38 km    38.31 km      +0.8%         ±5%     OK
PAR: traccia 2 su 3 al 90%, frontale, 3000 m                       38 km    38.19 km      +0.5%         ±5%     OK
PAR: Pd cumulativa 0,9, frontale, 100 m (orizzonte)                48 km    47.96 km      -0.1%         ±5%     OK
PAR: Pd cumulativa 0,9, frontale, 3000 m                           68 km    67.52 km      -0.7%         ±5%     OK

[CWAR contro il Prizrak (dossier 06 §9.2, §3.4)]
CWAR: portata frontale, Pd 0,5, spazio libero                      22 km    22.11 km      +0.5%         ±5%     OK
CWAR: portata laterale, Pd 0,5, spazio libero                      45 km    45.11 km      +0.3%         ±5%     OK
CWAR: portata frontale a 100 m (orizzonte 48 km)                   22 km    22.11 km      +0.5%         ±5%     OK
CWAR: portata laterale a 100 m (orizzonte 48 km)                   45 km    45.11 km      +0.3%         ±5%     OK
CWAR: semiampiezza del notch a 250 m/s (v_n 15)                     3.4°       3.44°    +0.0398       ±0.05     OK
CWAR: portata in beaming (az 90°, 100 m)                            0 km        0 km         +0          ±0     OK
CWAR: portata in beaming (az 93°, 100 m)                            0 km        0 km         +0          ±0     OK
CWAR: Pd a 10 km in beaming esatto (σ = 14 m²)                         0           0         +0          ±0     OK

[TPS-43E contro il Prizrak, senza terreno (dossier 04 §1.5, dossier 06 §2.1, §9.3)]
TPS-43E: portata frontale, spazio libero                          137 km    137.9 km      +0.7%         ±5%     OK
TPS-43E: portata laterale, spazio libero                          265 km    267.5 km      +0.9%         ±5%     OK
TPS-43E: frontale, 100 m (limita l'orizzonte da 8 m)             52.9 km    52.88 km      -0.0%         ±2%     OK
TPS-43E: laterale, 100 m (orizzonte)                             52.9 km    52.88 km      -0.0%         ±2%     OK
TPS-43E: frontale, 3000 m (§1.5: ~140)                            140 km    137.8 km      -1.5%         ±5%     OK
TPS-43E: laterale, 3000 m (265 > orizzonte 237)                   237 km    237.4 km      +0.2%         ±2%     OK
TPS-43E: portata al traverso esatto (MTI, |v_r| = 0)                0 km        0 km         +0          ±0     OK

[HPI e configurazioni]
HPI: portata frontale (dossier 04 §1.5: ~33 km)                    33 km    31.72 km      -3.9%        ±10%     OK
PAR: portata con baie_aperte, az 0° (R ∝ σ^¼)                   93.54 km    93.59 km      +0.1%         ±5%     OK
PAR: portata con carrello, az 0° (R ∝ σ^¼)                      143.1 km    143.2 km      +0.1%         ±5%     OK
PAR: portata con torretta_fuori, az 75° (R ∝ σ^¼)                99.6 km    99.66 km      +0.1%         ±5%     OK

[Beryoza: quali radar della slice vede (dossier 04 §6.3, dossier 02 §4.1)]
Beryoza vede AN/TPS-43E (3 GHz)                                       no          no                            OK
Beryoza vede AN/MPQ-50 PAR (0.75 GHz)                                 no          no                            OK
Beryoza vede AN/MPQ-55 CWAR (10 GHz)                                  sì          sì                            OK
Beryoza vede AN/MPQ-57 HPI (10 GHz)                                   sì          sì                            OK

[Informazioni, senza esito]
  AN/TPS-43E       K_r =  229.9 dB(m²)   scansione ogni 10 s, un passo di 2500 m a 250 m/s
  AN/MPQ-50 PAR    K_r =  207.3 dB(m²)   scansione ogni 3 s, un passo di 750 m a 250 m/s
  AN/MPQ-55 CWAR   K_r =  201.6 dB(m²)   scansione ogni 3 s, un passo di 750 m a 250 m/s
  AN/MPQ-57 HPI    K_r =  207.8 dB(m²)   scansione ogni 2 s, un passo di 500 m a 250 m/s
  AN/MPQ-50 PAR    cieco a 250 m/s entro ±4.6° dal traverso (mti, v_min 20 m/s)
  AN/TPS-43E       cieco a 250 m/s entro ±4.6° dal traverso (mti, v_min 20 m/s)
  AN/MPQ-55 CWAR   cieco a 250 m/s entro ±3.4° dal traverso (cw, v_min 15 m/s)
  AN/MPQ-57 HPI    cieco a 250 m/s entro ±3.4° dal traverso (cw, v_min 15 m/s)
  CWAR a 94° (fuori dal notch): σ = 1.40 m², portata 48.4 km a 100 m
  CWAR a 95° (fuori dal notch): σ = 0.73 m², portata 48.4 km a 100 m
  CWAR a 100° (fuori dal notch): σ = 0.55 m², portata 45.1 km a 100 m
  Beryoza, portata d'intercettazione (una via, senza orizzonte; G_t di guadagno_dbi, CHIAVE NUOVA):
    AN/TPS-43E       fuori banda
    AN/MPQ-50 PAR    fuori banda
    AN/MPQ-55 CWAR   lobo principale   33.8 km, lobi laterali   1.1 km (S_min -60 dBm); lui vede il Prizrak di fronte a 22.1 km
    AN/MPQ-57 HPI    lobo principale   56.4 km, lobi laterali   1.8 km (S_min -60 dBm); lui vede il Prizrak di fronte a 31.7 km
  Multipath (dossier 06 §2.3) non modellato: righe «terreno» e «mare» del caso 1 non verificate.

93 prove su 93 OK
```
<!-- fine: verifica_radar -->

## C1.5 Cosa si sente in gioco

- **La quarta potenza.** Le distanze cambiano poco con la firma: aprire le baie (σ ×10 di fronte) allunga la portata solo
  di 1,8 volte. Per questo contano più le direzioni (C3) e il terreno (C2) dei decimi di metro quadrato.
- **A sprazzi.** A distanza pari alla portata a Pd 0,5 il radar vi vede un passaggio su due; a 0,62 della portata nove su
  dieci; a una volta e mezza uno su venti. Sulla carta F3 ogni scoperta lascia una **X**: vicino al bordo del cerchio le X
  sono sparse, dentro fitte.
- **La traccia vuole tempo.** Con 2 su 3 un radar lento come il TPS-43E o l'E-3 impiega 20–30 s ad aprirla anche se vi vede
  bene; tre giri senza vedervi (30 s) e la perde. L'HPI, che vi valuta quattro volte al secondo, vi perde in tre quarti
  di secondo: basta un crinale o il notch (C2), e il missile resta senza guida (volume 1, §6.3.1).
- **I cerchi della carta sono ottimisti per voi e pessimisti insieme.** Contano l'aspetto di adesso ma non il terreno e il
  notch: dietro una collina siete al sicuro anche dentro il cerchio; di traverso a un radar Doppler pure. La bolla del
  replay conta tutto (volume 1, §15.2).
- **Lo stesso volo, lo stesso esito.** Con lo stesso seme e gli stessi comandi le estrazioni sono le stesse: un nastro
  rivisto ha le stesse scoperte nello stesso istante.
- **I caccia vedono poco.** Il radar di un caccia NATO dell'epoca vi trova di fronte a 14–43 km, e solo se vi sta davanti
  e alla vostra quota (C2 per la vista in basso). Il guaio sono i radar grandi: TPS-43E, P-37, l'E-3.

## C1.6 Limiti noti

- **Solo Swerling 1.** Il dossier 06 §1.5 propone SW3 vicino ai picchi dei bordi e SW2/SW4 contro i radar ad agilità di
  frequenza; il motore usa SW1 ovunque e non legge `swerling_rif` né `swerling`. Il PAR e il CWAR avrebbero le stesse
  portate a Pd 0,5 (sono calibrati su quella), ma Pd diverse altrove. *Discordanza con il dossier 06 §1.5.*
- **Nessuna perdita variabile salvo la pioggia.** Il dossier 06 §1.9 mette nella SNR il fattore di propagazione F⁴ del
  multipath e le perdite `L_var` di atmosfera e pioggia; il motore ha solo la pioggia (C2). Niente perdita di forma del
  fascio, niente CFAR come soglia adattiva (resta la cella, §C1.3.7), niente operatore umano. *Discordanza con il dossier
  06 §1.9 punti 3 e 4, §1.2 e §1.7.*
- **Il fascio è una linea.** Un passaggio per giro, sempre, anche se il fascio è largo 6° come quello del P-18: non c'è
  integrazione sul numero di impulsi dentro il fascio, che la calibrazione già contiene.
- **La Pd delle portate pubblicate è ignota.** Tutte le calibrazioni leggono la portata pubblicata come Pd 0,5 per
  passaggio con Pfa 10⁻⁶: il dossier 06 §10.1 n. 1 stima che questo sposti i casi di prova del ±15–20% in distanza.
- **Gli illuminatori non cercano.** `giri_min` e `settore_deg` dell'HPI, del 1S91 e del 1S32 non sono usati: l'inseguitore
  valuta solo il bersaglio che gli si indica.
- **La traccia non tiene memoria del moto.** Si chiude dopo N passaggi mancati di fila, anche se la battuta di prima
  diceva dove sareste andati; la previsione la fanno, se la fanno, quadro e catena (E4).
- **La bolla** tiene il bersaglio alla **stessa quota assoluta** in ogni direzione (non la stessa altezza sul suolo),
  guarda il notch a 20 km, ignora il secondario e usa la firma che le si passa invece di `BersaglioRadar::firma`. Per il
  Prizrak quest'ultima cosa non cambia nulla, perché la sua firma è quella che si passa. Nel volo vero la bolla e la stima
  concordano in più del 95% dei casi (prova di `prove_replay.cpp`, §C1.7).
- **Distanze nel piano.** `R` e le elevazioni si calcolano nel piano locale del teatro, non sulla sfera: la curvatura entra
  solo nella linea di vista (C2). A 205 km l'elevazione di un E-3 vista dal Prizrak risulta di 2,5° invece di 1,8° (CALCOLO a mano),
  dentro la stessa riga della firma (C3).
- **`tools/radar/README.md` è indietro rispetto al codice in due punti.** Dice ancora che il motore
  interpola la firma linearmente in azimut (è Catmull-Rom dal nodo 4) e che non ci sono perdite variabili (c'è la pioggia
  dal nodo 39). Vale il codice.
- **L'E-3 vola a 9150 m** (`data/sensori/awacs.toml`, `awacs.hpp:18`); il caso di prova del dossier 06 §9.3 lo mette a
  9000 m. L'orizzonte cambia di pochi km (432 → 436 km per un bersaglio a 100 m, CALCOLO a mano).

## C1.7 Casi di prova

**`engine/test/prove_radar.cpp`**
- «radar: calibrazione e Swerling 1 (dossier 06 §1.9)»: `Pd(SNR_req(0,5)) = 0,5` e `Pd(SNR_req(0,9)) = 0,9`; il PAR di
  prova (96 km su 3 m²) ha portata a Pd 0,5 di **52,6 km** su 0,27 m², **90,0 km** su 2,3 m², **155 km** su 20 m², entro
  l'1%: il caso di prova 1 del dossier 06 §9.2.
- «radar rotante: scoperta, notch Doppler e traccia M su N, deterministici»: un bersaglio a 20 km e 3000 m sopra il
  terreno, σ 1 m², 30 s col PAR a 20 giri/min: **10 passaggi**; in avvicinamento radiale a 250 m/s la traccia si apre; di
  traverso ogni passaggio è nel notch e la traccia non si apre; due corse con lo stesso seme hanno la stessa impronta.

**Esempio svolto a mano** (le formule di §C1.3.1–C1.3.2). PAR contro il Prizrak di fronte, 0,27 m², a 40 km:
SNR = 18,93 · (52,63 / 40)⁴ = 18,93 · 3,00 = 56,7; Pd = 10⁻⁶^(1/57,7) = e^(−13,82/57,7) = **0,79**. È la riga «PAR: Pd per
scansione, 100 m, frontale, 40 km» della verifica (0,7872).

**`engine/test/prove_awacs.cpp`**
- «E-3: il radar del dossier 06 §9.3 contro il Prizrak a 100 m: di fronte no, di fianco fuori dal notch sì, al traverso
  preciso no»: APY-2 a 9150 m sopra 50,70° N 8,10° E, Prizrak a 100 m sul suolo a 50,70° N 11,00° E, 250 m/s, a circa
  **205 km**. Di fronte (prua 270°) σ 0,069 m², **Pd < 0,2**; di sbieco (prua 20°, l'E-3 a 110° dal muso) σ 0,97 m²,
  **Pd > 0,5** e fuori dal notch; al traverso (prua 0°) nel notch, **Pd = 0**; a 3° dal traverso ancora nel notch, a 4° no.
  A mano: K_r · σ / R⁴ = 18,93 · (400/205)⁴ · σ/5 = 54,9 · σ; di fronte SNR 3,79 → Pd **0,06**; di sbieco SNR 53,2 →
  Pd **0,78**: i numeri del README del motore, nodo 72.
- «E-3: in crisi l'orbita c'è giorno e notte e il Prizrak di sbieco è in traccia; spento per i nastri di prima»: tensione 1,
  ore 3, Prizrak a 300 m e 20° fuori dal traverso dell'E-3: in 90 s almeno un E-3 lo ha in traccia, a 9150 m; con
  `RegoleVolo::awacs` spenta non c'è nessun E-3.

**`engine/test/prove_quadro_radar.cpp`** (il radar di prova: banda S, 400 km su 5 m², 6 giri/min, MTI 15 m/s)
- «quadro radar: chi vola dentro la cella di un aereo di linea non ha un'eco sua, chi sta fuori sì»: un bersaglio da
  0,3 m² con un 737 (15 m²) a 20 km ha più di 60 battute in 20 minuti e nessuna nascosta; con il 737 nella stessa cella
  (200 m e 300 m di scarto) più di 40 nascoste e meno di un quinto delle battute; a onda continua lo stesso vettore lo
  nasconde anche a 40 km di distanza, 50 m/s in più lo separano.
- «quadro radar: i bersagli lontani non cambiano le estrazioni del Prizrak»: venti 747 in più lasciano identica la
  sequenza delle scoperte del Prizrak (§C1.3.4).
- «quadro radar: chi risponde al secondario si vede oltre la portata e di traverso, chi non risponde no»: primario corto
  (50 km), bersagli a 100 km: chi risponde è in traccia, anche fermo (velocità radiale nulla), chi non risponde no.

**`engine/test/prove_replay.cpp`**
- «radar: la stima è il passaggio vero, senza estrazioni; la bolla ha lobi, notch e terreno»: σ costante 1 m² e radar
  calibrato su 100 km: la bolla è a **100 km** a est e a ovest (entro l'1%), vuota e `notch` a nord e a sud per un
  bersaglio che va verso est; sul bordo la stima dà **Pd 0,5**; con σ ×4 il raggio cresce di **√2**; a 150 m l'orizzonte
  taglia la bolla (visibile al 97% del raggio, non al 103%); stima e bolla non cambiano l'impronta del radar; un radar a
  settore di 90° vede solo il suo settore.
- «radar: la bolla rispetta i limiti di elevazione, sopra e sotto il radar»: a 5 km di quota il cono di silenzio di un
  radar con `el_max` 30° comincia a (5000 − z) / tan 30° (più di 8 km); un radar su un crinale a 1000 m non vede un
  bersaglio a 500 m entro 500 / tan 1° = 28,6 km, poi sì; un bersaglio a 2 m sotto l'orizzonte di un radar a 300 m dà una
  bolla vuota.
- «replay: sul volo vero la bolla dice le stesse cose della stima, a ogni radar»: su un volo registrato, più di 200
  confronti, bolla e stima concordano in più del 95%.

**`engine/test/prove_militari.cpp`**
- «caccia: gli F-4 d'allarme coi loro radar (0.72.6): APQ-120 senza vista in basso per la Luftwaffe, AWG-12 Doppler per
  la RAF; per i nastri di prima l'APG-63»: Neuburg e Wittmund hanno `apq120`, Wildenrath `awg12`, Bitburg `apg63`; con
  `radar_veri` spento tutti `apg63`; l'APQ-120 ha `el_min` > −5° ed elaborazione `nessuna`, l'AWG-12 `el_min` ≤ −30° e `pd`,
  e portata minore (C2).

**`tools/radar/verifica.py`**: 93 prove su 93 alla 0.72.6 (§C1.4.4).

## C1.8 Fonti

- Dossier 06 §1.1–§1.9 (equazione, SNR richiesta, Swerling, M su N, versione per il gioco), §9.1 (determinismo), §9.2 e
  §9.3 (casi di prova 1 e 2), §10.1 (lacune).
- Dossier 04 §1.5, §2.3, §3.1, §3.3, §6.1, §6.4 (radar NATO); dossier 13 §4.2 e §5 (radar dell'est); dossier 23 §1.6,
  §3.16, §6.5–§6.7, §6.14 (radar civili, secondario, cella, echi falsi); dossier 11 (F-4F e Phantom FGR.2); dossier 02 §3.3
  (Sapfir-23).
- Codice: `engine/nucleo/src/radar.cpp`, `engine/nucleo/include/nucleo/radar.hpp`; `engine/app/difesa.cpp`,
  `caccia.cpp`, `volo_awacs.cpp`, `volo_mfd.cpp`, `vista_divina.cpp`, `regole.hpp`.
- Dati: `data/radar/*.toml` (formato in `data/radar/FORMATO.md`), `data/scenari/slice_fulda.toml`,
  `data/sensori/awacs.toml`, `data/traffico_aereo/militari.toml` e `rete.toml`.
- Strumenti: `tools/radar/README.md`, `modello.py`, `verifica.py`. Nel motore: `engine/README.md`, nodi 4, 8, 49, 50, 72 e
  correzione 0.72.6.
