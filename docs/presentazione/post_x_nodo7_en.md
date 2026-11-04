PRIZRAK — node 7: hands on the cockpit

Version 0.7.0. From now on every node gets a version: 0.NODE.FIX, with 1.0.0 reserved for the complete vertical slice.

Node 6 closed with this: "The zoom into the cockpit's zones, proposed last time, didn't make it. The MFD pages are still fixed." Both are in now. Until this node the two screens in the middle of the panel showed one thing each, a map and a turret picture, and all you could do was look at them. Now they have keys you can press and four pages each, and the panels can be pulled up to 2×. The MFDs go full screen.

Four images go with this post. The first three are the same moment of the mission, 11:23:00 on the on-board clock, seven seconds after the first release. The pilot is the same small test script as last time, which isn't part of the game.
- istantanee/nodo7_pagine.png: the front cockpit in the climb after release, 1047 km/h, 933 m above the ground. Left MFD on NAV: point B, bearing 235, 2.6 km, 9 s away, 4 s ahead of plan. Right MFD on LASER: bay 1 empty, bay 2 still loaded, laser ACCESO ("on"), the cycle bar, SERVE 8 S DISP 35 S (needs 8 s, has 35), and AUTO off, because the test pilot lases by hand.
- istantanee/nodo7_mfd_2x.png: the right MFD at 2×, on the TV page, in a 320×336 window over the cockpit, with the battery's site as dark shapes around the crosshair. T-8 means 8 s to impact, KAB T+6 G means the bomb is 6 s into its fall and guided. The dim keys are CON, INS and POS. The window hides the middle of the HUD, and that's the price. The speed box is still there on the left, and half of the left MFD.
- istantanee/nodo7_arma_piena.png: the ARMA page full screen, each pixel of its 128×90 grid drawn 4×4, with the keys along the edges. B1 is dark and B2 lit. The solid block on the ZONA DI LANCIO ("release zone") bar is where a second bomb would have to go from, 7.7–8.2 km at this height and speed. The line at 2.6 km is where the target is. So there's no second release on this pass, and the HUD in the first image agrees: SCARTO +5355 M.
- istantanee/nodo7_motori_2x.png: not the mission, but the bench attack run (--attacco), 25 s in and one second after impact. The engines and fuel of the F7 panel at 2×, under the title MOTORI E CARBURANTE ×2 · ESC TORNA ("Esc to go back"), with the main row of the panel still visible above. The figures under the five tanks are hundreds of kg, rounded down, so they add up to 42 next to TOT 4626 KG.
As always, 640×480 in 256 indexed colours, drawn by the engine itself. The small line at the top left of the first two is a diagnostic. It reads 0 F/S because snapshots run without a window.

THE KEYS
Each MFD has five keys above and five below, with the label on the screen next to each one. There are two ways to press them:
- Mouse: left click on the key or on its label.
- Keyboard, on the active MFD, the one with the lit frame: 1 to 5 are the top row from the left, 6 to 0 the bottom row. M switches to the other MFD, and clicking on one makes it active.
The label tells you the state: bright if it's on or selected, normal if you can press it, dim if it doesn't do anything yet. BAIA ("bay") stays bright while the bays are open or moving, LAS while the laser is on.
A key that acts on a system (laser, bays, field of view, slaving) doesn't take a path of its own. It becomes the same command of the simulation step as its keyboard key.

THE PAGES
On the right, amber. PAG cycles through them, in any page.
- TV: the turret picture as before, plus T-n, the seconds to impact of the bomb nearest the ground. Top keys for field (×1, ×3.5, ×16), slaving and laser. The mouse "trackball" grabs the picture only on this page. F6 always brings this page back, because whoever presses F6 wants the picture.
- ARMA: the bomb and the bays that still hold one; the release zone bar, which is the current ballistic range ±250 m (a game estimate, the same one behind SGANCIO in the HUD), and a line at the distance to the designated target. Below that, height with OK or NO against the weapon's limits, speed, who switches the laser on, and fall time or time to impact. BAIA opens and closes the bays.
- LASER: PRONTO, ACCESO or RAFFR ("ready", "on", "cooling"); the cycle bar, full when cold; and SERVE / DISP, the seconds of designation you need against the seconds you have left, bright when they don't suffice.
- REG: the tape, with the last six marks.
On the left, green. The top keys pick the page, MENU cycles.
- CART: the map, now with a scale of 10, 20, 40 or 80 km a side, and MIN to hide or show the radar rings. With the turret out it also draws the cone of the line of sight and a cross on the point you're looking at. That answers a question the picture alone can't: where am I really looking?
- NAV: heading and ground speed, then the next point's bearing and distance, time to go, estimated arrival, planned time and the difference, bright beyond 30 s.
- PIAN: the flight plan, with the planned time and the time you actually passed each point, and a > on the next one.
- RCS: your X-band signature as a rose by 30° sectors, with bays and turret as they are now, and the distance and σ you're showing the four nearest active radars. Three seconds before release, bays open, 6 km out: 0.41 m² to both HPIs and the CWAR, 3.5 m² to the PAR.

