PRIZRAK — node 10: what the splinters hit

Version 0.10.0.

Until now, a missile that didn't kill you left a number. The aircraft took "damage", the grade noticed, and a light or two came on. Now a splinter hits a specific system, and the damage carries on over time until you do something about it. An engine burns until you shut it down and put it out. A hydraulic circuit drains. A punctured tank empties until you close it off. To make that possible, the Prizrak now really has two engines, not one engine multiplied by two.

Three images go with this post, doubled to 1280×960 pixel for pixel so the small type stays readable. As always, 640×480 in 256 indexed colours, drawn by the engine itself. The game's text is in Italian, and I translate it where it matters.

The first two are staged. The damage in them is injected with a --guasti ("faults") switch at the start of the flight. It doesn't come from a missile.
- istantanee/nodo10_stat.png: the test pilot at 30 s, 11:20:30, 772 km/h, 282 m above the ground, with a fire in engine 1, a hit on that engine, a hit on hydraulic circuit 2, a punctured tank and two hits on the skin. Right MFD on the new STAT page.
  - MOT1 26%, FUOCO 30: on fire for 30 s.
  - IDR1 PERDE 75%: "leaking, 75% left". Nobody hit that circuit. The fire reached it at 20 s, and it's lost 10 s worth of fluid.
  - IDR2 PERDE 25%: the direct hit, 30 s into its 40.
  - CARB 4583, −1,2 KG/S: the leak.
  - FIRMA ×4: signature four times what it should be.
  - COLPI 5: five hits. EST 12: both extinguishers still loaded.
  - The Ekran line and the HUD say FUOCO MOTORE 1, and PERICOLO and ATTENZIONE are lit.
  - Left MFD: the PIAN page, now with the terrain under the route.
- istantanee/nodo10_f7.png: a bench flight, not the mission, 12 s in, from 2,500 m. It has a fire in engine 2, a hit on that engine and a punctured tank. So PIAN reads NESSUN PIANO ("no plan"). This is the F7 panel. The FUOCO 2 lamp is lit, and the figures under the five tanks are hundreds of kg: 9, 8, 10, 10, 5 next to TOT 4626 KG.
- istantanee/nodo10_pian_pieno.png: no damage here. The test pilot at 40 s, with the left MFD at its third zoom level and the PIAN page filling the screen, keys around it spelled out in full. The whole route at a 20 KM scale, with the theatre underneath. The dashed arcs are the radars' range at a 50% chance of seeing you, without terrain. The map stops on the right where the terrain data stop. You can count the blocks. That's a limit, and it's listed below.

THE HIGHLIGHT: A DAMAGE THAT KEEPS HAPPENING
A burst that doesn't kill you brings hits: 4 within 15 m, 3 within 30 m, 2 within 50 m, 1 out to 100 m. Each hit goes to a system, drawn by weight, roughly by exposed area. Each one also adds a little drag.
- Engine (14% each): top rpm 80%, no afterburner. A second hit seizes it. Each hit has a 35% chance of starting a fire.
- Fire: at 20 s it reaches that engine's hydraulic circuit, and at 60 s the engine explodes and the aircraft is lost. I re-ran it, ignored: 20.0 s and 60.0 s. The procedure is MOT1 to shut down, then EST1 to discharge. You get one discharge per engine. Over 1,000 draws it put out the fire 906 times with the engine off and 288 times with it running. A burned engine doesn't relight.
- Hydraulics (10% each): a punctured circuit runs dry in 40 s. The pump sits on its engine, so a seized engine takes its circuit too. On one circuit the actuators run at half speed. On none, the controls stay where they are.
- Tanks (22%): 1.2 kg/s from one 2 cm hole, which I measured at 71.9 kg in a minute. ISOL closes the leaking tanks and stops it. What's left inside no longer reaches the engines. In my run that was T1 and 820 kg, gone in one press: from 4,535 kg to 3,715 kg. Closing it is a real decision.
- Skin (20%): the signature doubles per hit, up to ×30. The radars and the replay's bubbles both see it. With ×4 at 1,000 m above the ground, the PAR's furthest reach goes from 52.6 to 74.4 km, which is the √2 the radar equation asks for, and the HPIs go from about 35 to 45 km. The CWAR and the TPS-43E don't move at all at that height. Something other than signal already stops them there.
- Turret (5%): no picture, no laser. You drop unguided or go home.
- Bay (5%): stuck open, with signature and drag up, and the turret's forward view blocked.

