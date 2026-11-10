PRIZRAK — node 17: the theatre grows to nine boxes

Version 0.17.0.

The whole game so far has lived in one box of terrain, about 120 × 122 km around the Fulda gap. Now that box sits in the middle of nine, 360 × 367 km in all. It's a short post because it's a simple node: the world got bigger, and almost nothing else moved. The eight new boxes are real terrain with nothing on them yet.

Four images go with this post, drawn by the engine itself in 256 indexed colours. The game's text is in Italian, and I translate it where it matters. The line at the top left of the cockpit views is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo17_teatro_v0170.png, one sheet of 1280×480. Left: F3 at ×1, the whole theatre at 833 m per pixel, with 500 m contours and a 50 km grid. On the right margin, ZONA 360 × 367 KM and AL LIMITE 160,3 KM, the distance to the zone limit from the bench's start. The radar rings in the middle are the same battery as ever, now small on a big sheet. Right: the briefing, whose work map opens on the mission and doesn't look any different.
- istantanee/nodo17_carte_v0170.png, one sheet of 1280×480. Left: F3 at ×8, centred on the old west edge of the box, which runs down the middle of this map. I looked for the join here and couldn't find it. Right: F3 at ×32, 26 m per pixel, 20 m contours, on the Brocken.
- istantanee/nodo17_brocken.png, 640×480: the high view, flying level towards the Brocken, 536 m above the ground. The hump on the horizon, about 17 km ahead, is the highest point in the theatre. None of this was flyable before.
- istantanee/nodo17_miniera.png, 640×480: the same view near the inner-German border, 347 m up, heading for the lowest cells in the theatre. By the map that's the lignite district around Helmstedt, and it's where this data shows its age. More on that below.

THE HIGHLIGHT: THE OLD BOX DIDN'T CHANGE
- 4,000 × 4,078 cells of 90 m, from 48.95 to 52.25° N and from 7.35 to 12.45° E. Same centre, same cell size.
- Heights from Copernicus GLO-90, land cover from CORINE 1990, as before.
- The start box is copied in from the 0.16.0 tag. I compared it myself, cell by cell, against that tag: 1,814,240 cells, no height differs and no land cover differs. Rebuilding it from scratch would have changed 115,468 land cells, from the woodland pattern and the recalculated rivers, so it's copied rather than rebuilt.
- Heights run from −29 m to 1,138 m. I found both ends. The top is at 51.799° N, 10.616° E, which is the Brocken. The bottom is at 52.137° N, 11.002° E, and only 31 cells in the whole theatre are below zero.

Those 31 cells are a real problem of a small kind. GLO-90 is from 2011–2015, and the land cover is from 1990. An open-pit lignite mine is exactly the thing that moves in 25 years. So the holes in the ground are where the pits were decades after this game's date, and the land painted around them is from 1990. It isn't the only place the two sources can disagree, just the one where the number gives it away. I'm not fixing it. I'd need 1986 elevation data, and I don't have any.

WHAT IT COST
Nothing changes shape in flight, but the data is 9 times the size.
- Files: 33 MB of heights and 16 MB of land cover, both in git.
- Memory: 317 MB across a full test-pilot mission, against 66 MB on 0.16.0, by my run. The build notes say 303 against 51.
- Loading: the terrain now loads once per data folder, and every later scene shares it. First scene 1.4 s and later ones 40 ms in the build notes. On my run, with the machine busy, 2.5 s and 68 ms.
- Drawing: blocks are only walked up to the haze range, with the same picture. 37 ms a frame against 34, step included, measured under a load average of 40. I didn't re-measure this one, and a loaded machine doesn't give a clean number.

THE MAP
F3 and the briefing map have six zoom levels now, from 833 down to 26 m per pixel on F3. Contours go 500, 200, 100, 50, 20, and the grid goes from 50 km to 10 km. Past ×32 a data cell would just be a bigger square.

WHAT IT MEANS FOR A MISSION
Very little yet. The zone limit is still 5 km past the data, but the data's edge is now far away, so the test pilot's log has lost its VICINI AL LIMITE line. On 0.16.0 it got there because point 3 was 9 km from the old south edge. The limit logic from the last two posts still works the same way around the new edge, and the plane of fields past it is still there. All I've checked of that is the tests.

The new boxes have no bases, no radars and no targets. The next post starts on that.

170 automated tests, all passing, none new. New fingerprint for the test pilot: 94BFBC936D9BF817, 25,479 steps, partial, grade 3, a 344,800-byte tape. It moved by one step even though the cells it flies over are identical, because the grid's origin goes into the height lookup and rounds differently. So older tapes aren't faithful any more: the 0.15.2 and 0.16.0 pilot tapes both diverge. The new tape is faithful.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand yet. Everything here comes from tests, snapshots and my own comparison.
- Everything rests on the same estimates as before. This node added no new ones, but it did add a lot of unpopulated world.
- The projection's cosine is the one for 50.6°, so east-west distances are exact in the middle and off by about 3.5% at the north and south edges. By my arithmetic, +3.5% in the south and −3.5% in the north. It stays that way for now.
- Rivers that come in from outside are underestimated near the edges. The Rhine, the Main and the Neckar start out with only what CORINE's polygons show, in lines at least 100 m wide. A few streams also start exactly on the old box's boundary.
- The elevation data is 2011–2015 and the land cover is 1990, as above.
- The maps are getting busy. In the first image the radar names still sit on top of each other, as they have for a while.
- The test pilot still scores a 3. I still can't show you a 5.
Next up: node 18, the first batch of what's actually out there.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #maps #terrain #devlog
