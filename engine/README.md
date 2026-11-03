# Motore di «Prizrak»

C++20 + SDL3, CMake. Struttura e piattaforma riprese da melchior-688 (per copia, non come dipendenza).
Stato al 3/11/2026: **nodo 4**. Ci sono:
- il file dei comandi;
- il terreno vero di Fulda e la resa 3D software;
- il Prizrak che vola col modello a 6 gradi di libertà, il fly-by-wire, l'autopilota, l'HUD e la torretta stabilizzata
  sul terreno;
- la difesa aerea della slice: radar, firma, catena d'ingaggio dell'I-HAWK, Beryoza, oggetti 3D, carta di controllo.

## Struttura

| Parte | Cartella | Contenuto | Dipende da |
|---|---|---|---|
| nucleo | `nucleo/` | orologio a passo fisso (1/60 s), generatore casuale deterministico, brandeggio della torretta da tutte le sorgenti (concept 02 §4.5), meccanica della torretta (limiti, velocità, accelerazione, campi), terreno (griglia di quote e classi del suolo, file di `tools/terreno`, o procedurale), **modello di volo** (`volo.hpp`) | toml++ |
| grafica | `grafica/` | tela 640×480 a 256 colori indicizzati, palette e colormap della guida di stile, caratteri FNT2, istantanee BMP, camera prospettica, **resa del terreno** | nucleo |
| scene | `app/scena.hpp`, `banco_prova.*`, `volo_prova.*` | il banco di prova della torretta (F1) e il volo sul terreno di Fulda (F2): il Prizrak col modello di volo, HUD, torretta stabilizzata | grafica |
| piattaforma | `piattaforma/` | finestra SDL3 (nitida a multipli interi o sharp bilinear); **file dei comandi**; ingressi tradotti in azioni: tastiere per dispositivo, tasti per codice di scansione, mouse a sfera e a leva, gamepad, joystick | scene, SDL3, toml++ |
| app | `app/main.cpp` | l'eseguibile `prizrak` | tutto |
| prove | `test/` | doctest (41): orologio, casuale, brandeggio, torretta, palette, caratteri, tela, comandi, terreno, resa, ISA, volo, limitatori, autopilota, motori, torretta stabilizzata, radar (calibrazione, orizzonte, notch, M su N), catena d'ingaggio e Beryoza, scenario di Fulda, determinismo | scene, piattaforma |

Il nucleo non conosce né la grafica né SDL. La simulazione avanza a passo fisso e il disegno usa lo stato
interpolato tra due passi: animazione fluida al ritmo dello schermo, risultato deterministico. Il replay registrerà
il comando di brandeggio quantizzato (`Brandeggio::quantizza`), non i dispositivi.

### Il modello di volo

È nel nucleo (`volo.hpp`, `volo.cpp`) e segue il dossier 09:
- **Corpo rigido:** assi corpo con quaternione, RK4 a sotto-passi di 1/120 s (due per passo), atmosfera ISA fino a
  20 km, posizione nel piano locale del terreno.
- **Aerodinamica:** coefficienti a somma di contributi (CL di Polhamus con il fattore di Mach, polare con K che cresce
  oltre CL 0,55 e K supersonico di Raymer, resistenza d'onda, Cm instabile in subsonico e stabile in supersonico,
  derivate laterali con la stabilità direzionale che cala ad alto α).
- **Motori:** due motori con dinamica dei giri, ritardo e salita del postbruciatore, lapse in quota e Mach, consumi
  di Mattingly; massa e inerzie seguono il carburante.
- **Fly-by-wire SDU-6S:**
  - beccheggio a comando di g con un anello interno sulla velocità di beccheggio;
  - integrale condizionato con anti-windup;
  - limitatore di α come tetto alla velocità di beccheggio;
  - guadagni che scalano con la pressione dinamica;
  - rollio a comando di velocità, smorzatore d'imbardata e coordinazione;
  - attuatori del primo ordine con velocità limitata.
- **Autopilota SAU-6S:** ritorno all'orizzonte e quota barometrica; la cloche lo scollega.
- **Dati:** in `data/aerei/prizrak/`. `aereo.toml` contiene aerodinamica, masse, motore e prestazioni attese; lo
  controlla `tools/volo/prestazioni.py`. `comandi_volo.toml` contiene leggi, guadagni e limiti.
- **Determinismo:** si compila con `-ffp-contract=off`, come chiede il dossier 09 §1.3.

La torretta nel volo è **stabilizzata sul terreno**: lasciato il comando, si aggancia il punto del terreno sulla linea
di mira e la torretta lo insegue mentre l'aereo vola e vira (sull'MFD «TV · STAB» e la distanza).

### Il nemico che vede (nodo 4)