The draws come from a counter, so they don't depend on what you're looking at, and a flight with damage replays the same. A test shuts an engine down and relights it in a mission, then replays the tape to the same fingerprint.

TWO ENGINES
Each has its own rpm, afterburner, thrust and state. Shut one down, and it falls to 15–25% rpm in windmilling and brakes you instead of pushing. Seized, it stops and brakes twice as much. The difference in thrust gives yaw, 1.1 m off the axis, and the fly-by-wire holds it. MOT1 again tries a relight: 15 s, above 350 km/h, below 10 km, and it works 4 times in 5. Over 1,000 draws, 802 worked. Those limits are my own estimates, because I didn't find real ones.

The flight is the same to the bit while both engines are healthy. I re-ran the test pilot: 8C4496D0C03C20DA, the same fingerprint as node 9, 25,477 steps, partial, grade 3. Replacing "one engine times two" with two real engines changed nothing until one of them gets hurt.

Engine 1 off, altitude hold on, at 3,000 m above the ground. What the aircraft does depends on the thrust you leave on the other one:
- Throttle untouched, at 23%: 0.3° of sideslip and the nose 2.3° off after a minute.
- Full dry thrust: 0.8° of sideslip and the nose 9.3° off.
- Afterburner: 1.3° of sideslip and the nose 16.8° off.
Lower down it's a bit more: 13° on full dry at 1,000 m, and 22° on afterburner. So the fly-by-wire holds it, and on full thrust you still have to steer.

What one engine gets you, level at 3,000 m above the ground, settled, at full throttle on whatever still runs:
- Both healthy: 1,221 km/h, 219 kg/min.
- One hit, limited to 80%: 1,195 km/h, 186 kg/min.
- One shut down: 934 km/h, 87 kg/min.
- One seized: 815 km/h, 80 kg/min.
- One shut down, afterburner on the other: 1,125 km/h, 380 kg/min.
For comparison, both healthy on afterburner reach about 1,500 km/h, still gaining a little, at 923 kg/min. And both healthy at 936 km/h need 36% throttle and 66 kg/min, against 87 on one engine. Going home on one engine isn't the economical choice it sounds like. It costs about a third more fuel per kilometre.

There's a trap in that first case. Leave the throttle alone with one engine shut down and altitude hold on, and the speed goes from 836 km/h to 616 in a minute and to 270 in five. That's below the 350 km/h you need for a relight.

THE PAGE AND THE PANEL
STAT is on the right MFD: press S, or the STAT key on the TV page, or cycle with PAG. The top keys are MOT1, MOT2, EST1, EST2 and ISOL. An EST key brightens when its engine is on fire, ISOL when something's leaking, and a MOT key while its engine runs. The STAT key brightens when something's wrong. The Ekran gives the worst item, in order of how urgent it is.

The F7 panel's gauges now read the systems: rpm per engine, pressure per circuit, kg per tank, a fire lamp per engine. In node 7's post I wrote that gas temperature and hydraulics were estimates from rpm and damage. Hydraulics now come from the circuit. Gas temperature is still a formula from rpm, with a fixed value for a fire. The panel only shows. You act from the page.

