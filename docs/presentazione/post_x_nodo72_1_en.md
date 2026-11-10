PRIZRAK — 0.72.1: the manual catches up with the game, and an exam that couldn't be passed

Version 0.72.1.

A fix release, mostly paper. The pilot's manual now matches the game, and one of the new exercises from my last post is rebuilt, because as written it couldn't work. The numbers are the project's, from its build notes and manual. I didn't re-measure them. The simulation and the test pilot's fingerprint, 104F47F961AB2EEA, are unchanged.

No images this time: nothing new on screen except one exercise and a few tooltips.

THE HIGHLIGHT: FIVE CHAPTERS THAT WERE MISSING
The first volume of the manual had gaps where whole systems already existed in the game. Now it has five new chapters, about 14,700 words of Italian between them:
1. Introduction: what Prizrak is, the aircraft in two words, the theatre, how you play, your first flight.
4. Navigation: where the computer thinks you are, inertial drift, dead reckoning on the Doppler, the position fix, RSBN and ADF radio aids, the maps, waypoints and the autopilot, and beacons that go quiet or lie in wartime.
5. Signature and stealth: radar signature by aspect and band, what makes it worse, a damaged coating, the beam and the Doppler notch, your own emissions, contrails, being seen by eye, heat, and the evidence you leave.
10. The enemy: who watches, the air picture and the control centres, quick-reaction fighters, ground defences, the E-3, evidence and escalation, and their weak points.
11. Weather, night and Moon: weather regimes, clouds, rain and fog, wind and turbulence, storm cells and ice, the Groza weather radar, Sun and Moon, night vision, lights and trails.

Every chapter ends with a section on what isn't in the game yet. Chapters 2, 3, 6 to 9, 12, 15 and the key appendix were checked sentence by sentence against the code, and the glossary gains 20 entries.

CORRECTIONS
- Exercise 6, "Navigation and FIX". In my last post: fly the route on the autopilot, fix your position by flying over the Vieselbach substation, arrive at the last point with under 300 m of inertial error. It couldn't work that way. With nothing broken the inertial platform doesn't drift, and the game refused an overflight fix with the autopilot flying the route. Now the instructor switches off the Doppler, the platform drifts at half a metre a second, and you fix your position with the turret on a known point: the 8th Guards Army headquarters at Nohra, in the target list, filter BASES. The bar for a 5 is now under 50 m. By the exercise file, without a fix you arrive about 95 m out, and with one, less than half that.
- Stale tooltips. In my post on 0.66 I said the oxygen tooltips told the truth. Not all of them did. The oxygen and pressurisation switches still said the pilot didn't breathe yet, which hasn't been true since the pilot's body arrived. The IFF said nobody interrogates, but our side does, with the code of the day. All fixed. The SPO-15 volume knob is still not connected, because the warner has no sound yet, and its tooltip now says so plainly.

WHERE WE ARE, HONESTLY
- A manual checked against the code by the project itself is still not a manual checked by a player. The notes don't say anyone has learned the game from it yet.
- Nobody has flown the new exercise 6 by hand, or any exercise.
- The SPO-15 is silent. The IFF has no emergency code.
- Still no career, no spoken flight director, no refuelling, no flying in pairs, no whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #stealth #simulation #documentation #manual #navigation #devlog
