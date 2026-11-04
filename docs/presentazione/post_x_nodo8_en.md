PRIZRAK — node 8: why they saw you

Version 0.8.1: node 8 is 0.8.0, and checking this post found a mistake in the bubbles, so there's already a fix (more below).

The debriefing tells you that a radar held you for 187 seconds. It can't tell you why, or what would have changed it. Now there's a replay that can: press R on the debriefing and the whole flight runs again from above, with every radar's beam turning and an outline around each one showing where it could see you right now.

Five images go with this post. All five come from one run of the test pilot, the small script from the last posts, which isn't part of the game. They're doubled to 1280×960 pixel for pixel so the small type stays readable. The game's text is in Italian, and I translate it where it matters.
- istantanee/nodo8_appr.png: the god view at 90 s, 11:21:30, 544 m. The PAR is selected, so its bubble is filled. It has passed over the aircraft 30 times, with no hits and 0%. At 25 km it reads NASCOSTO ("hidden"): the terrain is in the way. Up on its ridge, the TPS-43E is already at 100%, with one hit in 9 passes.
- istantanee/nodo8_attacco.png: 165 s, 11:22:45, with the map following the aircraft at 100 m per pixel. Now it's 7 km from the PAR, and after 54 passes the PAR is still at 0%. The aircraft is just outside the amber outline.
- istantanee/nodo8_lancio.png: 200 s, 11:23:20, 4126 m, after the climb that holds the spot. The PAR's bubble now fills the map. The trail has red X marks where radars found it, HPI A reads SPENTO ("off") because the bomb got it, and HPI B has 30 hits in 33 passes. There's a clean hole around the site, and the aircraft is in it. The last event in the strip is a MIM-23B leaving launcher B1.
- istantanee/nodo8_cockpit.png: the same step as the second image, from the front cockpit: 1136 km/h, 140 m above the ground, signature 0.04 m². The cockpit views and the external view all work inside the replay.
- istantanee/nodo8_debriefing.png: the debriefing, with one new line at the bottom: R: RIVEDI IL VOLO ("review the flight"). The numbers are the same as in node 6's image.
As always, 640×480 in 256 indexed colours, drawn by the engine itself.

THE HIGHLIGHT: THE DETECTION BUBBLE
Each radar's bubble answers one question: if the Prizrak were over there, now, at this height, with this heading, this speed and these bays, would this radar have at least a 50% chance of seeing it on each pass? Inside the outline yes, outside no.
It isn't a circle, and the shape is the lesson:
- Spikes and dents are the signature's lobes. The bubble stretches where you'd show your side and shrinks where you'd show your nose.
- Cuts towards the radar are the Doppler notch, the directions in which you'd be flying across its beam and your radial speed falls under its filter.
- Sharp edges are terrain. Go lower and the bubble pulls back behind the hills. Climb and it opens all at once. Compare the first and third images.
- The hole around the radar is its elevation limits. Above it there's the cone of silence: at 4 km, a radar that looks up to 30° can't see you within 7 km. If you're below it, because it sits on a ridge, its lower limit opens a wider hole: looking down 1° from 950 m, it can't see an aircraft at 550 m within 23 km.
- Sector radars get their sector.
The bubble isn't a drawing made to look right. For each of 72 directions the engine bisects for the distance at which the signal falls to the 50% threshold, cuts that by the elevation limits, then samples and bisects for terrain, using the radar's own equation and the signature tables. The tests check it against the real pass calculation:
- On the edge of a test bubble, the pass calculation gives Pd 0.5, within 1%.
- Four times the σ gives √2 times the range.
- Low over a curved Earth, 3% inside the edge is visible and 3% beyond it isn't.
- On the edge of the hole, 2% inside isn't visible and 2% outside is, above the radar and below it.
- On the real flight, every 5 s and for every radar, being inside the bubble has to agree with the pass calculation more than 95% of the time. It can't be 100%: the directions are 5° apart and the aspect changes between them.
- Calculating a bubble leaves the radar's state untouched.
The selected radar's bubble is filled. The others are outlines, red if that radar has a track. Around the aircraft, in turquoise, are the signature's lobes as the selected radar sees them, in its band and from its elevation, with a small mark pointing at that radar. If the mark sits on a spike, you're showing the wrong side.

