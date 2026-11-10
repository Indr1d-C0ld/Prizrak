PRIZRAK — node 34: night falls, and on 17 October 1986 the Moon goes out

Version 0.34.0.

This is the one the last few posts kept waiting for. Five of the six missions now take off in the dark, under a Sun and Moon computed for the date, hour and place. And the war's first evening has a real total lunar eclipse in it. Everything here comes from the project's build notes and manual. I didn't re-measure it.

Two images, drawn by the engine in 256 indexed colours, from the project's own scripts just before the tag, with the aircraft placed by hand:
- istantanee/nodo34_cieli_v0340.png: the same cockpit at 900 m on 17 October. Top left 18:10, with the Moon low. Top right 20:18, in full eclipse. Bottom left 23:30. Bottom right 05:00.
- istantanee/nodo34_canali_v0340.png: the same night at 23:30. Top left the TV turret, blind, marked LUCE ("light"). Top right the low-light channel on the same ground. Bottom left the F3 map, still bright. Bottom right the outside view, with stars and town lights.

THE HIGHLIGHT: THE ECLIPSE
The total lunar eclipse of 17 October 1986 peaked at 20:18 Central European Time, with 1 h 14 of totality and 3 h 36 of partial phases. So from about 19:41 to 20:55 the night is dark despite a full Moon, and order 12, Colonna di Hersfeld, takes off at 20:20, right inside it. How much light is left in totality is an estimate. A high full Moon gives about 0.2 lux, and stars alone 0.0002, a thousand times less. The briefing tells you which sky you're getting: LUNA PIENA 40, LUNA IN ECLISSE, SENZA LUNA or SOLE 30.

THE TURRET
The first key on the TV page switches channel, by hand:
- TV: full above 50 lux, blind below 1.
- Low light (BL), modelled on the concept's Merkuriy: full with the Moon, sparkling and marked POCA LUCE ("little light") in the dark, and dazzled above 100 lux. Its fields are 7.3° and 3.65°.

Tracking contrast depends on the light. With stars alone BL keeps a quarter of it and locks only close in. The laser works the same day and night. Thresholds and gain are estimates, apart from the 50 lux and the fields.

THE LIGHTS
- Towns are yellow and white points, seen even past the haze that hides the ground. Runways and sites have lamps, and each column vehicle a faint red point. This is a rendering proposal, not a census.
- From the second sortie of a war, towns are blacked out to one point in three, and runways and sites go dark. A town that loses power goes fully dark in mid-flight, the moment the grid falls. So the power network from node 28 finally shows.
- Blasts, fires, missile motors and your own afterburner light up the ground and models around them. A burning tank lights the countryside for over a kilometre.

The canopy has a thin metallic film that reflects radar and stays transparent, as documented on real stealth aircraft, so the view inside is a little darker at night. How much light it passes wasn't found, so 75% is an estimate. Reconnaissance photos are always taken by day.

By my count there are 220 tests in the tree. I didn't run them.

WHERE WE ARE, HONESTLY
- No night mission has been flown from start to finish, by hand or otherwise. That's the big one.
- The test pilot flies Porta aperta by day and can't choose BL. With the Sun above 6° the scene's light is unchanged, so its flight isn't affected. The night is covered only by automated tests.
- Sun and Moon don't move during a flight. There are no long Moon shadows, canopy reflections, flares, red horizon at dusk or thermal channel, and an intensifier doesn't burn out on a flash.
- The town lights don't sit on real streets, and F3 stays as bright as a sheet under a lamp.
- Loadout and cannon still aren't in. The project's vision paper now records choices for them: internal bays only, and each weapon only from its service date.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #nightflying #eclipse #devlog
