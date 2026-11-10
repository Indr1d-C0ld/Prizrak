PRIZRAK — nodes 65 and 66: edges without stairs, a map to print, and who comes looking when you fall

Version 0.66.0.

One tag again: the image (65), a printable map, and then runways, runway lights, ditching and the search after a crash (66). Music and the quick game, nodes 63 and 64, are still ahead. The numbers are the project's, from its build notes and manual, and many are estimates. I didn't re-measure them. The commit lists what nobody has checked: the sounds by ear, hand flying, a whole mission through to the score, the filters in a real window and the map on real paper.

Two images:
- istantanee/nodo65_bordi_v0660.png: bench crops of one frame the engine drew in 256 indexed colours. Left, the bare pixels. Right, BORDI LISCI. Look at the wing's edge, and at the defect described below.
- istantanee/nodo65_carta_v0660.png: the single-sheet map, rendered from the PDF in the tag, with the Italian text as it is.

THE HIGHLIGHT: THE STAIRS ARE GONE, THE 640×480 STAYS
Smooth edges are now the default. The game still draws 640×480 in its palette and its simulation doesn't change. Between the canvas and the screen, a filter looks at each step between two rows or columns of pixels. If the border carries on one pixel up or down at both ends, the true line runs through the middle of the step, and it's redrawn at a higher resolution. A rectangle's corner doesn't carry on, so it stays sharp. Thin details like a far-off cable that shows in pieces stay in pieces, because there's nothing to rebuild.

The project's measure is how far the border sits from the true line, in canvas pixels, bare against smooth:
- Slope 0.05: 0.29 to 0.01.
- Slope 0.53: 0.32 to 0.14.
- Slope 1.07: 0.39 to 0.25. Near 45 degrees it gains least.
- Slope 2.61: 0.31 to 0.08.

MMPX and FXAA were tried and dropped, because they leave the long steps. ANNI 90 brings the bare pixels back. About 2 ms a frame on the development machine.

A new IMMAGINE options tab has tubes of the period: VGA and SVGA monitors, cable TV, aerial TV with snow, green and amber phosphor. Twelve settings can be adjusted by hand, from scanlines and mask to curvature and instability. A tube costs 7 to 9 ms at a 2× window. None of it touches flight, score or tapes.

A DEFECT IN THIS VERSION
The notes say dither dots are left out of the smoothing, and the manual says the dither stays as it was. In my image they don't all stay: in the forest and on the fields the dither gets faint diagonal lines, a pattern of crosses and diamonds. I ran that bench frame through the filter of the final copy and it came out identical, so it's in 0.66.0, at least at this zoom. I've told the project.

THE MAP
extra/carta holds the whole theatre, with the game's data, symbols and lettering: an A0 sheet at 1:500,000, six A3 sheets to join, and a single A3 at about 1:1,330,000 for your knee. All have the legend, the 43 runways with heading and length, and the radio channels. Red is ours and blue is NATO. It doesn't show mission routes, and the briefing has the last word on threats. Many positions come from open sources and others are estimates. It has been checked on screen, not printed.

RUNWAYS AND LIGHTS
All 43 runways are now levelled: flat across, at most 1% along the axis. At night: white edges every 60 m, green threshold ahead, red at the far end, 900 m of approach lights with two bars. In wartime the alarm turns them off. The Sosna doesn't exist, so it stays dark until you switch on the guidance within 40 km.

This moved the test pilot's fingerprint for the first time in a long while: DB65FD3DABE0FE2B is now 544F89B58F72AB35, with the same 25,479 steps. The terrain changed, so this is expected. Tapes from before 0.66 replay on the old terrain.

DITCHING
A last resort, gear up, nose high, a little under 300 km/h, on a lake or a wide river. The banks are a crash.
- Nose above 5 degrees, descent under 3 m/s, wings level: 3 to 5 g, you skip and stop in 100 to 200 m. The project's run: 18 t at 270 km/h and 1.9 m/s, 160 m.
- Nose under 5 degrees or descent over 3 m/s: 8 to 12 g, a ruined structure and often an injured pilot.
- Nose under 2 degrees, descent over 5 m/s, roll over 10 degrees or gear out: it breaks up.

The engines stop at once and it floats for 15 to 60 s. Either way the aircraft is lost and the mission failed.

WHO COMES
The debriefing now tells who arrived and when: first witness, soldiers, whoever found you. From 5 minutes in a city by day to an hour in a forest by night, and an hour to a day for the pilot. Past the border with the radio on they find you in a third of the time, and not only your own side. On our side a Mi-8 picks you up in 1 to 6 hours. Past the border and unhurt, you can try walking back at night at 2 km/h, and if you get there first it's one chance in two. For two days helicopters circle the spot, UH-1 or Mi-8, and command's news mentions them. All of these times are estimates.

CORRECTIONS TO MY LAST POST
- Only the Sosna levelled, no runway lights, no ditching, nobody looking for you: all done, although the search helicopters are only there to look at. They aren't on any radar.
- The sounds now come from the Freesound originals, all CC0, as the owner asked. Still not heard in flight.
- The two defects I reported are fixed: FINE DELLA MISSIONE and PARTENZA have their own MISSIONE section, and the oxygen tooltips tell the truth.

By the project's notes all 440 tests pass, and tapes from 0.54, 0.58.1, 0.59, 0.62 and 0.66 stay faithful.

WHERE WE ARE, HONESTLY
- Still no landing or ditching with a real stick.
- A wreck in the living world has searchers, but no mission lets you deal with your own wreck.
- My effects volume question still has no note behind it.
- Loadout and release are still on hold.
- Next: music, then quick game and editor.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits and landing: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds; the real-world data and the sounds are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #CRT #cartography #aviation #devlog
