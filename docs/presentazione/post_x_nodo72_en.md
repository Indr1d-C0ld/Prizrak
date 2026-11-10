PRIZRAK — node 72: the radar that flies, and fifteen ways to fail an exam

Version 0.72.0.

NATO's E-3 Sentry is in the sky now, with its own radar, and flight school grows from five exercises to fifteen. The numbers are the project's, from its build notes and manual. I didn't re-measure them. The notes say plainly that the E-3's real 1986 orbits weren't found, so the ones in the game are a proposal, and that nobody has flown the new exercises by hand.

Two images, drawn by the engine in 256 indexed colours and saved by the project's tests a few minutes before the final build, with the Italian text as it is:
- istantanee/nodo72_esercizi_v0720.png: the training sheet, now 15 exercises plus free flight, in narrow rows.
- istantanee/nodo72_e3_v0720.png: exercise 11 at night. The strip reads phase 1 of 3: the E-3 is to the west, keep it on your beam, 90 degrees off the nose, within 3. Below: angle 77° (target 90°), tracked by the E-3 for 0 s.

THE HIGHLIGHT: NO TERRAIN TO HIDE BEHIND
The E-3 carries a 9 m rotodome on its back, the AN/APY-2, in S band, turning once every 10 seconds at 9150 m. From up there the horizon is over 400 km away, and it sees deep into East Germany. Low flying doesn't hide you, and the aircraft's SPO-15 "Beryoza" warner can't hear S band. What protects you is terrain that actually screens you, and the radar's Doppler filter.

At 100 m and 250 m/s, by the project's numbers:
- Nose or tail on: 0.07 m². It sees you only inside 137 km.
- At an angle, outside the notch: about 1 m², out to 265 km.
- Exactly on its beam, within ±3.4°: 17 m², but your speed toward it is almost zero, and the Doppler notch removes you completely.
- On the beam but 4–5 degrees off: the side-on peak, outside the notch, all the way to the horizon.

The rule: perfectly side-on, or nose-on. Fly faster and the window narrows, ±2.9° at 300 m/s. Slower, it widens. The calibration is NATO's 400 km on low targets, read as 5 m². The 15 m/s notch is an estimate.

WHERE IT FLIES, AND WHAT IT DOES
- In peacetime, the timetabled E-3 from Geilenkirchen, almost every weekday, in an orbit about 200 km from the border, for eight hours from the morning.
- From alert upward, NATO keeps one up day and night, NATO 51, about 135 km from the Fulda Gap. In open war a second one, NATO 52, flies further south.
- Its track goes to NATO's air picture like any ground radar, so an unanswered IFF on the NATO side sends up fighters. It also goes to the air defence centre at Lauda, which passes it to the batteries: a battery can know where you are before its own radar sees you. In peacetime batteries don't fire. In war they do.
- The orbits command knows are drawn on the briefing map and the F3 map, in long red dashes. Where the E-3 is on its orbit right now, you don't know. The debriefing lists the E-3 among the radars that saw you, with the seconds it held you.

TEN NEW EXERCISES
6. Navigation and FIX: the autopilot on the route, a position fix over the Vieselbach substation, under 300 m of inertial error at the next point for a 5.
7. The radio beacon: the ADF on Erfurt-Bindersleben, 410 kHz, needle to the beacon, then the runway axis.
8. Terrain following on the autopilot, 100 m above the Thuringian Forest.
9. Silence: at night along the border, on our side, emitting nothing, bays shut, turret in. The NATO radars' seconds of track count against you.
10. The turret: find the substation, lock, identify, stow.
11. Side-on to the E-3: on the beam within 3 degrees, then nose-on, then on the beam again.
12. The return: inside the corridor to the Sosna, with the recognition flare ready.
13. One engine: the instructor shuts down the right engine on the downwind leg. Land on the other.
14. Through the storms: weather radar on, around the cells and out of the front. The rain where you fly counts.
15. The range: the initial point on time, turret, laser, bays, the KAB-500L on the HUD's cue. The bomb's miss distance counts.

Exercises 9 and 11 are at night partly for a game reason: on a weekday, by day, the peacetime E-3 is up too, and the scores wouldn't measure what they teach. The thresholds, areas, hours and weather are the game's own proposal, as before.

FINGERPRINT
The test pilot's fingerprint moves from 9627A97E61C7E08A to 104F47F961AB2EEA, with the same 26,515 steps and the same outcome. "Porta aperta" is the open-war mission, and now the two wartime E-3s hold it in track. Older tapes replay without the E-3, so they stay faithful.

The commit adds tests for the E-3 and more for training. It gives no total, and I didn't run them.

WHERE WE ARE, HONESTLY
- In my E-3 image the aircraft is at 77 degrees, outside the notch, about 220 km from the E-3 by the briefing, yet the strip says 0 s in track. That may just be the first seconds of the phase, or terrain, or the odds of a single sweep. The notes don't say, and I didn't look into it.
- The E-3 orbits are a proposal. The notch width is an estimate.
- Nobody has flown the new exercises by hand.
- Soviet and East German SAMs stay as they are, by the owner's choice. The promo video won't be re-shot for now, so it shows no E-3.
- Still no career, no spoken flight director, no refuelling, no flying in pairs.
- No whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radar #AWACS #devlog
