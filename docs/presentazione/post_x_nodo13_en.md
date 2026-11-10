PRIZRAK — node 13: a canopy, two side views, the first switches

Version 0.13.0.

Until now the cockpit had a hand-drawn arch over the windscreen, and you could only look ahead or down. The panels were pictures. Now the canopy comes from the aircraft's own model, you can look out to each side, and ten controls answer to the mouse. This node also fixes the autopilot mistake I left in the last two posts. The fix works, and checking it showed what it costs.

Four images go with this post, doubled to 1280×960 pixel for pixel so the small type stays readable. All four are the bench attack run (--attacco), 7 s in, 1,000 m above the ground, with no damage. As always, 640×480 in 256 indexed colours, drawn by the engine itself. The game's text is in Italian, and I translate it where it matters. The line at the top left, on the three that have it, is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo13_frontale.png: the front view. No arch and no crossbars. There's the V of the sill below the HUD, the two joints climbing away from it, and the centre seam as a dotted line. The HUD's lower lines now sit against the sill.
- istantanee/nodo13_fianco_s.png: the new left view, 90° from the nose and 12° down, with the sill along the bottom and the strip under it: Ekran, speed, altitude, weapon, threat receiver. The right view is its mirror. No wing in sight, and that's correct. More below.
- istantanee/nodo13_basso.png: the F7 panel. The INSER. lever and the BAIE ("bays") selector on the armament panel respond now, and so do the FUOCO 1 and FUOCO 2 lamps, and LAS and AP under the signature. The other switches here are still drawn. The stick's labels at the bottom don't do anything either.
- istantanee/nodo13_console_s.png: the F8 console. MOT 1 and MOT 2, the throttle guide and FERMO PC ("afterburner stop") respond. Pumps, lights, radio, countermeasures and the AVVIO ("start") button don't.

THE HIGHLIGHT: THE CANOPY IS THE MODEL
The old arch came from the design plate and I'd drawn it by hand. Now the vertices of the canopy in the aircraft's model are projected from the pilot's eye, with the same camera as the world. A test checks that those points really are the model's glass, and that the front view is symmetrical, has its sill where the geometry says, and has no arch across the top. From the eye, the tip of the sill is 2.5 m ahead and 46 cm below, so your view over the nose ends about 10° down.

The model also settles what you can see. I worked out the angles from the eye: the wing's outer corners sit about 141° to 149° off the nose. That's behind your shoulder, so a view at 90°, which covers 58° to 122°, doesn't show them.

LOOKING SIDEWAYS
[ looks left and ] looks right, and the same key takes you back to F1. Free look is out, and that's my choice: it would take away the MS-DOS feel. Fixed views are how those games did it. The instrument-only views, F7, F8 and F9, stay, at my explicit request. The strip of outside above F8 and F9 now looks 2° down instead of 25°, so the horizon's in it.

The outside view changed too, and that one came from trying the game by hand. One F5 in three did nothing. There were three framings: chase, side and behind the weapon. With no weapon in the air the third was the chase view again, so the press that went from it back to the first changed nothing. Now F5 goes round the whole aircraft: chase, right, front, left, above, below. Behind the weapon joins the cycle only while one is flying. If its flight ends while you're watching, you're on the chase view and the next F5 goes to the right. A test checks that the six images really differ, and that no press is wasted.

THE FIRST SWITCHES
Each one has a tag if you rest the pointer on it.
- INSER. ARM., which is new as a function. Armament off means release denied, the bays stay shut, and the log says why. The mission starts with it on.
- BAIE: bays open or shut.
- FUOCO 1, FUOCO 2: the lamp is also the button. One discharge per engine, as on the STAT page.
- MOT 1, MOT 2: running, it shuts down. Stopped, it tries a relight.
- The throttle guide: the throttle goes where you click. I tried it: a click at 80% and 10 s later the engines are at 80%, a click at 20% and they're at 20%.
- FERMO PC: afterburner on or off.
- LAS: laser on or off. AP: disconnects the autopilot.
They all work inside the 2× window too. A click is already on the tape, and a test confirms that a flight using them replays faithfully.

132 automated tests, all passing, 7 new. The test pilot's fingerprint hasn't changed: 8C4496D0C03C20DA, 25,477 steps, partial, grade 3. Its tape from 0.12.0 still opens and is faithful. A 0.11.0 tape flown on the autopilot's route mode now diverges, which the manual says old tapes may do.

THE AUTOPILOT'S SKIPPED POINTS: FIXED, AT A PRICE
Node 11's rule marked a nearby point as passed without flying it. That rule is gone. Now, if a point is inside the turn circle, the aircraft flies straight on until it can make the turn, then comes back. Nothing gets marked unless you've really got there.

A point 3 km to the side takes 168 s in the test, and 159 s with the mission's rule, under which a point counts as passed within 2 km. I then tried more than that one case, always with the mission's 2 km:
- One point, in 44 positions up to 10 km ahead, behind and to the right: all taken. Worst case 177 s with the throttle untouched, and 219 s with the speed held at about 850 km/h. The faster you go, the wider you turn.
- Eight points in a zig-zag, in 15 shapes, plus two squares: all finished. It's the cost that varies. Spaced 12 km with ±1 km, it's 95 km flown for a 97 km plan. Spaced 3 km with ±3 km, it's 363 km flown for a 51 km plan: 26 minutes and 1,741 kg of fuel with the speed held, more than a third of the 4,650 kg on board. With the throttle untouched that same plan costs 187 km and 827 kg, because the slower aircraft turns tighter.
- A square with 4 km sides: 210 km flown for 24 km.
Each tight point can cost about 3 minutes, and the autopilot won't tell you beforehand. The plan page doesn't either.

There's one more thing the numbers showed. "Passed" still means within 2 km, so the aircraft doesn't overfly these points: in the zig-zags it passes them at about 2,003 m. And the fix relies on that wide radius. With a 500 m radius, which is what the test uses and which nothing in the game uses, it can go round forever. 33 of those 44 positions weren't taken in 10 minutes with the speed held, and my longest try went 40 minutes and 426 km without ever reaching a point 1 km behind it. The 168 s is one of the cases that happens to land. It holds for the game as it is, and any mission with a smaller radius would bring the problem back.

WHERE WE ARE, HONESTLY
- Every number in this post comes from scripted runs, not from someone flying it. Trying it by hand found the F5 fault, but that isn't a measurement.
- The pilot's eye is an estimate. The sill's position on the screen depends on it, and so do the 10° over the nose and those wing angles.
- Most of the panels are still pictures. Ten controls respond. Pumps, lights, radio, countermeasures, the landing gear panel, the fuel sequence and the stick's labels don't. The right-hand console hasn't got any.
- The release window of ±250 m is still to be revised. Last post's numbers stand: it's much tighter than the bomb from high up and promises too much at low level.
- Design plate 3 still shows the old arch. The plate and the game no longer agree.
- The side views show only the outside and the sill. By my arithmetic a bit of the body's side should show in the far corner, towards the tail, and it isn't drawn. There's no view to the rear.
- The FUOCO button works whether or not there's a fire, so a wrong click wastes your only discharge.
- The strip under the side views can't tell moving bays from open ones. In the second image it says BAIE APERTE ("bays open") while the first, at the same moment, says BAIE IN MOTO ("bays moving").
- No speed figures. I didn't measure the new views on their own.
- The test pilot still scores a 3. I still can't show you a 5.
Next up (proposal): the map, then the release window, the command and control centre, and the ground world.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #cockpit #FuldaGap #devlog
