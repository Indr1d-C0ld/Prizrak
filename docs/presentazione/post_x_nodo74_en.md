PRIZRAK — node 74: damage that breaks parts, not boxes

Version 0.74.0.

The second node of the weapons programme. Until now damage came from tables by distance: this far from the blast, this much broken. Now every warhead and every target is a game simulation model built from published formulas, and damage happens to the parts inside each thing. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours, with the Italian text as it is, from a 0.74.0 build:
- istantanee/nodo74_debriefing_v0740.png: the test pilot's debriefing for "Porta aperta": route flown and planned, the bomb at 0 m, one HPI out of two and one radar knocked out, PARTIAL, grade 3. The red line at the bottom reads "REGOLE NON STANDARD: NON TI ABBATTONO", non-standard rules, they don't shoot you down. Taken with `prizrak --istantanea-debriefing <file>`.
- istantanee/nodo74_eventi_v0740.png: the same flight's EVENTS page. At 23:09 the bomb hits, and the PAR, the HPI and the generator are out, while the CWAR and three launchers are only damaged. At 23:37 a HAWK missile bursts 11 m away and its fragments reach engine 1. Taken with the same command and `--debriefing-pagina 1`.
- istantanee/nodo74_impatto_v0740.png: the TV sensor on the attack run's bench start, two seconds after the KAB-500L lands on the HPI. Taken with `prizrak --da 50.180508,10.022447,1000,90 --attacco --vista sensore --istantanea-volo <file> 26`.

THE HIGHLIGHT: A TARGET HAS INSIDES NOW
Each thing that can be hit has a skin and parts behind it: a radar has its reflector and electronics, a generator its engine and its diesel, a launcher its missiles. A fragment that gets through the skin and reaches a part with enough energy can damage it, and a second hit can lose it. A broken part that matters puts the whole thing out. Pierced fuel can catch fire, and hit munitions can cook off later. Damaged things stay damaged, and a second attack finds them that way.

Every one of those draws comes from the flight's seed, so a tape replays the same damage every time.

THE MODELS
- Warheads by type: blast, fragmentation, penetrating, incendiary and fuel-air. Shaped charges are out, like the cluster bombs.
- Each is described with textbook public formulas: Kingery-Bulmash for blast, Gurney and Mott for fragments, the 1961 THOR equations for what a fragment goes through, and Young for penetration, with the blast after it.
- Craters come from how deep the bomb went off. A blast inside a building, a pierced hangar, and traffic on the roads are handled too.
- Fire in fields and woods follows Rothermel's spread model with Anderson's fuel models, by moisture, wind and slope.
- Secondary explosions and cook-offs come from one deterministic process per burning thing.
- The KAB-500L's blast is now worth 145 kg of TNT, down from 159, from its charge and casing. The crater on contact stays 4.7 m.

THE TEST PILOT AND THE HAWK
The HAWK's missile now hurts the Prizrak through the same fragment model. With physics alone, a burst within 30–40 m would wreck the aircraft almost every time. The project scaled that down so that at 15 m about four systems are hit on average, the figure the earlier research asks for. That's a game proposal, written as such.

On the test pilot's run the first missile still bursts 11 m away. In 0.73 the Prizrak came out unhurt on a lucky draw. Now the fragments hit both engines and fuel tank T1 and jam the left flap. Engine 1 burns, the fire reaches hydraulics 1, and a minute later engine 1 explodes. With real damage the flight ends there, and that's now a test of its own. The user decided the test pilot flies with "they don't shoot you down", so it comes home on one engine, 67 s later, past point U. The new fingerprint is CFDB6DAE5E08FE1B, with 30,544 steps instead of 26,521 and the same outcome. By the notes all 518 tests pass, and every reference tape replays faithfully.

One bug found on the way: an exploded engine exploded again at every step. It only showed with "they don't shoot you down". Now it stays exploded.

CORRECTIONS
- My node 73 post said "what the explosion then does to the target doesn't change yet". Now it does.
- In my research post the KAB-500L was 534 kg with a 360 kg warhead. That still holds. Only its blast equivalent changed, as above.
- From this node the test pilot's fingerprint comes from a flight with "they don't shoot you down", so it doesn't compare directly with earlier ones.

WHERE WE ARE, HONESTLY
- The fragment scaling on the Prizrak is a game proposal, and the KAB's casing is an estimate.
- Many thresholds are estimates, such as the one for a blast confined inside a building.
- In my run's log the HAWK burst also cracks the left wing root. The build notes don't mention it.
- Nothing has been flown by hand yet, and no whole mission run through to the score with real damage. In missions only the KAB-500L and the HAWK's missile fly. Next is node 75, the loadout and the bays.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Blast: Kingery-Bulmash, Swisdak and Jarrett. Fragments: Gurney, Mott and the 1961 THOR equations. Penetration: Young. Fire: Rothermel's spread model with Anderson's fuel models. All by way of the project's research files 16, 29 and 31. The other air traffic, radar, radio, landing, training, body, structure, weapon, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #physics #determinism #damagemodel #devlog
