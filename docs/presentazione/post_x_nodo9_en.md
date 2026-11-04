PRIZRAK — node 9: the plan is yours

Version 0.9.0. This post also covers 0.8.2, 0.8.3 and 0.8.4, the three small versions that came out of the first time I flew the game by hand.

Until now the route belonged to the order. You could fly it or ignore it, but you couldn't change it. Now the on-board computer takes changes, on the briefing table and in flight, and the autopilot can circle a point. It circles very well. Building it also showed me that an idea I'd been carrying was wrong, and the turret question these posts have been dragging along is now closed.

Two images go with this post, doubled to 1280×960 pixel for pixel so the small type stays readable. As always, 640×480 in 256 indexed colours, drawn by the engine itself. The game's text is in Italian, and I translate it where it matters.
- istantanee/nodo9_pian.png: the test pilot at 60 s, 11:21:00, in a turn at 797 km/h, 239 m above the ground. Left MFD on the new PIAN page, the map of the whole route: point 1 passed and dimmer, PI filled because it's next, then B, 3 and U. The dot at the top left is a radar that's switched on. Under the map: CLIC SU PUNTO: SCEGLI, ALTROVE: PUNTO NUOVO ("click a point: select it; elsewhere: new point"). SEL, INS, TOG and DIR run along the bottom. TOG and DIR are dim, because nothing's selected. Every key on both MFDs now carries its label on its own face too. The HUD agrees with the page: PR PI 10,4 means next point PI, 10.4 km. The line at the top left is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo9_briefing.png: the briefing before take-off, with the work map on the right. The legend now has the gestures: CLIC: PUNTO, O SPOSTA ("click: a point, or move it"), CANC TOGLIE ("Del removes"), R DA CAPO ("R starts over").
Both show the order's plan, untouched. Neither shows a changed route or a circle.

THE HIGHLIGHT: A CIRCLE AROUND A POINT
Press O, or CIRC on the NAV page. The autopilot circles at your current altitude, around the point the turret is looking at. If the turret isn't holding a point, it uses the waypoint you've selected, and failing that the next one.
- The radius is your distance when you press it, from 1 to 20 km, so it starts without a jerk. R- and R+ change it by 500 m.
- The direction is the way you're already going. VER reverses it, and the aircraft leaves the circle and comes back the other way.
- It steers for the tangent, bent in or out by atan(1.5·(d−r)/r) when you're off the radius. Bank is what a coordinated turn at that radius needs, plus a correction for the track error, up to 55°, which is my own game value.
- NAV shows the radius you asked for and the real one, the direction, bank and altitude. PIAN draws the circle.
- Moving the stick disconnects it, and so does O.

I measured it again for this post, with a small program outside the repo. Start 2,500 m above the ground at 849 km/h, the point 6 km to the right, throttle left alone for 4 minutes. From 30 s to the end:
- Radius 5,995 to 6,039 m. The test only asks for ±5%, 5.7 to 6.3 km.
- Altitude within 2.0 m.
- The best-fit circle's centre is 2 m from the point.
- A bit over three minutes a lap.
- Bank about 40° at 30 s, down to 31° at 4 minutes, because speed falls from 800 to 674 km/h. The throttle stays yours.
- The ground underneath ran from 2,428 to 2,691 m below the aircraft. It holds altitude, not height.

THE PLAN
On the briefing map:
- Click a point to select it, and click it again to let go.
- Click elsewhere with a point selected to move it there.
- Click elsewhere with nothing selected to get a new point, W1, W2 and so on, on the nearest leg.
- Del removes the selected point. R goes back to the order's plan.

In flight, the PIAN page takes the same clicks, including at 2× and full screen, and so does the F3 map at 250 m per pixel. The page's map rescales when the route changes, so the whole route always fits.
- SEL steps through the points. A selected point shows its distance and planned time.
- INS puts a new point halfway along the leg and leaves it selected, so your next click places it.
- TOG or Del removes the selected point.
- DIR goes straight to the selected point. The ones you skip stay unpassed.
- PIAN again gives the list of planned and real times.

