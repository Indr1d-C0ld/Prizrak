PRIZRAK — node 47: you can bend the rules now, and the debriefing will say so

Version 0.47.0.

The options page grows from four tabs to seven: general, graphics, flight, world, turret, keys, joystick. For the first time some of them change the simulation itself, and the default for all of those is the real thing. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, from the project's bench before the tag, with the Italian text as it is:
- istantanee/nodo47_schede_v0470.png: the GRAFICA and VOLO tabs side by side. On the second, at the defaults, thrust, drag and fuel burn at 1.00, the fly-by-wire limits at 7 g and 24 degrees, and the note REGOLE VERE (real rules).

THE HIGHLIGHT: NON-STANDARD IS NEVER HIDDEN
Change a rule and three things follow:
- It applies from the next take-off. Changed during a pause, the flight in progress stays as it is.
- It's written on the tape, so a replay flies with that flight's rules, not today's. Only the flight and world rules go on the tape, and the other options don't. The tape format moves to PRZRPLY4, and older tapes still load, as real rules.
- The debriefing says REGOLE NON STANDARD (non-standard rules) in red, and lists what changed.

The grade is calculated the same way either way, so the red line is what marks a flight flown with a bent aircraft.

WHAT YOU CAN CHANGE
- Flight: thrust, drag, fuel burn, the fly-by-wire's g and angle-of-attack limits, damage to the Prizrak (real, can't be shot down, or none), crashes, avionics failures.
- World: wind, turbulence, storms, icing, misting, contrails, radar signature, battery alert time, all batteries on, traffic, spreading fire, cut roads.
- Graphics, which apply at once and don't touch the flight: output, window scale, full screen, monitor sync, brightness, terrain and world detail, model and relief shadows, reflections and rain on the glass, the frame rate line.
- General: an overall volume, plus the Morse's volume and pitch, still the only sound in the game.

With "can't be shot down", hits still break things and the battery keeps firing at you.

WHAT YOU CAN'T
Bombs, guidance and release, which wait for the loadout work. The turret's limits and the radars' performance. Difficulty and match rules come with the quick game.

A CORRECTION TO MY LAST POST
I said factory settings works tab by tab. It's now one reset for all the options, while on the keys and joystick tabs it resets the controls.

The test pilot's fingerprint hasn't moved. By my count there are 275 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- The rules are covered by automated tests. Window scale, full screen, monitor sync, brightness and audio have only been compiled, and need someone to look at them by hand.
- Nobody has flown with changed rules by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #UI #devlog
