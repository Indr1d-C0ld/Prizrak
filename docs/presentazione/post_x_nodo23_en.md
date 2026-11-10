PRIZRAK — node 23: now you have to find it, and what the consent was hiding

Version 0.23.0.

Three posts ago I showed you could skip the looking: slave the turret to the list, lock, and the HUD gave you a name. This node fixes that. The lock now has two stages, like the Kaira, and only the second gives a name. I also chased the one odd bomb I'd left unexplained, and it turned out not to be one odd bomb.

Images, drawn by the engine in 256 indexed colours:
- istantanee/nodo23_area_punto_v0230.png: a bench run at the mission's HPI. Slaved to the list, 76 m off. First press, AREA. Second press, PUNTO: NIENTE NELLA FINESTRA ("nothing in the window"). Then on the object, PUNTO, with the name. For that last frame the script moved the aim, not the controls.
- istantanee/nodo23_tv_v0230.png: the TV page enlarged. AREA, a square. PUNTO, a diamond. And the archive photo of the site.

THE HIGHLIGHT: AREA, THEN POINT
First press: area. It holds the ground and knows nothing about what's on it. On flat uniform ground it drifts and says DERIVA. Second press: point. It needs a real object inside the window, a tenth of the field of view, at least 6 lines out of 400, and contrast of 0.2 or better. On today's haze that's 13 km over meadow, 10 km over fields, 5 km over broadleaf forest, and 2.5 km over conifers or in a town. If you lose the view it holds from memory for 8 s, then goes back to slaved.

Only the 0.2 and the 8 s come from the research. The rest is estimated, and contrast comes from the ground type and distance, not the picture. The test pilot doesn't use the tracker, which is why its fingerprint is unchanged (94BFBC936D9BF817). Only the new tests and my scripts have used it.

DID IT CLOSE THE HOLE?
Before, 141 of 155 entries gave a name without looking. I ran the same cheat on all 171 now on the list: three fields of view, six distances, no correcting, 3,078 tries. 22 names, on 7 entries, all correct, mostly big sites like power stations. None for the mission's battery. So yes, near enough.

What it leaves:
- SGANCIO doesn't need a name. In area you can still get a perfect hit on empty ground, 128 m from the site, but the HUD now says SOLO TERRENO ("only ground") while you do it. I think that's right, since bombing a coordinate is a real thing to do.
- Only sites with models can be named: 78 of 171 entries by my count.
- Open the bays too early and the memory runs out. Opened 5.5 km out in a level run, 144 flights gave no consent at all.

THE ODD BOMB, AND THE EDGE OF THE CONSENT
The Lauda bomb landed 30 m off on a consent. I can repeat it. I'd pressed laser and release together with the bays shut. The release waits 2.5 s for the bays, and the laser doesn't. So it hits its 40 s heat limit before the bomb arrives. Press the laser once the bomb's gone, and the same run lands 0.1 m away.

That pointed at something the big grids don't test, because they open the bays first and step along the run. A person presses when the word lights up. So: 11 points, six heights, two offsets, bays shut, pressing on the very first frame of SGANCIO, false if over 5 m off:
- Laser with the release: 55 of 132 false, worst 99 m.
- Laser once the bomb's away: 45 of 132 false, mostly small, worst 67 m.
- Laser on AUTO at T−12: 18 of 132 false, worst 308 m, where the prediction had said 0.8 m. The bomb runs out of energy at the far edge of its window.

The same runs pressing 200 m later, about a second, with the laser after release or on AUTO: 0 of 132, worst 3.5 m.

So the consent is right, and its first second isn't. The rule for now: wait a second after SGANCIO lights. The real fix belongs in the consent, and I've passed it on. These runs are mine, on this version, and the fix isn't in it.

THE REST
- The HUD's glow now darkens over a bright background, and in the frame I compared it reads clearly better. It isn't what a collimator does, and it's not been checked on a real monitor or at night.
- FOT shows an archive photo of the chosen site.
- N or SEG marks where the turret's looking, on the maps and the list.
- PageDown, PageUp and Insert work the list with your eyes up.

184 automated tests, all passing.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand.
- Pressing on the first frame of SGANCIO misses too often.
- No moving targets, decoys, smoke, clouds or other channels yet.
- HUD text still overlaps: SGANCIO and the target's name, in the first image.
Next up, by the confirmed order: the theatre coming alive, with vehicles, a control centre and neighbouring batteries.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map network: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #HUD #targeting #devlog
