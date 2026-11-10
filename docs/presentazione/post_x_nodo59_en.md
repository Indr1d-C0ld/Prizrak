PRIZRAK — node 59: on the runway at last, and a visor for the Sun

Version 0.59.0.

For the first time the Prizrak starts on the ground. The five peacetime missions begin on the runway at the Sosna, with the engines idling and a checklist to work through. The pilot also gets a helmet and a visor. The numbers are the project's, from its build notes and manual, and many are estimates. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench right after the final build, with the Italian text as it is:
- istantanee/nodo59_pista_v0590.png: outside view, stopped on the threshold, heading 060, with the centreline ahead.
- istantanee/nodo59_foglio_v0590.png: the cockpit with "TORRE: LAMPADA ROSSA, ASPETTA" (tower: red lamp, wait) on the HUD and the new DECOLLO sheet on the clipboard.

THE HIGHLIGHT: A TAKE-OFF WITH NOTHING SAID ALOUD
The Sosna doesn't exist officially, and the listening post on the Stöberhai is close, so the tower doesn't talk. A red lamp comes first and a green one at 20 s. You can go early. Nobody stops you, but it goes on record.

The sheet, in short:
1. Flaps to 20, with X twice.
2. Parking brake off with End, throttle fully forward. Dry thrust holds on the brake, afterburner doesn't.
3. Pedals hold the white line: nosewheel ±31 degrees up to 50 km/h, ±8 up to 250, then the rudder takes over.
4. At 290 km/h pull. On the wheels the stick asks for a pitch rate, up to 5 degrees a second, and holds attitude when released. Full, the nosewheel won't lift before about 300 km/h.
5. 12 degrees. At 13 the tail touches, which goes on record and hurts the tail.
6. Climbing, gear up. It won't move with weight on the wheels, and you have to do it below 500 km/h, which arrives fast.

THE GROUND
Each leg has its own spring, damper, brake and steering, felt where the wheel really is.

The project's measured runs with flaps 20:
- At 26.1 t: 780 m with afterburner and 1260 m dry.
- At 21.65 t: 600 m and 920 m.

That's 10 to 18% longer than the project's own research estimate, which left out the nosewheel. The project declares the gap and keeps the longer figure. The runway is 2600 m. Stopping from 200 km/h takes about 480 m.

Touching down faster than 4.5 m/s breaks the legs that touch. On grass it rolls worse and brakes less, and the nosewheel fails above 180 km/h. A missing leg means something else touches, and that's a crash. Backspace brakes, and beyond a quarter of pedal the brake releases the other wheel so you can turn tight.

Mission clocks shift by the time to reach the first waypoint: an estimated 90 s for take-off, plus the distance at 850 km/h. The time of day doesn't move. "Porta aperta" still starts in the air, and PARTENZA IN VOLO in the options gives you the old way everywhere.

HELMET AND VISOR
F lowers one brown filter by hand, in 0.4 s. Everything darkens, HUD and instruments included, because you see them through it. A real filter takes out more than 80%. On screen it takes about half, as an eye would adapt. The Soviet figure wasn't found, so it's an estimate. At night it's not worth it.

Look within 35 degrees of the Sun and everything veils, HUD included, depending on its height and the clouds. The visor leaves a quarter of that. The helmet rim darkens the upper corners, and you can switch it off. Your breathing in the mask rises with g. All of it is drawing and sound only, and it stays off the tape, so a replay shows the visor up.

CORRECTIONS
- Earlier posts said you always start in the air and that touching the ground is a crash. Now, with the gear down and locked, the ground holds your wheels.
- A wingtip or a landing without gear is still a crash.

Tapes before 0.59 stay faithful. The test pilot's fingerprint hasn't moved, DB65FD3DABE0FE2B. By my count there are 414 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- The manual says plainly that a take-off with a real stick and pedals, and holding the line in a crosswind, haven't been tested by hand.
- A proper landing, with guidance and the drag chute, is the next node. Belly landing and ejection come after.
- Only the Sosna is levelled and has runway markings. The theatre's other runways still follow the terrain in stretches.
- The sounds are still low-quality previews. The owner has asked for the originals in better quality, and that's planned for the sound node.
- My effects volume question from last time still has no note behind it.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits: NASA test on the T-38, by way of the project's research file 25. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet and visor: research file 28. Sounds: CC0 previews from Freesound, listed by title and page in the project's sound credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds; the real-world data and the sounds are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #takeoff #aviation #devlog
