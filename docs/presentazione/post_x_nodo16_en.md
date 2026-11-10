PRIZRAK — node 16: the cue flies the bomb before you drop it

Version 0.16.0.

Last post ended with two faults in the release cue: a pull-up it hadn't measured, and a late laser over some ground. The table behind the cue is gone from the decision. Now the HUD simulates the release you could make right now, and only says SGANCIO if the bomb lands. Around that: a racetrack for the autopilot, drawn on the maps, terrain following on a Relyef radar, Dryden turbulence, NATO listeners who can hear that radar, and a damage page with a silhouette. Nobody has flown any of it by hand. The Relyef's figures and the listeners are estimates, and I'll say where.

Four images go with this post, drawn by the engine itself in 256 indexed colours. They're bench runs. The game's text is in Italian, and I translate it where it matters. The line at the top left is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo16_cabrata.png, 640×480: full throttle, holding about a 20° climb, 778 m above the ground and 1,106 km/h over it, bays shut. SGANCIO is lit. LUN says an unguided bomb would land 2 km short, CADUTA 25,8 S is the fall time, and the ARMA page's bar reads 5,6 – 9,5 km with the marker at 8,6.
- istantanee/nodo16_ippodromo.png, one sheet of 1280×480. Left: the racetrack at 3,400 m, SAU IPPODROMO on the HUD. The SAU page gives the distance to the point on the outbound leg, 8,4 km, the radius and the leg length. The TV has the point, and SGANCIO's lit there too. Right: F3 at ×4 with the track dashed and a rhombus on the point. It's there, but it's thin on a busy map.
- istantanee/nodo16_suolo.png, one sheet of 1280×480. Left: the Relyef on soft in the racetrack, SUOLO 300 MOR on the HUD, 387 m over the ground with 300 set, because of what's ahead. The marker on the altitude tape follows the terrain. Right: the director with the SAU off, SUOLO 100 DIRETTORE MOR, 159 m up. The small V under the velocity marker is where the marker should be. The line below it is the log: RELYEF: DIRETTORE SULL'HUD, EMETTE ("director on the HUD, emitting").
- istantanee/nodo16_danni.png, 640×480: the STAT page with hits I put there on the bench. A silhouette seen from above, with the fire in engine 2 and damage by zone, and the list beside it. MOT2 FUOCO, IDR2 PERDE ("hydraulics 2 leaking"), CARB PERDE (fuel leaking), BAIE APERTA (bay stuck open), RIVE ×4 for the skin, which multiplies the radar signature. COLPI 5 is 5 hits.

THE HIGHLIGHT: A TABLE WAS NEVER GOING TO WORK
I ran 4,860 real releases in a pull-up, 1,620 of them flown after the release by just letting go of the stick. On 0.15.1 the table's consent was false 66 times out of 274, as far off as 1.2 km. I reran that grid on 0.15.1 for this post and got the same 66 of 274, the worst at 1,223 m. To hold, a table would have had to depend on speed, climb, fall time and side offset all at once. So it stopped being a table.

Ten times a second, and at once if the target changes, the cue runs the release of right now with the same model that flies the bomb, on a coarser step, 1/60 s against 1/240 s. It runs it twice, laser from release and laser at T−12 s, and both must land within 5 m. It assumes you press now, that the bays shut a second after the bomb goes, and that you then let go of the stick: 1 g, no turning, the climb curving over and the speed falling.

It also counts the turret's limits and rate, the 40 s of laser heat, the bays, and a grazing line of sight. There are margins, and each came from a hole I found: 2° off the seeker's cone, after a spot it only just saw; T−12 taken 0.25 s late; nothing below 430 km/h over the ground, after consents there landed 2 km away. The table stays for the ARMA bar and for the HUD's advice lines. So the countdown can be a second out, and the bar can disagree. Then the simulation decides.

This is a game choice. I'm not claiming that a fire-control computer of 1986 did this, and it's not an instrument I can document. It costs about 0.18 ms a step, with peaks of 2.1 ms on a loaded machine, by the build notes. I didn't re-measure that.

