PRIZRAK — node 42: craters, fire that spreads, and rescuers you must not hit

Version 0.42.0.

Node 38 made the world break, and listed what was missing: fragments, spreading fires, craters. Those are in now, along with chain explosions and rescue vehicles. Fire, secondary blasts and fragment effects all run on estimated parameters. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, from the project's bench with test blasts before the tag, not from a mission:
- istantanee/nodo42_crateri_v0420.png: a town after several blasts, with craters and their scorched rings, rubble heaps, blackened shells and small fires.

THE HIGHLIGHT: A FIRE THAT MOVES
Every ten seconds a fire can pass to neighbours within 30 m, more easily downwind and less in the rain, up to 64 fires at once. Timber and sheet metal come down once they've burned out. In woods, if it isn't raining, burning patches remain. Smoke goes with the wind, so node 39's wind now shows on the ground.

WHAT ELSE A BLAST LEAVES
- Craters: 4 to 5 m for a KAB-500L, depending on the ground, up to 400 of them, and they stay for the whole war. They're only drawn, and the terrain itself doesn't change shape.
- Buildings: four looks. Intact, darker with glass and tiles gone, a blackened shell when badly hit, and a heap of rubble sized from the body's volume when collapsed.
- Fragments: they reach beyond the blast. Lorries, parked aircraft, electrical cabins and pylons can be knocked out at a hundred metres or more. One fragment in four stops, an estimate. A wall doesn't stop them yet.
- Secondary blasts: ammunition and fuel depots keep going off at irregular intervals, and the big ones hit their neighbours, so it can chain. Armour cooks off its ammunition for a while. A depot is recognised by words in its name, which is crude.

THE RESCUERS
A few minutes after civilians are hit, 3 to 5 by the notes, a fire engine and an ambulance arrive. They count as protected sites, so hitting them costs you what hitting a hospital does under the grade rule from 0.38.1.

By the project's notes, all 258 tests pass and the test pilot's fingerprint hasn't moved.

WHERE WE ARE, HONESTLY
- It's been tried with test blasts, not in a mission, and not by hand.
- No terrain deformation, no staged progressive collapse, no rubble blocking roads, no forest fire as a moving front, and nothing inside hardened shelters.
- Air defence sites and column vehicles still use their old damage tables, and only get the visual effects here.
- The bomb still passes through roofs, and that depends on the loadout and release work, which stays on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #damagemodel #devlog
