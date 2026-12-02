PRIZRAK — 0.84.1: "follow me", in the language pilots really used

Version 0.84.1.

A correction after node 84. When a fighter comes to see who you are, the game now uses the real exchange of visual signals between interceptor and intercepted aircraft. These are the international signals as they stood in 1986, the same ones East Germany wrote into its 1982 law. They replace the invented wing-rock code. The numbers are the project's, from its handover and README, and nearly all of them are declared estimates. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and saved at twice the size, with the Italian text as it is. The project's tests made them with `PRIZRAK_FOTO_0841=<folder>`:
- istantanee/nodo84_1_serie1_dalla_cabina_v0841.png: from the Prizrak's cockpit, turning, by day. The MiG-23 is ahead on the left, past the HUD glass, banked as it rocks its wings: "follow me".
- istantanee/nodo84_1_carrello_sulla_pista_v0841.png: the MiG-23 with its gear down, passing over the runway at Köthen: "land here". The gear is a generic drawing, the same for every type.
- istantanee/nodo84_1_nato_da_sotto_v0841.png: the NATO case. The F-15 passes under the Prizrak to photograph its belly, and its call shows at the top: "UNIDENTIFIED AIRCRAFT, THIS IS LIMA ALPHA 01, ON YOUR LEFT SIDE, CALL SIGN, CALL SIGN".
- istantanee/nodo84_1_verbale_v0841.png: the new seventh page of the debriefing, the interception record. Here the Prizrak rocked its wings, was seen and understood ("understood, will comply"), and then didn't follow. That's reported as a false answer: two warning bursts, then the order to fire.

THE HIGHLIGHT: A CONVERSATION WITHOUT A RADIO
The fighter arrives from behind and sits on your left, a little above and ahead, then closes in to identify you. Then it moves ahead on the left and rocks its wings: "follow me". At night it also flashes its lights. A sharp climbing break away means "you may proceed". Gear down over the runway means "land here". You answer with the aircraft:
- rock your wings and follow: "understood, will comply";
- lights on and off at a regular rhythm: "unable to comply";
- lights flashing irregularly: "in distress".
The fighter pilot doesn't decide. He reports, and the ground decides. Inside your sortie's time window, in peace, the answer is "go home, he's one of ours", and the fighter breaks away. Otherwise it leads you to a runway. You're left alone only if you follow. Rock your wings and then don't follow, and that's a false answer. Fly away and that's escape. Then come warning bursts ahead of your nose, and then the order.

MISUNDERSTANDINGS ARE A RULE, NOT A DIE
A signal counts only if it can be seen. Side, distance, night, weather and the cockpit's own blind spots all matter, both ways. A harmless turn during a signal can be read as escape. At night a burst without tracers can't be seen at all, as happened in a real case in 1983. When you can see the signal, a line appears on your strip. When you can't, nothing appears, and the record says why.

THE REST
- NATO fighters: by day they pass under you and photograph the belly, change sides, signal "follow me" once and call on the emergency channel. If you follow one to a base and land, you've handed over the aircraft. If you don't follow, they escort you to the border and break away.
- At night with your lights off, a fighter with a radar now finds you: it closes from behind and turns on a searchlight. Up to node 84 you were hidden from it.
- Pact fighters now go through the same sequence against a NATO intruder. In peace it ends with "fire not authorised, escort him to the border".
- Two node 84 cases are now tested inside a real flight: the Parol' IFF lock-out and PERICOLO. With the right Parol' code the Buk sites don't launch; sites with an older interrogator still do.
- No new key: wings, lights and gear are controls you already have. Answering by radio isn't there, because it would need a new command.

By the notes all 773 tests pass, 21 of them new, 15 inside a real flight. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C: no fighter reaches it in "Porta aperta". All 28 reference tapes replay faithfully.

CORRECTIONS
- My node 84 post said the old wing-rock signal still worked. It's gone, replaced by the real signals.
- My node 84 post said that at night with lights off the fighter never saw the Prizrak. One with a radar now finds it.
- My node 84 post said the fighter sat on the right, against international procedure. It now comes ahead on the left.

WHERE WE ARE, HONESTLY
- The research file gives almost no numbers, so positions, timings and distances are estimates. A NATO "follow me" to a Pact aircraft, and flying over your own runway rocking your wings, are game proposals.
- Nobody has tried the signals by hand. How comfortable four light cycles with a knob are, while flying behind a fighter, nobody knows yet.
- Two wing reversals are recognised too easily: in a test, an autopilot correction was taken for a wing rock.
- Up close the fighter is held in formation by kinematics, with no minimum speed. Following a fighter all the way to a landing has only been tested from a set-up final approach. A crisis over the convoys, and Pact fighters firing at an intruder in war, aren't tested inside a flight.
- The summary page's long lines still run off the right edge.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Interception signals: the ICAO signals as of 1986 and East Germany's 1982 law, from the project's research file 37; the game's positions and timings are estimates. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gameAI #aviation #ICAO #determinism #devlog
