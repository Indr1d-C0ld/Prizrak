PRIZRAK — 0.72.2: the strike camera keeps rolling, and the briefing map zooms out

Version 0.72.2.

Two small interface fixes. Both change only what's drawn, so the test pilot's fingerprint is unchanged, 104F47F961AB2EEA. The details are the project's, from its build notes and manual.

Two images, drawn by the engine in 256 indexed colours, with the Italian text as it is:
- istantanee/nodo72_2_registratore_v0722.png: the debriefing of "Porta aperta" from a run in the external view. Bottom left, the recorder's frame of the turret TV, taken while the turret image wasn't on screen.
- istantanee/nodo72_2_briefing_e3_v0722.png: the briefing of exercise 11, side-on to the E-3. The map now opens out to 50 km a square and shows the E-3 NATO 51 orbit in red dashes, west of the Rhön.

THE RECORDER
The aircraft's recorder keeps one frame of the turret TV while a bomb is falling, and the debriefing shows it. Until now it only took that frame if the turret image was actually on screen. In the high view, the external view, or with the right-hand display on another page, the debriefing had no picture. Now the game draws the turret separately, for the recorder only, whenever it wasn't drawn that frame and a bomb is in the air. A test checks it in the external view.

THE BRIEFING MAP
An exercise that measures something against the E-3 now opens the briefing map wide enough to take in the orbits flown at that level of tension. Before, exercise 11 opened on a 5 km scale around its area, and the orbit it's about was 220 km off the sheet. I saw that in the bench images for my last post on 0.72, but I didn't mention it.

Checked and left as they are, by the notes: the HUD's halo is already readable against a bright sky, and every take-off still starts from the same cockpit setup: nose view, MAP and TV pages, map at 40 km, ADF and RSBN on their default channels. The manual now says that's how the ground crew leaves it, and it's also what keeps every tape the same.

WHERE WE ARE, HONESTLY
- In the briefing image the peacetime E-3 orbit sits at the left edge, and its label is cut to "…3 IN PACE". Exercise 11 is at night, at alert, so the one that matters, NATO 51, is fully on the map.
- The recorder still keeps only the last frame. To see the whole flight there's the replay.
- Nobody has flown the exercises by hand. Still no career, no spoken flight director, no whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #UI #devlog
