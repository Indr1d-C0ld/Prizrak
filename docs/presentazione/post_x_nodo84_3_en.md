PRIZRAK — 0.84.3: the guard radio gets a switch position of its own

Version 0.84.3.

A small correction after 0.84.2, and it undoes a choice I flagged in my last post. At 0.84.2 the radio's transmit key quietly switched to the emergency frequency, 121.5, when an interceptor was alongside, on a frequency the channel selector doesn't show. Now you choose it on the panel. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and enlarged without smoothing, with the Italian text as it is. The project's tests made them with `PRIZRAK_FOTO_0843=<folder>`:
- istantanee/nodo84_3_leva_soccorso_tre_posizioni_v0843.png: the RADIO panel, cropped by the project, in its three new positions, top to bottom: SPE (off), ASC (listen) and TRASM (listen and transmit). The switch is still called SOCCORSO, and GUARDIA, "guard", is now written under it.
- istantanee/nodo84_3_hud_segnale_prima_dopo_v0843.png: the bottom-left corner of the HUD before and after, side by side, from the project. Before, the signal you'd just given took four broken lines. Now it takes two short ones, "SEGNALE DATO: / NON POSSO", with the ready phrase under them: "121,5: MAYDAY".
- istantanee/nodo84_3_frase_pronta_wilco_in_cabina_v0843.png: inside a mission, an F-15 on the left after its "follow me". With the switch on transmit, the HUD shows what the key would say now: "121,5: WILCO".
- istantanee/nodo84_3_verbale_wilco_sentito_v0843.png: the interception record afterwards. The F-15, LIMA ALPHA 01, passes under the Prizrak to photograph its belly, then changes sides and gives "follow me". The Prizrak answers "WILCO, WILCO" on 121.5, and the fighter hears it: it counts like the wing rock, as long as you now follow.

THE HIGHLIGHT: YOU CHOOSE THE FREQUENCY, THE GAME CHOOSES THE WORDS
The guard switch on the RADIO panel now has three positions, in the same place and at the same size as before. On transmit, with the radio on and the silence switch down, the transmit key you already had speaks on 121.5. Otherwise it speaks on the selected channel, always. The game still picks the phrase from what you've signalled: MAYDAY after "in distress", CAN NOT after "unable to comply", WILCO if you're following a fighter that gave "follow me", and MAYDAY in every other case. You can now call MAYDAY on your own too, with nobody alongside. It leaves a line in the record and, if a western station hears it, evidence. It brings no rescue and no diversion. Before you press, the HUD tells you what you'd say. If the silence switch is up it says so, and if you've already said that phrase it shows "GIÀ DETTO", "already said".

THE REST
- An old tape with clicks on the old two-position switch still replays: a test records a mission with real clicks on it and replays it faithfully.
- A test from 0.84.2 that never finished, WILCO with NATO inside a mission, was the test's fault, not the game's: it was watching the first NATO pair to take off, which lost track and went home. It now watches the pair that arrives, and finishes.
- No new key, no new control bit, no control moved.

By the notes all 803 tests pass, eight of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C. All 30 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My 0.84.2 post said that with an interceptor alongside, the transmit key spoke on 121.5 by itself. It now does only with the guard switch on transmit.
- My 0.84.2 post said MAYDAY by radio wasn't tested. It is now, with a NATO fighter and on your own.

WHERE WE ARE, HONESTLY
- Nothing has been tried by hand. Only the tests have clicked the switch.
- The phrase changing on the HUD in flight, from MAYDAY to WILCO when the fighter gives "follow me", was photographed in two separate tests, not as it changes.
- CAN NOT and MAYDAY after a light signal, with the new switch, aren't tested towards NATO.
- In one mission the NATO alert pair takes off four times and only one arrives. Nobody has looked at why yet.
- Other long warnings on the HUD still break into narrow lines by themselves. Only the signal and guard-radio lines were given short ones.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Interception signals: the ICAO signals as of 1986 and East Germany's 1982 law, from the project's research file 37; the game's positions, timings and thresholds are estimates. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #cockpit #radio #UIdesign #aviation #determinism #devlog