THE HIGHLIGHT: A ZOOM THE PANEL DOESN'T KNOW ABOUT
The 2× level doubles pixels that have already been drawn, with no filter. So it works on any zone, and the zone's own drawing code never hears about it. The window sits over the cockpit, with the world and the other panels around it.
- Clicks inside the window are mapped back to the spot they're showing, and from there they go the normal way. So the MFD keys work from the window, and the trackball grabs the picture where it is now.
- Middle click or double click on a zone goes to 2×. G does the same on the active MFD. Again, and an MFD goes full screen: the right one in the sensor view with its current page, the left one as the map or as its page with the keys around it.
- Esc goes back one level, and to the view you came from. A view key closes everything. Esc quits the program only when nothing is zoomed.
- How far each panel goes is one line in the cockpit layout file. Only the MFDs reach full screen. The world, the HUD, the stick and the strips don't zoom. A zone too big to double, like the glare shield or the radio, zooms the part around your click.
The manual's warning, in one line: at full screen the outside world is gone, and at 50 m above the ground a few seconds are enough.

NEW BEHIND THE KEYS
- AUTO, on the LASER page. It switches the laser on at T−12 s and off when the last bomb has fallen. Switching off by hand disengages it, or it would switch back on. The test releases level from 2,200 m with AUTO engaged: the laser stays off for the first part of the fall, comes on between T−12 and T−11, and the bomb lands guided within 15 m of the HPI.
- The time to impact, a ballistic estimate refreshed ten times a second.
- The tape: 20 minutes, starting with the mission. It marks points passed, releases, impacts and being shot down by itself, and SEGN adds a mark by hand.

THE SIMULATION DOESN'T NOTICE
Pages and zoom levels are interface state. A test flies two aircraft with the same flight commands for 240 steps, one of them leafing through pages and zooming, and they end with the same state fingerprint. I also re-ran the whole mission for this post, three times: right MFD on TV, right MFD on REG, and from the F2 view. All three came to 25,477 steps, the same fingerprint (E546824C5EA1EA95), and the same outcome, partial, grade 3. The log matches last post's, from the 11:22:53 release to the 11:27:04 return.
71 automated tests, all passing. 11 are new: ten for keys, pages and zoom, and one that puts real SDL events in the queue with no screen (middle click, double click and Esc, in a window of 1280×960) and follows them down to the scene.

WHERE WE ARE, HONESTLY
- Dim keys do nothing, and there are plenty of them: CON, INS, POS, SAL, AGG, C-, C+, TEL, RIAV, ORA and PUL. They're waiting for tracking, salvos, laser codes, the replay and the on-board radar. The TV key is bright, but there's only one channel to choose. Every bomb and the laser are on code K2, the page says IR NON IN USO ("IR not in use"), and the energy and temperature the concept asks for aren't there.
- The tape records the marks, not the picture. The film comes with the replay.
- The recorder takes the debriefing's image only if the TV is on screen. In the runs above, with the MFD on TV the debriefing shows the frame from 11:23:10. With the MFD on REG, or from F2, the simulation is identical and the same space on the table says NESSUNA REGISTRAZIONE ("no recording"). A recorder shouldn't care what you're looking at. This one does.
- The decision on the turret's limits is still open. The attack sequence in my concept (turret concept, §5) has you turn 150° after release and keep lasing with the target in your tail, low. There the target ends up at about −175°, past the turret's −160°, and overflying it asks for more than the servo's 15°/s. Either the limits change or the tactic does. This node didn't settle it, and the manual still says so.
- Only the MFD keys respond. You can zoom the fuel panel or a console and read it, but its switches are still only drawn. In the fourth image the sequence lever is just a picture. The consoles remain still. Gas temperature and hydraulics are estimates from rpm and damage, and both engines take the same command.
- The RCS page knows too much. It lists the nearest radars that are switched on, whether you've found them or not, and nothing checks what you know, although its empty message says "no known radar".
- The numbers are estimates and they read that way. NAV aims at the point itself at the current speed, while a point counts as passed within 2 km: at 11:23:00 it says 11:23:09, and the log has B passed at 11:23:02. T-n is ballistic: T-8 at 11:23:00, impact at 11:23:09.
- AUTO has been flown only in that test. The test pilot still lases by hand, makes one attack run and scores a 3. I still can't show you a 5.
- Everything above was checked without a screen, through tests and snapshots. They can't tell you how finding a key feels at 120 m with a mouse in your hand.
- This node didn't touch the rest of last time's list: one mission, no night, damage that costs only the grade and some panel lights, bays with no depth, towns as blocks of grey.
- Speed, on the same bench (a 24-thread Xeon E5-2696 v2), during the --attacco run, mean of 60 frames, two runs each, with a load of about 3–4 of 24 threads: front cockpit 9.4–11.9 ms, with the right MFD at 2× 9.6–13.1, with ARMA in place of TV 7.7–8.0, because the world isn't rendered a second time. In free flight at 500 m the front cockpit took 16.8 ms in one run with a load of about 4. Last time's figure was 23 ms with a load of about 8. That isn't a saving, since the conditions differ and nothing was optimised. The whole cockpit is still redrawn every frame.
Next up (proposal): the replay with the detection bubbles, built on the tape and its marks. And the turret's limits still need deciding.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #cockpit #FuldaGap #devlog
