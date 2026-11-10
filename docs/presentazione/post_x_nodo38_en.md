PRIZRAK — node 38: the world breaks, and a bomb near a village does what it does

Version 0.38.0.

My last post said the new towns were only scenery. That's over already: a bomb's blast now acts on the houses, objects and bases around it. The bomb itself hasn't changed. Its flight, guidance and point of impact are as they were. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench with test blasts, not from a mission:
- istantanee/nodo38_prima_dopo_v0380.png: the same frame before and after. Look at the middle distance, where the fires and gaps are.
- istantanee/nodo38_macerie_v0380.png: closer in, with collapsed buildings, a fire and dust.

THE HIGHLIGHT: WHAT A BLAST DOES
Pressure comes from Kingery-Bulmash in Swisdak's form, tested against the research file's table, using the warhead's charge. The game then sorts each body into a class by its name, category, density, mass and shape: masonry, reinforced concrete, light, slender, hardened, massive, flat, vehicles, aircraft. The masonry thresholds come from Jarrett's distances, and the others from the research file or from estimates.

With one KAB-500L, 159 kg of TNT by the project's figure:
- House or church: down within about 10 m of the wall, uninhabitable at about 20, glass and tiles gone out to about 50.
- Shed: the sheet metal goes first, and it comes down within about 15 m.
- Pylon, mast or chimney: falls whole if the blast is close enough.
- Skyscraper: loses a corner, and takes many bombs to bring down.
- Bunker or hardened hangar: a near miss isn't enough.
- Dam, potash heap or runway: nothing changes.

So node 37's mass and volume are now in use. Volume says how much of a body one bomb can reach, hits add up, and mass says how much falls and how long it burns.

THE CONSEQUENCES
- Damage has three states: light, heavy and collapsed. Dust and fires appear for the twelve heaviest bodies of each hit.
- A fallen pylon can't be hit any more, but the Relyef still sees it.
- What's broken stays broken for the whole war, and it's kept on the tapes, because nobody rebuilds in wartime.
- A bomb near a village can do more damage than you meant. The log counts how many bodies collapsed, how many were civilian, and how many were protected sites such as churches, hospitals and schools.

That count doesn't change your score. It's waiting for a decision on rules of engagement, so for now the game records it and does nothing with it.

By the project's notes, all 246 tests pass and the test pilot's fingerprint hasn't moved.

WHERE WE ARE, HONESTLY
- It's been tried with test blasts, not in a mission, and not by hand.
- The bomb passes through roofs and bursts at ground level, and the laser and turret see through buildings. That belongs to guidance, and the loadout work stays on hold.
- No fragments, spreading fires, progressive collapse, craters or rubble blocking roads.
- Catalogue structures, air defence sites and columns still use their old damage tables, so there are two systems side by side.
- Damage is tied to each body's number in the world file. If the world is regenerated, old saves' damage lands on the wrong bodies.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #damagemodel #devlog
