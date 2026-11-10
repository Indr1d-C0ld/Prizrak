PRIZRAK — node 19: bases, radars, SAMs, and two things found by flying it

Version 0.19.0.

Two kinds of work in this one. The catalogue gets its second batch: bases, units, radars and SAM batteries, on both sides. And two fixes that didn't come from a test or a measurement. They were found by the person trying a test copy by hand: a turret that wouldn't stay where you left it, and maps that wouldn't move. That was a first look and not a real hand test, and everything else here is still the engine measuring itself.

Three images go with this post, drawn by the engine itself in 256 indexed colours. The game's text is in Italian, and I translate it where it matters. The line at the top left of the cockpit views is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo19_f3_v0190.png, one sheet of 1280×480. Left: F3 at ×1 with the new symbols on the legend: a flag for a base or unit, an antenna for a radar or listening post, an arrow for a SAM. The legend line reads SAM, NOTO: NON TUTTI SPARANO ANCORA ("SAM, known: not all of them fire yet"). Right: F3 at ×4 around Point Alpha and Fulda.
- istantanee/nodo19_siti_v0190.png, one sheet of 1280×960, four bench views low over sites. Top left: the Wasserkuppe radomes on the hill, small at 1.3 km. Top right: the GLCM site at Wüschheim, 6 shelters. It's so far west that you get LIMITE ZONA on the Ekran, which is the theatre's edge. Bottom left: the Pershing II site at Waldheide. Bottom right: Point Alpha. Their layouts are all estimates.
- istantanee/nodo19_carta_spostata.png, one sheet of 1280×480, the same moment before and after moving CART. On the right, the page says SPOSTATA ("moved") and the key has become CEN, to centre it again. On the TV page of both, the turret says LIBERA ("free").

THE HIGHLIGHT: THE TURRET NOW STAYS WHERE YOU PUT IT
Let go of the turret and it used to lock itself to the ground it was looking at. With the aircraft moving on, that point swung away, and the turret ran towards its limit by itself. You could see why it was built that way, and it's still wrong when you're just looking around.

Now it stays fixed relative to the aircraft until you say otherwise. I checked it: 10 s of flight at 1,500 m with it free, and it hasn't moved, 0° and −20°. Then I locked it, and 10 s later it had followed the point down to −32°. Locking is explicit: F4, keypad 5, INS on the TV page, or A on a gamepad. A second press or any turret command releases it. Without a lock there's no target on the HUD and no release consent, and the laser lands wherever the line of sight falls.

Locking is now a command that goes on the replay tape, so tapes moved to a 64-bit command word, and old tapes aren't faithful: the 0.18.0 pilot tape diverges. The test pilot's fingerprint didn't change, because it was already pointing the turret at a known spot.

CART and PIAN also move now. SPO turns the keys into west, east, north, south, a quarter of the map per press. FIN ends it, CEN puts it back on the aircraft, and holding the right button drags at any scale. PIAN stays inside the theatre.

THE SECOND BATCH
39 bases and units, 9 radars and listening posts, 13 SAM entries. That makes 249 entries in all, by my count from the file: 8 graded A, 193 M, 48 B, the same grades as last post. New sources are usarmygermany.com for US HAWK and Patriot batteries, en.wikipedia for V Corps, VII Corps and the 8th Guards Army, and coldwardecoded as a weak source. That wikipedia order of battle is from 1988, and the page itself warns that it's disputed.

The rule that matters here: a unit known only by its town gets a symbol on the map and nothing in the world. A division in Würzburg is a flag on Würzburg. There are models only for sites whose place is known or where the estimate is declared: Point Alpha, Wüschheim, Waldheide, Eichhof, Wildflecken, the Wasserkuppe, the Brocken and five HAWK batteries. That added 94 models, 599 in all by my count. None is tall enough to count as an obstacle, so that stays at 111.

- All of it is inert. The radars and SAMs in the catalogue don't see and don't fire. The only live defence is still the Reiterswiesen battery and the slice's TPS-43E. The legend says so, because a SAM on a map looks like a threat.
- The east has Soviet forces only, for now. The East German forces do belong on our side, by a decision the project's commissioner took on 5 November, which overrides an older exclusion. They have no entries yet and the next batch adds them. Other allies stay out.
- Declared gaps: coordinates for the German Nike sites, the Soviet radars and the Soviet air-defence batteries, whose regiments just sit in their towns. Some batteries are documented only to 1985 or from 1987, so 1986 itself is a guess for them. Hanau's Patriot site wasn't found at all and is graded B.

174 automated tests, all passing, 2 new. The test pilot's fingerprint hasn't changed: 94BFBC936D9BF817, 25,479 steps, partial, grade 3, a 344,800-byte tape.

WHERE WE ARE, HONESTLY
- One look by hand found two faults that all the tests had passed. That says something about the rest. Nobody has properly flown this.
- 48 of 249 entries are B. The Soviet positions are towns and not sites. Almost every site layout is an estimate.
- All of it's scenery so far. You can fly over a Pershing site and nothing at all happens.
- Sites are drawn from small estimated models and read as boxes. The Wasserkuppe at 1.3 km is a white speck.
- Radar names still sit on top of each other on F3, now with more of them.
- The test pilot still scores a 3. I still can't show you a 5.
Next up: node 20, a target list, slaving the turret, identification, and a redrawn HUD.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #maps #history #devlog
