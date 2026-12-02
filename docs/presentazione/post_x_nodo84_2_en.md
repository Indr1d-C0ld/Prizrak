PRIZRAK — 0.84.2: a wing rock has to mean it, and "WILCO" on 121.5

Version 0.84.2.

A second correction to the interception signals. It covers what 0.84.1 left open: a wing rock that was too easy to make by accident, no way to answer by radio, a fighter with no minimum speed, and a night search that couldn't fail. The numbers are the project's, from its handover and README, and the new thresholds are all declared estimates. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them with `PRIZRAK_FOTO_0842=<folder>`:
- istantanee/nodo84_2_segnale_riconosciuto_in_cabina_v0842.png: the cockpit, with the MiG-23 on the left past the frame. At the bottom left of the HUD the new line confirms what you've just signalled with your lights: "SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)", "unable to comply, lights at a regular rhythm".
- istantanee/nodo84_2_prizrak_fa_seguimi_a_un_civile_v0842.png: the other way round. Seen from behind a Boeing 727 airliner, the Prizrak is ahead on the left, about 270 m away, giving it "follow me". It's small at that distance, and you can barely see the lowered wing.
- istantanee/nodo84_2_verbale_risposta_per_radio_v0842.png: the debriefing's interception record. The Prizrak answers with its lights ("unable to comply"), the fighter sees it and understands, and then the Prizrak says "CAN NOT, CAN NOT" on 121.5. In red: fighter 214 didn't hear it, because Pact fighters don't listen to 121.5, only to their ground controller.

THE HIGHLIGHT: A WING ROCK HAS TO BE MEANT
At 0.84.1, two wing reversals were enough, and an autopilot correction was once taken for an answer. Now a wing rock needs three alternating sides past 20°, with a rhythm, wings level at the end and the nose held steady. In the tests, rolling out of a turn, a sharp correction and an S-turn no longer count. A real wing rock still counts, and so does a sloppy one. Lights are now read against the median of your own flashes, so a regular rhythm made by an uneven hand still reads as regular. Between "regular" and "irregular" there's a wide "unclear" band on purpose, and "unclear" does nothing. When the aircraft understands you, a line in the cockpit says so.

THE REST
- Answering by radio, with no new key. With the silence switch up, the radio on, guard listening on and an interceptor alongside, the transmit key you already had says the one phrase that fits, once: MAYDAY, CAN NOT or WILCO. NATO fighters hear it and treat it like the gesture. Pact fighters don't listen to 121.5. Western stations within range record it, and that's evidence. Otherwise the key does what it always did.
- No 7700. The Prizrak has no civil transponder, and the game doesn't invent one.
- Follow a fighter without answering, and it reports exactly that: "doesn't answer the signals, is following me". The ground takes twice as long to decide.
- You can give "follow me" yourself, to a civil or a military aircraft. An airliner may follow you for a while, or call on 121.5, and either way that's evidence. A NATO military aircraft reports you by day. At night with your lights off it doesn't see you, and with them on it sees a silhouette.
- At night with your lights off, a fighter now depends on its radar, your signature and the visibility. The searchlight's reach shrinks with the visibility. Getting in behind you has a time limit and a number of tries, and it can lose you. In poor visibility it doesn't try.
- Below 90 m/s a fighter no longer flies in formation with you: it flies racetrack circuits around you, leader and wingman both.
- A defect found while testing: when your Parol' code was accepted with a fighter alongside, nobody called the fighter back, and it kept leading a just-recognised aircraft down, up to the warning bursts. Now the accepted code recalls it at once.
- Köthen's runway is now where it is on the map.

By the notes all 795 tests pass, 22 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C: no fighter reaches it in "Porta aperta". All 29 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My 0.84.1 post said two wing reversals were recognised too easily. The threshold is now stricter, as above.
- My 0.84.1 post said answering by radio wasn't there because it would need a new command. It's there now, on the key you already had.
- My 0.84.1 post said the close-in fighter had no minimum speed. It now has one, and flies circuits below it.
- My 0.84.1 post said that at night with your lights off a fighter with a radar finds you. It may, depending on radar, signature and visibility, and it may also lose you.
- My 0.84.1 post said following a fighter to a landing was tested only from a set-up final approach, and the crisis over the convoys not inside a flight. Both now are: the circuit is flown down to a stop on the runway at Köthen.

WHERE WE ARE, HONESTLY
- Nothing has been tried by hand. How comfortable the lights are was measured on a declared model of a hand, not a person. Only the test pilot has pressed the transmit key.
- The transmit key doing one more thing is a choice to be judged: in that situation it sends on a frequency the channel selector doesn't show.
- At 280 km/h with flaps, the Prizrak rolls so slowly that the test pilot couldn't make a wing rock that was recognised.
- Giving "follow me" to a Pact aircraft is written but not tested in a flight: at five different times no Pact military aircraft was flying where one could get ahead of it. Circuits around a slow intruder, NATO circuits and MAYDAY by radio aren't tested either.
- If you just fly straight on, you still count as "following" for the first twenty seconds or so, because the fighter's turn is that slow.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Interception signals: the ICAO signals as of 1986 and East Germany's 1982 law, from the project's research file 37; the game's positions, timings and thresholds are estimates. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gameAI #aviation #ICAO #radio #determinism #devlog
