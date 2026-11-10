PRIZRAK — correction 0.36.4: 655 units modelled, none of them in the world yet

Version 0.36.4.

Every entry in the project's census of the war now has a 3D model: enemy, allied, civilian and neutral. You won't meet them yet, because no scene uses them. This also fixes a gun door that was floating in the air, and lets you drag route points. The numbers are the project's, from its build notes. I didn't re-measure them.

Two images from the project's own bench before the tag, with the Italian text as it is:
- istantanee/nodo36_4_corazzati_v0364.png: one of the 22 sheets, NATO armour, small and in a grid, each vehicle with its side and top views.
- istantanee/nodo36_4_briefing_v0364.png: the new briefing, with the map legend always on the card, the FILTRI key, the small photo and the forecast in the order's point 6.

THE HIGHLIGHT: THE CENSUS
655 entries: 310 NATO, 128 Soviet and Warsaw Pact, 210 civilian and 7 neutral. They're aircraft, helicopters, armour, vehicles, air defence, ships and structures, tagged for Fulda, the North and Baltic, and the Gulf. That makes 615 new model files, 40 entries reusing a model that already existed, and 71,910 faces.

Where the 615 sets of measurements come from:
- 263 from the project's research files.
- 228 from web pages it read.
- 124 estimated, and each of those records says so.

Confidence is high for 22, medium for 365, low for 228.

These are parametric shapes by family, not models from drawings. Overall sizes are right as far as they're documented, with detail only where an entry asks for it, and one entry can stand in for several types. One test loads them all.

A CORRECTION: THE GUN DOOR
The door in my 0.36.1 post's image was wrong. It hung 1.01 m off the skin, and opening turned it inward, into the fuselage. Now it sits 1.8 cm from the skin and opens outward, and a test checks both.

THE MAP
- Hold the left button on a route point to drag it, on the briefing map, on F3 or on the PIAN page. It stops short of the zone's limit. Points already passed, the last one and the target don't move. Drags go on the flight tape.
- A click on the briefing photo enlarges it.
- FOTAB-250T and AGITAB-500-300 are dropped from the catalogue, as their dimensions can't be found. So the leaflet mission idea is shelved.

By the project's notes, all 240 tests pass and the test pilot's fingerprint hasn't moved.

WHERE WE ARE, HONESTLY
- Populating the theatre is separate work still to come. That's the big one.
- Dragging and the door selector haven't been tried by hand.
- Known flaws in the models: ship heights are always estimated, the EF-111A and EC-130H have no antennas of their own, the HQ-2 borrows the S-75's launcher, and M1, M2, M113, T-72 and BMP are 10 cm below the research figure.
- The Prizrak's own model still lacks undercarriage, side bays for the R-73 and a probe.
- Firing, loadout and the bay tank still aren't in the engine.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions: public sources named in the project's research files and in each model's record.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #3Dmodels #devlog
