PRIZRAK — node 33: the game's first sound is Morse, and the enemy's beacons can lie

Version 0.33.0.

The ARK can now point at West German transmitters, which in wartime may go silent or lie. The tuned beacon also sends its ident in your headphones, and that's the first sound the game has ever made. Everything here comes from the project's build notes and manual. I didn't re-measure it.

One image, the same as last post, drawn by the engine in 256 indexed colours and cropped:
- istantanee/nodo32_fari_v0320.png: the radio page in 0.32.0. There's no fresh image, because this page has no snapshot mode, and a tone can't be pictured. Its top row shows Merseburg on 398 kHz, the value corrected below, so read it as the old card.

THE HIGHLIGHT: THEIR BEACONS
An ARK points at any long or medium wave transmitter, a broadcast station included. CAM's last field shows their card: three radio stations, Weiskirchen and Hoher Meißner on 594 kHz and Dillberg on 801, and seven radio beacons around Frankfurt, Nuremberg, Würzburg, Giebelstadt and Ramstein.

On the first sortie all of them are on and honest. From the second, each one has, sortie by sortie, a 40% chance of being silent and a 20% chance of lying. A repeater shifts the needle 20 to 40°, and you can't see that from the cockpit. A FIX on a false beacon goes badly wrong, so compare two. Those odds are estimates, as the project found nothing on what West Germany would have done in 1986.

The weak points: there's no West German list for 1986, so those beacons are from 1958/59, 28 years earlier, and the idents may have changed. On a shared 594 kHz the needle simply goes to the nearer transmitter, where in reality two would confuse it. Ranges are estimates.

THE MORSE
With the radio page open, the tuned beacon sends its ident at about 7 words per minute, on a 1020 Hz tone, with a 3 s pause. All estimates, since the ICAO standard couldn't be checked. A light on the ARK line follows it, for playing without audio. It tells you you've got the right beacon, but a false beacon repeats the same ident. Soviet idents would be in Cyrillic Morse, and here they use the source's Latin letters.

The tone sits outside the simulation and the fingerprint. The commissioner listened to it at the test, while the automated tests only check its timing.

CORRECTIONS TO MY LAST POST
The Military Airfield Directory's domain is now parked. The beacons were rechecked on its pages through the Internet Archive, so they no longer rest on search excerpts:
- Merseburg was wrong. The 398 and 810 kHz were old "1970?" data, and it's now 614 and 297.
- Köthen is back, on 350 and 718 kHz. Its ident is uncertain, RC on the base's page and RZ in the 1980s list, which the project kept.
- Dessau really isn't in the list, so it has no beacon.
- There are six RSBNs now, not two, plus Altenburg, Erfurt, Leipzig and three en-route beacons on the ARK.
- Our side's lists are from the 1980s, with kHz as the source states, but the exact year isn't known. Allstedt's is 1990, and Cochstedt and Nohra have none.

A SMALL DOUBT
The README names three radios and the Frankfurt beacon. The manual and the data file have seven beacons, so I followed those.

By my count there are 216 tests in the tree, 2 new. I didn't run them.

WHERE WE ARE, HONESTLY
- The Morse was heard by hand. The flying still hasn't been tried by hand, only by automated tests.
- The radio stations make no sound of their own, and the card marks them RAD.
- Night and its lights, and loadout and cannon, aren't in this node's notes. They're still to come.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia, whose Weiskirchen entry is flagged as poorly sourced.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #avionics #navigation #MorseCode #devlog
