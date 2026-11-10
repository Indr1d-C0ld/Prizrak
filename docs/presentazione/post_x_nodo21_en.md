PRIZRAK — node 21: more batteries than the test pilot can survive

Version 0.21.0.

Until now there was one live SAM battery in a theatre that had plenty. The engine can now run several, and a mission chooses whether to switch on the neighbours. With them on, the test pilot dies every time. So in our one mission they stay off, by the commissioner's decision. East Germany also joins the map, and the release consent learns to fly the Relyef's profile.

Images, drawn by the engine in 256 indexed colours:
- istantanee/nodo21_altri_siti_v0210.png: one flight with every site on. Left, the replay at 11:23:22, with missiles in the air from three batteries. Right, its debriefing: bomb in at 1 m, then ABBATTUTO ("shot down"), grade 1.
- istantanee/nodo21_relyef_1000_600_v0210.png: the same bench run on the Relyef, 1.5 km before the same point. Left, 1,000 m: SGANCIO ("release"). Right, 600 m: TORRETTA NON TIENE: CABRA ("turret can't hold: pull up").

THE HIGHLIGHT: EVERY BATTERY FOR ITSELF
Each battery has its own state, timers, illuminator and one missile at a time, so three batteries are three missiles together. Added: I-HAWKs at Wildflecken, Schweinfurt, Kitzingen and Flechtdorf, and the TPS-43E at Mehlingen, 22 radars against 5. They load only if a mission says altri_siti = true. They don't share targets, because the control centre doesn't exist yet. Past 60 km a battery won't illuminate, and that number's an estimate.

The same scripted pilot on the same route, at different heights:
- 40 to 500 m: it releases, the bomb goes in within 1 m, and it's shot down 207 to 304 s in.
- 1,000 to 3,000 m: shot down at 150 to 172 s, before it releases.
- 5,000 m: it crashed by itself at 220 s, and I didn't look into why.

That's one script on one route, and nobody has tried another. With the neighbours off the flight hasn't changed: fingerprint 94BFBC936D9BF817, grade 3.

THE CONSENT ON THE RELYEF
In the node 16 post, 68 of 70 consents at 600 m on the Relyef were false, by up to 412 m. The prediction now flies the Relyef's profile, terrain only, and refuses when it loses the line of sight, because the real laser stays on and the spot walks away with the bomb behind it.

On the project's grid I reran: nothing at 300 or 600 m, 38 consents at 800 m, and hundreds each from 1,000 to 3,000 m. Every bomb that landed was within 0.9 m. On 6 other points of my own: none at 700 or 800 m, 1,202 from 900 to 2,500 m, also within 0.9 m. So the Relyef can't release below 800 m now. That's a real loss, and I think it's the honest price.

In level flight the project has 14 false consents, by up to 2,151 m, all on one point inside the battery's reach. I retried all 14. Each time the release comes first, then a Hawk bursts nearby and the shrapnel jams the bay open, which blocks the laser. No consent could foresee that.

The manual's big grids came back unchanged, for example 2,304 consents with 5 false, worst 6.6 m, in straight flight.

THE GDR
16 new entries for Military District III and the 51st air-defence brigade, 10 graded M and 6 B, making 265 in the catalogue. All inert. Only Seeberg has models: six S-75 ramps and a Fan Song, in estimated shapes on a layout borrowed from another site. Its name is the 1988 number. In 1986 it was FRA 513.

One side effect: the four neighbouring batteries lost their catalogue models so they aren't drawn twice. With the neighbours off, they're a symbol on the map and nothing on the ground.

178 automated tests, all passing.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand.
- With the neighbours on, I've shown one script dying. Whether the fight's winnable, I can't tell you.
- Names with an ordinal, like 39ª, show on F3 as 39?, because that font has no ª.
- The replay's strip labels pile up with 22 radars.
Next up: node 22, the briefing map.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radar #SAM #devlog
