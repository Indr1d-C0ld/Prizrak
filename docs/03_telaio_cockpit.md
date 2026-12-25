# Telaio strutturale del cockpit

Stato al 30/10/2026. Il telaio è la struttura su cui si costruisce tutto l'abitacolo del Prizrak: cosa c'è, dove sta,
a quale dato del simulatore è legato, in quale vista dello schermo compare. Sta in un solo file dati,
`data/cockpit/prizrak.toml`, letto sia dalle tavole sia, in futuro, dal motore: un pannello si disegna una volta e si
mostra uguale in ogni vista.

Tavole: `tavole/telaio/t1_pianta_prospetto.png` (abitacolo in pianta e pannello frontale in prospetto, in stile
cianografia) e `tavole/telaio/t2_viste.png` (le viste dello schermo con le loro zone, in scala 1:6). Dalla 1.8.0 (nodo 112) lo schermo è
960×540; F3, F6, F7, F8 e F9 l'hanno riempito alla 1.11.0 (nodo 113). Il piano delle zone, un'immagine per vista:
`python3 tools/stile/zone_cockpit.py <cartella>`. Le tavole si rigenerano con:

```bash
python3 -I tools/stile/tavole.py /home/randolph/Claude/melchior-f19_f117 telaio
```

## 1. Principi

1. **Un pannello, un disegno.** Ogni zona di una vista rimanda a un pannello del file dati; lo stesso pannello compare
   identico nella vista frontale e nel pannello completo.
2. **Tre cose sempre visibili** nelle viste interne: dove sto andando, chi mi vede, cosa ho armato (dossier 10 §4.6).
   In pratica SPO-15, Ekran, velocità, quota, carburante e arma scelta.
3. **Monoposto**: il pilota fa il lavoro di due. I comandi che si usano in attacco stanno su cloche e manette
   (§3); le console servono prima del decollo, in crociera e nelle emergenze.
4. **Ogni emettitore ha il suo interruttore** (radar, inseguimento del terreno, radioaltimetro, Doppler, IFF,
   disturbatore): il campo `emette = true` nel file dati li segna, e la firma li conta (dossier 02 §6.6).
5. **Tasti F1–F9 per le viste**, come in F-19; il clic su una zona la porta in primo piano.

## 2. L'abitacolo fisico

In pianta (millimetri, il pilota guarda in avanti): pannello frontale largo 820 mm; console laterali di 170 mm per
910; seggiolino K-36DM; cloche al centro; manette sulla console sinistra; pedaliera. In prospetto il pannello frontale
ha due piani:

- **in alto** (quello della vista frontale): strumenti di volo, MFD sinistro verde, MFD destro ambra, minacce e firma
  sul pannello turchese più vecchio;
- **in basso** (visibile guardando in basso): armamento e carrello, carburante e antincendio, strumenti di riserva. Dalla 1.11.0 giri, temperature, olio
  e idraulica si leggono solo in alto, nella colonna dei motori: in alto si legge, in basso si comanda.

Sopra stanno la **palpebra** con l'Ekran e le spie generali, l'**HUD** con il vetro combinatore e l'arco del
tettuccio.

## 3. Pannelli e comandi

| Pannello | Contenuto | Note |
|---|---|---|
| Palpebra | Ekran, quadrante del punto di rotta, spie PERICOLO e ATTENZIONE, contatori di carburante e cartucce | Sempre visibile |
| Strumenti di volo | KPP (convenzione sovietica), velocità, altimetro, radioaltimetro, variometro, Mach, accelerometro | Il radioaltimetro emette |
| MFD sinistro (verde) | Carta, navigazione, piano di volo, RCS, radar | |
| MFD destro (ambra) | Pagine della torretta (TV, ARMA, LASER, REG), IRST | `docs/02_concept_torretta_ottica.md` |
| Minacce e firma | SPO-15, indicatore di firma, spie di stato | Pannello turchese |
| Motori e carburante | Giri e temperature dei due motori, carburante per serbatoio, sequenza automatica dei serbatoi, idraulica | La sequenza tiene il baricentro (dossier 09) |
| Armamento e carrello | Armamento inserito (protetto), selettore delle stazioni, baie, leva del carrello, paracadute freno, getto d'emergenza (protetto) | |
| Strumenti di riserva | Orizzonte, velocità e quota di riserva, orologio, bussola | Per i guasti |
| Console sinistra | Manette, avviamento, pompe, contromisure, luci, radio R-862 | |
| Console destra | Navigazione, IFF Parol', pannello del radar e dell'inseguimento del terreno, guerra elettronica, alimentazione dei sensori, elettrico, ossigeno | Quasi tutti gli emettitori stanno qui |

