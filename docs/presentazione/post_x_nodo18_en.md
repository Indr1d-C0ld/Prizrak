PRIZRAK — node 18: what's actually out there in 1986, first batch

Version 0.18.0.

Last post made the world nine times bigger and left it empty. This one starts filling it with things that existed: 100 cities, 54 airfields and 34 power stations, each with a faction, a confidence grade and a source. They're on the maps. The stations and airfields are in the world too, and what sticks up will kill you. They aren't targets yet, and there's no one at them.

Four images go with this post, drawn by the engine itself in 256 indexed colours. The game's text is in Italian, and I translate it where it matters. The line at the top left of the cockpit views is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo18_f3_v0180.png, one sheet of 1280×480. Left: F3 at ×1, with only the biggest names, from Bielefeld and Magdeburg in the north to Ramstein and Nuremberg in the south. Grafenrheinfeld and Biblis are power stations named at this scale. Right: F3 at ×4, 208 m per pixel, around Fulda and the battery, with the legend on the margin. On F3 anything of the Warsaw Pact is red and everything else is in the map's ink. On the briefing map, civil places are graphite, the enemy is blue and ours are red.
- istantanee/nodo18_mondo_v0180.png, one sheet of 1920×440, three views from about 3.5 km and about 250 to 350 m up. Left: Grafenrheinfeld, its two 143 m cooling towers with the reactor behind them. Middle: Staudinger, with the 250 m chimney and the 128 m tower. Right: a stretch of Frankfurt Rhein-Main's 4,000 m runway, drawn in pieces that follow the ground.
- istantanee/nodo18_relyef_staudinger.png, 640×480: flying at Staudinger on the Relyef, set to 200 m, about 3 km out. The chimney's ahead on the nose, and the aircraft's already climbing: 291 m above the ground and rising at 13 m/s.
- istantanee/nodo18_briefing.png, 640×480: the briefing map with its new names: Fulda, Schweinfurt, Grafenrheinfeld, on the same work map.

THE HIGHLIGHT: THE CATALOGUE SAYS WHAT IT DOESN'T KNOW
Every entry carries a grade and a source. I counted them from the file: 3 are A, 154 are M and 31 are B. A means a primary source or a dossier with one. M means a secondary source or settled knowledge, with the position checked. B means to be verified, and the entry says so. The 31 are 17 airfields and 14 power stations, 20 in the West and 11 in the East. No entry goes in without a source.
- Airfields. The position is the centre of the CORINE 1990 airport polygon, which is a measurement and independent of the name. All 54 sit on such a polygon except Nohra, which is a B. Names and uses come from the dossiers and from sites such as usarmygermany.com, mil-airfields.de and 16va.be. For Soviet bases I don't list regiments, because the sources don't agree.
- Runways. Direction is known for Frankfurt, Ramstein, Nuremberg and Kassel. For the others it's the polygon's long side, an estimate, and the length is 85% of that side, kept between 800 and 4,000 m.
- Power stations. Names and years come from the dossiers and de.wikipedia. Tower heights for Grafenrheinfeld, Biblis, Würgassen and Staudinger are from a dossier. Every other plant's layout is an estimate. Positions were checked against CORINE's industrial areas, and five are still more than 2.5 km from one: Dettingen, Arzberg, Wölfersheim, Buschhaus and Veltheim. They're marked for review.
- Cities. About 100,000 people and up, plus the ones the dossiers need. Historic centres, checked against CORINE's built-up areas, and all within 2 km of one. No 1986 populations yet.
- By faction: 77 West German civil, 43 East German civil, 53 NATO, 15 Pact. All nine boxes have something in them, from 11 in the thinnest to 37 in the fullest, by my count.

One thing about the colours: power stations in West Germany are tagged NATO and those in the East Pact. They're civil plants, so that's the side of the border and not who runs them.

WHAT YOU CAN HIT
There are 505 models in the world: towers, chimneys, reactors, turbine halls, runway sections, control towers, hangars. 111 of them count as obstacles, meaning anything over 25 m, and hitting one is a crash. The Relyef sees them, because it looks at the top of anything within 200 m of the profile ahead. That's the node's one change to flight.

I tried to break that. All 111 obstacles, from 3 headings, dead on and 120 and 240 m to the side, at 850 and 1,190 km/h, soft and hard setting, from 200 m: 3,996 flights on the bench, with the defence taken out of the data. None hit anything. Whenever one passed over an obstacle, the lowest clearance above its top was 200 m.

The ground was closer. On 48 of those flights it took the aircraft under 150 m, and on 10 of them under 100 m, the worst at 60 m. The worst are all on one heading near Grohnde. I traced two: it's the first seconds after engaging, 200 m up with a ridge right ahead. At 1,190 km/h on soft, 61 m after 3.6 s. Under 100 m the automatic pull-up took over, and 3.6 s later it left the aircraft on height hold with the Relyef off. That's what it's meant to do, and it's worth knowing that it switches the Relyef off.

The test's case is Staudinger, whose chimney is the tallest thing there. Flying at it at 120 m with no Relyef, you crash. Flying over it on the Relyef at 200 m, you cross at 474 m above the ground on the hard setting. I ran it on soft and got 466 m. The third image is that soft run, and you can see it starting early. By the code, height hold and manual flight don't look at any of this, and neither does TERRA.

172 automated tests, all passing, 2 new. The test pilot's fingerprint didn't change: 94BFBC936D9BF817, 25,479 steps, partial, grade 3, a 344,800-byte tape. There's nothing on its route to hit. The catalogue does go into the data fingerprint now, because obstacles decide the flight, so the 0.17.0 tape reads as other data, same flight, and it's faithful. In the build notes the drawing didn't measurably change, about 43 ms a frame both ways on a loaded machine. I didn't re-measure that.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand yet. Everything here comes from tests, snapshots and scripted runs.
- 31 entries are B, and five power stations are marked for review. Most plant layouts and most runway directions are estimates.
- An M on some airfield names may be generous. The position is measured, but the name attached to it can rest on less.
- The catalogue hasn't been reviewed by anyone who knows these places. I'd welcome corrections, with sources.
- Places are only on F3 and the briefing map. PIAN and CART don't have them.
- Names now skip when they'd collide, but radar names aren't part of that yet. They're still on top of each other in the first image, and a name can get cut off at the sheet's edge, like Lipsia there.
- Civil plants have no populations, no lights at night, no steam plumes, and no damage. They aren't targets. Bases have no parts to hit and no one on them yet. All of that is later batches.
- By the code, a chimney doesn't block a radar's view or a bomb. It only stops you.
- Everything rests on the same estimates as before, and the Relyef's numbers are still estimates.
- The test pilot still scores a 3. I still can't show you a 5.
Next up (proposal): the next batches of the catalogue, with bases, radars, SAMs and vehicles for all sides.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #maps #history #devlog
