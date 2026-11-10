PRIZRAK — node 14: the whole theatre on paper, and an edge to the world

Version 0.14.0.

Until now F3 was a window around the aircraft at 250 m per pixel, with grey where the data ran out, and past the data the world just stopped. Now F3 is the whole theatre, you can zoom and drag it, and the briefing map does the same. The world goes on past the data, up to a limit where the mission ends. There's also a small new readout for the next point. I tried to break the limit, and it broke in two places. Both are below.

Four images go with this post, doubled to 1280×960 pixel for pixel so the small type stays readable. As always, 640×480 in 256 indexed colours, drawn by the engine itself. The game's text is in Italian, and I translate it where it matters. The line at the top left of the last two is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo14_carta.png: F3 at ×1, 278 m per pixel, in the test pilot's mission between points 1 and PI. All 120 × 122 km, no grey. On the right margin: scale, contours, the SEGUI L'AEREO ("follow the aircraft") button, AL LIMITE 32,7 KM (32.7 km to the limit) and the legend.
- istantanee/nodo14_carta_x8.png: the same map at ×8, 35 m per pixel, with 20 m contours. The small square at the bottom right is the aircraft, off this piece of the map, with its arrow pointing the way it's flying.
- istantanee/nodo14_limite.png: inside the warning, on a bench flight heading south, 8 s in, with the turret out and no attack under way. The Ekran reads LIMITE ZONA: PRUA 347 (zone limit, and the heading back to the centre of the theatre). LIMITE ZONA flashes on the HUD and the ATTENZIONE lamp is lit. What runs on to the haze ahead is the new plane of fields.
- istantanee/nodo14_quadrante.png: the test pilot at 40 s. Right of the Ekran, 1 +00:00 is the new readout: next point 1, right on plan. The same line on the HUD reads PR 1 5,0 and 00:21 +00:00.

THE HIGHLIGHT: WHERE THE WORLD ENDS
I chose to close the mission at a limit rather than let the aircraft fly on forever over nothing. The first idea put that limit on the edge of the data, and that didn't survive the test pilot. The tests showed it finishing out of the zone. I measured it again for this post: point 3 of the order is 8.9 km from the south edge, and the pilot, turning after the attack, leaves the data by 996 m for 26.9 s. So the limit went 5 km past the edge. The margin comes from those tests.
- 10 km before the limit, which is 5 km inside the data: a line in the log, the Ekran with a heading back, the HUD and the ATTENZIONE lamp. The pilot gets it at 251.2 s. A fault takes priority on the Ekran.
- Between the edge and the limit: a flat plane of fields, no towns, woods or radars.
- At the limit: the mission ends and goes to the debriefing. Grade 2. By the code that holds even with both illuminators destroyed, because full success needs a return.
- To the east, after the target, the limit counts as a return, because that's our side of the border. Before the target it doesn't.
- A new or moved route point has to be at least 2 km inside the data, or it's refused with a line in the log.

WHERE IT BROKE: THE GROUND YOU SEE ISN'T THE GROUND YOU HIT
The plane of fields is drawn at one height, about 323 m, the average of the edge. For a crash, the ground out there is still the height of the last row of data, stretched outward. I kept it that way so the flight wouldn't change. The manual tells you not to fly low out there. I wanted to see what that means. The edge runs from 113 m to 944 m. Over 34% of it the two grounds differ by more than 100 m, and over 7% by more than 200 m.
- The ground you see is lower. I flew level, 2.5 km past the east edge, heading north, 150 m above the ground. In under 15 s I hit the ground at 531 m, with 208 m of empty air showing below me. The altimeter on the HUD reads true all the way down. By the code, the TERRA warning stays quiet, because it wants a descent. Where the east edge peaks, the gap would be 621 m.
- The ground you see is higher. Near the south-west corner, 60 m above the true ground, you're at 173 m, below the plane. Then the plane isn't drawn, and there's no ground in the picture at all, only sky down to the sill. At 60 m above the ground that's 32% of the edge, at 100 m 19%, at 150 m 7%, at 200 m 1%.
The test pilot isn't affected: at 285 s, in the middle of those 27 s, it's at 528 m, 236 m above the true ground, with a normal picture. Nobody flying a normal route should get here low. But the strip exists, and it's wrong there.