FROM TRYING IT BY HAND
These changes came from flying it by hand.
- The theatre under the plan. The PIAN page now has the terrain under the route, in dim phosphor: woods in a dither, water, towns, contours every 200 m. It's redrawn only when the map moves or the scale changes.
- Zoom and pan on that map. Last post's page always showed the whole route, and you couldn't adjust it. Now + and − go up to 16× and − all the way back returns to the whole route. Zooming in starts from the selected point, if there is one. Hold the right button and drag to move the map once it's zoomed. The wheel stays with the MFD zoom. The centre can't wander far from the route. Clicks still land in the right place, and the drag goes on the tape along with the keys, because where a click falls depends on them. A test zooms, clicks, and replays it to the same result.
- The keys moved to make room: + − SEL INS TOG along the bottom, and DIR takes PUL's place at the top. There's no MENU on this page, so you change page with the top row.
- Only the wheel zooms now. There were too many ways: the wheel, a tap of the right button, the middle button, a double click and G. The other four are gone, and G only does its job in the replay.
- The third zoom level is now really the MFD. It used to turn the right MFD into the F6 sensor view and the left one into the F3 map, and I found that confusing. Now the third level is that MFD filling the screen, with the page it had and its own keys. F3 and F6 are reached only with their own keys. This replaces what I described in node 7's post.

113 automated tests, all passing, 12 new: 8 on the systems, one on the map's terrain, two on zoom and pan, one on the right button dragging over the map and working the turret elsewhere. The tape is 344,762 bytes, one more than last time, and I'd put that byte down to the longer version number. Analysis 1.67 s, NASTRO FEDELE ("faithful tape"). The test pilot's tape from 0.9.0 still opens here, and it's faithful too.

WHERE WE ARE, HONESTLY
- The hands-on time on this version went into the map and the zoom levels. The engines, the damage and the STAT page rest on tests and snapshots.
- At full screen the PIAN map is still the same 128×66 grid drawn at 4×, so it's made of blocks. It gives you more room to click, not more detail.
- Damage has never happened in a real flight under fire. The test pilot takes no hits in its mission, so all of this is proven by tests that inject it.
- And that's luck, not skill. In its run a MIM-23B bursts 13 m away. My tables give about 59% that it kills you, about 34% that it damages you, and about 7% that nothing happens. The draw for that missile falls in the 7%, which is why the fingerprint could stay the same. With another seed, that burst would most likely have done something.
- Almost every number here is an estimate. There's no open data on in-flight failures, and the file says so: the weights, the times, the 35%, the 90%, the 80%, the ×2 per hit. The ×30 cap is an average over all aspects. Real peaks are higher and narrower. The 1.2 kg/s and the drag per hit lean on my research dossier, and they're still estimates.
- No ejection and no landing. Without hydraulics the aircraft is simply lost. I let it fly on with frozen surfaces: it climbed, ran out of speed and hit the ground 103 s later from 3,000 m, and 74 s later from 200 m. There's no decision to make in those seconds.
- No compressor surge, no stuck nozzle, no failed regulator, no structural overload, no hits on wings and fins, no centre-of-gravity shift as tanks empty, no sound. And damage adds no new risk to manoeuvring.
- One throttle for both engines. You can shut one down, but you can't set them apart.
- The signature box on the panel and the RCS page used to miss the skin damage. Checking this post caught it: the box read 1.0 m² while STAT said ×4 and the radars saw four times that. They read the real figure now, and so do the range rings.
- The starting throttle isn't a true trim. The flights above start at 23% because the game calls that equilibrium, but it takes about 31% to hold 850 km/h at 3,000 m. Both healthy engines also lose speed at the start, 850 to 784 km/h in a minute. That's why I compare with the same throttle and not with a steady state. It also explains part of the speed loss in last post's circle.
- No speed figures this time. I didn't measure the new page on its own.
- The test pilot still scores a 3. I still can't show you a 5.
Next up (proposal): a richer HUD with the designated target's box, then a rethought briefing map, then NATO's command and control with its delays. After that, the ground world in batches: roads, civilian traffic, identification, and collateral damage as a real risk.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #avionics #FuldaGap #devlog
