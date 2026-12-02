PRIZRAK — 0.89.1: the sheets learn to turn the page

Version 0.89.1.

A correction to the interface. The flight doesn't change. The orders sheet had run out of room, and the debriefing summary had been running off the bottom of the page for a while. Both now go to pages. The numbers are the project's, from its handover and README. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them:
- istantanee/nodo89_1_scheda_ordini_pagina_2_v0891.png: page 2 of 2 of the orders sheet in cold war. No. 17 and No. 18 on keys 1 and 2, with their summaries now inside the line. Under a pencilled dashed rule, a mission made with the editor, marked "DALL'EDITOR" ("from the editor"). It's a copy of "Misura", numbered 101 for the test.
- istantanee/nodo89_1_debriefing_pagina_1_richiamata_v0891.png: "Ospite a Nohra" flown from the base, obeying. RIUSCITA ("success"), mark 5, and "Tratti validi 0 su 1 (richiamata)": no valid legs out of one, because the sortie was recalled. At the bottom, "PAG SU E GIÙ: LE ALTRE RIGHE (1 DI 3)", page up and down for the other lines.
- istantanee/nodo89_1_debriefing_pagina_3_v0891.png: page 3 of the same summary: "Sortie cancelled by command: the legs aren't judged." In 0.89.0 that line fell off the sheet.

THE HIGHLIGHT: NOTHING FALLS OFF THE SHEET
The orders sheet now shows eight lines a page, one for each of the keys 1 to 8, and holds every order. The game's orders come first, then the editor's, which were unreachable in 0.89.0. You turn the page with Page Up and Page Down, or by clicking left or right on the page line. These keys did nothing on that screen before, and no existing key changed. With eight orders or fewer, the sheet is the one it was. The debriefing's notes now wrap on the real width of the handwriting font. If they don't fit, they go to pages, with the numbers, outcome and mark staying put on each page. A new check runs at the end of 18 whole flights in the tests: every line inside the sheet, every word there and in order.

THE REST
- A recalled mission used to show "0 valid legs out of 1" next to a success with mark 5. It now says why: "(richiamata)", recalled, or "(annullata)", cancelled on the runway. Obeying counts as flying the mission, and the sheet now says so.
- The summaries of No. 17 and No. 18 were too long for their line and were rewritten shorter. "Ospite a Nohra" was touching the edge too, although nobody had flagged it.
- The summary's title loses the word "missione" when the name is too long, so "Bersaglio di controllo", No. 17, fits.
- Page Up and Page Down are the "next target" and "previous target" actions. Rebind those, and the pages follow. The keyboard overlay and the options' key sheet say so.

By the notes all 888 tests pass, five of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 39 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My node 89 post said the ninth and tenth orders were chosen with a click. Now they are keys 1 and 2 on page 2.
- My node 89 post, and before it my 0.88.1 post about "Cintura nord", said the debriefing summary still ran off the sheet. It doesn't any more.

WHERE WE ARE, HONESTLY
- Nothing has been tried by hand in a window: no real mouse, no real Page Up and Page Down on a keyboard. Only the test bench and the snapshot option.
- A recalled mission with bombs, which would read "Bombe: 0 (richiamata)", exists only in code. No flight has done it.
- A training exercise with many phases could still run its numbers down to the bottom. It isn't paginated.
- The long flights of "Bersaglio di controllo" in a crisis now take five or six pages of notes.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #UI #UX #typography #testing #determinism #devlog
