PRIZRAK — 0.72.6: five bugs found by reading the manual

Version 0.72.6.

Writing the manual sentence by sentence against the code, back in 0.72.1, turned up places where the honest sentence was "this doesn't work yet". Five of them are fixed now, and all five change the simulation. The details are the project's, from its build notes and manual. I didn't re-measure them. The test pilot's fingerprint is unchanged, 104F47F961AB2EEA.

No images: these are changes in behaviour, not in the picture.

THE HIGHLIGHT: NOT EVERY PHANTOM CAN LOOK DOWN
Until now every NATO quick-reaction fighter carried the F-15's APG-63, a pulse-Doppler radar that sees down into ground clutter. That was wrong for half of them. Now:
- F-15s keep the APG-63.
- The RAF's Phantom FGR.2s at Wildenrath get the AWG-12, also pulse-Doppler.
- The Luftwaffe's F-4Fs at Neuburg and Wittmund get the APQ-120, a plain pulse radar. Looking down it's almost blind, and it sees less far. Fly low under an F-4F and its radar won't find you. Only the crew's eyes can.

The APQ-120 and AWG-12 ranges are estimates from secondary sources.

THE OTHER FOUR
- Navigation lights at night. Civilian pilots used to see you only by your formation lights. Now bright navigation lights count like daylight, seven times in ten within 1,500 m, and dim ones like formation lights, one in two. Lights off, it's still one in ten within 300 m. All estimates.
- Inertial drift. The error always grew in the same direction, in every flight, because the avionics seed was always 1986. Now the direction depends on where and when you leave, the sortie number and the airframe. Within one flight it still drifts one way. After an hour at 3 m/s you're still almost 11 km from where you think.
- RSBN counts as an emission. While a ground station is your source for a position fix, the RSBN radio is transmitting, and the exercises' emissions measure now counts it.
- Evidence says what was heard. A listening station that identified you used to report "it heard the Relyef", whatever it actually heard. Now it names it: weather radar, Relyef, radio altimeter, Doppler or RSBN.

Tapes from before 0.72.6 replay with the old behaviour, so they stay faithful. The notes list the tapes re-checked, plus a new one from this version. The test pilot's flight has no failures, and the F-4Fs from Neuburg don't change how it ends, so the fingerprint stays.

CORRECTIONS
- In my 0.72.1 post, exercise 6 drifted "half a metre a second". It still does, but no longer always in the same direction.

WHERE WE ARE, HONESTLY
- The F-4 radar ranges and the chances of being seen by night are estimates.
- Nothing has been flown by hand yet. Still no career, no countermeasures, no whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. Fighter radars: secondary sources named in the project's research file 04. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits, and two synthetic warner tones of the project's own. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #ColdWar #stealth #simulation #radar #F4Phantom #bugfix #devlog