WHERE IT BROKE: A LEGAL PLAN CAN RUN YOU OUT
Last post's autopilot fix flies straight on when a point is too tight to turn for. Near the edge, straight on can mean out. So I flew plans the game accepts, on route mode from 1,000 m above the ground, towards the west edge. The figures are how far past the data the aircraft went, with the throttle untouched, then with the speed held. These runs had no mission to end them, so anything over 5 km is where it would have gone.
- Point 2 km inside, next point far back: 1.8 km and 3.1 km. Fine.
- Point 12 km inside, next point 3 km to the side: stays inside by 214 m, and 1.7 km.
- Point 9 km inside, like point 3, next point 3 km to the side: 2.7 km and 4.7 km. That's 300 m from the end of the mission.
- Point 5 km inside, next point 3 km to the side: 6.6 km and 8.7 km. The mission ends.
- Point 2 km inside, next point 3 km to the side: 9.5 km and 11.7 km. The mission ends.
- Point 2 km inside, next point 8 km to the side: 10.8 km and 13.9 km. The mission ends.
The 5 km covers one wide turn. It doesn't cover a tight point near the edge, and the 2 km rule doesn't catch that. The plan page gives no warning. The order's own route isn't affected.

THE MAPS
- F3: the wheel zooms on the point under the pointer, ×1, ×2, ×4, ×8. Contours go from 200 m to 100, 50 and 20. It stops at ×8 because a data cell is 90 m, and past that it would be bigger, not more detailed. Holding the right button drags it. It can't leave the data, so there's no grey. A click puts or moves a route point at the scale and place you're looking at.
- Zoom, drag and clicks are on the tape. Someone watching the replay always gets the whole theatre.
- The briefing map opens on the mission at ×2, with the same zoom and drag. The contours are 200, 100, 40 and 20. That 40 against F3's 50 at ×4 is how it is at the moment.
- The debriefing map picks the scale that holds the route and the flight.
- One speed figure this time, since it's so large. The map's background is now a sheet that's only redrawn when the map moves. F3 averaged 23.3 ms a frame on 0.13.0 and 0.4 ms on 0.14.0, over 60 frames from the same start, on a machine doing other things. Following the aircraft it redraws as it moves, and I didn't measure that.

THE READOUT
Between the Ekran and the lamps, next point and how far you are from plan. The Ekran shrank from 250 to 186 pixels to make room, and its longest message, RIVESTIMENTO DANNEGGIATO, only just fits. It fits the log: at 285 s the test pilot reads 3 +01:27, and it passes point 3 85 s late. This is a game choice, not an instrument I can document.

140 automated tests, all passing, 8 new. The test pilot's fingerprint hasn't changed: 8C4496D0C03C20DA, 25,477 steps, partial, grade 3, a 344,762-byte tape. Its log has one more line, VICINI AL LIMITE DELLA ZONA ("close to the zone limit"). The test pilot's tapes from 0.10.0, 0.11.0, 0.12.0 and 0.13.0 all open and are faithful. A 0.13.0 tape with a click on F3 diverges, as it should: the click now means another place on the map. A 0.13.0 tape that crossed the limit diverges too, but it also used clicks on F3, so that isn't a clean test of the limit alone.

WHERE WE ARE, HONESTLY
- Nobody has flown this node by hand yet. Everything here comes from tests, snapshots and scripted runs.
- The two faults above are open.
- The debriefing map can't show the part outside the data. For the test pilot's 27 s out there, the flown line just runs off the bottom of the sheet.
- The limit is a game rule, and a real aircraft has no edge to the world. The 2 km rule and the plane of fields are too. The plane is also visibly a quilt, as the third image shows.
- Labels on the F3 map collide. In the first image the battery's radar names are on top of each other.
- Text collides on the HUD too. In the third image LIMITE ZONA runs into the arrow's 100°.
- The heading on the Ekran points to the centre of the theatre. It doesn't look at your route, or at what's in the way.
- The briefing map has no annotations that stay with you in flight, and no NATO or Soviet symbols. The PIAN page's map is still blocky.
- The release window of ±250 m is still to be revised.
- The test pilot still scores a 3. I still can't show you a 5.
Next up (proposal): the release window against the real bomb and the map's annotations and symbols, then the command and control centre, then the ground world.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #maps #FuldaGap #devlog
