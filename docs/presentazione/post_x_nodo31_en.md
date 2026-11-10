PRIZRAK — node 31: radios that don't lie, and one that gives you away

Version 0.31.0.

Until now, checking the inertial system meant looking out of the window. Now there are navigation radios that ask it nothing, so you can compare them with the map and see whether it's lying. The Doppler and the compass also become real parts that can fail or be heard. Everything here comes from the project's build notes and manual. I didn't re-measure it.

One image, drawn by the engine in 256 indexed colours and cropped:
- istantanee/nodo31_radio_v0310.png: the new radio page on the left MFD, from the project's own script, some time before the tag. The aircraft was placed at 5,000 m over East Germany. Beacon Merseburg, ARK reads 57°, RSBN 59° and 120 km, FIX source RSBN, 7 beacons. I read the 2° gap as the ARK's error.

THE HIGHLIGHT: THE CHOICE OF FIX
The RAD key on the NAV page opens the radios. FARO steps through the beacons from the nearest, and the key beside it picks FIX's source: VISTA, RSBN or ARK. The beacons are the 7 Warsaw Pact airfields in the catalogue, all in East Germany. That they all have an RSBN and a radio beacon is an estimate, and if an airfield's tower falls, its beacon goes silent.

- ARK-19: passive. It hears beacons up to 300 km away, even behind mountains, with 1.5 to 2° of error. A FIX needs two beacons crossing at 30° or more, and at 200 km that still leaves several kilometres of error.
- RSBN: azimuth and distance with small errors, 0.25° and 200 m, both estimates. It needs line of sight, up to 350 km, so from the west at low level it gets nothing. And it transmits: while it's the chosen source, anyone listening can hear you.

So the accurate one can give you away, and the quiet one is vague. Its transmitter is an estimated 300 W.

THE DOPPLER AND THE COMPASS
The Doppler helps the inertial system, is on by default, and emits weakly downward, so it can be heard too. Switching it off has a price: a healthy INS then drifts 30 m per minute, and an intermittent one 180 instead of 60. With the INS dead, Doppler and compass keep a dead reckoning going, with error growing 300 m per minute. Lose either of those as well and you get NAV PERSA. All estimates.

The compass now breaks: intermittent, it wanders 0.5° per second up to 30°; out, it freezes.

A CORRECTION
Two earlier posts said the Relyef didn't depend on the radio altimeter. As of this version it does. Without the altimeter the Relyef won't switch on, and it drops out if already on. So turning the altimeter off over a listening post, as I suggested last time, now costs you terrain following too.

The AVI page also gets LAN and APP keys, which split dials and boxes. The README says the test pilot's flight doesn't change with the Doppler on. By my count there are 213 tests in the tree, 2 new. I didn't run them.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand, only automated tests.
- The beacons aren't from a real 1986 list, and the radios have no frequencies to tune.
- No box emits more or less when intermittent.
- Night and its lights, and loadout and cannon, aren't in this node's notes. They're still to come.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #avionics #navigation #devlog
