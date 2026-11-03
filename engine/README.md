# Motore di «Prizrak»

C++20 + SDL3, CMake. Struttura e piattaforma riprese da melchior-688 (per copia, non come dipendenza).
Stato al 3/11/2026: **nodo 1**, le fondamenta e un banco di prova.

## Struttura

| Parte | Cartella | Contenuto | Dipende da |
|---|---|---|---|
| nucleo | `nucleo/` | orologio a passo fisso (1/60 s), generatore casuale deterministico, brandeggio della torretta da tutte le sorgenti (concept 02 §4.5), meccanica della torretta (limiti, velocità, accelerazione, campi) | — |
| grafica | `grafica/` | tela 640×480 a 256 colori indicizzati, palette e colormap della guida di stile, caratteri FNT2, istantanee BMP | nucleo |
| scene | `app/banco_prova.*` | il banco di prova: immagine TV ambra della torretta su un terreno procedurale, indicatore del brandeggio, diagnostica | grafica |
| piattaforma | `piattaforma/` | finestra SDL3 (nitida a multipli interi o sharp bilinear), ingressi: tastiere per dispositivo, tastierino per codice di scansione, mouse a sfera e a leva, gamepad, joystick | scene, SDL3 |
| app | `app/main.cpp` | l'eseguibile `prizrak` | tutto |
| prove | `test/` | doctest: orologio, casuale, brandeggio, torretta, palette, caratteri, tela, determinismo della scena | scene |

Il nucleo non conosce né la grafica né SDL. La simulazione avanza a passo fisso e il disegno usa lo stato
interpolato tra due passi: animazione fluida al ritmo dello schermo, risultato deterministico. Il replay registrerà
il comando di brandeggio quantizzato (`Brandeggio::quantizza`), non i dispositivi.

## Compilazione (senza sudo)

Niente è installato nel sistema; tutto sta in `tools/deps/` (fuori da git):
- **CMake 3.31.6** in `tools/deps/cmake`, **Ninja** in `tools/deps/ninja` (copiati dal venv di melchior-688; in
  alternativa `pip install cmake==3.31.6 ninja==1.11.1.4` in un venv e si copiano i binari);
- **SDL3 3.2.10** dai pacchetti Debian estratti: `apt-get download libsdl3-0=3.2.10+ds-1 libsdl3-dev=3.2.10+ds-1
  libsndio7.0` in `tools/deps/deb`, poi `dpkg -x <pacchetto> tools/deps/sysroot`;
- **doctest 2.4.11** e **toml++ 3.4.0** (header singoli, licenza MIT) in `terzi/`.

```bash
engine/costruisci.sh
```

Configura, compila e lancia le prove; `--pulito` riparte da zero.

## Uso

```bash
engine/build/prizrak
```

```bash
engine/build/prizrak --istantanea istantanee/banco.bmp
```

La seconda forma non apre la finestra: tre secondi di brandeggio di prova, poi l'istantanea.

| Comando | Effetto |
|---|---|
| tastierino `8` `2` `4` `6`, diagonali `7` `9` `1` `3` | brandeggio: tocco = passo di 1/16 di campo, tenuto = velocità in rampa |
| tastierino `+` / `−`, tastiera `Z` | campo più stretto / più largo; `Z` in ciclo |
| tastierino `0`, Maiuscolo | lento (× 0,25) |
| tastierino `.`, tastiera `A` | asservire al bersaglio (il sito di prova) |
| frecce | brandeggio, come il tastierino |
| mouse: sinistro tenuto sull'immagine | a sfera: si trascina il terreno |
| mouse: destro tenuto | a leva: lo scarto dal punto di pressione è la deflessione |
| gamepad | levetta destra = asse analogico; croce = come il tastierino; dorsali = campo; grilletto sinistro = lento; Y = asservire |
| joystick | cappello = come il tastierino; gli assi si leggono nella diagnostica (la mappa degli assi arriva col file dei comandi) |
| F10 / F12 / Esc | uscita nitida o sharp bilinear / istantanea in `istantanee/` / esce |

La diagnostica in basso dice quante tastiere vede il sistema e da quale è arrivato l'ultimo tasto del tastierino:
serve a sapere se un tastierino USB dedicato si distingue da quello della tastiera (concept 02 §4.5).

## Dati

Dalla guida di stile, con `python3 -I tools/stile/esporta_motore.py .`:

| File | Formato |
|---|---|
| `data/stile/palette_<variante>.pal` | 768 byte RGB a 8 bit |
| `data/stile/luce.cmap`, `nebbia_<variante>.cmap` | livelli × 256 byte (luce 32, nebbia 16) |
| `data/stile/caratteri/<nome>.fnt` | `FNT2` (formato in `tools/stile/esporta_motore.py`) |