- **Radar** (`nucleo/radar.*`), modello comune del dossier 06 §1.9:
  - costante calibrata su una portata di riferimento, SNR ∝ σ/R⁴, Pd di Swerling 1 a ogni passaggio del fascio;
  - orizzonte e mascheramento del terreno con la Terra di raggio 4/3;
  - notch Doppler per i radar MTI, Doppler e CW;
  - traccia con la logica M su N;
  - estrazioni da un generatore a contatore (seme, radar, bersaglio, scansione), quindi deterministiche;
  - formule uguali a `tools/radar/` (README), che le verifica sui casi di prova del dossier.
- **Firma del Prizrak** (`data/aerei/prizrak/firma.toml`):
  - per banda, azimut ed elevazione (Catmull-Rom in azimut, interpolazione in dB e log f tra le bande);
  - picchi a ±48°, ±90° e ±132°;
  - configurazioni (torretta fuori, baie aperte).
- **Difesa della slice** (`app/difesa.*`, `data/scenari/slice_fulda.toml`):
  - siti (`data/siti/`) e modelli (`data/modelli/`) di una batteria I-HAWK PIP II e di un TPS-43E, posati sul terreno;
  - radar ai ruoli;
  - catena d'ingaggio dell'I-HAWK coi tempi del dossier 04: scoperta, valutazione, acquisizione dell'HPI, aggancio,
    pronta al lancio. I missili arrivano col nodo 5.
- **SPO-15 «Beryoza»** (`data/sensori/spo15.toml`):
  - banda 4,4–10 GHz;
  - potenza ricevuta dal lobo principale o dai lobi laterali, soglie per impulsi e per CW;
  - precisione d'azimut per settore;
  - spie, aggancio, scala di potenza e lettere.
