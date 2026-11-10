PRIZRAK — node 22: the map you plan on, and the symbols nobody could show me

Version 0.22.0.

The briefing map now tries to read like a Soviet staff sheet: simplified from far away, with hill shading, spot heights, mountain and river names, motorways, railways, tactical symbols, a legend that switches things off, and a pencil. The same background sits under F3. This one's mostly about sources, because the symbols I wanted most don't have a good one.

Images, drawn by the engine in 256 indexed colours and enlarged three times:
- istantanee/nodo22_segni_legenda_v0220.png: the work map at ×4 with four numbered pencil marks in magenta, and the legend, where every row is a click.
- istantanee/nodo22_teatro_v0220.png: the same map at the whole theatre, simplified.

THE HIGHLIGHT: WHAT WASN'T FOUND
I looked for a 1980s Soviet manual with the symbols for airfields, SAM sites and radars, and didn't find one. The closest, TM 30-547 Soviet Military Symbols (US Army, 1958), exists, but I found no readable copy online. So:
- Colours are grade A: ours red, our missiles and air defence black, the enemy blue.
- Airfield, factory, radio mast and storage tank come from TM 30-548, Soviet Topographic Map Symbols, 1958.
- Rank flags, the radar's half circle and the SAM's arrow come from a guide to Russian army maps of today, so flags are M at best, and radar and SAM are estimates.
- Nuclear plant, ground missile, training area and post are my own drawings.

If you've got TM 30-547 or a real sheet showing these, that's the most useful thing you could send me.

Hill shading and the paper-coloured outline on labels aren't on real sheets. They're there so it can be read at 640×480, and filters turn the shading off.

THE ROADS, AND WHERE THE 1986 FILTER IS WRONG
399 motorway lines, 5,536 railway lines and 332 river lines, from today's OpenStreetMap, removing what's known to be newer. High-speed lines go. Motorways are kept by number, from a list written from memory, and only the A66 was verified.

I checked four numbers against the opening lists on German Wikipedia, and all four have stretches on this map that weren't there in 1986:
- A6 east of Amberg-Ost, which was its eastern end until 2008. Here it runs to the theatre's edge.
- A63 from Freimersheim to Kaiserslautern, 1989 to 2004.
- A70 from Knetzgau to Bamberg-Hafen, 1987 and 1991.
- A93 north of Falkenberg, apart from short bypasses.

Four tried and four wrong, so assume there are more. Railways closed after 1986 are missing, and there are no ordinary trunk roads.

LEGEND AND PENCIL
16 filter rows, for the briefing and debriefing but not F3. The pencil does cross, circle, triangle and stroke, numbered, and a tap erases. No text, no marks in flight, none in the replay, and none of it touches the simulation. On F3 the marks are thin, in the labels' ink and without numbers, and I had to diff two frames to find mine.

The sheet is rebuilt only when the view or a background filter changes: 30 to 70 ms in the briefing and up to 132 ms on F3, as measured by the project on a busy machine. I got up to 105 and 172 ms at a load near 50. After that the screen costs 1 to 2 ms.

181 automated tests, all passing. Test pilot's fingerprint unchanged: 94BFBC936D9BF817.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand.
- Many symbol shapes are estimates.
- The 1986 motorway filter is wrong in all four places I checked.
- Pencil marks are nearly invisible on F3.
Next up: real targeting.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Motorways, railways and large rivers: © OpenStreetMap contributors, under the Open Database License (ODbL); the game's network file is a derived database under the same licence.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #maps #cartography #OpenStreetMap #devlog
