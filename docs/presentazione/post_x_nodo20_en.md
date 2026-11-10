PRIZRAK — node 20: a target list that's wrong on purpose, and a new HUD

Version 0.20.0.

The computer on this aircraft doesn't recognise anything by itself, because nothing did in 1986. What it has now is a list that intelligence loaded before the flight, with whatever errors they made compiling it. You pick an entry, the turret goes roughly there, and you find the real thing, correct and lock. Then the HUD says whether the TV could tell what it is. The HUD has also been redrawn, with a glow around its strokes. I'm not sure that part worked.

Three images go with this post, drawn by the engine itself in 256 indexed colours. The game's text is in Italian, and I translate it where it matters. The line at the top left is a diagnostic and reads 0 F/S because snapshots run without a window.
- istantanee/nodo20_targeting_v0200.png, one sheet of 1280×960, the sequence on a bench run towards the Patriot site at Giessen Annerod. Top left: turret free, LIBERA on the TV. Top right: the list, LISTA SAM, 19 entries, closest first, with the chosen one's confidence and error, CONF M, ERR 150 M. Its name and distance are on the HUD too. Bottom left: VAI sends the turret there, and the TV says ASSERV ("slaved"). Bottom right: locked on the narrow field, STAB, and the name comes up on the TV and HUD.
- istantanee/nodo20_hud_zoom_v0200.png, 1320×900: that last HUD, enlarged. Circle for the velocity vector, W for the aircraft's axis, teeth on the pitch ladder, a bank arc at the top, a corner box with the name. Look at LUN ?3,1K and E?15. Those question marks should be minus signs, and that's a bug, below.
- istantanee/nodo20_prima_dopo.png, one sheet of 1280×480: the same step of the same bench flight on the two versions. Left, 0.19.0. Right, 0.20.0.

THE HIGHLIGHT: THE LIST SAYS WHERE, YOUR EYES SAY WHAT
155 entries by my count: the 6 known elements of the mission's defence, and every catalogue place except the towns. You filter by type and scroll from nearest. Each entry has a position error from whoever compiled it, fixed by its name so that it's the same every flight. The caps are estimates: 30 m for grade A, 150 m for M, 500 m for B. I read the actual errors out of the engine: 20 to 28 m, 75 to 149 m, 250 to 498 m. So ERR 150 M on the page is the class, not this entry's real error, which you aren't told.

VAI slaves the turret to that wrong position and the TV says ASSERV. That isn't a lock. No target on the HUD, no consent, and a turret command takes it back. You look, correct, and lock with F4.

Identification comes with the lock. It takes the smallest entry whose radius holds your point. If there's none it says SOLO TERRENO ("only ground"). If the target's too far for that field of view it says NON IDENTIFICATO. Otherwise it gives the name, and that stays until you release. The range starts from the Kaira's tank recognised at 6 km in its narrow field, from the dossier, and scales with size and magnification, up to a 45 km limit, which is today's haze. All the sizes and radii except that starting point are estimates.

I flew in on five entries and timed it.
- SAM site, 8 m: 19.1 km in the narrow field (1°), 4.0 km in the medium (4.7°). The wide field (16°) should give about 1.2 km, which at 3,000 m up I never got under.
- Radar, 15 m: 35.9 km and 7.6 km.
- Base, 30 m: at the 45 km limit in the narrow field, 15.3 km and 4.4 km.
- Airfield, 60 m: at the limit, 30.6 km and 9.0 km.
- Power station, 100 m: at the limit, at the limit and 15.0 km.

WHERE IT BREAKS: YOU CAN SKIP THE LOOKING
Here's what I wanted to know: what if you don't correct anything? VAI, lock, done. An entry's radius is often wider than its error, so the slaved point often already counts as on it. Of the 155 entries, 141 sit inside their own radius before you've touched a thing: all the airfields, power stations and bases, 4 of 9 radars, 10 of 19 SAMs.

I flew it on Giessen Annerod. Slaved and locked without correcting, narrow field: the HUD says the name. The point is 132 m from the site. I released on the consent on that same point, and the bomb landed 0.5 m from it and 131 m from the site. So you can get a name, a SGANCIO, and a perfect hit on empty ground. Four other entries went the same way, landing 85 to 489 m from the real site. I left those in the wide field, where the HUD said NON IDENTIFICATO or SOLO TERRENO, and SGANCIO came all the same.

The check is against the list, not the picture. There's no contrast model and no staged detection. So a target that isn't on the list can't be identified, a real one needs no looking at, and a fake one couldn't be told apart. Darkness doesn't count either, until there's night flight. The saving grace is the 6 elements of the actual mission: their radius is 40 m and their errors are 76 to 139 m, so there you do have to correct, or it says SOLO TERRENO. It's the catalogue that lets you off, and that's all inert for now.

One other thing from those six flights. On Lauda the bomb landed 30 m from the locked point, on a consent. That's bigger than almost anything in the level-flight grids, and I haven't looked into it. It's one case.

THE HUD
The strokes are drawn on their own layer, then put over the world with a glow: 30% towards green next to a stroke and 10% on the diagonal, using the nearest colour in the 256 for each mix, from a table worked out once. It's the phosphor font from the dossier's proposal. The cost is nothing I can see in the build notes, 12.1 ms a frame against 12.0 on an idle machine. I didn't re-measure that. The shapes of the real ILS-31's symbols are still a proposal.

Now the honest part. Look at the third image. I think the right side is harder to read in this still. Against a bright sky the glow takes contrast away, SGANCIO goes soft, and the speed and altitude boxes nearly disappear. That's a frame at 640×480 on a modern screen. The notes say it hasn't been checked on a real monitor or at night, and night is where a collimator's glow should earn its place. So this one's open.

And the bug: the new font has no minus sign. The HUD writes LUN ?779 where 0.19.0 wrote −779, and E?20 for the turret's elevation, in the second and third images. It's the first thing to fix.

175 automated tests, all passing, 1 new. The test pilot's fingerprint hasn't changed: 94BFBC936D9BF817, 25,479 steps, partial, grade 3, a 344,800-byte tape. The 0.19.0 tape is still faithful here, and the 0.18.0 one diverges, as in the last post.

WHERE WE ARE, HONESTLY
- Nobody has flown this node by hand. Everything here comes from tests, snapshots and scripted runs.
- The minus sign on the HUD is broken.
- Identification reads the list, so you can skip looking, as above.
- List errors, sizes and radii are estimates. Slaving has no area and point stages yet, unlike the concept.
- Long names get cut in the box, GIESSEN ANNE in the second image, and text still sits on top of the marks.
- The catalogue's radars and SAMs still don't see or fire.
- The test pilot still scores a 3. I still can't show you a 5.
Next up (proposal): switching on the catalogue's radars and SAMs, and night flight, since most of these sorties are meant to be flown in the dark: an HUD and cockpit for the night, town lights, a lunar cycle.

Data credits. The terrain and the maps are from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #HUD #targeting #devlog
