PRIZRAK — 0.88.3: a base doesn't fire on its own circuit

Version 0.88.3.

A third small correction. Around the secret base there's a zone where the Pact air defence, during the sortie's window, doesn't fire on the Prizrak even outside its corridors. Until now it reached 12 km. But the Soviet landing circuit the project follows, the "korobochka", with its 12 km final and its 7 km side leg, reaches 15 km from the base on paper, and up to 17 km in the returns the tests measured. In "Waldheide" our own air defence shot the aircraft down on its own circuit. The zone is now 20 km. We widened an estimate and left the real procedure alone. The numbers are the project's, from its handover and README. I didn't re-measure them.

Two images:
- istantanee/nodo88_3_zona_base_e_korobochka_v0883.png: a diagram drawn by the project outside the game, copied as it is. It shows the base's circuit, the old 12 km zone in red and the new 20 km one in green. Every dot is a test-pilot return, one every 5 seconds. "Waldheide" (red dots) comes in from the south, turns at the third corner and swings out to 17.2 km, where it used to be shot down.
- istantanee/nodo88_3_waldheide_riuscita_ritagliata_v0883.png: the debriefing of "Waldheide", flown whole from the base in a conventional war, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing. One hangar out of one out of action. RIUSCITA ("success"), mark 4. Take-off at 03:40:44 and landing at 04:28:59, both "with nobody in sight". I cropped off the bottom of the text, which gives the range a missile was fired from.

THE HIGHLIGHT: THE ZONE COVERS THE CIRCUIT
The new value is the farthest point measured, 17.2 km, plus 2 km of declared margin for wind in a near-180° turn and for a go-around, rounded up to 20 km. The ceiling of the zone stays at 3000 m above the field, because the circuit flies at 600 m. The zone shields the Prizrak. It doesn't take the weapons away, so near the base, inside the window, our own batteries hold fire and our fighters stay on the ground. A new rule keeps the tapes from before 0.88.3 on the old 12 km.

"Waldheide" went from FAILED, mark 1, to SUCCESS, mark 4. The aircraft lands and stops at the base. It's 4 and not 5 because on the way home a missile from the Kitzingen battery damaged it. No other flight in the suite changes: none of them passed uncovered between 12 and 20 km, and none of them uses the wider zone to leave low outside its corridor. "Porta aperta" hasn't changed by a step. No new key.

By the notes all 868 tests pass, four of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 37 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My 0.88.2 post said "Waldheide" was lost on the circuit back at the base, to our own air defence, seen and not yet fixed. It's fixed.

WHERE WE ARE, HONESTLY
- 20 km covers the test pilot with 2 km of margin, not every way of flying the circuit. Come in from the opposite side and turn almost on the spot at 500–600 km/h, and you can swing beyond 20 km. The manual now says to slow down first or join the circuit in its own direction. A wider zone would take in a civil airfield and other Pact units, and that wasn't done without asking.
- The 2 km for wind is reasoning, not a measurement.
- Two of our own sites near the base now sit inside the zone. Inside the window they hold fire on you even outside the corridor.
- On the way in, the test pilot doesn't slow down for the circuit, and in "Poligono in casa" it swings 16.5 km east. It's covered, by the corridor and now by the zone too.
- "Lauda" never gets back to the base, so the zone doesn't save it.
- Nothing has been flown by hand.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #autopilot #testing #aviation #gamedesign #OpenStreetMap #determinism #devlog
