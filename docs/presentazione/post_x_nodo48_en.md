PRIZRAK — node 48: the sky gets a timetable

Version 0.48.0.

Above you there's now the civil traffic of a day in 1986, and every aircraft flies because it has a schedule. For now it's only something you see. This is the first of the "living world" nodes, the lowest layer. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, enlarged crops from the project's bench shortly before the tag, not from a mission:
- istantanee/nodo48_giorno_v0480.png: an airliner by day, through the HUD.
- istantanee/nodo48_notte_v0480.png: an airliner at night, on the left at the 10-degree mark, a dark shape with its lights.

THE HIGHLIGHT: A FLIGHT HAS NO STATE
Where a flight is at any moment is a function of the clock, along a few segments: take-off run, climb, cruise, descent, a 3-degree final, landing run. The day is built from a seed, with the tail of yesterday and the start of tomorrow, so it isn't on the tape and comes back identical. Same seed and same day means the same aircraft at the same times. Airframes are assigned by airline and type: one leg's arrival is the next one's departure, a delay carries over, and the stop absorbs part of it.

WHO'S UP THERE
- The Berlin corridor. Only Pan Am, British Airways and Air France, right past Fulda into East Germany at Mansbach, below 10,000 ft in a band 32 km wide. Lufthansa can't use it.
- Frankfurt northbound: Hannover, Hamburg and Bremen traffic, climbing or descending past Fulda.
- North-south overflights, much higher, between 7,500 and 11,000 m.
- Night mail: on weeknights aircraft reach Frankfurt around midnight and leave after 00:30. From 2 to 5 the sky is nearly empty.
- East Germany's own flights, Interflug and Aeroflot, on their own airways.
- A few Cessnas by day, between Fulda-Jossa and Kassel.

That comes to about 160 aircraft a weekday over Fulda, peaking at around a dozen an hour in the morning, with fewer at weekends and more charters in summer. There are 19 aircraft types. By day a distant one is a dot, and at night you know them by their navigation lights, beacon and strobes, with a landing light below 10,000 ft. A VOLI CIVILI (civil flights) rule on the world tab controls them.

HOW TRUE IT IS
Flight numbers and times for the corridor and Frankfurt come from 1983 timetables, so they may have changed by 1986. The airways are from 1968–78. Flows without a timetable are an estimate tuned to the totals, with a margin of ±50%, and there's no real count for traffic over Fulda.

A CORRECTION TO AN OLD POST
In node 41 I wrote that the sky was closed to civilians, so there were no airliners. Now the sky is closed only after the first sortie, once it's war. Road traffic also had its weekday off by one, so Saturday and Sunday were wrong. 17 October is a Friday, so the mission doesn't change.

The test pilot's fingerprint hasn't moved. By my count there are 282 tests in the tree. The commit doesn't state a test result, and I didn't run them. The same commit adds a research file on airbrake, undercarriage, take-off and landing, and none of that is built.

WHERE WE ARE, HONESTLY
- They only fly. They don't see or hear you and they don't talk. No radar sees them, and you can't collide with them or hit them. Radar, collisions, radio and military traffic are planned for the next nodes.
- They don't taxi. They appear at the head of the runway and vanish at the end of the landing run.
- Nothing ever goes wrong for them.
- Fleets restart each day, so the chain of flights doesn't continue across midnight.
- Some flights from outside the theatre start at altitude at an entry point, not from an airport.
- The VOLI CIVILI rule is on the tape like the others, but for now it only changes what you see.
- The notes don't say anyone has seen this by hand in a mission.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Other air traffic sources are named in the project's research file 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #aviation #aviationhistory #devlog