A PROBABILITY AND WHAT ACTUALLY HAPPENED
The panel on the right keeps two things apart. The bar is the chance of having been seen at least once so far, 1 − Π(1 − Pd) over every pass, and it never goes down. Below it is the count of real hits, the draws of that flight. A bar at 60% with no hits means you were lucky, and the replay says so.
The first image shows this at work, and it adds a footnote to the run I described in the node 6 post, which said: "Low, the aircraft stayed hidden." It mostly did. But the TPS-43E's first pass, in the first six seconds, happens 36 km out with Pd 1.00, and it hits. Then the aircraft goes behind the terrain, later into the notch, and the bar sits at 100% with one hit. The TPS-43E needs 2 hits in 3 rotations for a track, and a rotation takes 10 s, so nothing follows. The log reports it only at 11:22:57, after the pull-up. A radar that knows you were there once isn't yet a radar that has you.
The first image also has an odd pair on that row: NOTCH next to 16.7 m². Side-on to that radar you show it a big signature and almost no radial speed at once. The notch is what saves you there, and it lasts only as long as you hold that line.
The second image shows how much terrain can do. The PAR, at 0.75 GHz, sees 0.352 m² where the CWAR and the HPIs on the same site see 0.041, and at 7 km it still has nothing, because nothing gets past the hills.

THE TAPE
The replay holds no film. The file contains the commands of each step and never a state, and the same simulation flies the flight again. That's why you can watch it from places you couldn't look from in flight.
- Only steps where a command changes are written. The turret goes in as its final quantised command, so a flight made with the mouse should replay the same for someone with a keypad and other settings. A test replays a flight with different turret settings and gets the same fingerprint.
- Every 600 steps, or 10 s of flight, the tape also carries a fingerprint of the whole scene.
- On opening, the game re-flies everything at full speed without drawing, to build the timeline and compare the fingerprints. I re-ran it: 425 s of flight in 1.64–1.67 s on my bench, about 250 times real time, with the machine busy (load about 7 of 24 threads).
- The header then says NASTRO FEDELE ("faithful tape"), DIVERGE A plus the time, ALTRI DATI, STESSO VOLO ("other data, same flight") or ALTRA VERSIONE, STESSO VOLO ("other version, same flight"). A hash of the data files goes in the header too. Your key bindings aren't part of it.
- I tried to fool it. I flipped a single bit in six places of a copy of the tape. All six still opened, all six logged the same number of events, 28, and all six reported DIVERGE, at 11:21:10, 11:22:10 three times, 11:24:00 and 11:25:10. Cut short at 150,000 bytes the file is refused, with "il file è tagliato" ("the file is cut"). Garbage is refused too.
- The tests cut a small tape at every single byte and reject it each time, and they try wrong values in every byte. The mission's name becomes a path, so a name with ../ in it is refused.
- The size: 344,624 bytes for this flight, 25,476 steps and 25,454 changes, about 13.5 bytes each. That's large for one reason. The test pilot's analogue stick moves on almost every step. The manual says a keyboard flight costs a few bytes per key press, but I haven't measured a full flight flown that way.

