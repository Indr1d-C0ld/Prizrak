PRIZRAK — node 37: the empty country fills up, all 360 × 367 km of it

Version 0.37.0.

Until now the theatre was terrain with targets on it. Now it has towns, villages, farms, roads, railways, power lines, factories, bases and the inner German border, everywhere you can fly. The other half of this node is invisible: every model now has a mass and a volume, for damage modelling that doesn't exist yet. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench run before the tag:
- istantanee/nodo37_francoforte_v0370.png: over Frankfurt, with the towers and the river.
- istantanee/nodo37_fulda_v0370.png: coming in over Fulda.

THE HIGHLIGHT: WHAT'S DOWN THERE
- Inhabited cells: 1,179,100, from the terrain and CORINE's 1990 land cover, each knowing the direction of its nearest road. The engine generates the houses when needed, from a seed per cell, so they aren't stored.
- Objects: about 340,000 points, including village houses, farms, churches, castles, chimneys and stations, and 126 named objects.
- Power: 20,291 pylons along the 220 and 380 kV lines, about every 380 m, a spacing that's an estimate. You can follow a line by eye.
- The inner border: 59,193 elements.
- Roads: motorways, main roads and railways filtered to 1986. Secondary roads are as they are today.

HOW TRUE IT IS
Roads, churches, castles, stations and many named objects are in their real places, but they come from today's maps, cleaned of what's known to be newer. Wind turbines, for instance, are removed by rule, and the rest is presumed to be from 1986, a low-confidence call. Towns follow 1990 land cover and the roads, but each house is generated. Your house isn't there. Bases have a typical layout, not the real plan.

WHAT CAN HURT YOU
Anything 25 m or taller is an obstacle, about 46,000 of them: pylons, masts, steeples, chimneys. You can hit them, and the Relyef terrain-following radar sees them. Everything else is scenery. It doesn't break, and it doesn't stop a laser or a bomb. Only the structures in the map's catalogue can be destroyed.

THE COST
Four levels of detail, picked by how many pixels an object covers, with a ceiling per frame. Over a city that adds 12 to 17 ms a frame: at Fulda from about 28 to 40 ms, at Frankfurt from about 23 to 40, cockpit included. That's about 25 frames a second, but the measure is only 60 frames of one flight, with the machine under load.

MASS AND VOLUME
All 1,200 models now carry both, from missiles to dams. Volume comes from the geometry. Of the masses, 399 have a source and 801 are estimated, and each model says which. Buildings use a density per construction class, tuned where possible on the Eurotower, the Rheinturm and Heidelstein. Nothing in flight uses them yet.

The weak points: overlapping solids count twice, and a part drawn with thin rods counts only the rods. A model standing in for several types has the main type's mass, and tanks and silos are empty. The 164 composite sites are only an order of magnitude.

By the project's notes, all 243 tests pass and the test pilot's fingerprint hasn't moved.

A SMALL DOUBT
The world's notes say Philippsthal–Vacha wasn't a crossing in 1986, according to German Wikipedia and other sources, so one research file and one census entry still need correcting. In the world it stands as a stretch of border.

WHERE WE ARE, HONESTLY
- Nobody has tried this by hand.
- There's no traffic, and nothing moves outside the columns.
- Towns have 4 or 5 buildings per hectare against a real 8 to 20, to keep the drawing affordable.
- East German towns use the same house models as West German ones, because the research files don't have East German building types.
- Bridge and viaduct models have a fixed length.
- 40 units known only by their town aren't placed, since the base would land inside the town.
- Firing, loadout and the bay tank still aren't in the engine.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #OpenStreetMap #proceduralgeneration #devlog
