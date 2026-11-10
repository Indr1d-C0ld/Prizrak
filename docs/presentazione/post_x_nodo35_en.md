PRIZRAK — node 35: a darker night, a sky that moves, and a thermal channel that finds but can't name

Version 0.35.0.

Six things the last post listed as missing are in. Sun and Moon now move during the flight, the darkness is calculated rather than chosen by eye, and the turret gets a thermal channel. The numbers here are the project's, from its build notes and manual. I didn't re-measure them. By the README, all 228 automated tests pass and the test pilot's fingerprint hasn't moved.

Two images, drawn by the engine in 256 indexed colours, each from two frames of the project's own bench run just before the tag, with the aircraft placed by hand:
- istantanee/nodo35_tramonto_v0350.png: the same cockpit at 17:24 and 18:12, sunset and after.
- istantanee/nodo35_bl_ir_v0350.png: the same spot under a full Moon. Left the low-light channel, right the thermal one, where a few warm blocks stand out.

THE HIGHLIGHT: THE THERMAL CHANNEL
It's 96 × 64 points over 3° × 2°, with detector stripes, noise and automatic gain. It ignores light and smoke and sees temperature, from a heat balance run over four days in one-minute steps for seven materials. Against the research notes' table it lands within 1 to 3 K, with the armour/grass crossover at 06:40 instead of 06:20.

It's a system to manage. You switch it on from the LASER page, it takes 5 minutes to cool, and the gas bottle lasts 25 minutes for the whole sortie, cooling included. After 4 minutes of continuous use the noise climbs and covers everything within a minute. Leave it on for a full bottle and there's a 10% chance of failure, more under load.

Generators (30 K above their surroundings), running radars (15 K) and moving vehicles (40 K, estimated) stand out. Earthworks, bunkers, launchers and parked trucks don't. Nobody wrote the crossover into the game. It comes out of the curves: on 17 October at Fulda, armour and grass stay under 1 K apart for most of the night, so a parked truck can't be locked.

It finds, but it doesn't name. A generator locks from kilometres away, but for a tank the name appears at:
- TV by day: 8.4 km.
- Low light, narrow field: 5.9 km under a full Moon, 2.5 km under stars, 0.8 km in the eclipse.
- Thermal: 0.8 km, by Johnson's criteria.

THE REST OF THE NIGHT
- Sky: Sun, Moon, phase and eclipse update every 10 s of flight, in the simulation, so a tape replays the same. Enter the eclipse and you see it coming.
- Darkness: the level now comes from Ward's 1994 law and the ground's luminance measured from the palette. A full Moon drops from level 7 to about 4, and below 4 the ground is black. With no Moon you get lights, stars and haze, and the rest is turret and Relyef. One weak point: the formula comes from an implementation that cites Ward. The chapter itself wasn't read, so the constants aren't checked against it.
- Also new: relief and model shadows under a low Sun or Moon, a red horizon, and the MFDs reflecting faintly on the glass.
- Flares: bomb within 5 km of a site or column at night, and after 45 s up to six M485 shells follow, one a minute, at 1,000,000 candela for 120 s. TV sees again within about 500 m, while the low-light field gets a white disc that kills contrast. The timing and count are a game proposal. The defence doesn't use eyes yet, so the light only helps you.
- The map: F3 is paper now, so at night you can barely make it out. J turns on the red cabin lamp, which leaves a quarter of the light outside and takes two minutes to come back, an estimate.

WHERE WE ARE, HONESTLY
- No night mission has been flown from start to finish, and the lamp and channels haven't been tried by hand. An automated test covers the lamp key reaching the flight.
- The sky is always clear, because there's no weather.
- Town lights still don't sit on real streets, and there's no road traffic.
- The thermal channel has no black-hot polarity, partial failures or cracked window.
- Loadout and cannon still aren't in.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare: GlobalSecurity and FAS.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #nightflying #thermal #devlog
