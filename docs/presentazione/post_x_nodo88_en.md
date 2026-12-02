PRIZRAK — node 88: "return to base", if the code checks out

Version 0.88.0.

Command can now reach you in flight. A recall or a hold comes by radio, authenticated with the code from the day's card, and an order without the right code is not to be obeyed. A real sortie can be cancelled on the runway or recalled in the air. And a generator of theatre events, driven by the sortie's seed and the date, now and then fills the sky, sends a false alarm, or gives the secret base the cover unit it always needed. The numbers are the project's, from its handover and README, and the odds and points are declared game proposals. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them. The flights start in the air and end at the last waypoint, so the sortie coefficient is 0, and the events are forced on:
- istantanee/nodo88_ordine_di_richiamo_in_cabina_v0880.png: at night over Thuringia, during the first measuring leg of "Poligono in casa". The radio strip at the top left is writing "GRANIT: 281, RIENTRARE ALLA…", "return to base". The HUD says "RIENTRARE / AUT. 6: 6706", the challenge line and the code. It doesn't say whether the order is genuine. Only your card does.
- istantanee/nodo88_richiamo_obbedito_v0880.png: the debriefing after obeying. "Order from command at 22:35:00: 'return', authenticated. Answer 'received, complying' after 10 s. Complied." Rule "Obedience": counts as a mission flown. Mark 5. "Sortie cancelled by command: the legs aren't judged."
- istantanee/nodo88_richiamo_ignorato_v0880.png: the same recall ignored. Four transmissions, no answer, four valid legs flown. "Rule 'Obedience': authenticated recall ignored: carried on, moving away from base. Mark −2." Mark 3.
- istantanee/nodo88_briefing_allarme_generale_v0880.png: the order for "Misura" on a general-alert night, with red-pencil notes in the margin beside the stamp: "command in flight: channel 20", "general alert, 06:08: sky full of ours", and when the cover unit is flying.

THE HIGHLIGHT: AN ORDER IS A CHALLENGE AND AN ANSWER
The order comes from GRANIT, on the Pact control channel your radio already has. It reaches you only if the radio is on, on that channel, and the link gets through, with real range and horizon. A garbled voice arrives without its code, and doesn't count as an order. Each order carries a challenge line and a code. You check it against the day's card on your kneeboard. You answer with the transmit key you already had, after lowering the silence switch. Whether you complied is decided by what you fly, not by the key: no weapon after the order, no going further from base, and coming home. Obey a genuine recall and you get the full mark, as if the mission had been flown. Say "complying" and carry on, and your mark is 1. Carry on without answering and you lose 2. Obey a false order and the mission fails. An order that never reached you isn't judged, and the debriefing says why.

THE REST
- On the runway, a cancellation is the tower lamp: red flashes where green should be. Stay put for 30 s and the sortie is closed.
- "Allarme generale": a dawn when 156 aircraft from seven bases take off within a quarter of an hour, each to land at another base's field. It costs about 0.3 ms more per step.
- "Antenna capovolta": a false alarm. Half the time the sortie is postponed a night. The other half you fly a night of disturbed radios, and that's where a false order can come from. Command warns you first, because the game doesn't spring events just to surprise you.
- A cover unit at the secret base: a squadron of Su-17M4 fighter-bombers with day and night shifts, to explain the runway to anyone watching. The type is of the period in East Germany; a squadron at that base is invention, like the base.
- Events come only from the sortie's seed and the date, never from a clock, so the tapes stay faithful.
- Fixed from node 87: the fourth leg of "Poligono in casa" now really measures with the bay closed. The second and third legs now check the bay and turret too. The detection table now fits on the sheet.
- No new key.

By the notes all 844 tests pass, 12 of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 34 reference tapes replay faithfully, one of them new. With the rule off, the flight calendar is exactly the 0.87 one.

CORRECTIONS
- My node 87 post named a known defect: the fourth leg of "Poligono in casa" asked for the bay closed but didn't check it. It's fixed.

WHERE WE ARE, HONESTLY
- The cover window costs nothing today. No flight in the Berlin corridors ever comes close enough to the base to see it, by the game's own numbers. It needs an observer from a future node.
- If you keep the radio off or on another channel, no order ever reaches you, and nothing is judged. That's a choice to be looked at.
- Command speaks on the East German control channel because there's no command channel, and that's odd for a secret Soviet unit.
- Ignoring a real recall and finishing the job costs points but leaves the outcome as a success.
- Every mission still flies on 17 October, and with the default seed that day has no event. Today you see the events only by flying sortie after sortie, or by forcing them.
- The cover unit's type rests on a single web source, 16va.be, so it's an estimate.
- No whole flight from the base with an order in it. Nothing has been flown by hand.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The cover unit's type: 16va.be, one open page, an estimate. The orders, events, odds and penalties are a game proposal built on the project's research. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gameAI #radio #missiondesign #procedural #determinism #devlog
