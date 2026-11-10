PRIZRAK — node 32: a short list of beacons, rather than invented ones

Version 0.32.0.

Last post's beacons were an estimate: every Warsaw Pact airfield in the catalogue got one. Now they come from sources, the list is shorter for it, and you tune the radios by hand. Everything here comes from the project's build notes and manual. I didn't re-measure it.

One image, drawn by the engine in 256 indexed colours and cropped:
- istantanee/nodo32_fari_v0320.png: the radio page, from the project's own script before the tag, with the aircraft placed at 6,000 m. The ARK is tuned to 398 kHz, ident DK, bearing 137°. RSBN channel 17 reads 35° and 54 km. Below is the beacon card a pilot would carry.

THE HIGHLIGHT: WHERE THE NUMBERS COME FROM
ARK frequencies and RSBN channels come from the Military Airfield Directory's airfield pages:
- Merseburg: 398 kHz DK and 810 kHz D, data from 1970?
- Zerbst: 708 kHz KJ and 345 kHz K, RSBN channel 17, 1970s.
- Allstedt: 365 kHz LU and 740 kHz L, 1990.
- Cochstedt: 950 kHz S and 470 kHz SL, 1970s.
- Nohra: 860 kHz ZQ, 1980s and early 1990s.
- Falkenberg: RSBN channel 34 BL, 1980s?

Now the weak points. None of this is from 1986, and each entry keeps its own year. The project couldn't open the site, so it read only search excerpts and still has to check them against the pages. The kHz unit is inferred from the values. For Köthen and Dessau it found nothing, so they aren't beacons any more, as a short list beats made-up frequencies. Only two airfields have an RSBN with a source, because the other channels aren't known. If a base's tower falls, its beacon still goes silent.

TUNING
On the radio page, CAM moves the cursor between FIX source, the three digits of the kHz and the RSBN channel, and + and - change them.
- ARK: tuned to a beacon, it shows the ident and the needle. Outer markers reach 150 km and inner ones 50, both estimates, because the real figure is for a 500 W beacon. That replaces last post's flat 300 km.
- ARK FIX now takes two presses: one bearing, retune to another beacon, then press again within 5 minutes. The first bearing is carried along by the distance you've flown since, and they must cross at 30° or more. At 100 km that leaves a few kilometres of error.
- RSBN: 40 channels. Its azimuth error is now about 0.2°, from a source, and the 200 m stays an estimate. It still needs line of sight up to 350 km, and it still transmits while it's the chosen source.

FIXED
Resetting the interface at take-off skipped the AVI page and radios added in nodes 29 to 31, so a replayed tape could diverge.

By my count there are 214 tests in the tree. I didn't run them.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand, only automated tests.
- No NATO beacons, which in wartime could be switched off or faked, and no Morse to listen to.
- No box emits more or less when intermittent.
- Night and its lights, and loadout and cannon, aren't in this node's notes. They're still to come.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read from search excerpts.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #avionics #navigation #devlog
