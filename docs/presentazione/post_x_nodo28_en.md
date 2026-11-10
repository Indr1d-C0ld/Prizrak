PRIZRAK — node 28: four aircraft, three repair crews, and a map that lies

Version 0.28.0.

The last post's war was one-sided: you broke things and they mended on a timer. Now the clock is real, your aircraft run out, repairs need crews and spares, and the batteries move. Everything here comes from the project's build notes and manual. I didn't re-measure it.

Two images, drawn by the engine in 256 indexed colours. Both come from the project's own script just before the tag, with a staged state rather than a war anyone played:
- istantanee/nodo28_scheda_v0280.png: the sheet of orders. Bottom line: 18 OTTOBRE, ORE 08:30, PRIZRAK 3 DI 4 ("3 of 4 left"), 15 pieces out of action.
- istantanee/nodo28_briefing_v0280.png: a briefing, cropped and enlarged. The strip under the photo reads RAM RAPPEZZATO ("patched skin"), BATTERIE MOSSE: CARTA VECCHIA ("batteries moved: old map") and 9 bridges cut. All 9 is the script's doing.

THE HIGHLIGHT: THE MAP IS ONE SORTIE BEHIND
An I-HAWK battery that fired and lost nothing moves 8 to 20 km between sorties, onto flat ground. The nearest battery within 60 km of one that lost all its HPIs closes about 15 km toward the gap. Intelligence learns it one sortie later, so the map, F3 and the list still show the old place, and only the strip warns you. The first real news may be the Relyef or a launch. The debriefing shows where it actually was. If the battery is your objective, point B follows it. All estimates.

THE REST OF THE WAR
- Clock: the war starts on 17 October 1986, orders carry the true date and hour, and the Sun comes from Spencer's formulas, fixed for the flight. There's no night yet, so you only take off with the Sun above 10°, roughly 08:00 to 15:00, and the rest of the time passes. The true Sun also replaces the old fixed one in missions outside the war.
- Aircraft: 4, a game proposal for an experimental unit. Shot down or crashed means gone for good, and with none left the war is over. Damage means the shop, 6 to 72 hours by the worst fault. A patched skin flies after 24 hours, with a worse signature for two weeks.
- Repairs: repair times are now hours of work, for 3 crews in the whole theatre, radars and command posts first. A crew is a truck by the wreck. It isn't on the target list, so you find it with the turret, and a crew you hit doesn't come back. Spares: 6 radars, 8 launchers, 6 antennas, 4 transformers, 60 vehicles. When they run out, that piece stays broken.
- Power: last post's 40 km rule is gone. It's now a graph of 140 substations and 196 lines at 220 and 380 kV from OpenStreetMap, with no links between the two Germanys. One power station almost never darkens anything, because power comes from elsewhere. Two of a substation's three transformers will stop it, and a transformer takes a month to replace. The map is today's, so 1986 is approximate, and there's no 110 kV network or line capacity. It still only shows on the map, since lights wait for night.
- Bridges: 9, where column roads cross big rivers, found by crossing OSM data rather than from a 1986 list. A KAB at 10 m cuts one 60% of the time. Columns that haven't crossed stop until the engineers lay a temporary one, 36 hours of work. They don't look for another road.

All the numbers are estimates, in one data file, and the state belongs to one version of the game.

The manual contradiction from the last post is fixed. The README doesn't say whether the test pilot's fingerprint moved this time, so I won't quote one. By my count there are 204 tests in the tree. I didn't run them.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand, only automated tests. Whether 4 aircraft and 3 crews make a good war, nobody knows yet.
- In the project's test war with the test pilot, no battery moved. So the moves are verified only by automated tests.
- The war ends only when the aircraft run out. You can't win it yet.
- Only I-HAWKs move. The TPS-43E and the control centre stay put.
- The game says nothing about what happens to the pilot of a lost aircraft.
Next up: night and lights, says the manual. That's a plan.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #campaign #OpenStreetMap #devlog
