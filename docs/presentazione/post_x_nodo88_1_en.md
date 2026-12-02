PRIZRAK — 0.88.1: the test pilot comes home

Version 0.88.1.

A correction after node 88. The test pilot is the autopilot that flies the missions inside the project's tests, and until now it only knew how to start in the air. Given a mission from the secret base, it sat at the end of the runway forever, because it never released the parking brake. Now it takes off, flies the mission, comes back and lands. For the first time the missions are tested from take-off to a stop on the runway. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them:
- istantanee/nodo88_1_finale_notturno_alla_base_v0881.png: the test pilot on final approach to the secret base at night, after flying "Misura" from start to finish. Gear down, "FINALE" on the HUD, and the runway lights, which come on only for an aircraft coming home. The strip says "tasks closed: 3 valid legs out of 3. Return".
- istantanee/nodo88_1_atterrato_alla_base_v0881.png: the same flight from outside, rolling on the runway at 13 km/h, heading 060, a moment before stopping.
- istantanee/nodo88_1_cintura_nord_volo_intero_v0881.png: "Cintura nord" flown whole in a limited war, 44 minutes 45 seconds. Take-off at 21:30:43, landing at 22:14:28, and both lines say "airfield quiet: nobody within sight". One HPI out of two, PARZIALE ("partial"), mark 3. The map shows the agreed entry point, the route and the way home.
- istantanee/nodo88_1_poligono_in_casa_volo_intero_v0881.png: "Poligono in casa" flown whole in cold war, 27 minutes 53 seconds, with empty bays from take-off to landing. Four valid legs out of four, RIUSCITA ("success"), mark 5, sortie coefficient 1.

THE HIGHLIGHT: TAKE-OFF, KOROBOCHKA, STOP
On the ground the test pilot waits for the tower's green light. If the sortie is cancelled, the lamp stays red and it stays put, which closes the sortie by obeying. It releases the brake, applies full power without afterburner, holds the centre line, rotates and raises the gear. Before the route it flies to the agreed entry point, the first corridor of the sortie's plan, the one the Pact air defence knows about. On the way home it follows the base's landing guidance round the Soviet rectangular circuit, the "korobochka". It starts the final only once it's stable, and goes round if it isn't. Then flare, brakes, drag chute and a stop. The base has no landing radio aids, so the guidance is geometry only, read off the HUD as a pilot would. Nothing the world doesn't have was needed to land.

Three faults in the pilot were found on the way, none in the world. It flew over Flechtdorf without attacking, because it looked for the wrong site's HPI by name. Its roll control oscillated at low speed, and the Pact defences read that as wing-rocking 37 times in one flight. And its landings broke on real approaches: a belly contact, then 85 m off the centre line in a crosswind. It now holds the track over the ground and flares from 10 m. Touchdowns now come in between 1.0 and 1.6 m/s.

THE REST
- Whole flights tested: "Cintura nord" in a limited and in a conventional war (PARZIALE, mark 3, about 45 minutes), "Poligono in casa" in cold war and in crisis, and "Misura" (RIUSCITA, mark 5, empty bays both ways).
- "Porta aperta", flown by the test pilot, hasn't changed by a single step: it's the engine's fingerprint, and a test now checks it.
- The test suite now runs in 22 slices at once: about 8 minutes instead of more than an hour. A build from scratch plus the whole suite takes 11 min 25 s.
- Small fixes: the orders sheet's last line ran off the sheet; waypoint labels sat on top of each other on the maps ("P321"); the editor lost the load section; "VELOCITà" on the strip is now "VELOCITÀ". The node 88 radio strip that looked cut off wasn't: it writes the phrase while it's being spoken, and the image caught it two seconds in.
- No new rule, because nothing that a tape records has changed.

By the notes all 855 tests pass, 11 of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 35 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My node 85 and node 86 posts said the test pilot didn't finish any mission starting from the Sosna base, and that no whole flight had been judged except in conventional war. It now finishes three of them whole, in every step they allow.
- My node 87 and node 88 posts said neither task mission had been flown whole from the base. Both now have, and so have their empty-bay take-offs and landings.
WHERE WE ARE, HONESTLY
- The test pilot can't close every mission yet. In "Colonna di Hersfeld" it falls three minutes after its bomb, low and level, and the log doesn't say why. In "Lauda" and "Waldheide" it loses its hydraulics under the missiles.
- It drops one bomb only, so "Cintura nord" stays PARZIALE at every step.
- The "Cintura nord" debriefing summary still runs off the bottom of the sheet when a battery has fired at you.
- Only the test pilot has landed at night at the base. Whether a person can find the runway with only its lights and the HUD's steering circle, nobody knows yet.
- Nothing has been flown by hand.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #autopilot #testing #aviation #nightflying #determinism #devlog
