PRIZRAK — node 12: the glass tells you what to do

Version 0.12.0.

Until now, the turret knew where the target was and the HUD didn't. To see what you'd designated you had to look down at a screen, at 200 m. Now the HUD has two modes, a box on the target, tapes, a release countdown, and the state of the systems. Writing it also turned up a real mistake in the old release cue. Checking that mistake for this post turned up something I hadn't expected about the new one.

Four images go with this post, doubled to 1280×960 pixel for pixel so the small type stays readable. As always, 640×480 in 256 indexed colours, drawn by the engine itself. The game's text is in Italian, and I translate it where it matters. The first is the mission. The other three are the bench attack run (--attacco), 8 s in, from 1,000 m above the ground, with bays open and laser on. The line at the top left is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo12_nav.png: the test pilot at 90 s, 11:21:30, turret in. NAV KAB ×2 at the top left. Tapes for speed and altitude either side of the boxes, 787 km/h and 544 m. PR PI 11,7 is next point PI, 11.7 km, and under it 00:52 +00:05: 52 s to go at this speed, 5 s behind plan. The small triangle near the velocity marker is that point on the ground. Bottom right: VY −3, climb in m/s, C 4556, fuel, R 273, height above the ground, and 26% throttle. There's no release cue with the turret in and the bays shut, so the glass stays clean.
- istantanee/nodo12_att.png: ATT, with SAU QUOTA, BAIE APERTE and LASER 37 listed under it, the laser's 37 s left. The square sits on the target, with a diamond under the heading tape for its bearing, and a mark on the altitude tape with 1316 above it for the set altitude. The data box reads D 12,3 (km), T 00:52 (to overflight), A+0 E-7 (the turret's angles), MASCHERATA ("masked": the open bays are covering it). CADUTA 14,6 S is the fall time. LUN -9,0K LAT +0 means that a bomb released now would fall 9 km short and dead on line. SGANCIO TRA 00:37 means release in 37 s.
- istantanee/nodo12_sgancio.png: the same run, started closer. The target's 19° below the axis and out of the HUD's field, so the square has become an arrow with 19° next to it. LUN −240 LAT +0, and SGANCIO in big letters, flashing.
- istantanee/nodo12_alta.png: the same moment as the second image from the F2 view. The same HUD, with more outside to look at.

THE HIGHLIGHT: A CUE THAT LOOKED ONLY ONE WAY
The old SGANCIO lit when the bomb's predicted impact was within 250 m of the target along the track. It never asked about the side. I built v0.11.0 again to see it, flew it to a target 1 km to the right of the predicted impact, from 2,000 m, and compared the same frame in both versions at step 280:
- 0.11.0: SCARTO +81 M and SGANCIO flashing.
- 0.12.0: LUN +81 LAT −1,0K and VIRA A DESTRA ("turn right").
Now the two errors count together, as a circle of 250 m. Too far sideways gives VIRA A DESTRA or VIRA A SINISTRA. Past it gives OLTRE ("beyond"). Outside the bomb's heights, SOTTO 200 M or SOPRA 5000 M. A test sets 400 m to the side with no error along the track, and 200 m on both axes, and none of them lights the cue.