**Cloche**: grilletto (cannone e sgancio), aggancio a due scatti, cappello del cursore, cappello del compensatore,
autopilota fuori, **ritorno all'orizzonte** (il tasto dei SAU sovietici che rimette l'aereo livellato), laser.
**Manette**: radar in emissione, freno aerodinamico, bengala, chaff, radio, campo della torretta.

## 4. Le viste dello schermo

| Tasto | Vista | Zone |
|---|---|---|
| F1 | Cockpit frontale | Mondo 960×360 con l'HUD 288×271; palpebra; **sei colonne** da 160×168: motori, volo, i due MFD, minacce e firma, armi e SAU (le due esterne dalla 1.8.0; tavole 3 e 4 per le altre) |
| F2 | Vista alta | Mondo 960×480; striscia di 60 px con tre display e gli strumenti sempre visibili |
| F3 | Carta di tutto il teatro | Carta di controllo 752×500 con zoom e spostamento (a tutto il teatro 492×500, e accanto il foglio del piano di volo), margine del foglio 208×500; striscia 960×40 |
| F6 | Sensore a pieno schermo | Tasti dell'MFD sopra e sotto; immagine 744×432, con lo stesso campo di prima; ai lati brandeggio, immagine, laser, bersaglio e arma; striscia (tavola C4) |
| F7 | Pannello completo | Una striscia di mondo di 64 px, la palpebra, le sei colonne del frontale, tre pannelli di 320×152 (armi e carrello, carburante e antincendio, riserva), la cloche con le sue targhe |
| F8 | Console sinistra | Fianco sinistro fuori, 960×148; manette alte 364 px e cinque pannelli |
| F9 | Console destra | Fianco destro fuori, 960×148; sette pannelli |
| `[`, `]` | Viste fisse a sinistra e a destra | Mondo 960×480, 90° di lato; davanzale della calotta; striscia di 60 px |
| F5 | Vista esterna | In ciclo: dietro, destra, davanti, sinistra, sopra, sotto; dietro l'arma, se ne vola una |

**Scelta del 4/11/2026:** niente sguardo libero, che toglierebbe sapore MS-DOS alla simulazione. Per guardare fuori ci sono viste fisse laterali, sopra la strumentazione, come negli originali dell'epoca. Le viste di sola strumentazione F7, F8 e F9 restano. La calotta è quella del modello (`[calotta]` in `data/cockpit/prizrak.toml`, gli stessi vertici di `data/modelli/prizrak.toml`), senza montanti trasversali: nelle tavole 3 e seguenti è ancora il vecchio arco.

### 4.1 Ingrandimento delle zone (scelta del 30/10/2026)

Ogni zona del cockpit si può **ingrandire** e usare da ingrandita: un MFD, l'SPO-15, il pannello del carburante, una
console. Tre livelli:
1. **normale**, nella sua vista;
2. **2×**, in una finestra sopra il cockpit centrata sulla zona, con il mondo e gli strumenti fissi ancora visibili
   attorno;
3. **pieno schermo**, solo per gli MFD: quell'MFD con la pagina che ha e i suoi tasti ai bordi; dalla 1.11.0 accanto ci sono l'altro MFD a 2×, il volo e i motori. Non è una vista (decisione del 4/11/2026): le viste
   F3 e F6 si raggiungono solo coi loro tasti, e l'ingrandimento non ci porta.

Col puntatore fermo su un tasto d'MFD, un cartellino d'aiuto (nodo 8). Comandi (decisione del 4/11/2026): solo la rotella avanti sulla zona per passare al livello successivo; rotella indietro o `Esc` per tornare. Da ingrandita la zona risponde ai clic e ai tasti come nella sua vista. A 2× i pixel si raddoppiano
senza filtri, come il resto della grafica. Nel file dati `[ingrandimento]` dà il livello massimo di ogni pannello; le
zone che non ci sono non si ingrandiscono.

