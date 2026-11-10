PRIZRAK — 0.72.5: the manual for making your own missions, and a key to every label in the cockpit

Version 0.72.5.

Documentation only: the game and the test pilot's fingerprint, 104F47F961AB2EEA, are unchanged. Two new pieces of the pilot's manual, written in Italian. The details are the project's, from its build notes and the manual itself.

No images: nothing on screen changes.

THE HIGHLIGHT: CHAPTER 14, EDITOR, SEED AND SWAPPING
The quick mission, the editor and swapping missions and tapes had grown inside the missions chapter. Now they have a chapter of their own, about 2,200 words, with three things that weren't written down before:
- The quick mission code, sign by sign. Take R-14PBA-0001J6. After R- come the target type (1, a HAWK battery), the time of day (4, night), P for peace or G for war, B from base or V airborne, A for the whole theatre awake or S for the target's own defences only. After the dash comes the seed in six base-36 digits: 0001J6 is 1986. The code isn't typed into the game. You set the same rows and the same seed, and the same code should reappear underneath.
- The mission file, key by key, as the game reads it: weather regime, minimum tension, departure, waypoints, and objectives by role, site, column, place or point. Anyone can write one in a text editor.
- Missions that replay the same. Every flight is deterministic, so the same mission and the same inputs give the same flight, step by step. The code is the whole quick mission in fourteen characters. It isn't the four-digit mission code in the briefing, which is the sortie's authentication code for the radio panel and changes every sortie.

The chapter ends with what the project's vision promises and the game doesn't have yet:
- a layered editor with NATO forces placed one by one, including E-3 orbits;
- hand-written triggers and win conditions;
- your own briefing photos and maps;
- a code for hand-made missions;
- packages bundling a mission with its photos and an integrity check;
- date checks on weapons and systems;
- a library of ready missions beyond the six and the fifteen exercises.

APPENDIX B: THE LABELS
Every abbreviation on the panels, the displays, the HUD and the SPO-15: what it means, where you read it, and which chapter explains it. The keys, page by page, stay in appendix A. Left out on purpose: the test bench's labels, which you never see in flight, and whole lines and messages, which are sentences and not abbreviations.

WHERE WE ARE, HONESTLY
- In my node 64 post the example code was R-00PBA-0001J6: the same seed, with random target and time. Both are valid.
- A manual is only as good as its first reader. The notes don't say anyone has made a mission from chapter 14 alone.
- Nothing has been flown by hand yet. Still no career, no countermeasures, no whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits, and two synthetic warner tones of the project's own. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #ColdWar #simulation #documentation #leveleditor #modding #procgen #devlog
