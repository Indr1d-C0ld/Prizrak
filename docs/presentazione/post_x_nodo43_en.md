PRIZRAK — node 43: bombs meet roofs, walls give cover, and the test pilot's fingerprint finally moves

Version 0.43.0.

This node works through the limits node 42 left open. The biggest change for play is that air defence sites and columns are now bodies like everything else, instead of having their own tables. That changed the test pilot's flight, so its fingerprint moved for the first time since version 0.27. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench with test blasts before the tag, not from a mission:
- istantanee/nodo43_crollo_v0430.png: three moments of the same strike as the aircraft flies on, with things coming down and the dust rising.
- istantanee/nodo43_crateri_v0430.png: an enlarged view with two craters in a field, each with its rim, and a dark scorched patch.

THE HIGHLIGHT: THE BATTERY IS MADE OF BODIES
Pressure and fragments now depend on charge, distance, mass and volume for sites and columns too. The old tables only say which weapon can touch what. A fix went with it: exposed area now comes from volume, not the bounding box, because with the box one bomb was switching off a whole battery.

With a KAB-500L on one HAWK section's illuminator, the illuminator is lost and the generator at 23 m almost always goes. The radar at 53 m falls a bit less than one time in two, the one at 87 m one in seven, and the other section's illuminator at 120 m one in ten. So you usually need a second bomb, but luck exists. That one fragment in four is enough to knock something out is still an estimate.

THE FINGERPRINT
It went from 5ADB2C01DDD0865A to 21310ECDE2A25405. The flight has the same 25,479 steps, the same result and the same grade. What differs is that the bomb now also takes out other pieces of the battery through fragments and pressure.

THE LIMITS REMOVED
- Roofs: below 250 m above ground, a bomb inside a walled body bursts there, with no crater. Its flight and release are untouched. The world just notices it.
- Cover: behind a wall or earthwork taller than the line from the blast, you get half the pressure and a tenth of the fragments. There's no diffraction, and a burst on a roof clears lower walls.
- Collapse: a building comes down in 1 to 5 seconds by height, faster and faster, then dust and a rubble heap.
- Roads: a crater on the road, or a building of 50 t or more collapsing on its edge, cuts it. The column stops, the traffic vanishes from that stretch, and engineers clear it in 8 hours, an estimate. There are no detours, so everyone waits.
- Craters: a dark bottom, a sunlit wall and a real rim a tenth of the diameter high. This is graphics only, as the simulation's ground is a 90 m grid. You can't fall into one, and line of sight doesn't change.
- Forest fire: it spreads cell by cell, faster downwind, at 5 m/min in conifers, 2 in broadleaf and 6 in grass and stubble. A test of 15 minutes in conifers burned 9 cells in July, 5 in October and 1 in the rain.
- Hardened shelters: up to about 90 kg of explosive only holes the roof. With more, or a second hit, the blast goes off inside, with fire and smoke out of the doors. What's inside isn't tracked yet, so it doesn't count as a target.

Two bugs fell out on the way. "HAS" in the name of the Lynx HAS.2 helicopter made it a hardened hangar. And launchers, generators and command posts had no fragment values at all.

By my count there are 263 tests in the tree. The commit doesn't state a test result this time, and I didn't run them.

WHERE WE ARE, HONESTLY
- The roof burst hasn't been tested with a bomb in flight, only in its pieces. The block on loadout and release is still there.
- Nobody has tried any of this by hand or in a mission.
- Laser and turret still see through buildings.
- Bombs still don't feel the wind.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #damagemodel #devlog
