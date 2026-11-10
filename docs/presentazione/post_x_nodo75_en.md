PRIZRAK — node 75: four bays, a loadout screen, and a test pilot who had to learn the lighter aircraft

Version 0.75.0.

The third node of the weapons programme. Until now the Prizrak always took off with the same fixed load: two KAB-500L and 1,391 kg in all. Now you choose what goes in each bay before take-off, the aircraft carries its real weight and balance, and the cockpit can be set up the way you like it. The weapons are game simulation models, from the project's research files. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours, with the Italian text as it is, from a 0.75.0 build:
- istantanee/nodo75_briefing_v0750.png: the "Porta aperta" briefing, with the new tab above the order: "CARICO E INTERFACCIA: TASTO 0", loadout and interface, key 0. Taken with `prizrak --istantanea-missione <file>`.
- istantanee/nodo75_arma_3x_v0750.png: the ARMA page 150 s into the test pilot's flight, enlarged ×3 without smoothing: two KAB-500L in the main bays B1 and B2 and, on the bottom line, an R-73 in each side bay. Taken with `prizrak --istantanea-missione <file> 150 --pagine 0,1`, then cropped.
- istantanee/nodo75_debriefing_v0750.png: the test pilot's debriefing with the real load: 9 min 13 s, the bomb at 0 m, one HPI out of two and one radar knocked out, PARTIAL, grade 3. Taken with `prizrak --istantanea-debriefing <file>`.
- istantanee/nodo75_timbro_es14_v0750.png: the foot of exercise 14's order, now "Tabella dei voli 01.07.86". Taken with `prizrak --missione ../addestramento/es14_temporali --istantanea-missione <file>`, then cropped.

THE HIGHLIGHT: THE LOADOUT SCREEN
From the briefing, the tab or key 0 opens a screen of 21 rows. For each bay you set the weapon, how many, and the laser code or seeker band. Then rounds and belt for the cannon, and seven rows for the cockpit at take-off. Arrows or the mouse change the values. At the bottom you see the load, the take-off mass and how far the centre of gravity moves. Enter takes off, Esc goes back to the briefing.

There are four internal bays. The two main ones, B1 and B2, take up to 1,600 kg each, and the two side ones, L1 and L2, 200 kg. What fits in a bay depends on size and weight, adapters included. The list depends on the date. A weapon is available only from its service date against the mission's date, and the cannon only from April 1984. The recommended load is one KAB-500L per main bay, one R-73 per side bay and 150 rounds, minus whatever doesn't exist yet on that date. No mission in the game sets its own load yet.

IN FLIGHT
- The aircraft weighs what it carries, and its inertia and balance follow. A KAB leaving bay B1 shifts the centre of gravity 2.1 cm sideways.
- A bay fuel tank fits the main bays and is used first.
- Emergency jettison: Alt+B, or two clicks on the GETTO button of the F7 panel, twice within 2 s. It opens the bays and drops everything, one weapon every 0.15 s and alternating sides, all unarmed, and it's refused on the ground. The 0.15 s is a game proposal. The new key is in the keys appendix, on the keyboard overlay and on the options' controls page.
- Only the KAB-500L can still be released armed. Aiming and release for the other weapons come with node 76. Laser codes, seeker bands and the cannon belt are only data for now, for nodes 77 and 79.
- Tapes now carry the load and the interface, and older tapes replay with the old fixed load.

THE TEST PILOT
With the real load the test pilot crashed at 247.7 s. Up to the release the flight was almost the same. The real load is 80 kg heavier than the old fixed one, and the KAB still lands 0 m from the point. After the release, though, the aircraft is 534 kg lighter, as it should be. It came back down from 4 km faster, and at 50° of bank the pull-out wasn't enough. The project measured it by taking out one thing at a time. The lighter mass was the cause, not the shift in balance. The orchestrator chose to change the pilot and not the physics. After the release, in a dive steeper than 10°, it now banks at most 20° instead of 50°.

Merged with node 74, the new fingerprint is 44FBA7ECE91E8C71: 33,203 steps, home past point U, PARTIAL, grade 3. By the notes all 530 tests pass, and every reference tape replays faithfully. Node 74's real-damage test now flies with the old fixed load. With the real one the same missile bursts at 13 m, not 11, and doesn't reach engine 2.

CORRECTIONS
- My 0.73.1 post said exercise 14's stamp still read 17.10.86. Fixed: the stamp now takes the date from the exercise file.
- My node 74 post gave the fingerprint CFDB6DAE5E08FE1B. That was the fixed load. With the real load it's the one above.

WHERE WE ARE, HONESTLY
- On the ARMA page the line with the side bays sits on the page's bottom edge and is cut in half, as in the image. I've passed it on.
- Adapter masses, the cartridge box position and the jettison interval are estimates or game proposals.
- The test pilot flies with "they don't shoot you down", and its fix touches only one line of its own flying.
- Nothing has been flown by hand yet. Next is node 76, the GSh-301 cannon.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Bays, adapters, service dates and jettison: public sources named in the project's research files 21 and 29. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #loadout #physics #determinism #devlog
