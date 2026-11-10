PRIZRAK — node 27: what you break stays broken

Version 0.27.0.

Until now every sortie started in an untouched world. Now the buildings break, Lauda becomes a target, and from the sheet of orders one sortie follows another: the theatre remembers what you did, even if you close the game. Everything measured here is the project's, from its build notes and manual. I didn't re-measure it.

Two images from the project's own run, drawn by the engine in 256 indexed colours and cropped:
- istantanee/nodo27_scheda_guerra_v0270.png: the bottom of the sheet of orders. OBIETTIVO FUORI USO: LO RIPARANO FRA 320 ORE ("objective out of action, repaired in 320 hours"). War hour 11, 2 sorties, 13 pieces out of action.
- istantanee/nodo27_briefing_guerra_v0270.png: a briefing in that war. Under the photo, the command's strip: CENTRO MUTO ("centre silent, batteries on their own"), 2 enemy radars out, Würzburg and three other towns dark. On the map, a cross on each broken thing.

THE HIGHLIGHT: THE WAR GOES ON
Between sorties, the flight's length plus 4 hours pass. Repairs are just a time: 2 to 3 hours for a truck or generator, 8 for a launcher or the centre's antennas, 12 for a radar, 48 for a radome or column vehicle, 336 for buildings, tanks and shelters, which in a short war means never. All estimates. If an order's objective is already down, the sheet says so in red and the order won't start. If it's partly down, what's left is what counts.

- Columns keep marching in the hours between, and an attacked one loses an hour.
- Two of four tanks gone at the Eichhof depot, and NATO columns that started within 60 km stay put until it's repaired.
- A power station is out when its turbine hall is. A town goes dark if every station within 40 km is out, which is a crude estimate with no real grid. For now that only shows on the map. Lights wait for night flying.
- Hit vehicles and buildings burn for 20 minutes, tanks for 6 hours, so you can still see those next sortie.
- A hit on a site alerts every battery after 20 s, for 3 minutes. Coming back for a second pass costs more. The project found that without the 20 s the test pilot died right after its first bomb.

R twice on the sheet starts a new war. The state belongs to one version of the game, and old tapes are refused.

BUILDINGS AND LAUDA
Buildings, hangars, barracks, radomes, towers, chimneys, tanks and shelters can now be knocked out. For a KAB-500L: a building 70% at 15 m and 30% at 25 m, a radome or guard tower 50% at 30 m, a tank 35% at 30 m, a chimney only near the centre, a hardened shelter only on a direct hit. Reactors and runways don't break. All estimates.

The control centre is now five things in the world, on a site whose layout and position are estimates, since nobody knows where the real bunker is. Order 14 asks for its three antennas. Lose the bunker or all the antennas and the centre goes quiet, and each battery is on its own again. The test pilot never gets there: Schweinfurt shoots it down halfway, from 60 to 200 m. So the antenna damage has only been exercised by automated tests.

At Waldheide the objective is now a shelter. At 60 and 100 m it falls, then the pilot crashes going home.

The test pilot's fingerprint changed to 5ADB2C01DDD0865A: same 25,479 steps and result, because the defence has five more elements in its sums. By my count there are 199 tests in the tree, 9 new. I didn't run them.

A DOUBT
The manual's two sections disagree. The section on structures says being out of action has no consequences, that nobody repairs anything, and that nothing carries between missions. The next section describes all of those happening. The README has the same line. I read the later section as the current one, and this post follows it, but check it if you're using the manual.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand. It's had only the 199 automated tests and the test pilot.
- Your aircraft comes back new every sortie, even after being shot down.
- Roads don't get cut, and nobody moves defences to close gaps. The order's departure time stays the same as the war's hours go by.
- The grade 5 is still that one Occhio spento run, at one height.
Next up: the project's order goes on to loadout and cannon. That's a plan.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map network: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #campaign #devlog
