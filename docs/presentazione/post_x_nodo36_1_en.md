PRIZRAK — correction 0.36.1: bombs you can look at, a gun door that costs you, and a tank that isn't in yet

Version 0.36.1.

A small correction, not a node, and mostly groundwork for the loadout. Nothing here adds a weapon you can use: the new models are only pictures, the cannon doesn't fire, and release and guidance weren't touched. The numbers are the project's, from its build notes and research files. I didn't re-measure them.

Two images from the project's own bench run before the tag, drawn by the engine in 256 indexed colours:
- istantanee/nodo36_1_armi_v0361.png: the first batch of models, each on its data sheet, with the Italian captions as they are.
- istantanee/nodo36_1_sportello_v0361.png: the gun door from two angles. Left closed, right open.

THE HIGHLIGHT: THE GUN DOOR
The door has a three-way selector, CHIUSO, AUTO, APERTO (closed, auto, open), on the ARMAMENTO panel or with the U key. Open, it multiplies the radar signature by 4 from the front and from above, which is an estimate. Radar detection depends on it, so its position goes on the flight tape.

The gun now sits on the left shoulder, with the muzzle 7.5 m from the nose, above and behind the intake lip. That keeps firing gases out of the engine and the flash away from the pilot's eyes at night, and from below the fuselage hides the door. Position and sizes are the project's estimates.

AUTO is meant to open the door when you fire, and there's no firing yet, so for now it stays closed. A normal burst of about 15 rounds is written in the research file and nowhere else.

THE MODELS
Eight bombs, three cluster dispensers and the bay tank, with up to 131 faces each. A build script refuses anything that doesn't fit in a bay. The bays themselves grew to 1.6 m wide in the model and the research file, with centres moved to ±0.85 m because they overlapped at the old spacing.

THE BAY TANK
This is a design choice, on paper only, and it reaches the engine with the loadout. A tank can replace a main bay's load, at most one per bay: 1,450 kg of fuel, 1,600 kg with its shell.
- One tank: at most about +135 km of radius all low, or +330 km high-low-high.
- Two, with no weapons in the bays: about +275 km or +660 km.

Those are calculated ceilings that ignore the extra mass. It's fitted on the ground and can't be dropped, and one alone leaves the aircraft about 4 cm off-centre, so it should burn first. It's fiction with precedents: the Tu-16 had removable bay tanks, while the project found no confirmation for the Su-24.

By my count there are 235 tests in the tree. I didn't run them.

WHERE WE ARE, HONESTLY
- Tested by automated tests and bench images. Nobody has tried the selector by hand.
- The preview script for all models currently stops on one runway model with an error not yet understood, so the weapons were rendered one by one.
- The Prizrak's sheets still show the old 1.25 m bays.
- Firing, loadout and tank still aren't in. Neither are the other weapons in the project's catalogue, which is research only for now.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #3Dmodels #devlog
