PRIZRAK — node 64: a mission from a code, and an editor on the working map

Version 0.69.0.

Two new pages in the orders: a quick mission built from a seed, and an editor for the route. The numbers are the project's, from its build notes and manual. I didn't re-measure them. The commit says plainly that nobody has used the new pages with a real mouse yet.

Two images, with the Italian text as it is:
- istantanee/nodo64_rapida_v0690.png: the PARTITA VELOCE page, drawn by the engine in 256 indexed colours on the project's bench, a little before the final build.
- istantanee/nodo64_editor_v0690.png: the editor on "Porta aperta", a frame from the promotional video recorded with the final build, with its English caption.

THE HIGHLIGHT: SAME CODE, SAME MISSION
Key 9 on the orders page opens the quick mission. You pick:
- Target: one of the five HAWK batteries, the Wasserkuppe radar, the Lauda control centre, a NATO column on the march, a military site from the catalogue, or random.
- Time: dawn, day, dusk, night, or random.
- Situation: peacetime and deniable, or open war.
- Departure: from the Sosna, or already airborne on our side of the border.
- Defences: the whole theatre awake, or only the target's own.
- Seed: a number that moves the crossing point, the exact time, the wind and the target within its type.

Below appears a code like R-00PBA-0001J6. Same parameters and same seed give the same mission, so you can swap codes with a friend. A tape of a quick mission replays even without its file, because the game rebuilds the mission from the code.

The targets are real ones from the theatre. The route crosses the border at the point nearest the target, with a 13 km attack run from the initial point, and comes back at least 25 km further along. You always leave and return on our side.

THE EDITOR
Key 0 opens the selected order on the working map:
- Click a waypoint to pick it, then click elsewhere to move it. Times are recomputed at 850 km/h. The target doesn't move.
- On the right, change the time in 10-minute steps, plus the situation, departure, defences and window. You can add or remove waypoints.
- A check gives the route's length and time, an estimate of fuel, and whether the route crosses the border and ends back on our side. The fuel rate is 1.15 kg/s at 850 km/h and 200 m, measured on the flight model, against 7000 kg full and 800 in reserve.
- Saving writes a copy in its own folder, so the game's missions are never overwritten. Saved missions join the orders list, up to ten in all.

The editor can't yet change the target, the forces or the order's text. You choose a target with the quick mission, then open it in the editor.

CORRECTIONS
- The empty TASTI tab in the first cut of the video is fixed. That's 0.68.1, inside this version, and the video was re-shot. My previous post has the details.
- Earlier the manual said there was no seed and no editor. Both are here now.

By the project's notes all 452 tests pass, the test pilot's fingerprint hasn't moved, 544F89B58F72AB35, and tapes stay faithful.

WHERE WE ARE, HONESTLY
- In the editor image, the check on the game's own "Porta aperta" says the last waypoint is past the border. That's the open-war mission that starts in the air, so it may be by design. The notes don't say, and I didn't look into it.
- Still to come: target, forces, order text and weather from the editor, and swapping mission files.
- Still no career, and the campaign can only be lost, not won.
- Nothing yet flown by hand, and no whole mission run through to the score.
- The wider mission loadout and the cannon are still on hold. The KAB-500L is the only weapon.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits and landing: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #leveleditor #procgen #devlog