- **Oggetti 3D:** a facce piatte nello z-buffer del terreno, con le parti mobili (antenne rotanti, brandeggio
  dell'HPI).
- **Torretta:** esce e rientra in 4 s (`T`), e fuori aumenta la firma.
- **Carta di controllo** (F3):
  - suolo e curve di livello;
  - portate a Pd 0,5 nell'aspetto attuale;
  - scia e punti di scoperta.

### La resa del terreno

È il «Gouraud a retino con texture leggera» della tavola 5, portato da `tools/stile/raster3d.py` e
`tavola5_terreno.py`.
- **Triangoli e z-buffer:** triangoli della griglia, z-buffer, attributi corretti in prospettiva.
- **Colore di ogni pixel:**
  - la classe del suolo letta con uno scarto di mezza cella, così i bordi sono irregolari e non quadrati;
  - la grana dei campi (70 × 220 m) e delle chiome (30 m);
  - luce e foschia dalle colormap a 32 e 16 livelli col retino Bayer 4×4.
- **Cielo:** a fasce secondo l'elevazione, anche col rollio.
- **Dettaglio e crepe:** blocchi da 32 celle; il passo cresce con la distanza finché una cella resta sotto 10 pixel. «Gonne» verticali ai bordi dei blocchi coprono le crepe tra passi diversi.
- **Volo basso:** il ritaglio sul piano vicino (1 m) permette di volare bassi senza buchi.
- **Parallelismo:** la vista si divide in fasce orizzontali disegnate in parallelo; ogni fascia ha il suo frustum e scarta da sola i blocchi che non la toccano.

Con l'aereo inclinato oltre 45° le fasce diventano verticali. Tempi sul banco (Xeon E5-2696 v2, 24 thread): il volo,
cioè vista dal muso 640×236 con l'HUD più torretta 256×192, si disegna in 12–18 ms secondo l'assetto, con
25 000–50 000 triangoli.

## Compilazione (senza sudo)

Niente è installato nel sistema; tutto sta in `tools/deps/` (fuori da git):
- **CMake 3.31.6** in `tools/deps/cmake`, **Ninja** in `tools/deps/ninja`. Sono copiati dal venv di melchior-688; in
  alternativa si installano con `pip install cmake==3.31.6 ninja==1.11.1.4` in un venv e si copiano i binari;
- **SDL3 3.2.10** dai pacchetti Debian estratti:
  1. `apt-get download libsdl3-0=3.2.10+ds-1 libsdl3-dev=3.2.10+ds-1 libsndio7.0` in `tools/deps/deb`;
  2. `dpkg -x <pacchetto> tools/deps/sysroot` per ciascun pacchetto;
- **doctest 2.4.11** e **toml++ 3.4.0** (header singoli, licenza MIT) in `terzi/`.

```bash
engine/costruisci.sh
```

Configura, compila e lancia le prove; `--pulito` riparte da zero.

## Uso

```bash
engine/build/prizrak
```

Si apre sul volo; F1 passa al banco di prova della torretta, F2 torna al volo. Senza finestra:

```bash
engine/build/prizrak --istantanea istantanee/banco.bmp
```

```bash
engine/build/prizrak --istantanea-volo istantanee/volo.bmp 20
```

```bash
engine/build/prizrak --da 50.1635,10.0742,120,45 --istantanea-volo istantanee/batteria.bmp 6
```

- La prima forma fa tre secondi di brandeggio sul banco, poi salva l'istantanea.
- La seconda simula i secondi indicati di volo (una virata a destra con una tirata e la torretta spostata e lasciata),
  salva l'istantanea e misura il tempo medio di disegno su 60 fotogrammi.

### Comandi

Si cambiano in `data/comandi/comandi.toml`, commentato. Sono letti per codice di scansione con i nomi di SDL3, quindi
valgono con num lock acceso o spento e con qualunque disposizione della tastiera. Ci sono anche:
- le tastiere dedicate, riconosciute da una parte del nome: il tastierino USB come pannello della torretta, se il
  sistema lo distingue;
- gli assi, il cappello e i pulsanti dei joystick, per nome del dispositivo;
- le levette e i pulsanti dei gamepad;
- le regolazioni del brandeggio.

Se il file manca valgono i predefiniti, uguali al file; un file sbagliato ferma il programma e dice la riga e il nome
sbagliato.

| Predefinito | Effetto |
|---|---|
| frecce; `,` `.`; `=` `-`; `Tab` | volo: cloche (↑ spinge), pedaliera, manetta, postbruciatore |
| `H`, `Q`, `R` | autopilota: ritorno all'orizzonte, quota barometrica; ripartire dopo lo schianto |
| tastierino `8` `2` `4` `6`, diagonali `7` `9` `1` `3` | brandeggio: tocco = passo di 1/16 di campo, tenuto = velocità in rampa |
| tastierino `+` / `−`, tastiera `Z` | campo più stretto / più largo; `Z` in ciclo |
| tastierino `0`, Maiuscolo | lento (× 0,25) |
| tastierino `.`, tastiera `A` | asservire |
| tastierino `5`, `Invio`, `/`, `*`; `T`, `K` | aggancio, laser, canale, scatto, torretta: per ora solo mostrati in diagnostica |
| mouse: sinistro tenuto sull'immagine della torretta | a sfera: si trascina il terreno |
| mouse: destro tenuto | a leva: lo scarto dal punto di pressione è la deflessione |
| gamepad | levetta sinistra = cloche, destra = torretta; grilletti = pedaliera; croce su e giù = manetta, a sinistra e a destra = campo; dorsale destro = postbruciatore, sinistro = lento; Back orizzonte, Start quota; Y asservire, A aggancio, B laser, X scatto |
| joystick | assi 0 e 1 = cloche; pedaliera, manetta e brandeggio si assegnano nel file (`asse_pedaliera`, `asse_manetta`, `asse_x`, `asse_y`) leggendo l'indice nella diagnostica del banco; cappello = come il tastierino |
| `T` / F3 | torretta fuori o dentro / carta di controllo |
| F1 / F2 / F10 / F12 / Esc | banco / volo / uscita nitida o sharp bilinear / istantanea in `istantanee/` / esce |

La diagnostica del banco (F1) dice quante tastiere vede il sistema e da quale è arrivato l'ultimo tasto del
tastierino, mostra i valori di tutti gli assi dei joystick e l'ultimo comando con il dispositivo che l'ha dato.

## Dati

| File | Formato | Da |
|---|---|---|
| `data/stile/palette_<variante>.pal` | 768 byte RGB a 8 bit | `tools/stile/esporta_motore.py` |
| `data/stile/luce.cmap`, `nebbia_<variante>.cmap` | livelli × 256 byte (luce 32, nebbia 16) | idem |
| `data/stile/caratteri/<nome>.fnt` | `FNT2` (formato in `tools/stile/esporta_motore.py`) | idem |
| `data/comandi/comandi.toml` | TOML commentato | a mano |
| `data/aerei/prizrak/aereo.toml` | aerodinamica, masse, motore, prestazioni attese | dossier 09, tarato con `tools/volo/prestazioni.py` |
| `data/aerei/prizrak/comandi_volo.toml` | leggi del fly-by-wire e del SAU | dossier 09 §3, tarato sulle prove del motore |
| `data/aerei/prizrak/firma.toml`, `data/radar/*.toml`, `data/sensori/spo15.toml` | firma, radar, avvisatore (formato in `data/radar/FORMATO.md`) | `tools/radar/` (93 prove sui casi del dossier 06) |
| `data/modelli/*.toml`, `data/siti/*.toml` | modelli a facce piatte e piante dei siti (formato in `data/modelli/FORMATO.md`) | `tools/modelli/` |
| `data/scenari/slice_fulda.toml` | siti, radar ai ruoli, tempi della catena | a mano, dossier 04 e 08 |
| `data/terreno/fulda/quote.ter`, `suolo.ter`, `terreno.toml` | `TER1` e `SUO1` (formato in `tools/terreno/README.md`), griglia 1334 × 1360 da 90 m | `tools/terreno/costruisci_fulda.py` |
