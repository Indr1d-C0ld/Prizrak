PRIZRAK — node 73: one ballistics engine for everything that falls or is fired

Version 0.73.0.

The first code of the weapons programme. Until now the game had two weapons, each with its own path through the code. Now there's one engine for every family. The weapons are game simulation models, built from published formulas and open historical data, at the level of detail the game needs and no finer. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

A falling bomb looks the same as it did. What changed is the maths under it. Three images, drawn by the engine in 256 indexed colours, with the Italian text as it is, from the 0.73.0 build:
- istantanee/nodo73_impatto_v0730.png: the TV sensor 25 seconds into the attack run, on the smoke of the KAB-500L's impact at the battery. The bomb went at 9.5 s, and the log lists a generator out and a launcher and a truck damaged. Taken with `prizrak --da 50.180508,10.022447,1000,90 --attacco --vista sensore --istantanea-volo <file> 25`.
- istantanee/nodo73_caduta_2x_v0730.png: the lower HUD at 120 m, enlarged ×2 without smoothing. "CADUTA 7.2 S" is the predicted fall, now from the same model as the bomb at a coarser step, with how far long and wide it would land. "OLTRE" says the good release point is already behind you. A crop of `prizrak --da 50.1635,10.0742,120,45 --istantanea-volo <file> 6`.
- istantanee/ricerca_armi_kab_v0730.png, shared with my research post: the ARMA page with the KAB-500L's launch zone, 2.3 to 5.4 km. That's the node 15 table, kept because the new physics didn't move the window.

THE HIGHLIGHT: THE AIR IS REAL NOW
Every weapon flies as a point mass with drag by Mach number, integrated in small steps of 1/120 s. The air comes from the standard atmosphere and the day's weather, temperature by height, and the wind from the weather too, at 16 heights above the ground. A free-fall bomb now drifts with the wind on its way down. The prediction used for the HUD runs the same model at a coarser step. It takes 0.38 ms for a 26-second fall, against 0.81 for the old method.

Five families share one data format: free-fall bomb, retarded bomb with a parachute or air brake, guided bomb, missile, and gun round. Rounds live in one compact list kept in firing order, built for bursts of hundreds.

WHAT THEY HIT
- The ground, water down to the bottom, and the bodies of the world: buildings, walls, roofs. Until now a bomb went straight through a roof. Now it stops on it, or goes through it and then the floor.
- Delayed fuzes penetrate before going off, using Young's public penetration equations for soil and concrete.
- Fuze types at game level: impact, delay, proximity and height, with arming time and self-destruct.
- What the explosion then does to the target doesn't change yet. That's node 74.

THE BOMB BAY
The ejector that pushes a bomb clear of the bay is now 4 m/s, down from 6, from the research file. That moved the test pilot's fingerprint from 104F47F961AB2EEA to E31E14DB4DDD1603, with 26,521 steps instead of 26,515 and the same outcome. The bomb now lands 0 m from the aim point instead of 1, and the return past point U comes six steps later.

The KAB-500L's release window was re-measured with 5,940 real drops under the new physics, at six heights, and 2,970 more under the old. The window didn't change beyond the grid's step. The table in the game, from node 15, stays as it was, and it's more cautious than this measurement.

THE LIST
46 weapon files in the game's data, each value with its source and confidence, or marked ESTIMATE:
- the Prizrak's cannon rounds, plus NATO's M61 and Vulcan rounds for later nodes;
- four air-to-air missiles;
- five guided weapons;
- general-purpose, retarded, anti-runway, incendiary, fuel-air and special bombs.

Out of the list:
- cluster bombs and dispensers;
- the R-27T and R-24;
- the KAB-1500TK;
- the Kh-25, Kh-27 and Kh-23 families. The user took these out because their rail launcher would need an invented bay mechanism, and with them go all command-guided weapons.

CORRECTIONS
- My research post said the KAB-500L weighs 534 kg. It now does in the game too, with a 360 kg warhead.
- My 0.72.7 post said the old reference tapes from 0.54 to 0.70 no longer exist. From this node the checks use a fixed set kept outside git, with a note per tape: the video's "Porta aperta", the test pilot from the 0.66, 0.69 and 0.72.6 builds, three peacetime flights with the whole theatre awake, and the 0.73 pilot. All replay faithfully.

WHERE WE ARE, HONESTLY
- The release cue doesn't know about wind. That piece is on hold and will be decided by the project lead. A free-fall bomb in a strong wind will still miss.
- With the common drag and the thrust figures from enthusiast forums, the missiles fly slower than their published speeds. The files say so, and tuning waits for guidance in nodes 77 and 78.
- No weapon fires or flies with new guidance yet. The new guidance types are only read and checked. Only the KAB-500L and the HAWK's missile fly in a mission.
- Several service dates are estimates. The anti-runway bomb with a rocket boost is a game proposal, because the point-mass model can't pitch it down to its dive angle.
- Ground layers, soil and water values for penetration are estimates.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Weapons, munitions and their dates: public sources named in the project's research files 29 and 30 and in each weapon file. Penetration: Young's equations, by way of research file 16. Weather on trajectories: research file 31. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. The other air traffic, radar, radio, landing, training, body, structure, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #ballistics #physics #determinism #devlog
