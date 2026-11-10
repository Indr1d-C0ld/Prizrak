PRIZRAK — node 24: columns on the road, and the first second of SGANCIO fixed

Version 0.24.0.

The theatre has started moving. Eight columns, 114 vehicles, drive along real roads, and now you can track one and bomb it. They don't shoot back yet. This node also takes in the faults from the last few posts, including the one where pressing as soon as SGANCIO lit could miss. Everything measured here is the project's own measurement, from its build notes. I didn't re-measure this one.

Images, drawn by the engine in 256 indexed colours:
- istantanee/nodo24_f3_colonne_v0240.png: F3 at ×1. The flags with arrows are the columns, blue for NATO, red for ours, around Erfurt, Fulda and Frankfurt. The legend on the margin doesn't list them yet.
- istantanee/nodo24_briefing_v0240.png: the briefing, with column flags at Fulda and Reiterswiesen.

THE HIGHLIGHT: A TARGET THAT MOVES
NATO, Soviet and East German columns, 21 to 78 km each, routed by shortest path over the OpenStreetMap road network. A column's position is a law of time along the road until a bomb lands within 400 m, then it stops at the roadside. Units and towns come from the catalogue. Destinations, make-up and timing are game proposals, not history. New models for the M1, T-72, M2, M113, BMP and Ural use dimensions from the research notes, in estimated shapes. Their damage is all estimated.

They don't enter the flight simulation until one's hit, so the test pilot's fingerprint hasn't moved: 94BFBC936D9BF817.

The point lock now follows a vehicle, and the consent predicts where it'll be. Its threshold is 15 m here rather than 5, because the prediction puts the bomb 10 to 15 m behind a moving spot. The project's test: 108 tries from 1,500 to 3,500 m and 7 to 12 km. The point took 60 times, since past 10 km the contrast isn't enough. Of 60 releases on the first consent, 58 vehicles were knocked out within 5 m, median 2.4 m. 2 landed over 20 m off, the worst 47 m, not yet looked into, perhaps a bend in the road. So the prediction is on the generous side, and I'd treat a consent on a moving target with care.

The list has one entry per column, placed where it was at the briefing, and it doesn't update. You have to find it.

WHAT GOT FIXED
- The first second of SGANCIO. A consent now counts only if it would also work pressing 200 m earlier. In the first-frame test from the last post, false releases went from 55, 45 and 18 by laser habit, up to 308 m, to 12 each, up to 17 m, and all of those are on one point of uniform ground where the area lock drifts. So the rule "wait a second" isn't needed any more, by the project's test.
- The Lauda bomb. The laser's heat now counts the time the bays take to open.
- The four neighbouring batteries have their models back when switched off.
- The motorway filter was redone from opening dates, but A1, A2, A3, A5, A7, A8, A9, A45, A48, A61, A65, A67 and A81 haven't been checked stretch by stretch. Ordinary trunk roads are on the map now too.
- ª exists in all fonts, pencil marks are readable on F3, the HUD counts down the tracker's memory, and SGANCIO sits lower. The HUD's dark edge is now the same everywhere, by the commissioner's request. The manual's been corrected.

A DOUBT
After the new margin, the project reran only the Relyef grid, worst 0.9 m. The others in the manual were measured before it. The margin can only remove consents at the short edge, so their counts may now be a little high. I'd read them that way until they're rerun.

187 automated tests, all passing.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand.
- Columns don't see, don't shoot and don't react beyond stopping. No Stinger, Gepard or 12.7 mm yet, and no civil traffic.
- The mission's result ignores them.
- The test pilot doesn't use the tracker, so only tests have exercised this.
Next up: more of the theatre coming alive. That's a plan, not a promise.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Road network: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #targeting #OpenStreetMap #devlog
