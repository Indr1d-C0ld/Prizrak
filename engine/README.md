# Motore di «Prizrak»

C++20 + SDL3, CMake. Struttura e piattaforma riprese da melchior-688 (per copia, non come dipendenza).
Stato al 3/11/2026: **nodo 2**. Ci sono il file dei comandi, il terreno vero di Fulda e la resa 3D software.

## Struttura

| Parte | Cartella | Contenuto | Dipende da |
|---|---|---|---|
| nucleo | `nucleo/` | orologio a passo fisso (1/60 s), generatore casuale deterministico, brandeggio della torretta da tutte le sorgenti (concept 02 §4.5), meccanica della torretta (limiti, velocità, accelerazione, campi), terreno (griglia di quote e classi del suolo, file di `tools/terreno`, o procedurale) | — |
| grafica | `grafica/` | tela 640×480 a 256 colori indicizzati, palette e colormap della guida di stile, caratteri FNT2, istantanee BMP, camera prospettica, **resa del terreno** | nucleo |
| scene | `app/scena.hpp`, `banco_prova.*`, `volo_prova.*` | il banco di prova della torretta (F1) e il volo di prova sul terreno di Fulda (F2) | grafica |
| piattaforma | `piattaforma/` | finestra SDL3 (nitida a multipli interi o sharp bilinear); **file dei comandi**; ingressi tradotti in azioni: tastiere per dispositivo, tasti per codice di scansione, mouse a sfera e a leva, gamepad, joystick | scene, SDL3, toml++ |
| app | `app/main.cpp` | l'eseguibile `prizrak` | tutto |
| prove | `test/` | doctest: orologio, casuale, brandeggio, torretta, palette, caratteri, tela, comandi, terreno, resa, determinismo | scene, piattaforma |

Il nucleo non conosce né la grafica né SDL. La simulazione avanza a passo fisso e il disegno usa lo stato
interpolato tra due passi: animazione fluida al ritmo dello schermo, risultato deterministico. Il replay registrerà
il comando di brandeggio quantizzato (`Brandeggio::quantizza`), non i dispositivi.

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

Tempi sul banco (Xeon E5-2696 v2, 24 thread): il volo di prova, cioè vista dal muso 640×236 più torretta 256×192, si
disegna in circa 13 ms, con circa 47 000 triangoli.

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

Si apre sul volo di prova; F1 passa al banco di prova della torretta, F2 torna al volo. Senza finestra:

```bash
engine/build/prizrak --istantanea istantanee/banco.bmp
```

```bash
engine/build/prizrak --istantanea-volo istantanee/volo.bmp 20
```

- La prima forma fa tre secondi di brandeggio sul banco, poi salva l'istantanea.
- La seconda simula 20 secondi di volo, salva l'istantanea e misura il tempo medio di disegno su 60 fotogrammi.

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
| tastierino `8` `2` `4` `6`, diagonali `7` `9` `1` `3`; frecce | brandeggio: tocco = passo di 1/16 di campo, tenuto = velocità in rampa |
| tastierino `+` / `−`, tastiera `Z` | campo più stretto / più largo; `Z` in ciclo |
| tastierino `0`, Maiuscolo | lento (× 0,25) |
| tastierino `.`, tastiera `A` | asservire |
| tastierino `5`, `Invio`, `/`, `*`; `T`, `K` | aggancio, laser, canale, scatto, torretta: per ora solo mostrati in diagnostica |
| mouse: sinistro tenuto sull'immagine della torretta | a sfera: si trascina il terreno |
| mouse: destro tenuto | a leva: lo scarto dal punto di pressione è la deflessione |
| gamepad | levetta destra = asse analogico; croce = come il tastierino; dorsali = campo; grilletto sinistro = lento; Y asservire, A aggancio, B laser, X scatto |
| joystick | cappello = come il tastierino; gli assi del brandeggio si assegnano nel file (`asse_x`, `asse_y`), leggendo l'indice nella diagnostica del banco |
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
| `data/terreno/fulda/quote.ter`, `suolo.ter`, `terreno.toml` | `TER1` e `SUO1` (formato in `tools/terreno/README.md`), griglia 1334 × 1360 da 90 m | `tools/terreno/costruisci_fulda.py` |