The rules:
- B and U stay put. They belong to the order, not to the plan.
- A point you've already passed can't be touched.
- 24 points at most.
- Times after the changed point are redone at the plan's mean speed, and the target window doesn't move, so a wide detour costs you.
- Your plan carries over to the next mission until you press R.

THREE MISTAKES THE TESTS CAUGHT
1. The circle went the wrong way. One sign was flipped in the check for which side the point is on. I put that sign back in a private build to see what it did. With the point 6 km to the right, the aircraft banked 55° away from it, was 12.9 km out within a minute, and got back to a 6 km circle only after about 160 s, going round the wrong way. The test wants the right direction and the radius within 5% from 30 s on, and this version misses both.

2. A radius too tight gave a circle in the wrong place. At 849 km/h the tightest circle you can fly is just under 5 km. Asked for 1.5 km, the first version sat at its bank limit, overshot, and never settled. I rebuilt that too. After 2 minutes the radius wandered between 1.0 and 4.0 km, bank swung between 0° and 55°, the best-fit centre was 1,281 m from the point, and speed fell to 432 km/h by 4 minutes. Now it aims for the tightest circle it can fly with some margin, 90% of the bank limit. It still swings out to about 5.9 km at first. Then it tightens as the speed drops: 2.1 km at 4 minutes, at 542 km/h, with the centre 153 m off. Ask for 3 km and it's on 3 km from about 160 s, at about 630 km/h. A radius you can fly isn't a promise. It depends on the speed you've let it reach.

3. The third one is mine, and it's the important one. I'd assumed that in a turn around a point the point falls under the belly, where the turret looks. That's wrong. It sits out along the inner wing, which is why an AC-130 fires from its side. The turret reaches ±35° of azimuth, then stops and loses the point. In the test the turret ends up pinned at 35° and looking at ground about 6 km from the point, while the circle itself holds fine. Say you pick a target with the turret and press O: the circle works, but the picture is gone within seconds.

The manual says "about 70° to the side", and that's a fair round number. Here is what I measured checking it for this post, at a 6 km radius, throttle untouched, averaged over a minute after 4 minutes:
- 500 m above the ground: 60° to the side and 30° above the plane of the wings, at 733 km/h, bank 35°.
- 1,000 m: 66° to the side, 24° above, 719 km/h, bank 34°.
- 2,500 m: 82° to the side, 7° above, 669 km/h, bank 31°.
- 4,000 m: 81° to the side, 9° below, 591 km/h, bank 25°.
That "above" matters. The turret looks down from under the fuselage and can't go above the plane of the wings at any azimuth. Wider azimuth was the obvious answer, and ±90° was on the table. On its own it would only have worked on the 4,000 m row. There's a simple reason. In a coordinated turn, the point is below the wings only if your height above it is greater than v²/g, and the radius cancels out. At 669 km/h that's about 3,500 m. A slow aircraft gets there easily: at 300 km/h it's about 700 m.

THE TURRET'S LIMITS ARE DECIDED
They stay: ±35° of azimuth and 0 to −160° of elevation, the figures my research dossier gives for the real Kaira (the MiG-27K's and the Su-24M's sight). The project's rule settled it, not these numbers: real limits are the base. The numbers only show that ±90° wouldn't have been enough at these heights and speeds anyway. Two things follow, and it's the tactics that give way:
- The circle is for waiting. The point stays outside the turret's reach, so it doesn't keep your target in the picture. A test fixes that behaviour.
- After release you climb towards the target, as chapter 9 of the manual already advised, instead of turning away. The 150° turn from my concept, which the last three posts kept flagging because it ends with the target at about −175°, past the −160°, is gone from the concept.

