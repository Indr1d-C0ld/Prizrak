PRIZRAK — correction 0.43.1: craters are ground now, not paint

Version 0.43.1.

My last post said a crater was graphics only, so you couldn't fall into one. That lasted half an hour. Craters are now part of the ground the simulation reads. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, enlarged crops from the project's bench before the tag:
- istantanee/nodo43_1_crateri_v0431.png: two craters seen close in, with the hollow, the shadowed wall, the darkened floor and the dotted scatter of earth around them.

THE HIGHLIGHT: THE GROUND IS A GRID PLUS STAMPS
The terrain grid is 90 m, and a 5 m hole doesn't fit in it, so each crater is stamped on top. Collisions, bombs, the Relyef and vehicles all read that same height. A KAB-500L makes a hole of about 4.7 m across and 1.2 m deep, with a rim nearly 40 cm high and a blanket of earth that fades out 7 m from the centre. The shape is the research file's proposal.

What that means in play:
- You can hit it.
- A second bomb bursts on the crater's floor.
- The rim stops a grazing line of sight. Each sight line checks the craters it crosses separately, so they cost time only when they're in the way.
- Several bombs on one spot don't dig a well: at most a fifth deeper than the deepest crater.
- Holes stay for the whole war, and the ground comes back identical on the next sortie, because craters are saved precisely enough to be restamped.

The drawing follows each pixel's ray into the hollow, so the wall on the Sun's side casts shadow and the opposite one catches light. From far off it's only a smudge.

The test pilot's fingerprint hasn't moved. By my count there are 266 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- It's never been looked at in a flown mission, only in tests and bench images.
- Houses, roads, sites and wrecks don't follow the hole, so they stay where they were and don't sink.
- Runway and road surfaces don't change type. Roads have their cuts from the last node, and runways have to wait until you can land.
- Overlapping craters are drawn one by one, not as the sum the simulation uses, so what you see and what you hit can differ there.
- The rim casts no shadow outward.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #terrain #devlog
