# 22 — Radar meteorologico di bordo sovietico: famiglia «Groza» e pagina di display per il Prizrak

> Quale radar meteo poteva stare su un aereo tattico sovietico verso il 1986 e come funzionava. Compilato: 6/11/2026.
> Convenzioni dei dossier 02 e 06: **[A]** due o più fonti, **[M]** una fonte affidabile, **[B]** fonte debole, in conflitto o
> deduzione. **STIMA** = valore di gioco, **CALCOLO** = numero ottenuto qui, **FINZIONE** = inventato. Fonti nella §7; `[D0x]` = dossier del progetto.

## 1. In breve

- Riferimento: la **Groza** (Гроза): banda X, magnetrone, non coerente, PPI su tubo monocromatico **[A]** `[BSUIR]` `[TGTU]`.
  Il numero dice l'aereo (Groza-26 per l'An-26) `[RUWIKI]`. Il manuale della Groza-26 è del 3/8/1973 **[M]** `[PAT]`.
- **Nessuna fonte letta mette una Groza su un aereo tattico d'attacco**: linea, trasporto, Tu-142MR (Groza-134VR **[B]** `[NC]`).
  Sul Prizrak è **FINZIONE** plausibile.
- Correzioni alle ipotesi di partenza: il modo è **«Метео»**, non «Гроза»; la scala bassa è **30 km**, non 20; il termine letto
  è **«Контур»**, «изоэхо» non compare nelle fonti lette; ±45° è solo la norma di una classe leggera.

## 2. Dati

| Dato | Valore | Conf. | Fonte |
|---|---|---|---|
| Frequenza | 9370 MHz (Groza-40/154/62); 9375 ±5 (M-24), λ 3,2 cm CALCOLO | [A] | `[BSUIR]` `[TGTU]` `[RUWIKI]` |
| Potenza di picco | ≥ 9 kW (appunti di studente: ≥ 10) | [A] | `[BSUIR]` `[TGTU]` `[RUWIKI]`; `[STUD]` |
| Impulso; PRF | 2 µs (Groza-40), 3,5 µs (154/62); 400 Hz | [M]; [A] | `[BSUIR]`; PRF anche `[RUWIKI]` |
| Antenna; massa | riflettore 560 mm: parabola + «visiera», cambio con la polarizzazione; 40 kg (Groza-40), 45 (154), 50 (62) | [M] | `[BSUIR]` |
| Fascio | stretto 4,2° (40), 3° (154), 3–4° (62); ventaglio cosecante (30° in `[STUD]`) | [A]/[B] | `[BSUIR]` `[GUAP]` |
| Settore; scansione | ±100° (40/154/62), ±90° (M-24); norma per classe: I ±100, II ±60, III ±45, IV ±60; 0,17–0,23 cicli/s | [A]; [M] | `[BSUIR]` `[GUAP]` `[TGTU]` |
| Tilt | ±10° (154, 62), ±20° (40), +15…−10° (M-24); stabilizzazione giroscopica | [A] | `[BSUIR]` `[TGTU]` |
| Scale | 30, 50, 125, 250, 375 km; anelli 10, 10, 25, 50, 50; Groza-M continua 10–375 | [A] | `[GUAP]` `[STUD]` `[BSUIR]` |
| Portata | temporali 130 km (40), 200 km (154, 62, M-24); città 250–350 km, da 6000 m | [A] | `[BSUIR]` `[TGTU]` `[RUWIKI]` |
| Altro | deriva ±1,5°; ricevitore −100 dBm; avvio 3–5 min; «Готов» non emette | [M] | `[BSUIR]` `[STUD]` `[TGTU]` |