WHAT THE CHECK FOUND
I reran the grids on the 0.16.0 tag, along with some of my own. These are engine measurements on the same estimated lift-to-drag ratio of 2. They aren't data about the real KAB-500L. A miss here means landing over 5 m away on a consent.
- Straight flight, 1,000 to 4,800 m, about 800 km/h, on the grid behind the table, 5,940 releases: 2,304 consents, 5 misses, the worst at 6.6 m. On my 5,940, with other side offsets: 2,674 consents, 5 misses, the worst at 6.7 m.
- The 12 points from last post, laser at T−12: 1,700 consents, none missed, the worst at 0.9 m. Laser from release: 1,700, 2 missed, the worst at 6.2 m.
- 430 to 1,030 km/h, other heights and points, 9,120 releases: 3,854 consents, 12 missed, the worst at 67 m. It's a real miss but a lone one, at a 1,400 m side offset. The other 11 are under 22 m.
- Holding speed, my own groups: 670 to 730 km/h, 349 consents, the worst at 3.6 m. About 720 km/h, 366, one miss at 5.9 m. About 1,220 km/h, 540, one miss at 5.3 m.
- The turbulence, my own: 15 and 23 m/s of wind on 180 releases each, 164 consents each, the worst at 0.9 m.
- It's still cautious. In my 5,940 it refused 3,266 releases, and 480 of those landed within 5 m.

The late laser from last post is closed. On the point where I'd seen 432 m, the HUD now says wait until 2,300 m short and goes to consent at 2,250 m. Releases on AUTO from 2,350 to 2,650 m short still miss by 148 to 586 m, and at 2,300 m short the bomb lands 0.3 m away. So the edge of that hole is sharp, and the cue now sits just inside it. Last post's other bad case, 1,500 m to the side and 340 m long, which missed by 1,539 m, has no consent any more.

THE PULL-UP
The test pilot, at full throttle, used to get 0.35 s. By my probe it now gets 1.1 s, from 240 m to 340 m. It releases at 240 m with the unguided point 175 m long, and the bomb lands 0.66 m from the point. Same result, partial, grade 3. That's a pilot who looks at every step. A person pulling 4 g still won't catch 1.1 s.

What helps is to stop pulling. I flew it held at a fixed climb, at full throttle, bays shut or open, and timed the consent.
- Held at 15°: 11 to 12 s.
- At 19°: 8 to 11 s. On one run, with the bays open, it goes from 2.8 km short to 1.2 km long. With them shut it goes from 3.7 km short to 0.4 km long, because the bays take 2.5 s.
- At 25°: 7.7 s.
- At 30° and 35° on these runs, none. At 45°, 0.1 s. The grids do find some consents up there at other speeds.
The manual says about 14 s at 1,130 km/h, which I couldn't reach in steady flight at any climb. I'd take my numbers.

And then what you do after the release decides whether it was true. Same grid, 1,620 releases each way, flown after release three ways:
- Climbing to 45°, like the test pilot: 288 consents, none missed.
- Letting go of the stick, which is what the sim assumes: 288, 5 missed, the worst at 80 m.
- Coming back to level: 288, 72 missed, the worst at 1,229 m.
On my own grid with other speeds and points: 352 consents each way. Climbing, none missed. Letting go, 18 missed, the worst at 190 m, and all 18 from the steepest climb I tried, 34°, 18 of its 36. Under that, 316 consents and no misses. Coming back to level, 64 missed, the worst at 503 m.

So the new cue is right about what it says it assumes. Levelling off after the release at low height loses the turret, and the cue can't know you'll do that.

WHERE IT STILL DOESN'T HOLD
- Levelling off, as above. It's the big one.
- Bays you opened by hand and forgot. I got 12 misses in 60 consents, the worst at 2,057 m. The sim assumes they shut. The manual warns you, and that's all.
- Under the Relyef at 600 m. This one's new, I found it checking this post, and it isn't in the manual. I released on the consent with the Relyef still flying, 1,752 consents on six points. Set to its maximum of 1,500 m, or coming down to it from higher, 1,282 consents, none missed. Set to 1,000 m, one miss in 400, but that one was 1,281 m. Set to 300 m, no consent ever came. Set to 600 m, 68 of 70 missed, by 56 to 412 m. I think it's the same thing as levelling off, with the autopilot doing it: at 600 m you only get a consent while climbing for a rise, then the Relyef noses over. I haven't proved that. Don't trust it there.
- Low and level, one spot. At 700 m, on my grid, the only 2 consents were at 500 m long, and both landed 82 m away. At 800 m there's none, and at 850 m and up it works.
- Spacebar from 4,000 m, far short. Opening the bays and releasing in one press gave 400 consents, 4 misses, the worst at 24 m, all from 2,875 to 3,000 m short at 4,000 m.