BUT HOW FAR CAN THE BOMB GO?
This is the part I didn't plan. "A bomb that would fall a kilometre to the side" is only true unguided. I re-ran that: laser off, it lands 1,006 m away. So I released real bombs with the laser on, in level flight, at growing offsets, in both versions, with identical results. The miss from the target, for a release offset to the side:
- From 4,000 m: within 1 m out to 2,000 m. At 3,000 m the seeker never sees the spot, and it misses by 3,002 m.
- From 2,000 m: within 1 m out to 1,000 m, then 16 m at 1,500 m. At 2,000 m the seeker never sees the spot.
- From 1,000 m: within 1 m out to 700 m, then 72 m at 800 m and 274 m at 1,000 m.
- From 700 m down: it misses even with no offset at all: 62 m from 700 m, 180 m from 500 m, 181 m from 400 m, 454 m from 300 m, 130 m from 250 m. The bomb only guides for its last 2.5 to 5.5 s, because in level flight the open bays cover the line of sight until they've shut.
Leaving it to AUTO, which lights the laser only at T−12 s, changes little: 1 km to the side still lands within 1 m from 2,000, 3,000 and 4,000 m, and 274 m off from 1,000 m.
So a fixed ±250 m doesn't describe this bomb. Higher up it's much tighter than the bomb needs: from 2,000 m, the new HUD tells you to turn for a release the old one would have got away with. Lower down it promises too much for a level release. The test pilot's attack, released in a pull-up at 220 m, still lands 1 m from the point, and that's what the order asks for. I don't know yet which is off, the window or the bomb's 4 g, which is an estimate too. The cue is better than it was, but it's not yet right.

WHAT'S ON THE GLASS
- Two modes, decided by the weapon system: NAV, and ATT with the turret out and working.
- The target: a square where the turret is stabilised, only its corners if it's stabilised on nothing, and an arrow with degrees when it's out of the field.
- The data box: slant range, time to overflight, turret angles, and the state of the line of sight: STAB, AREA, LIMITE or MASCHERATA. You can see those last two without looking down.
- The tapes: a tick every 50, a number every 100, and the mark for the autopilot's set altitude.
- The heading tape: a caret for the next point and a diamond for the target. Both stop at the edge.
- The next point: its name, distance, time at this speed and how far ahead or behind plan.
- Top left, only what's on: autopilot mode, bays, TV GUASTA, laser seconds or cooling, and AGG with a bearing if a tracking radar has locked you.
- The release countdown runs at current speed. From 2,000 m and 14 km it predicted 39.2 s and took 41.6, because with the starting throttle the aircraft slows from 234 to 223 m/s. Five seconds out it read 4.98 and took 5.3. It's slightly optimistic and corrects itself as you go.

125 automated tests, all passing, 8 new. Reading is all the HUD does: drawing it doesn't touch the flight, and a test checks that. The test pilot's fingerprint is the same, 8C4496D0C03C20DA, with 25,477 steps, partial, grade 3. The tape from 0.10.0 still opens and is faithful.

WHERE WE ARE, HONESTLY
- Nobody has flown this node by hand yet. Whether you can read all this at 200 m, I don't know.
- There's too much on it. The real ILS-31, the HUD of the MiG-29 and Su-27, is given as 120 symbols. I counted characters on these images: 83 in the NAV image and 157 in the ATT one. The bench has no route, and the waypoint lines would add 18 in a real attack. That's before counting tapes, ticks and marks. I don't know how the real figure counted, and the limit isn't applied.
- It also shows. In the second image the SGANCIO TRA line runs into the −10 ladder marks. Nothing keeps text and symbols apart.
- The shape of the symbols is a proposal. I never found what the ILS-31's symbols really looked like. The abbreviations are Italian and the units Soviet.
- AGG on the glass is a game choice, with no source behind it.
- The range is a cheat. D comes from the true point even with the laser off, where a real aircraft would have to measure it.
- SGANCIO doesn't look at MASCHERATA. In the third image it's flashing while the line of sight is masked. The spot comes back only once the bays shut after release.
- The time to the next point is an estimate at current speed, to the point itself, while a point counts as passed within 2 km. In the first image it says 5 s behind plan, and the test pilot passes PI 3 s ahead.
- Still not fixed from last post: the autopilot's route mode can mark a point as passed without flying it. The fix comes with node 13.
- No speed figures. I didn't measure the new HUD on its own.
- The test pilot still scores a 3. I still can't show you a 5.
Next up (proposal): a cockpit canopy shaped to the design drawing, fixed side views over the instruments, and the first clickable controls. After that, the briefing map, the command and control centre, and the ground world. Free look is out, my choice: it would take away the MS-DOS feel. Fixed views are how those games did it.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #HUD #FuldaGap #devlog
