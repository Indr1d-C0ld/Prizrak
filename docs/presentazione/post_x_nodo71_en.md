PRIZRAK — node 71: flight school, Soviet style, graded from 2 to 5

Version 0.71.0.

Training arrives, the way a Soviet regiment did it: numbered exercises split into elements, each with its tolerances for a 5, a 4 and a 3, and an analysis after the flight. Plus free flight, with no grade at all. The numbers are the project's, from its build notes and manual. I didn't re-measure them. The notes say plainly that the grade thresholds are a game proposal, and that nobody has flown the exercises by hand.

Two images, drawn by the engine in 256 indexed colours and saved by the project's tests, with the Italian text as it is:
- istantanee/nodo71_addestramento_v0710.png: the TRAINING sheet. Five exercises and free flight on the left. On the right, exercise 1's phases with the thresholds of each measure.
- istantanee/nodo71_debriefing_v0710.png: the debriefing of exercise 4, the approach through cloud, with the phase sheet in place of bombs and targets. Grade 4, "good". To work on: the final, touchdown.

THE HIGHLIGHT: THE EXAMINER IS A PROGRAM
An exercise is a chain of phases. Each phase has a task, a condition that closes it, and the measures to hold while it lasts: height, speed, bank, heading, vertical speed, distance from the runway axis, localiser and glideslope, sink rate at touchdown, distance from the aiming point, time over a waypoint. The judge keeps the worst deviation of each, and the thresholds turn it into a grade.

It's fair in the details. The continuous measures don't count while you settle, in the last 30 degrees of a turn, in the last 200 m of a climb or descent, or below the inner marker in the final flare. Touchdown, aiming point and timing are taken once, when the phase closes.

The flight's grade: any element at 2 makes the whole flight a 2. Otherwise the average: 4.5 or more is a 5, but only with nothing under 4; 3.5 is a 4; below that, a 3. Not finished, out of the exercise's area, or aircraft lost: 2.

THE FIVE EXERCISES
1. The circuit: the big "korobochka" box of the MiG-21 and MiG-29, from the runway. Four left turns at 600 m, gear down abeam, final on the 2°40′ glideslope at 340 km/h, touchdown 250 m past the threshold, roll-out on the axis. Third class, day, simple weather.
2. Area handling: level at 3000 m and 700 km/h, 360-degree turns both ways at 45 degrees of bank, climb and descent at a set rate.
3. Low-level route: three points over Thuringia and back, 200 m above the ground at 850 km/h, each point on time. 10 seconds for a 5. 200 m is the Soviet floor for extremely low flying.
4. Approach through cloud: a stratus at 350 m, descent on the axis, final on the bars.
5. The circuit at night.

The circuit's turns, speeds and aiming point come from the project's research file on landing, which uses MiG-21 and MiG-29 data. The cloud descent follows the MiG-21 profile. The thresholds, areas, hours and weather of each exercise are the game's own. The manual says the project couldn't find the actual Soviet norms of the 1980s.

IN FLIGHT AND AFTER
A strip above the instrument panel gives the phase and its task, and below it the live values against the target, for example "QUOTA 612 (600) M". It's the flight director's voice, written down. It doesn't go on the tape or touch the simulation. The landing guide draws the same four turn points the judge uses.

Free flight: from the runway or already airborne over the Sosna, at dawn, day, dusk or night, in the theatre's weather or a fixed one. Fly where you like. E ends the flight, and so does stopping on a runway. There's a debriefing, but no grade.

Neither is a sortie. You fly the theatre as it is in peacetime, and afterwards nothing has changed: no hours pass, nothing stays broken, and an aircraft lost in training isn't missing from the fleet. NATO is still across the border, though, and watching. Leave the exercise's area and it's a 2.

Anyone can write an exercise: it's a mission file with an [esercizio] section, and the manual's new chapter 13 lists every phase ending and measure.

CORRECTIONS AND FIXES
- My last posts said "still no career". That's still true: training is here, the career that builds on it isn't.
- A replay bug: after a flight under a fixed sky like "Porta aperta", the tape of a flight in the theatre's own weather didn't replay faithfully. Air traffic kept the airports' weather minima from the previous flight. Fixed. Older tapes stay faithful, and the test pilot's fingerprint hasn't moved, 9627A97E61C7E08A.
- Esc on the quick mission, editor and training pages now goes back to the orders. Before, it quit the game.

The commit adds a test file for training. Like last time, it gives no total, and I didn't run the tests.

WHERE WE ARE, HONESTLY
- Nobody has flown an exercise by hand. The debriefing in the image comes from a test run of only 9 km, while exercise 4 starts 28 km out. The notes don't say how that run began.
- No career yet: grades don't go into a logbook, and pilot classes aren't won and unlock nothing.
- The flight director doesn't speak. The task is written, not said on the radio.
- No air-to-air refuelling and no flying in pairs.
- No whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #aviation #pilottraining #devlog
