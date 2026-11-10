PRIZRAK — 0.72.3: same pixels, less time

Version 0.72.3.

A speed fix. Nothing on screen changes, and that's the point: the project compared eleven frames before and after, and they're identical to the pixel. The numbers are the project's, from its build notes. I didn't re-measure them. The test pilot's fingerprint is unchanged, 104F47F961AB2EEA.

No images: a before and after would be the same picture twice.

THE HIGHLIGHT: MEASURE FIRST
Before touching anything, the project timed each stage of a frame with temporary stopwatches, removed afterwards. The cockpit costs 0.2 ms, not the 23 an old note claimed. The time goes into the world: terrain, the models of the populated world, everything placed on the ground, and a second pass of the world for the turret's TV image.

So two changes:
- Objects in the world: their triangles are now prepared in blocks in parallel, and rasterised in bands of rows. Each pixel is worked out on its own, and the triangles keep their old order, so the image comes out identical.
- Threads: one fixed team of worker threads for terrain and objects, instead of about twenty threads opened and closed for every band and every list. If the team is busy, the work is done in place.

Tried and dropped: splitting or narrowing the terrain bands. They cost mostly in walking the blocks, not the rows, so that tripled the work.

The project's timings, taking turns between old and new on a loaded machine:
- Over Erfurt: 50.6 to 39.2 ms a frame.
- Over Frankfurt: 56.3 to 46.4.
- External view: 33.3 to 28.5.

That's 15 to 22% less, depending on the scene.

The eleven frames compared: the cockpit by day and night over countryside, Erfurt and Frankfurt, the high view, the external view, the map, cumulus, stratus and above the clouds.

CORRECTIONS
- In my node 6 post I gave 23 ms for the front cockpit and said keeping its still parts in memory was the first saving available. That 23 ms was the whole frame, and the cockpit is a tiny part of it, so that saving was never there. The world is where the time goes.

WHERE WE ARE, HONESTLY
- Even after this, 39 to 46 ms over a city is about 22 to 26 frames a second on that machine, under load. Better, not smooth.
- These timings were taken on a busy machine, as the notes say, so they're not directly comparable with the 35–50 ms for full cumulus in my 0.70 post.
- Nobody has flown the exercises by hand. Still no career, no whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #ColdWar #simulation #optimization #multithreading #rendering #devlog
