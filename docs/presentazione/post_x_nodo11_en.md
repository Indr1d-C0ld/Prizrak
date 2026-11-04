PRIZRAK — node 11: an autopilot with its own page

Version 0.11.0.

After flying the last versions by hand, I had two complaints. The autopilot couldn't follow the waypoints I'd just learned to edit. And its modes were scattered: H and Q on the keyboard, O for the circle, the circle's keys on the NAV page. So now it has a page of its own, and a new mode that flies the plan.

One image goes with this post, doubled to 1280×960 pixel for pixel so the small type stays readable. As always, 640×480 in 256 indexed colours, drawn by the engine itself. The game's text is in Italian, and I translate it where it matters.
- istantanee/nodo11_sau.png: 50 s into the mission, 11:20:50. There's no test pilot this time: a --sau switch engages the autopilot's route mode from the start and nothing else touches the controls. 780 km/h, 751 m, 7° of bank, heading for point 1. Left MFD on the new SAU page: mode ROTTA ("route"), QUOTA IMP 750 M, the altitude it's been set to, QUOTA 751 M, the real one, SUOLO 391 M ("ground"), INCL 7 (bank), VERSO 1, 2,9 KM ("towards 1"), POI 4 PUNTI ("then 4 points"). The HUD says SAU ROTTA 1 · 750, and the AP lamp is lit. Look at the signature box too: 17,0 M² in red, no damage involved. That's what the aircraft is showing the nearest radar at that moment, and the autopilot has no idea. The grey keys around both MFDs are blank again, which I'll come to.

THE HIGHLIGHT: ROT FLIES THE PLAN
ROT follows the plan's points in order, changing to the next as it passes each one, at the set altitude and with at most 40° of bank, which is my own game value. Finish the points and it holds altitude with wings level, and the log says ROTTA FINITA: SAU IN QUOTA. Change the plan in flight and it goes where you now say.

This isn't an invention of mine. My research dossier lists "route and path" among the real modes of Soviet automatic flight control systems, on the SAU-10 and on the SAU-6 with the PNS-24.

I re-ran the test for this post, with a small program outside the repo: 2,500 m above the ground, 850 km/h, four points in a zig-zag, throttle untouched. It passes them in order.
- Altitude within 3.9 m for the whole 364 s. The test only asks for 60 m.
- Bank peaks at 40.1°, load at 1.47 g.
- Then 40 s later: wings level, 0.7 m off.
- Point times against the plan: 60 s (planned 60), 153 (130), 266 (200), 364 (280). It falls behind because the speed goes from 850 to 686 km/h. Nothing in this mode touches the throttle.

THE ALTITUDE
QUO holds wings level and your current altitude. During a route, it stops following points and holds the set altitude. Q+ and Q- change the set altitude in round hundreds: from 2,960 m, the first touch goes to 3,000. Five touches took me to 3,400, reached within 10 m in 55 s, at up to 17 m/s and 1.87 g. It's a climb, not a pull-up. The set altitude carries over between route, circle and altitude modes. Pressing the active mode switches it off, and moving the stick still disconnects everything.

THE PAGE
SAU sits on the left MFD where PUL used to be: ROT, CIR, QUO, Q+, Q-. In a circle the last three become VER, R+ and R-. To make the page the one place for all this, some things went away:
- The O key is gone. Node 9's post told you to press O or CIRC on NAV. Now it's CIR on this page.
- The circle's keys are gone from NAV.
- INS is gone from the PIAN page. You still add a point by clicking on the map. That leaves + − SEL TOG DIR along the bottom.
H and Q stay on the keyboard.

THE KEYS WENT BACK
Node 9's post said "every key on both MFDs now carries its label on its own face". I asked for that, and node 9 built it. Then I noticed that on a real MFD the function is given by the legend on the screen, next to the key. So the keys are blank again, and the labels live on the screen only. Version 0.9.0 and that post describe something that no longer exists. A test now checks that the keys stay blank.

WHAT THE ORDER'S ROUTE IS WORTH
Here's the part I wanted to see. The whole mission, --sau from the start, 750 m set, no other input:
- Altitude within 3.5 m after the first 10 s, with 254 m of ground clearance at the lowest, 26 s in.
- Point 1 at 7 s early, PI at 1 s early, B at 6 s late. As navigation, that's good.
- 11:22:50: seen by the CWAR, then the PAR. 11:23:05: the HPI illuminates. 11:23:12: first MIM-23B.
- 11:23:17: it bursts 12 m away. 11:23:20: point B. 11:23:22: second launch. 11:23:26: it bursts at 14 m and the aircraft is shot down. Failed, grade 1.
So the autopilot gets you there on time and at constant altitude, right over the battery, with the bays never opened. That's correct. It flies the line. It doesn't know what the line is for.

Going higher doesn't help. With 15 touches of Q+ for 2,200 m and 30 s of climb before engaging, it was shot down at about 11:22:25, having passed only point 1.

The tape of that first flight is 368 bytes: 12,614 steps and one change of command. The test pilot's tape, for comparison, is 344,762.

117 automated tests, all passing, 4 new, all on this mode. The test pilot doesn't use any of it: same fingerprint, 8C4496D0C03C20DA, 25,477 steps, partial, grade 3. Its tape from 0.10.0 still opens and is faithful.

WHERE WE ARE, HONESTLY
- Nobody has flown this node by hand yet.
- It doesn't look at the terrain. It holds altitude, not height, so with a higher hill on the line you fly into it. The page shows how much ground you have, and the HUD flashes TERRA below 150 m when you're descending. That's all you get.
- It doesn't touch the throttle.
- It doesn't avoid anything. See above.
- It aims straight at the next point from wherever it is. It doesn't fly the leg between two points, and it doesn't anticipate the turn.
- A point can be skipped without ever being flown. To stop the aircraft circling a point inside its turn radius forever, a point closer than 1.2 turn radii and more than 80° off the nose counts as passed. At 850 km/h that's about 8 km. But the rule doesn't check that you've ever been heading for it. I tried it: engage ROT with a point 3 km to the side, and it's marked passed at once, 3 km away. Click a new point 5 km to the side in flight, and it's marked passed within three steps. There's no message, and the time goes in the log as if you'd been there. Further out it behaves: a point 9 km to the side got flown, down to about 2.5 km.
- PUL has no place any more. That key was reserved for the on-board radar's page, and when the radar comes, it will have to find room somewhere else.
- You can't change altitude in a circle. Q+ and Q- give way to R+ and R-, so you have to leave the circle first.
- The 40° and 1.2 turn radii are game values, and the circle's limits from node 9 still stand: the target stays out of the turret's reach, so it's for waiting.
- The test that's named for the whole mission reaching the exit accepts being shot down too, and on the numbers above, that's what happens. It proves the tape replays, not that you get home.
- The test pilot still scores a 3. I still can't show you a 5, and neither can the autopilot.
Next up (proposal): a richer HUD with the designated target's box, then a rethought briefing map, then NATO's command and control with its delays.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #autopilot #FuldaGap #devlog