MOVING THROUGH IT
- At the bottom, the timeline: event ticks by colour, and one strip per radar, dark where the beam passed without hope, brighter amber as Pd rises, red where it found you. You can see who saw you and when at a glance.
- A click jumps there. The arrows go to the next or previous event, landing 2 s before it so you see it happen. Speed goes from ¼ to 16.
- No states are saved, so going back re-flies from the start, in a couple of seconds at most.
- M or a click picks the radar. F1–F3 and F5–F9 give you the cockpit and the external view, F4 the god view, and G follows the pilot's own view, with their page changes and zooms. Looking elsewhere doesn't touch the flight: a test draws twelve views, jumps back and forth, and lands on the same fingerprints.
- R, inside the replay, takes the controls from that moment. Go back 30 seconds before that ridge and pass it better. The mission carries on for real, with its own ending, debriefing and grade. The new tape holds the old flight up to there and yours after it, and a test confirms that it replays faithfully. The file you started from doesn't change.
- Every finished mission saves its tape in replay/, and --replay opens it.

86 automated tests, all passing. 15 are new, all on the replay.

WHERE WE ARE, HONESTLY
- The automated checks run without a screen: keys and clicks go through real SDL events, and --replay runs with the dummy driver. Testing by hand only began on 4 November, and it isn't enough yet to say how it feels to scrub through a flight.
- No free camera and no cameras on the enemy's vehicles. You have the external view from node 6. No bookmarks, no statistics, no game code: the seed is the scenario's.
- The decision on the turret's limits is still open. It's the same question as in the last two posts: the concept's turn of 150° with the laser in your tail ends at about −175°, past the turret's −160°. The replay is a good tool for looking at it. It hasn't answered it.
- The test pilot's fingerprint changed since node 7, from E546824C5EA1EA95 to 7BE8DBDB69875A61. Stick axes now go through a float, so that the file holds them exactly, and that changes the flight in tiny ways. The outcome and grade are the same, partial and 3. Changes like this one are why a tape from an older version can diverge while the engine keeps changing, and the header will tell you when it does.
- My bubbles were wrong at first. Version 0.8.0 ignored the upper elevation limit, which I'd called a small cone of silence and left out. Checking this post caught it: at 200 s the aircraft sat inside the PAR's bubble while the panel said NASCOSTO, and at 4 km the cone isn't small. Looking closer, a radar above you was worse: its rays collapsed to nothing, which drew the TPS-43E as a fan of spikes. 0.8.1 makes each direction a stretch from here to there and tests it against the pass calculation. The simulation never used the bubbles, so no flight changed: the same fingerprint, and only the drawing moved.
- The bubble still has simplifications. Each direction shows only the first visible stretch going out, so a second one past a ridge isn't drawn. The 72 directions are 5° apart, so a narrow gap can fall between two of them. And the bubbles are refreshed in turn, 16 rays per frame.
- The bubble is as good as the game's radar model. Several numbers in those files are marked as estimates, including the PAR's 30° limit and the TPS-43E's 2 of 3.
- The bubble is a snapshot. It says what would happen here with your current heading, not what would happen if you actually flew there, turning on the way.
- Last post I wrote that the film would come with the replay. It's not quite what happened. The REG page stays as it was, with its marks and its dim RIAV key, and the replay doesn't go through it. The debriefing's recorder still takes its image only if the TV is on screen, and watching the replay doesn't change that.
- A flight cut short by closing the program isn't saved. The tape is written when the mission ends.
- The lobes have no labels. The numbers are in the panel.
- The test pilot still flies one run and scores a 3. Now I can show you exactly where it goes wrong, but I still can't show you a 5.
- Speed: with the tape running at ×1, mean of 60 frames, load about 11 of 24 threads, god view 1.9–4.7 ms, 16.5 ms at worst, the highest at altitude, where the bubbles reach far. The first frame after a jump takes 43–108 ms, because it rebuilds all five bubbles. After that the map is cached until it moves by a pixel, and each frame rebuilds 16 rays. With version 0.8.0, front cockpit inside the replay, paused, load about 7: 15.4 ms. I haven't measured the replay running at ×16.
Next up (proposal): decide the turret's limits, then the IR channel or a second mission, to tighten the slice.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radar #FuldaGap #devlog
