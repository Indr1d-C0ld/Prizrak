PRIZRAK — 0.73.1: a sky that stood still, a bomb NATO couldn't have seen, and dead radars that kept reporting

Version 0.73.1.

A correction, not a node: the bugs found while writing the manual's second volume, on the sensors and the world. The numbers are the project's, from its build notes and manual. I didn't re-measure them. By the notes all 503 tests pass, the test pilot's fingerprint is unchanged, E31E14DB4DDD1603, and every reference tape replays faithfully.

Three images, drawn by the engine in 256 indexed colours, with the Italian text as it is, from a 0.73.1 build. The clouds now move, and a still frame can't show that, so they show exercise 14 on its new date:
- istantanee/nodo73_1_es14_briefing_v0731.png: the exercise 14 order, "1 luglio 1986, ore 15:00": cold front and storms, the RCS page and then the weather radar, red is a cell, fly around it. The stamp at the bottom still reads "Tabella dei voli 17.10.86", the old date. Taken with `prizrak --missione ../addestramento/es14_temporali --istantanea-missione <file>`.
- istantanee/nodo73_1_es14_cabina_v0731.png: two minutes in, flown by the test pilot, in phase 2 of 3, "to point B, going around the weather radar's reds", in rain at 31 dBZ under the front's grey layer. Taken with the same command and `120` after the file name.
- istantanee/nodo73_1_es14_esterna_v0731.png: the same moment from outside, with `--vista esterna`: the Prizrak under the cloud base, low over the fields.

THE HIGHLIGHT: THE FIXED SKY HAD STOPPED THE CLOCK
In the editor and in free flight you can pick a fixed weather regime instead of the theatre's own: high pressure, low stratus, a cold front, thunderstorms and so on. Until 0.73.0, fixing the regime also froze time. The clouds never moved, and no storm cell was ever born, even under COLD FRONT or THUNDERSTORMS. Now the values stay fixed, at mid-life and at noon, so there's no night fog, but the clock runs. Clouds move, and cells are born and die as in the theatre's weather, with the season of the date.

That exposed exercise 14, "Through the storms". It was flown on 17 October, and in October the model allows only 12% of July's cells. A cold front at mid-life makes 1.8 an hour across the whole theatre, and at 15:00 there was none within 60 km of the exercise. The user decided to keep the weather rule as it is and move the exercise to summer. It now flies on 1 July, the first July day on which the model gives at least one live cell in the exercise area for all six minutes of its phases. The date in exercise files used to be text only. Now the game reads it, for the sky, the day's map and the debriefing.

THE BOMB IN EAST GERMANY
In peacetime NATO batteries launch only after a bomb has fallen. Until now any bomb counted, even deep in East Germany, where NATO could neither see nor hear it. The user decided that weapons are released only by a bomb that goes off west of the inner German border, or one that breaks or damages something of NATO's. A bomb on our side within 10 km of the line only raises the alert: the border observers hear the blast and at night see it, without knowing whose it was. That 10 km is a game proposal. Further east nothing changes.

THE OTHER FIXES
- Clouds and wind. Every cloud layer drifted west at three times the surface wind, whatever its direction. Now each layer goes with the wind at the middle of its height, where that wind blows: low layers slowly, cirrus with the jet. That counts in the simulation, because clouds hide the target from the turret, the laser and eyes on the ground.
- Dead radars. A search radar destroyed by a bomb while it was tracking the Prizrak kept that track for ever, so the air defence centre stayed informed and the battery stayed on to you. Now a broken radar reports nothing.
- The forecast on the briefing gives the base of the lowest layer, not of the first one in the file, which in a prefrontal sky was the high one. Valley fog has its own line and no longer counts as cloud.
- The HUD's halo is redone when the palette changes, from day through dusk to night. Before, it kept the first frame's.
- The data fingerprint written in every tape now also covers the world, the map and the air traffic files, which decide collisions, roads and flights. Older tapes are checked against the fingerprint as it was then.

All of this is behind a new replay rule, off for older tapes, so they keep the old behaviour. The manual's first volume, chapters 10 to 15, says what changed and from which version.

CORRECTIONS
- My 0.55 post said that after the first bomb and 20 s the alarm goes round and the batteries fire. In peacetime that now needs a bomb on NATO's side of the border or on something of NATO's.
- My 0.72 post listed exercise 14 as weather radar on, around the cells. Until this version, there were no cells to fly around.
- My 0.70 post offered a fixed regime "to a cold front with storms". The storms were drawn only where the weather radar showed cells, and a fixed regime had none.

WHERE WE ARE, HONESTLY
- The test pilot flies "Porta aperta" under a fixed clear sky with no layers or cells, no search radar breaks, and it's a wartime mission, so none of these fixes reaches its fingerprint. They're covered by their own tests.
- The 10 km heard from the border is a game proposal, and the fixed regime stays at noon.
- Exercise 14's order now says 1 July, but the stamp at its foot still says 17.10.86. A line of text in the exercise file, and I've passed it on.
- Nothing has been flown by hand yet, and no whole mission run through to the score. In missions only the KAB-500L and the HAWK's missile fly. The weapons programme goes on with node 74, effects and damage.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Weather and the 1986 forecast: the project's research file 07, with ERA5 (Copernicus Climate Change Service) for tuning, by way of the research notes. NATO's peacetime engagement rules: the project's research file 23. Groza radar and the Russian storm-avoidance norm: research file 22. The other air traffic, radar, radio, landing, training, body, structure, weapon, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #weather #determinism #replay #bugfix #devlog
