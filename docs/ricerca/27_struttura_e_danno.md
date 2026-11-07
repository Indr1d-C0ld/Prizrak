# 27 — Struttura, fatica e danno a stadi del T-6S

Ricerca per Prizrak, 7/11/2026, con documenti scaricati e letti (elenco in fondo). **[A]**, **[M]**, **[B]** come negli altri dossier. Le norme sovietiche militari (ОТТ) non si sono trovate: i numeri sono americani, usati per analogia. **Tutto ciò che è del T-6S è STIMA.**

## 1. Struttura

- MIL-A-8861B(AS), caccia e attacco: +7,5/−3,0 g a V_H; a massa massima +5,5/−2,0; comando brusco in 0,2 s; rolling pull-out da 0,8 del fattore di progetto [A].
- Al **limite** nessuna deformazione permanente dannosa; **ultimate = 1,5×** [A]. 1,5 non vuol dire «50% di margine ovunque», per le non linearità [A] (AFFDL-TR-78-8). Gli aerei superano spesso il limite [A].
- Massa × n costante: chi è pesante ha meno g [A]. Per il T-6S: 7 g a 21 650 kg, 5,8 g a 26,1 t (CALCOLO).
- Flutter, MIL-A-8870C: margine ≥15% di V_e, prove fino a 1,32 q [A]. q_flutter proporzionale alla rigidezza residua è fisica generale [M]: così il caso dell'F-117 viene da solo.
- Cedimenti veri: F-117, 1997: mancavano 4 fissaggi su 39, un sobbalzo, poi l'ala [A]. F-15C, 2007: longherone fuori disegno, cricche, collasso [M]. MiG-29, 2008: corrosione e deriva [M]. Su-27: T-10-17 perde parte d'ala e deriva, e atterra [M/B].

**T-6S (STIMA).** Limite 7 g a 21 650 kg; snervamento 1,2×; q limite 88 kPa; q flutter da sano 116 kPa, −20% in transonico. L'ala a freccia non diverge in modo critico [M]: non si modella.

## 2. Fatica

La procedura dell'F-4 è di tipo Miner, Σn/N, con S-N equivalenti di crescita della cricca [A]: N = 290 000 / 71 000 / 16 000 / 4000 / 1800 / 1200 a 3,5 / 4,5 / 5,5 / 6,5 / 7,5 / 8,5 g [A]. Riscalata su n/n_lim. **Una sortita dura vale D ≈ 0,005: venti sortite il 9%. Miner da solo non rompe niente in una campagna.** Serve quindi a tre cose: un indice che si vede a terra, l'età di partenza della macchina, le cricche che crescono su danni già esistenti (K ∝ σ√a; R = 1/√(1 + a/a_r)). Niente usura spontanea in volo. A 60 Hz: isteresi ±0,25 g, solo i punti di svolta, O(1) per passo.

## 3. Danno

- KK / K 30 s / A 5 min / B 30 min, confermati da Novak 1986 [A]. P(k/h) dell'A-20: motore 0,3, attuatore 0,35, circuito idraulico 0,5 [M].
- Vietnam: metà delle perdite da fuoco o esplosione [M]. Halon nelle gondole: meno dell'80% [M].
- Olio: 10 s a g negativi o 30 s di bassa pressione senza danni [M]. 7075-T6 quasi integro fino a 200 °C, crollo fra 200 e 300 °C [M, dopo 60 min, non sotto fuoco].
- **Si vola con molto meno di quel che si pensa:** DHL 2003, serbatoio distrutto, 3 impianti persi, 25 minuti [M]. F-15D 1983, mezza ala persa, atterrato veloce [M]. A-10 2003, reversione manuale, un'ora [M].

## 4. Il motore (PROPOSTA)

- **Carico contro resistenza.** λ = carico/limite per zona; resistenza R × U. U dal seme, lognormale con mediana 1,60, σ 0,05. Ala: λ = (n/n_lim)·(m−m_ali)/(m_d−m_ali)·(1 + 0,25·|p|/p_max). Deriva: q·|β|/(88 kPa·6°).
- **Stadi.** Sana → deformata → cricca → una via persa → ceduta.
- **Deterministico.** Per ogni processo un solo u = hash(seme, zona, canale, n° evento). Si integra H += h(λ, T, …)·dt e l'evento scatta a H ≥ −ln u. Niente estrazioni per passo, niente dipendenza dai fotogrammi.
- **Temperatura.** T' = (T_fuoco − T)/τ; R_T = 1 fino a 200 °C, 0,3 a 300 °C.
- **Sintomi, sempre prima:** λ>0,9 uno scricchiolio; λ>1 un colpo secco e la spia; deformata: scia sul trim e tremore a 2–5 Hz; cricca: uno scossone a ogni tirata; flutter: ronzio a 8–15 Hz crescente.
- **Non frustrare.** Mai togliere la fisica: si toglie la morte senza causa. Nessun guasto senza una variabile che lo guidi, sintomi sempre leggibili, un debriefing che ricostruisce la catena, fatica visibile a terra, eiezione sempre possibile.

## 5. Difetti trovati nel codice nostro

Isolare un serbatoio toglieva massa; capacità diverse dal dossier 09 §5.3 (T0 800, T1 2300, T2 2400, ali 1800, T3 2000); limite di g fisso a ogni massa; `estrai()` con un contatore unico, sensibile all'ordine; scarica d'estintore troppo efficace (0,9 contro <80%).

## 6. Non verificato

Ball e JTCG/ME (libro non ottenuto); norme sovietiche ОТТ; manuali Su-27 e MiG-29; limiti di q di F-15 e F-16; MIL-A-8860B, quindi 1,15 sullo snervamento non confermato per il 1987; tempi di autosigillatura; cronologie di DHL e F-15D solo da fonti secondarie; pendenza S-N e K_IC del 7075 da conoscenza generale.

## Fonti scaricate

MIL-A-8861B e MIL-A-8870C e MIL-A-8866C: everyspec.com. AFFDL-TR-78-8: archive.org/download/DTIC_ADA070237. Modlin-Zipay: ntrs.nasa.gov/citations/20140011147. AFFDL-TR-76-133: archive.org/download/DTIC_ADA048847. AFFDL-TM-78-1-FBE: archive.org/download/DTIC_ADA373976. NASA TM-110336: ntrs.nasa.gov/citations/19970022378. AD804528: archive.org/download/DTIC_AD0804528. Novak: archive.org/download/DTIC_ADA175723. MIL-HDBK-2069: everyspec.com. AGARD-R-729: archive.org/download/DTIC_ADA167594. USARTL-TN-29: archive.org/download/DTIC_ADA058188. NIST cap. 2: nist.gov/document/chapter-2pdf. Casi: Wikipedia, 2003 Baghdad DHL; 1983 Negev mid-air; Kim Campbell; F-117: man.fas.org/dod-101/sys/ac/docs/n19971215_971596.htm.
