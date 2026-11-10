PRIZRAK — node 49: every radar sees every flight, and an airliner can hide you

Version 0.49.0.

The civil sky from the last node is now part of the simulation. Each radar has all the flights in front of it, and two centres build a picture of the air from what their radars report. Nobody looks at that picture yet. The numbers are the project's, from its build notes and manual. Many are estimates from the research file. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench before the tag, with the Italian text as it is:
- istantanee/nodo49_quadro_v0490.png: the replay of a mission. Top right, the two centres' counts: MCC Lauda 19 tracks, Frankfurt 20, none unknown at that moment.
- istantanee/nodo49_debriefing_v0490.png: the debriefing, with the new line "Traccia ignota per MCC Lauda: 22 s" (unknown track for MCC Lauda).

THE HIGHLIGHT: HIDING IN AN AIRLINER'S ECHO
Inside one radar cell, beam and range together, two aircraft make a single echo, the stronger one's. Stay within a few hundred metres of an airliner and yours doesn't come out, except about one sweep in thirteen. At 100 km the cell is nearly 2 km wide. The battery's continuous-wave radar also needs you at the same speed relative to it, and a 3D radar like the TPS-43E separates you by height. When you leave the cell, a new echo appears. The manual says nobody really did this in the Cold War, and that holding the position is hard.

WHAT THE RADARS DO
- Transponders: all the civil traffic answers with code and altitude, so it's seen beyond the primary radar's range. You have no transponder, so you're only ever a skin echo.
- Two centres: the military one, MCC Lauda, and Frankfurt, which has two new civil radars at Neunkirchen and Deister. Which set really served Frankfurt in 1986 wasn't found, so that's an estimate.
- Tracks merge by proximity, within 6 km and with the same code. Frankfurt puts a name on one at once, while Lauda takes 1 to 3 minutes. Whoever doesn't answer stays unknown.
- Batteries only react to whoever doesn't answer IFF, which today means you. They don't fire on airliners.
- The debriefing tells you how long you were an unknown track and how many sweeps traffic covered you for. The replay shows the flights and the centre's picture: green with a name, yellow while it's being examined, red if unknown.

The project measured the cost at 309 µs per step for 200 aircraft and 10 radars on real terrain, 1.9% of the 16.7 ms step. In a real flight there are 20 to 30 aircraft at the moment.

THE FINGERPRINT
It went from 21310ECDE2A25405 to 254FA3ED5B1DB2E4, with the same 25,479 steps. That's declared: the defence now holds the flights' tracks in its state. The same pilot without the traffic data goes back to the old value. By my count there are 289 tests in the tree. The commit doesn't state a test result, and I didn't run them.

CORRECTIONS TO MY LAST TWO POSTS
- Node 48 said no radar sees the airliners, and that the VOLI CIVILI rule only changes what you see. Neither holds now.
- Node 48 said the chain of flights stops at midnight. It now carries over.
- Node 47 said older tapes load as real rules. Tapes up to 0.48 now replay with no traffic in the radars, as they were flown, and the debriefing flags that as a non-standard rule. The tape format is now PRZRPLY5.

WHERE WE ARE, HONESTLY
- Nobody watches the screens. An unknown track makes no one move. The controller and attention come with the next node.
- You can't collide with an airliner and it has no wake yet, so sitting next to one costs less than it will.
- Illuminators and missiles still read the true identity, so a Hawk can't lock onto the wrong aircraft. Tracks are the only part that changed for them.
- The extractor makes no false alarms or track swaps. Every transponder works. There are no East German or Soviet radars.
- The notes point to automated tests, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Noted for later, by the owner's choice: an airliner could one day be hit by mistake, as an outcome of the system and not a written scenario. Real flaps are also planned, as the model has none now.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Other air traffic and civil radar sources are named in the project's research file 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radar #aviation #devlog
