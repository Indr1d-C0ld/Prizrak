# 28 — Il casco, la visiera e quel che vede il pilota

Ricerca per Prizrak, 7/11/2026. **[A]**, **[M]**, **[B]** come negli altri dossier. Per i caschi sovietici si sono trovati solo forum, schede commerciali e siti divulgativi: nessun manuale. I numeri medici invece sono di letteratura aeronautica occidentale.

## 1. Fatti

**Il casco.** ЗШ-7 sviluppato nel 1985 ([reaa](https://reaa.ru/threads/zsh-7.70053/page-3)) [B]; base sperimentale, serie ЗШ-7А all'inizio degli anni '90 ([ngu](https://ngu.com.ua/ru/zsh-7-aviaczijnyj-zahysnyj-sholom-radyanskoyi-epohy/)) [B]. Massa ЗШ-7А 2,3–2,4 kg, con maschera КМ-35 e mirino oltre 3 kg ([forumavia](https://www.forumavia.ru/t/33559/)) [B].

**Il filtro.** Uno solo, marrone scuro; esterno sul ЗШ-5, interno sul ЗШ-7 ([ok.ru](https://ok.ru/aviatsiya.afrrussia/topic/69860913916724)) [B]. Leva manuale (ngu) [B], ma il forum dice che a mano si chiude male. Automatico all'eiezione su ЗШ-5А/7А. Il ЗШ-5 «tende a scendere sugli occhi» in manovra (forumavia) [B].

**Quanto toglie.** Visiera USN: trasmissione 12 ± 4%. Con filtri da 6,3 a 50,1% a 6870 cd/m² le funzioni visive non degradano in modo critico; a 343 cd/m² con abbagliamento cala l'acuità a basso contrasto ([studio](https://vufind-test.katalog.k.utb.cz/SummonRecord/FETCH-LOGICAL-p181t-ccc308773fec56d40e6f4b2f5316e74b28cf6cee16a982039d236f9daffaa9722), solo l'abstract) [A]. Le visiere laser bronzo non si usano al crepuscolo né di notte ([TM 1-8415-216-12P](https://aviationandaccessories.tpub.com/TM-1-8415-216-12P/css/TM-1-8415-216-12P_64.htm)) [M].

**Il Sole.** Cancella l'HUD a certi angoli ([US4447128](https://patents.google.com/patent/US4447128)) [M]. I graffi su parabrezza, combiner e visiere riducono la distanza di scoperta ([SPIE 3689](https://www.spiedigitallibrary.org/conference-proceedings-of-SPIE/3689)) [M].

**I g.** Rilassato: 4,1 ± 0,7 g a inizio rapido, 5,17 ± 0,94 g a inizio graduale (USAF). Sforzo AGSM +2,9–3,8 g; schienale inclinato +0,5 g ([IJASM](https://indjaerospacemed.com/centrifuge-training-vis-a-vis-g-loc-incidents-an-update/)) [A]. Tuta circa +1,5 g, Burton ([IJASM](https://indjaerospacemed.com/a-case-of-low-g-tolerance-an-approach-to-aeromedical-evaluation-and-disposal/)) [A]; «2–3 unità» per il ППК generico ([fighterbomber](https://fighterbomber.ru/notes?id=191)) [B]. G-LOC: soglia minima 4,7 g, mai prima di 5 s, media 9,65 s a ≥ 7 g con inizio rapido ([PMC3710154](https://pmc.ncbi.nlm.nih.gov/articles/PMC3710154/)) [A]. Collo a +7 g: sforzo dal 20,2% al 17,1% della massima con un casco più leggero ([PubMed 8424741](https://pubmed.ncbi.nlm.nih.gov/8424741/)) [A].

**L'ossigeno.** Tempo utile di coscienza: 18.000 ft 20–30 min; 25.000 ft 3–5 min; 30.000 ft 1–2 min; 40.000 ft 15–20 s; circa la metà con decompressione rapida ([tabella FAA su Wikipedia](https://en.wikipedia.org/wiki/Time_of_useful_consciousness)) [M]. Vista notturna ridotta già da 5000 ft ([migflug](https://migflug.com/afterburner/far-91-211-how-long-can-you-fly-without-oxygen-hypoxia/)) [M].

## 2. Stime nostre

- Ottobre 1986: ЗШ-5А o ЗШ-3М; il ЗШ-7 solo in prova. Nel gioco non si nomina un modello.
- Filtro sovietico al 12–20%: nessun dato, si è preso il riferimento USN.
- Casco a 7 g: 14–21 kgf (massa × g).
- Bordo del casco e maschera visibili in basso e agli angoli. Nessuna misura dell'ingombro.
- Appannamento: possibile da perdite della maschera con visiera fredda. Nessun dato.

## 3. Non trovato

Trasmissione dei filtri sovietici; visiera chiara su ЗШ-5/7; uso con una mano; ingombro visivo misurato; divieto notturno sovietico; dati sul ППК-1 e masse di КМ-34/35; soglie separate di grey-out e black-out; dati sul Sole basso; appannamento o riscaldamento di visiere aeronautiche; soglie sovietiche di ossigeno.

## 4. Che cosa fa il gioco (0.59.0)

- **Visiera, tasto `F`.** Su o giù in 0,4 s (STIMA), con clic di leva. Non è sul nastro: è solo disegno, non tocca la simulazione. Sulla palette: rosso ×0,575, verde ×0,5, blu ×0,4 di giorno. Vero il 12–20%: **sullo schermo resta circa metà perché l'occhio si adatta, e lo schermo non può fare il 15%** (scelta di gioco, dichiarata). Sole sotto l'orizzonte di 6°: metà di metà circa (×0,28), perché l'occhio non ha più niente da dare.
- **Il Sole negli occhi.** Dentro 35° dallo sguardo la palette sbianca: w = 0,45·(1 − ang/35)², col Sole basso e con le nubi meno; con la visiera giù un quarto. Velatura sopra tutto, HUD compreso. Solo nelle viste di cabina. STIMA.
- **Bordo del casco.** Retino scuro agli angoli alti del vetro. Spegnibile (GRAFICA, BORDO DEL CASCO). Solo aspetto.
- **Il respiro.** Il respiro in maschera sale e accelera col carico (`StatoSuoni::respiro`, da 1,5 a 6,5 g). Il sample è provvisorio fino al nodo 62.

## 5. Scelte dell'utente, fatte nella 0.59.1

L'utente ha chiesto tutte le proposte del 7/11/2026, salvo la visiera che scende da sola, sconsigliata. In `app/fisiologia.hpp` e `VoloProva::corpo_passo`.

- **G.** Ritardo 5 s a salire e 2 a tornare; fatica (g − 5)/90 al secondo fino a 1,5 g, torna sotto i 3 g in un minuto. Grigio da 5,6, buio da 6,5, svenuto da 7,6 g, con almeno 5 s sopra i 4,7 g. Misurato: 7 g 37,6 s; 9 g 8,4 s; 15 g 6,5 s. Dati: 9,65 s di media a ≥ 7 g senza protezioni: il pilota ha tuta e sforzo, ma viene comunque 8,4 s a 9 g: a favore di chi legge il dato, non a favore del pilota. STIMA.
- **Svenimento.** 10–15 s dal seme. Il vero tende a 24 s fra incapacità assoluta e relativa: 10–15 è la richiesta dell'utente.
- **Ipossia.** Dose = tempo / tempo utile, tabella FAA. Da 0,25 calano colori e mani; a 1 svenuto; con l'ossigeno torna a 1/15 al secondo.
- **Cabina.** Come fuori fino a 2000 m, poi 40% (circa 30 kPa). STIMA.
- **Testa.** 240°/(1 + 0,35·(|nz| − 1)²) al secondo. STIMA. Solo disegno.
- **Buio.** Tetto dell'adattamento da cabina e bengala; lampo: fino all'80% in meno. Torna con τ 180 s; il vero è di 20–30 minuti. Solo disegno.
- **Graffi e appannamento della visiera.** Solo disegno. Nessun dato.
