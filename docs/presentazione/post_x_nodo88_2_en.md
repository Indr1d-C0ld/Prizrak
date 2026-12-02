PRIZRAK — 0.88.2: the test pilot meets a potash heap

Version 0.88.2.

A second correction to the test pilot, the autopilot that flies the missions inside the project's tests. In my 0.88.1 post it fell three minutes after its bomb in "Colonna di Hersfeld", low and level, and the log didn't say why. Now we know: it flew into the Hattorf potash spoil heap, 120 m tall. It looked ahead at the ground, not at the tops of obstacles. The numbers are the project's, from its handover and README. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them:
- istantanee/nodo88_2_colonna_di_hersfeld_riuscita_v0882.png: "Colonna di Hersfeld" flown whole from the secret base in a limited war, take-off 20:20:43, landing 20:38:51. "Bombe: 1 a 11 m", "Mezzi fuori uso 2 su 2": one bomb, two vehicles of the column out of action. RIUSCITA ("success"), mark 5.
- istantanee/nodo88_2_perso_contro_un_ostacolo_v0882.png: the Prizrak deliberately sent into the heap. The debriefing now names it: "Aereo perso contro un ostacolo: Hattorf, Philippsthal", lost against an obstacle. Before, it read "lost against the terrain".

THE HIGHLIGHT: A CRASH NOW SAYS WHAT IT HIT
When the aircraft is lost, the log, the events and the debriefing now say whether it hit the ground or an obstacle, and which one: "URTO CONTRO UN OSTACOLO: Hattorf, Philippsthal, ALTO 120 M". The name is read from the world files only when the flight ends against an obstacle. It's text only and doesn't touch the fingerprint. On the way out low after its bomb, the test pilot now watches obstacle tops as well as the ground, and it attacks the column the mission file names. "Colonna di Hersfeld" went from FAILED, mark 1, to SUCCESS, mark 5.

THE REST
- The routes of "Lauda" and "Waldheide" now stay beyond the 15 km from the HAWK battery at Kitzingen that their briefings promise. Before, one leg of each passed much closer. Waldheide's briefing now says "south of Kitzingen", because no route ever went west of it.
- "Porta aperta" flown by the test pilot hasn't changed by a step.
- No new key.

By the notes all 864 tests pass, nine of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 36 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My 0.88.1 post said the test pilot fell in "Colonna di Hersfeld" for no reason in the log. It hit a 120 m potash heap. That's fixed, and the log now says so.

WHERE WE ARE, HONESTLY
- Beyond 15 km isn't out of range. "Lauda" is still lost to the Kitzingen battery on the way home. No evasive manoeuvre was added, by the user's decision.
- "Waldheide" now survives Kitzingen, but it's lost on the circuit back at the base. The landing circuit swings outside the base's zone and corridor, and in a conventional war our own air defence fires at unknowns outside the corridors. It was seen and not yet fixed.
- In "Misura" the leg-flying test pilot passes 5.4 m over the top of a 45 m hilltop castle. It doesn't hit it in the tests, but the risk is there, and it's left for a decision.
- After its bomb the test pilot climbs out of the corridor, and the Pact log writes "unknown track outside the sortie plan". It did no harm in the flights measured.
- Nothing has been flown by hand.

I've left out the project's diagram of the new routes on purpose, because it draws range circles around real air defence batteries.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #autopilot #testing #debugging #OpenStreetMap #determinism #devlog