CALCOLO di coerenza: 70·λ/D su 560 mm dà 4,0°, G ≈ 32 dB; 400 Hz dà 375 km non ambigui, cioè la scala massima; potenza media
7,2 W a 2 µs. **ROZ-1**: mappa per navigazione e bombardamento, vede i temporali **[B]** `[YUDIN]` `[FAV]`; parametri non trovati.
**KP-3A «Kupol»** (Il-76): variante con modo formazione **[M]** `[TGTU]`. **Kontur-10/A-813**: 9345 MHz, 3 kW, ≤ 90°, 200 km **[B]** `[ARMS]` `[PAT]`,
data non trovata: non usare per il 1986. **RPSN/Emblema su caccia** e **nomi NATO**: nessun riscontro.

## 3. Come funziona

- **«Земля».** Ventaglio su 30–125 km, alternato al fascio stretto su 250, stretto su 375. Video **a tre toni**: nero (acqua
  calma), grigio (terreno), bianco (città). Macchia scura al centro, di raggio pari alla quota **[A]** `[BSUIR]` `[GUAP]`.
- **«Метео».** Fascio stretto stabilizzato, ±1,5–2° attorno all'orizzonte: **sezione orizzontale** alla quota di volo, spostata
  col tilt; luminosità crescente col segnale **[A]** `[BSUIR]` `[TGTU]`.
- **«Контур».** Come «Метео», ma il video **sopprime ogni segnale sopra un livello fisso**: le zone di gocce grandi diventano
  **buchi scuri dentro un bordo luminoso** **[A]** `[BSUIR]` `[GUAP]` `[TGTU]`. Un guadagno variabile tiene costante l'ampiezza da
  30–40 km a pochi km (`[GUAP]`; `[BSUIR]` scrive «м», refuso); uso a 40–60 km `[BSUIR]`. Soglia in dB: non trovata.
- **Lettura.** Bordo stretto = gradiente ripido = turbolenza; è pericoloso ciò che si scopre oltre 100 km. **«Снос»**: battimento Doppler
  minimo col fascio sulla rotta al suolo. **«Контроль»**: prova dei canali **[M]** `[BSUIR]` `[TGTU]`.
- **Schermo.** A lunga persistenza, bianco e nero, si guarda da un «тубус» **[M]** `[TGTU]` `[PAT]`. **Il verde è scelta di gioco.**

## 4. Attenuazione, riflettività, evitamento

- **Attenuazione.** A 50 mm/h 3,3 dB/km andata e ritorno, 33 dB su 10 km: oltre la cella il radar è cieco **[A]** `[D06]` §2.5.
  Dietro una cella lo schermo è nero come il sereno. La pioggia intensa può nascondere di peggio **[B]** `[ABS]` (solo estratto).
- **Riflettività.** Le fonti sovietiche lette **non danno dBZ né classi**. Marshall-Palmer **[M]** `[ENW-DBZ]`: 20 dBZ 0,6 mm/h;
  30 dBZ 2,7; 40 dBZ 11,5; 50 dBZ 48,6 (grandine piccola possibile); 60 dBZ 205 (grandine probabile).
- **Regole.** Testo del 2008, non del 1986 **[M]** `[FAP08]` §13.3: a vista ≥ 10 km; con radar in IMC **≥ 15 km dal bordo vicino
  dell'eco**; tra due echi solo se **≥ 50 km**; sopra le cime ≥ 500 m. Un navigatore di Tu-134 attribuisce i 50 km al НПП **[B]**
  `[YUDIN]`. НПП ГА-85 e regole VVS: non trovati. Regola occidentale: 10–20 nm, `[D07]` §3.7.
- **Aerei d'attacco.** MiG-27: nessun radar **[A]** `[ENW-MIG]` `[AW]`. Su-17M: telemetro SRD-5M, tolto dal Su-17M2 **[M]** `[AW]`
  `[ENW-SU]`. Su-25: Klen-PS laser, nessun radar **[M]** `[AW]`. Su-24: Orion-A con specchio di 1400 mm **[M]** `[AW]`, modo meteo
  mai citato; una mappa X vede comunque le celle (deduzione **[B]**). I radar dei bombardieri erano troppo grandi per i
  cacciabombardieri `[AW]`: **gran parte degli aerei d'attacco non vedeva una cella se non a occhio** **[B]**.