THE TURRET, AND WHY IT'S BACK AT ±35°
I wanted to look at a point while circling it, so I tried a turret with ±90° to the side. It doesn't help where it matters. The belly faces out of a banked circle while the point's inside it, and to see the point at limit A you need cot²(A/2)·v²/g of height. At ±35° and 630 km/h that's over 30 km. Even at ±90° it's 3 km. On the racetrack's leg over the point it makes no difference at all. Flying the turret at 35, 45, 60, 75 and 90° side by side gave the same seconds per lap, and I repeated it by building the tag with ±90°: same seconds, to the second, on five cases. The wider limit only pays with the point off to the side of the leg, and that's easy to fix by flying over it. So the turret's back at the Kaira's real ±35°. The one change kept: when the point leaves the limits it stops and waits, where it used to swing through its whole travel at 15°/s.

THE RACETRACK
CIR now cycles through circle, racetrack and off. Two straight legs, two semicircles, 20 km and 6 km radius to start with, the point at the middle of the outbound leg, on the heading that brought you there. A selector picks what + and − change: radius, height, turn direction, leg length. It won't engage if it would leave the zone. It holds height within 6 m in the test, and within 4.5 m for me. It's drawn on CART, PIAN and F3.

Seconds on the point per lap, inside 8 km, from the build notes: at 890 km/h, 37 s from 300 m, 38 from 600, 51 from 1,000, 70 from 3,000. At 705 km/h: 52, 58, 70, 98. Those use a tolerance on the turret's angle. I measured the real line of sight landing within 100 m of the point, which is harsher, and got 30, 32, 41, 60 and 38, 43, 50, 72. Low down it depends on where you come from: on one point at 300 m I got only 7 to 9 s, because the hills cover it.

What the check found:
- The notes say it overflies the point at 1 m. That's the first pass, the straight run in. After the first turn it comes back with less room to settle: 60 to 90 m off with the throttle untouched, 95 m at 760 km/h, 232 m at 930 km/h. It holds there, lap after lap. It's a good result, but it isn't 1 m.
- The track on the map is what you set, not what you fly. At 6 km radius the aircraft stays within 261 m of it at about 700 km/h and 357 m at 930. With a radius tighter than it can turn, it swings wide and comes back late. At 2 km and 690 km/h it's out by 2.6 km and misses the point by 3.8 km on the next pass. At 4 km and 930 km/h it's out by 2.7 km.
- The zone check runs only when you engage, at the speed of that moment. Speed up later and the radius grows, and nothing checks again.

THE RELYEF
The SAU page's key, pressed again, becomes SUO: terrain following, on soft, then hard, then off. It works with route, circle, racetrack and height hold, and with the SAU off it's a director on the HUD. It takes the steepest climb needed for every point of the profile ahead, even along a turn, and passes it to the SAU.
- Soft looks 18 s ahead, descends at up to 5° and pulls 0.5 to 2 g. Hard looks 12 s ahead, 10°, 0.2 to 3.5 g. All ESTIMATES. The dossier doesn't have the Relyef's data.
- The minimum is 200 m on automatic and 100 m on the director, from the dossier at low confidence. Wind raises them by 100 m at 15 m/s and 200 m at 23 m/s, which is another ESTIMATE.
- The stick disconnects it, and the director stays. The dossier says the opposite at low confidence, and I chose this for safety.
- Under half the minimum there's an automatic pull-up: wings level, 3.5 g. For me, from 90 m, it took 4.3 s, reached 3.7 g, and left me at 303 m on height hold with the Relyef off.
- It holds the speed you engaged at until you touch the throttle. That's my proposal. The dossier doesn't list an autothrottle.
- Trees needed no work. GLO-90 is a surface model, so the crowns are already in the height, averaged over 90 m cells.

