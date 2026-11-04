PRIZRAK — node 6: the first mission

Node 5 closed with a blunt line: "No mission yet." You could fly the slice and attack, but nobody had ordered you to, and nobody told you afterwards how it went. Now they do. "Porta aperta" ("Open door") plays from start to finish: a typed order on a table, a flight along a route, an outcome, and a grade from the commander.

Four images go with this post:
- The briefing table. On the left the typed combat order, with the violet stamp and the colonel's scrawl. On the right the working map of the Rhön with the route in red and the threats in blue. Below it the paper-clipped reconnaissance photo and the legend.
- The debriefing table, after a full run. The map with the planned and flown routes and a thick band of blue detection marks, the recorder's last frame, the typed analysis, and a red 3 in a dotted circle.
- The new external view, from the side, just before release: 1165 km/h, 147 m above the ground, bay doors hanging open under the belly.
- The external view from 25 m behind a KAB-500L falling towards the battery, whose launchers and vehicles are the dark shapes across the fields ahead.
As always, 640×480 in 256 indexed colours, drawn by the engine itself.

THE MISSION
17 October 1986, 11:20, the first hour of the conventional war. The I-HAWK battery at Reiterswiesen covers the gap the regiment's first wave has to fly through. Destroy its two HPI illuminators before 11:30, because without them its missiles can't guide. PAR and CWAR are secondary. You have two KAB-500L and the turret's laser.
- You start over Thuringia, 300 m above the ground, heading 215°. No take-off yet.
- The route, planned at 850 km/h: the border at 11:21:01, the initial point at 11:22:17, a 13 km attack run to the battery at 11:23:14, point 3 at 11:24:05, and back over the border at 11:26:21.
- The route is on the HUD (a caret on the heading tape, with the next point's name and distance), on the MFD's map page and on the F3 map. A point counts as passed within 2 km. The on-board clock runs at mission time.
- Two HPIs, two bombs, one laser. The HPIs are 120 m apart, so one bomb leaves the other standing, and the laser lights one point at a time. Getting both takes two passes, or a second release after the first impact.
- It can end four ways: back within 3 km of the last point after the target, shot down, on the ground, or ended by you with E. Shot down or on the ground, it ends four seconds later, so you can see what happened. R no longer restarts: a lost aircraft is a failed mission, and the debriefing says so.
Route, times and thresholds are all game proposals, in one commented file, data/missioni/porta_aperta.toml. The order's text is in there too, line by line.

THE HIGHLIGHT: A TABLE DRAWN BY THE ENGINE
The style guide's plates 7 and 11 showed what a briefing and a debriefing should look like, back when they were only pictures. Now the engine draws them from live data, on a dark wood table, with a palette of its own for paper, pencil and ink, swapped in when you sit down and swapped out when you take off.
- The order is typewritten, with the "SEGЯETISSIMO" ("top secret") stamp in faux-Cyrillic lettering, the copy number and the protocol number.
- The working map is made from the real terrain, in the manner of a General Staff sheet: green woods with stippled edges, water, towns, contours every 40 m with every fifth one heavier, a 10 km grid. Our route is in red pencil. In blue pencil are the threats: the 20 km ring of the I-HAWK and the radar on the Wasserkuppe. Enemy blue, ours red, as on Soviet maps.
- The reconnaissance photo is rendered by the engine from the simulated site, seen from above at an angle, then printed as a grey halftone.
- The debriefing map overlays the planned route (dashed), the route flown (in pen), a mark for each point where a radar found you, and the bomb impacts.
- The analysis is typed: a timeline of points, releases, impacts and elements put out of action; each radar's seconds of exposure, as a bar; the distance of each impact from the nearest HPI; fuel on return; the outcome.
- The grade is in pen, circled, with at most two notes from the commander.
The outcome: success if all the HPIs are out inside the window and you get home; partial if at least one is out, but not all, or too late, or you didn't get home; failure if none is, or if you lost the aircraft. The grade is a game proposal, from 5 down to 1:
- 5: success without damage;
- 4: success with damage;
- 3: partial, and home;
- 2: partial without getting home, home without hitting anything, or ended by you;
- 1: aircraft lost.
(The first post said 2 to 5. For now the scale also has a 1, for losing the aircraft.)

ONE RUN, MINUTE BY MINUTE
The run in the debriefing image is flown by a test pilot, a small script that follows the route at 200 m over the terrain and makes one attack run at 120 m at full throttle. It exists for snapshots and tests. It isn't an enemy, and it isn't an AI in the game. The numbers below are from its log, and I re-ran it for this post:
- 11:20:52: point 1, 8 s early. 11:22:13: the initial point, 3 s early. No radar has held a track on the aircraft so far.
- 11:22:53: pull-up, release of KAB no. 1 at 220 m. Then a climb at 45° towards the target, throttle back, laser on.
- 11:22:56: the CWAR has a track, 3 s after release. A second later, the PAR and the TPS-43E. Low, the aircraft stayed hidden. Within seconds of pulling up, it isn't.
- 11:23:09: impact, guided, 1 m from the spot. HPI A is out of action, and so is a generator 23 m away. The PAR, launcher A1 and even HPI B, 120 m off, are damaged, but damage that doesn't destroy an element changes nothing yet.
- 11:23:11: HPI B is on the aircraft. 11:23:18: a MIM-23B leaves launcher B1. 11:23:28: it bursts 13 m away. By node 5's table a burst at that distance brings you down more often than not. In this run it leaves no damage. Two more missiles follow.
- 11:23:34: the laser, left on, reaches its 40 s and shuts itself off for 60 s of cooling.
- 11:25:29: point 3, 85 s late, after all that climbing past the battery. 11:27:04: back over the border, 3555 kg of fuel left. Just over seven minutes.
Exposure: TPS-43E 187 s, HPI B 40 s, PAR 39 s, CWAR 36 s, HPI A 0 s.
Outcome: partial. Grade: 3, "sufficient". The commander's notes: "Too long under HPI B. One HPI remains: go back."

THE EXTERNAL VIEW
F5 leaves the cockpit and shows the Prizrak from outside, with three framings in a cycle: chase (38 m behind and 9 m above, the horizon stays level), from the side (32 m to the right), and behind the weapon in flight, either your KAB heading for the designated point or a MIM-23B heading for you.
- The aircraft is the same design as the style guide's plates, rebuilt as closed solids: 362 flat-shaded faces, 21.65 × 14.00 × 3.95 m, dark grey skin, blue-grey belly, red stars on the fins.
- The four bay doors, the turret and the elevons sit where the simulation says they are. The doors swing down as you open them, the turret comes out as you deploy it.
- The KAB-500L (84 faces, with the seeker collar, the canards and the X tail) and the MIM-23B (51 faces) have models of their own in flight.
- To carry the aircraft and the weapons, model instances gained pitch and roll. Until now a placed model only had a heading.

THE TURRET, AND HOW TO HOLD THE SPOT
Two things about the turret came out of this node.
The first is geometry, and it's fixed. The line of sight now has elevation as its outer axis, from ahead to below to behind, as the concept specifies, and azimuth of ±35° inside that plane. It sees 35° to either side even straight below the aircraft, and there's no jump from front to back when the target passes underneath.
The second is about tactics. The bomb guides only while it sees the spot, and the spot is wherever the turret looks. The tests found three ways of losing it, now written up in the manual:
- Open bays cover the turret forward and down, so close them as soon as the bomb has gone.
- Overflight. Passing over the target the line of sight turns at V/h radians per second: at 600 m and 950 km/h that's 25°/s, and the servo does 15°/s. The turret falls behind, the spot runs across the ground, and the bomb follows it. Since the bomb is slower than the aircraft, flying straight on after release takes you over the target just before impact.
- A grazing line of sight. Low and far away, the beam clips the first rise before the target, sometimes hundreds of metres short.
What works: after the pull-up keep climbing steeply, 40–45°, towards the target, with the throttle back. You stay behind the bomb and the line of sight turns slowly. The price is height, in plain view of the battery's radars for about twenty seconds. That's the run above.

60 automated tests, all passing. New since last time: the mission data, its phases, the whole mission with the test pilot, and the external view.

WHERE WE ARE, HONESTLY
- An open design problem. The attack sequence in my own turret concept has you turn 150° after release and keep lasing from 5–6 km with the target in your tail, low. With the current limits it doesn't work: at low level the target ends up at about −175°, past the turret's −160°. Either the turret's limits change or the tactic does. I haven't decided, so the manual says so.
- The test pilot flies one attack run and scores a 3. I can't show you a 5 yet.
- One mission. No choosing, no seed, no editor, no career.
- The order says the battery's position is six hours old. In the game it's the true position. There's no target folder either, and the photo shows the site as it is, not as it was days ago.
- The grade ignores exposure, emissions and precision. The debriefing shows them, and that's all.
- The timeline on the sheet runs out of room and sheds entries by priority. In the run above it keeps 9 of 28, so the three missile launches and the 13 m burst aren't on the sheet at all.
- The recorder keeps only its last frame, not a film, and that frame can be dull: in the image it's dithered ground and a crosshair, 2.83 km out, a second after impact. The replay comes later.
- In the external view the elevons follow pitch only, the rudders are modelled but don't move yet, and there's no landing gear, so no take-off or landing. The bays have no depth: there's no room inside for the bombs to sit in, because the doors are on a flat fairing 4 cm under the belly.
- Damage to the Prizrak still costs you only the grade and some panel lights, not signature or manoeuvre.
- Towns are still blocks of grey on the ground, as you can see in the last image, with no roads or buildings. No night yet.
- The zoom into the cockpit's zones, proposed last time, didn't make it. The MFD pages are still fixed.
- Speed. On my bench (a 24-thread Xeon E5-2696 v2), at 500 m over the terrain, mean of 60 frames, with the machine busy (load about 8 of 24 threads): front cockpit 23 ms, high view 16, sensor view 15, external view 14. The whole cockpit is redrawn every frame. Keeping its still parts in memory is the first saving available.
Next up (proposal): zooming into the cockpit's zones and MFD pages on keys; then the replay with the detection bubbles, and the decision on the turret's limits.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #FuldaGap #devlog