FROM THE FIRST FLIGHT BY HAND
Until 4 November every check ran without a screen. Then I sat down and flew it, and three versions followed:
- 0.8.2: the middle button is uncomfortable. Now the wheel forward, or a short tap of the right button (under 250 ms, under 4 pixels of movement), zooms the zone under the pointer. Wheel back goes down one level and never quits the program. Middle click, G and double click still work, and the right button held stays the turret's lever. On an Italian keyboard the throttle sits on ì and ', and the manual now says so.
- 0.8.3: the mouse trackball was backwards. You were dragging the terrain. Now mouse right looks right and mouse up looks up, and inverti_mouse = true gives you the old way. A new test follows keypad, trackball and lever all the way to the point looked at in the world. Keypad and lever were already right, and no screenshot could have told me this one was wrong.
- 0.8.4: the turret used to come out at −20° and lock onto a ground point, which then slid away under you. Now it stays at a rest position, without locking, until your first command, and SERV or A brings it back. In 0.8.4 that was straight ahead along the fuselage. I then tried ahead and 45° down, and the numbers talked me out of it: at 200 m that point is less than a second of flight away. It's now ahead and 20° down, a compromise and a game choice, not a figure from the real sight. It's the same angle as before, but it no longer locks onto the ground.
- Also 0.8.4: rest the pointer on an MFD key for half a second, and a tag says what it does and how to press it. The pointer isn't a command, so it never reaches the simulation or the tape.
- Also 0.8.4: appendix A of the manual is now the one complete list of keys, and a test fails if a key in the commands file isn't in it.
None of these changed the test pilot's fingerprint.

LABELS ON THE KEYS
The MFD keys used to be blank, with the labels only on the screen beside them. Now each key carries its own label, on its face, in the same three states: bright if on, normal if you can press it, dim if it does nothing right now. It changes with the page, and a test checks that it does.

THE TAPE
Changes in flight are clicks and keys, which were on the tape already. The plan from the briefing goes in the file's header. I re-ran the test pilot:
- 344,761 bytes, 137 more than last time, with the same 25,476 steps and 25,454 changes.
- Analysis in 1.64 s and 2.04 s in two runs, both reporting NASTRO FEDELE ("faithful tape").
A test flies a mission with a changed plan, more changes in flight and an orbit, writes the tape, and replays it to the same fingerprint, even while looking elsewhere. Move one point by 500 m in the file and it reports a divergence.

101 automated tests, all passing, up from 86 last post. Four versions got there one step at a time: 87, 88, 92, then 9 new ones here. 8 of those are on the plan and the circle, and one is on the labels.

WHERE WE ARE, HONESTLY
- As I write this, node 9 itself has been checked only through tests and snapshots. The hands-on session was on the 0.8 versions. How it feels to place a waypoint with a mouse at 120 m, I can't tell you yet.
- The circle has been measured on test flights, not over the battery. The one mission test that uses it switches it on for about five seconds. Whether it's any use against a real radar site is unknown.
- It doesn't look at the terrain. It holds altitude, and if there's a higher hill on the circle you'll fly into it.
- There's no autothrottle. Left alone for 10 minutes on that 6 km circle, it's down to 651 km/h. With the throttle untouched at 8,000 m above the ground, speed fell to 300 km/h and it lost about 3 km in five minutes. That's not where this mission flies, but it shows who's in charge of the throttle.
- The plan doesn't advise you. It won't tell you what a detour costs in fuel, and it won't warn you about a point that's inside the I-HAWK's ring or behind a mountain.
- Plan speed is one mean figure for the whole route, so the planned times are rough.
- Tapes from 0.8.x no longer open. The format changed, so I tried the tape from last post and got "non è un file di replay di questa versione" ("not a replay file of this version"). That's the price of carrying the plan.
- The test pilot's fingerprint changed again, from 7BE8DBDB69875A61 to 8C4496D0C03C20DA, because the fingerprint now includes the route and the next point. That's what lets it catch an altered plan. Steps and outcome are the same: 25,477 steps, partial, grade 3.
- The test pilot flies the order's plan and uses nothing from this post, and a test holds it to that. I still can't show you a 5.
- The turret's rest position is a compromise. From 200 m its point is 550 m ahead, 2.3 s of flight at 849 km/h, so to search further out you have to raise it, a little over a second at the servo's full 15°/s. It also sits inside the zone the open bays cover, so you need to pick your target before opening them.
- Many keys are still dim: CON, POS, SAL, AGG, C-, C+, TEL, RIAV, ORA and PUL, and INS on the right MFD. The numbers in the data files are still estimates where they say so, and the 55° bank limit is one more.
- No speed figures this time. I didn't measure the new page on its own.
Next up (proposal): a page for damage and systems, then NATO's command and control with its delays.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #autopilot #FuldaGap #devlog