The notes have 972 flights on three points, none of them put on the ground by the autopilot. All the crashes there were shrapnel from a Hawk. I flew 1,716 of my own with no defence, on six other points, among the steepest in the theatre, at 540 to 1,190 km/h, from three headings, on soft and hard, with no wind and with 23 m/s. No crashes. Counting from 5 s after engaging, the lowest was 194 m from 200 on hard in calm air, and 352 m from 400 in the wind, on soft at 1,190 km/h. Speed held within 5.6%. In that wind on hard, the load went from −1.07 to 4.01 g.

WHO CAN HEAR IT
The Relyef emits. It always did on the real aircraft, per the dossier, and now someone's listening: stations on the Wasserkuppe and at Hammelburg, and an RC-135 fixed west of the theatre. Band, power and lobes of the Relyef and all of the NATO listeners are ESTIMATES, because the dossiers have gaps there. The radar's lobe is 15° around its axis and it's quiet to the side unless you're close. Heard for 5 to 8 s, it's identified. 20 s later the battery goes on alert for 3 minutes, and evaluates in 5 s instead of 15, and fires 3 s after lock instead of 6. Two hearing it at once give a position, and the battery can point its HPI there without any search radar having seen you. You aren't told. Only the debriefing says.

I ran it, heading west towards the listeners for 336 s. From 1,000 m: identified at 8 s, a position at 14 s, alert at 28 s, the first missile at 153 s, 3 missiles. Without listeners, none. From 600 and 300 m the same listeners hear it the same way, the battery hunts and never locks, and nothing's fired. On the mission's own route at 200 to 1,500 m nobody heard it at all, because the lobe points at no one with line of sight. Those five flights were all shot down early by the ordinary radars, since that route flown at a set height goes straight over the battery, so they only cover the first 2 to 4 minutes. It depends on where you come from. It doesn't cost any score yet, and the Relyef can't fail yet.

TURBULENCE AND DAMAGE
- Dryden, from MIL-F-8785C, deterministic and linear, from the mission's wind at 6 m, 4 m/s in this mission. On 400,000 samples at 15 m/s the sigmas were within 3% of what they should be, in the test's own output. Above 600 m I keep the 300 m sigma, an ESTIMATE, because the dossier lacks that table. By my run it's gentle at the mission's wind, 0.04 g of sigma, and at 23 m/s it's 0.23 g, up to 0.71 g. There's no mean wind yet, no rotational gusts, and the bomb doesn't feel any of it.
- STAT now opens on the silhouette: faint where healthy, screened where damaged, solid where lost, flashing on fire. ELE gets the list with values. It's a single phosphor, because these MFDs are monochrome. The ducts, tanks and hydraulic routing are a proposal of mine, since the model only has an outside. Avionics aren't on it, because they aren't a simulated system.

170 automated tests, all passing, 18 new. New fingerprint for the test pilot: 1C735B63B76A986B, 25,480 steps, partial, grade 3, a 344,813-byte tape. It moved because of the wind. Without it, and at ±35°, I get 5BD5A22BD559F8C5, and rebuilt at ±90° 2044F297814B10BD, as in the notes. Old tapes aren't faithful any more: the pilot tapes of 0.15.0, 0.15.1 and 0.15.2 all diverge, even with the wind taken out. I didn't chase which change does that.

A note on the manual. Its pull-up table was measured while the turret was still at ±90°. On that build I get exactly its numbers, 304 consents and 45 misses at 181 m coming back to level. On the real tag, at ±35°, it's what I gave above, and it's worse. The same goes for its counts in the straight grid, 2,630 consents where the tag gives 2,304, and in the speed grid, 4,182 where the tag gives 3,854. The misses and the worst cases there barely move. Those tables are stale and need updating.

WHERE WE ARE, HONESTLY
- Nobody has flown this node by hand. Everything here is the engine measuring itself.
- The Relyef's figures, the listeners and the 2 for the bomb's lift-to-drag ratio are estimates. Change the last one and every number on the cue moves.
- A sim that knows the bomb is a game rule. It knows your target, your laser and the ground perfectly.
- The ARMA bar is still a straight-and-level estimate, and it can disagree with the HUD.
- The faults above are open, and I'd call levelling off and the Relyef at 600 m the serious ones.
- The HUD still has text on top of its marks. In the third image SGANCIO TRA runs into the −10 ladder marks.
- The test pilot still scores a 3. I still can't show you a 5.
Next up: node 17, already tagged, which makes the theatre nine times bigger.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #HUD #radar #devlog