Nel motore dal nodo 7. Tre precisazioni venute facendolo: una zona che raddoppiata non entra nello schermo (la palpebra,
la radio) si ingrandisce per la parte attorno al clic; a pieno schermo la pagina è ×4 (×5 dalla 1.11.0); `F6` da tastiera riporta
sempre l'MFD destro sulla pagina TV, perché chi preme `F6` vuole l'immagine.

## 5. Il file dati

`data/cockpit/prizrak.toml` contiene:
- `[abitacolo]`: misure, `pianta` e `prospetto` come rettangoli in millimetri;
- `[[pannello]]`: identificativo, nome, dove sta, elenco degli strumenti e comandi;
- `[strumento.<id>]`: nome, tipo (quadrante, nastro, orizzonte, display, spie, interruttore, selettore, pulsante,
  leva, manetta), dati del simulatore a cui è legato, scala, tasti, `emette`, `protetto`;
- `[[vista]]`: identificativo, nome, tasto e zone in pixel (`id, x, y, larghezza, altezza, cosa mostra`).

Nel motore il telaio diventa: un registro degli strumenti, ciascuno con la sua funzione di disegno e i dati che legge;
un compositore di viste che disegna le zone nell'ordine e smista i clic; un registro dei comandi che lega tasti,
mouse e joystick alle azioni (`docs/02_concept_torretta_ottica.md` §4.2).

## 6. Le viste disegnate (`tavole/cockpit/`)

Generate dal file dati con `tools/stile/pannelli.py`:

```bash
python3 -I tools/stile/tavole.py /home/randolph/Claude/melchior-f19_f117 cockpit
```

I comandi di pannello sono disegnati in un solo modo e riusati ovunque: levette (con coperchio rosso se protette),
selettori rotanti a barra con le posizioni scritte attorno, pulsanti, pulsanti d'emergenza a strisce gialle e nere,
spie, display ambra, strumenti a due lancette numerate 1 e 2 come sui bimotori sovietici, orologio di bordo. I gruppi
sono contornati di bianco con il titolo nell'interruzione della linea.

| Vista | File | Contenuto |
|---|---|---|
| F7 pannello completo | `f7_pannello_completo.png` | Il piano alto è lo stesso della vista F1, copiato dalla tavola 3. Piano basso: armamento (armamento inserito sotto coperchio, selettore delle stazioni, modo delle baie), carrello (leva, tre spie verdi e tre rosse, paracadute freno, getto d'emergenza a strisce); motori (giri e temperatura dei gas a due lancette, idraulica), carburante (cinque serbatoi da 9300 kg in tutto, contenuto 6420 kg come il contatore della palpebra, sequenza automatica e spia del baricentro); riserva su pannello turchese (orizzonte, velocità, quota, orologio, bussola). Sotto, la cloche con i sette tasti numerati |
| F8 console sinistra | `f8_console_sinistra.png` | Manette con le posizioni ARR, MIN, MAX, fermo e postbruciatore, e i sei tasti; avviamento; pompe e sequenza; contromisure (programma, salva, cartucce rimaste, lancio); luci (navigazione, formazione, UV, rossa: tutte spente in missione); radio R-862 con canale, volume, ascolto di soccorso, silenzio radio protetto e la spia della trasmissione |
| F9 console destra | `f9_console_destra.png` | Navigazione (punto di rotta, distanza, ora, deriva dell'inerziale, FIX e correzione); radar (modo, settore, potenza ridotta, inseguimento del terreno sotto coperchio, spia dell'emissione); guerra elettronica su pannello turchese (disturbo, banda del localizzatore, volume e prova dell'SPO-15); IFF (modo, codice, pericolo protetto); alimentazione dei sensori con il raffreddamento del termico sperimentale; elettrico; ossigeno, condizionamento e registratore |

Ogni vista ha anche la **versione notturna** (`*_notte.png`), con la palette notturna del cockpit della tavola 4:
pannelli quasi neri, scritte, scale e contorni dei gruppi fluorescenti sotto la luce UV, display e spie attenuati,
terreno al livello di luce 3 e stelle nelle strisce di mondo. Non serve un secondo disegno: cambia solo la palette,
come nel motore.

## 7. Prossimi passi

1. Completare l'elenco degli strumenti nel file dati: oggi sono descritti quelli principali, gli altri sono solo
   nominati nei pannelli.
2. Definire F4 e F5 insieme alle viste esterne.
3. Legare il file dati alla prima versione del motore.