## 5. Come si sente l'emissione

Su NATO e Groza: **nessuna fonte**. Quanto segue è deduzione **[B]** o CALCOLO con `[D06]` §6.1 (ESM −60 dBm, 10 dBi; RWR −45 dBm,
0 dBi; 3 dB di perdite; lobi −21 dB, requisito ARINC-708 in `[BSUIR]`, non sovietico).

- **9 kW, 30 dB:** ESM 540 km sul lobo principale (conta l'orizzonte), 48 sui laterali; RWR 30 e 2,7 km. **3 kW:** 310 e 28; 17 e 1,6 km.
- 9370 MHz è dentro la banda 4,4–10 GHz della Beryoza `[D02]` §4.1: come col radar del MiG-29, metà anteriore cieca **[B]**.
- Firma lenta a 400 Hz, con frequenze da aereo di linea (ARINC-708: 9345, 9375 MHz **[M]** `[BSUIR]`): l'ESM dice «radar meteo». **Non
  è un mantello**: restano posizione, quota, nessun piano di volo.
- Nota: la stessa formula sul caso di 20 kW e 33 dB di `[D06]` §6.1 dà 1100 km e 64 km, contro ~700 e ~40: da ricontrollare lì.

## 6. Proposta per il Prizrak

Tutto **STIMA** o **FINZIONE**, salvo dove è indicata la fonte. Nome segnaposto «Гроза-П»: stadi Groza, antenna propria nel radome
del radar d'attacco (due antenne nello stesso radome ci sono già sul Su-24 `[AW]`).

| Voce | Valore | Origine |
|---|---|---|
| Banda; potenza | X, 9370 MHz; 9 kW, posizione **РИД** 3 kW | fonte; РИД FINZIONE (`docs/00_VISIONE.md` §5.3) |
| Impulso; PRF; massa | 2 µs (300 m); 400 Hz; 40 kg | fonte (Groza-40) |
| Antenna | 450 mm; fascio 5°; ventaglio 5°×30°; G 30 dB; lobi −21 dB | STIMA: più piccola per il radome condiviso |
| Portata su cella media; scale; anelli | ~100 km, ~60 in РИД; 30, 50, 125, 250 km; 10, 10, 25, 50 | CALCOLO da Groza-40, R ∝ √(P·G·τ); scale da fonte, senza i 375 km |
| Settore; scansione | **±45°**, stretto **±20°**; 80°/s (ciclo 2,25 s e 1 s) | ±45 norma III classe; ±20 STIMA; 80°/s CALCOLO |
| Tilt | ±15°, passi di 0,5°; stabile a rollio ±30° e beccheggio ±20° | +15 fonte (M-24); il resto STIMA |
| Modi | **ГОТОВ, МЕТЕО, КОНТУР, ЗЕМЛЯ, СНОС**; avvio 3 min | etichette e campo 3–5 min da fonte |

**Valore mostrato** (STIMA, tarata perché ciò che si vede oltre 100 km abbia più di 40 dBZ, regola di `[BSUIR]`):
`E = dBZ − 20·log10(max(R, R0)/R0) − L_pioggia`; `R0` = 10 km in МЕТЕО, 40 km in КОНТУР; `L_pioggia` da `[D06]` §2.5. Nucleo 50–55 dBZ,
margini 30 dBZ, diametri `[D07]` §3.7. A schermo nessun numero: settore polare, anelli, tilt, persistenza di due cicli.

| E | МЕТЕО | КОНТУР | Significato |
|---|---|---|---|
| < 20 | tacca 0, nero | nero | sereno, pioviggine **oppure ombra** |
| 20–30 | tacca 1, verde scuro | verde vivo | fino a 2,7 mm/h |
| 30–40 | tacca 2, verde medio | verde vivo | fino a 11,5 mm/h |
| ≥ 40 | tacca 3, verde vivo | **nero: il buco** | oltre 11,5 mm/h: non entrare |

**Iso-eco in verde monocromatico:** il buco è un **nero interno**, riconoscibile solo dal bordo vivo che lo chiude; l'ombra è un nero
senza bordo sul lato lontano. Da spiegare nel manuale, CALCOLO: (1) da lontano КОНТУР sottostima: 50 dBZ fa buco fino a ~125 km,
45 dBZ fino a ~70 km; (2) il buco misura il fronte, non il nucleo: a 50 dBZ, buco per ~3 km, falso bordo per ~6 km, poi ombra.
Avviso **ОБХОД 15 КМ** dal bordo vicino, varco minimo 50 km `[FAP08]`. Eventi ESM come in `[D02]` §3.8, classe «radar meteo»; ГОТОВ è muto.

## 7. Lacune e fonti

**Lacune.** Soglia reale di КОНТУР; classi sovietiche; НПП ГА-85 e VVS; parametri del ROZ-1; RPSN/Emblema; ascolto NATO della Groza.

| Sigla | Fonte | URL |
|---|---|---|
| `[BSUIR]` | Astrovskij, *Метеонавигационные радиолокаторы*, BGUIR 2009 (tab. 2 e 5) | https://libeldoc.bsuir.by/bitstream/123456789/841/2/Astrovskii_meteo.pdf |
| `[TGTU]` | Danilov, Ivanov, Moskvitin, *Самолётный метеонавигационный радиолокатор*, TGTU 2012 | https://tstu.ru/book/elib2/pdf/2012/danilov.pdf |
| `[RUWIKI]` | Wikipedia ru, «Гроза (РЛС)», voce non verificata | https://ru.wikipedia.org/wiki/Гроза_(РЛС) |
| `[GUAP]` `[STUD]` | Dispensa GUAP anonima; appunti di studenti, deboli | https://studfile.net/preview/5881008/page:2/ · https://studfile.net/preview/7900658/page:15/ · https://studfile.net/preview/10502277/page:29/ |
| `[PAT]` `[ARMS]` | Brevetto RU24734U1 (2002); ARMSNET, Kontur-10 | https://patents.google.com/patent/RU24734U1/ru · https://armsnet.duckdns.org/equipment/40ecc812-2332-4ec6-8acd-08decb838d08 |
| `[FAP08]` | Ordine Mintrans RF n. 108 del 17/7/2008, §13.3, abrogato | https://zakonbase.ru/content/part/582221 |
| `[YUDIN]` `[FAV]` | G. Judin, «Обходим грозу»; Forumavia, «Ищу книги о РОЗ-1» | https://proza.ru/2018/11/03/635 · https://www.forumavia.ru/m/t/195412/ |
| `[NC]` `[ABS]` | P. Dent, Tu-142MR; Airbus, *Optimum use of weather radar* (estratto, l'URL dà 404) | https://nuclearcompanion.com/tupolev-tu-142mr-inside-soviet-unions-tacamo/ · https://safetyfirst.airbus.com/optimum-use-of-weather-radar/amp |
| `[ENW-DBZ]` `[ENW-MIG]` `[ENW-SU]` | Wikipedia en | https://en.wikipedia.org/wiki/DBZ_(meteorology) · https://en.wikipedia.org/wiki/Mikoyan_MiG-27 · https://en.wikipedia.org/wiki/Sukhoi_Su-17 |
| `[AW]` | airwar.ru: Su-24, MiG-27, MiG-27K, Su-17M, Su-25 | http://www.airwar.ru/enc/bomber/su24.html · http://www.airwar.ru/enc/fighter/mig27.html · http://www.airwar.ru/enc/fighter/mig27k.html · http://www.airwar.ru/enc/fighter/su17m.html · http://www.airwar.ru/enc/attack/su25.html |
