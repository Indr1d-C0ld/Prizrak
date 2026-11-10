PRIZRAK — node 41: traffic that follows the clock and empties with the war

Version 0.41.0.

The towns from node 37 stood still. Now cars, lorries, vans and buses run on the roads, trains on the railways and tugs on the big rivers, and across the border there are Trabants, Wartburgs and IFA trucks. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

No image this time. The project made no new picture of the traffic, and I don't have one worth showing.

THE HIGHLIGHT: TRAFFIC WITH NO MEMORY
Nothing here is simulated car by car. Each vehicle is just a position along its line, worked out from the time: a slot number times a spacing, plus or minus speed times time. It's calculated only for the stretches near you, it always comes out the same, and it stays out of the test pilot's fingerprint unless something gets hit.

WHAT DRIVES IT
- The hour: peaks in the morning and evening, few people at night, fewer at weekends.
- The war: on the first sortie there are still people on the roads. After that the roads empty and nearly all the trains stop.
- The sky is closed to civilians, so there are no airliners.
- At night, blackout: dim headlights.

Parked vehicles are in too: tractors in the fields, aircraft and helicopters on the aprons according to who uses the airfield, and lorries and armour in the bases.

The density is a guess. The project's research didn't find the 1985 traffic counts, and the hourly curve, the weekly pattern, the wartime effect and the vehicle types are all estimates.

WHAT A BOMB DOES
It also hits whoever is passing. A wreck stays, and a civilian vehicle counts among the civilians. Wrecks don't carry over to the next sortie, unlike broken buildings, and no rescue vehicles come yet.

A SMALL DOUBT
The grade rule from 0.38.1 names civilian buildings and protected sites. The notes say a vehicle "counts among the civilians", but not whether that lowers your grade, so I can't tell you.

WHAT MOVED
The world file was regenerated, and that renumbers its bodies. In the node 38 post I warned about this, and now it has happened: damage in a game saved with 0.38 to 0.40 lands on different bodies.

By the project's notes, all 255 tests pass and the test pilot's fingerprint hasn't moved.

WHERE WE ARE, HONESTLY
- Nobody has tried this by hand, so nobody has yet seen from the cockpit whether the traffic looks right.
- No queues, no detours around a broken bridge, and no military traffic outside the columns.
- Bombs still don't feel the wind, and the loadout work stays on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #proceduralgeneration #devlog
