PRIZRAK — node 55: it's peacetime now, so every raid has to be deniable

Version 0.55.0.

The world starts at peace. Five of the six missions are now actions you have to be able to deny, and open war is what you get if you fail. The radio also gains a direction finder. The numbers are the project's, from its build notes and manual. The thresholds, weights and ranges are estimates or game proposals. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench shortly before the final build, with the Italian text as it is:
- istantanee/nodo55_pace_v0550.png: two screens stacked. On top, a new order for Waldheide, opening "In pace" (in peace): after the 1985 fire another accident would be believed, and "si nega tutto" (everything is denied). Below, a debriefing page with a scene frozen at a hit. Its clock runs from 11:20, the start time of "Porta aperta", so it isn't the flight ordered above.
- istantanee/nodo55_goniometro_v0550.png: three HUD frames near Frankfurt. A bearing mark on the tower, a frame on AIR FRANCE 778, and an arrow at the edge when the speaker is off the glass.

THE HIGHLIGHT: WAR IS NOW SOMETHING YOU CAUSE
In peacetime:
- Hawk batteries still track you and lock on, but nobody launches over a track. After the first bomb and 20 s, the alarm goes round and they fire.
- Eastern SAMs fire only once a fighter has fired.
- Civil and military traffic flies on every sortie, cities and runways stay lit, and beacons tell the truth.
- Evidence costs grade points: suspected −1, attributed −2, crisis −3.

Each sortie leaves tension, and the briefing shows where it stands: calm, some questions, alert, crisis. At 4.0 it's war. The flight that got you there gets grade 1, the teleprinter says so, and every order becomes open war until you restart. For scale, a bombing with fragments found is worth about 1, and leaving wreckage about 2. Tension halves in about ten days, but only hours pass between sorties.

"Porta aperta" stays as the "if everything blows up" scenario. Fly it and the theatre stays at war: blackout, empty roads, a closed sky, and enemy beacons silent or lying. The campaign still can't be won, only lost.

A DIRECTION FINDER ON THE R-862
It tells you where a voice comes from, with no height or distance, to within ±8 degrees, or double that if the voice is dirty. It doesn't emit. While someone talks and for 3 s after, there's a mark on the HUD with the name, or an arrow at the edge when they're off the glass. A dirty voice shows "?" instead of the name, and two people talking at once show nothing.

If the speaker is close enough to see by looking there, a frame sits on the real aircraft. By day that's up to 25 km for a civil one and 12 for a military one. At night it's 30 km for a civil aircraft's lights and 1.5 km for a dark military one, and never beyond the current visibility. It's on the NAV page, RAD, in the GON field: off, bearing only, or with the frame. No source says the R-862 had this. It's a project choice, like the way it's shown.

THE OWNER'S WORD
Four open choices are now confirmed: the Soviet defence doesn't know about you and shoots, the R-862 hears the civil band, the headset is Italian apart from NATO brevity such as BOGEY and ANGELS, and all missions but one are peacetime.

CORRECTIONS TO MY LAST POST
- All six missions being open war, the sky closing after the first sortie, and evidence costing nothing: none of that holds any more, except inside "Porta aperta" or after you've caused a war.
- I said a debriefing scene shows the world as it stood at the end of the flight. Now it's taken at the moment of the event, with the site as it was then, always in daylight so you can read it.
- My node 52 and 53 posts called the radio and "your own side shoots" unconfirmed. They're confirmed now, though still with no source for the radio.

Tapes up to 0.54 replay as open war and stay faithful. The test pilot's fingerprint hasn't moved, DB65FD3DABE0FE2B with 25,479 steps, but that doesn't cover the new rule: hold-fire is set only by the mission scene, and a test flight on its own fires as before. The direction finder is outside the fingerprint too. By my count there are 355 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- The manual's difficulty figures date from when every mission was at war. Peacetime is only partly rechecked: "Occhio spento" with the test pilot ends failed, grade 2, and on "Cintura nord" and Waldheide the flight is still going after 15 minutes, with no known ending. Reaching the target should be easier and getting out worse, but nobody has measured that yet.
- Peacetime missions are still raids. There are none for reconnaissance or photography alone.
- The agreed corridor is in the engine, and no mission uses it yet.
- The SAM missile still has no trajectory, a Hawk still can't lock onto the wrong aircraft, and a live pilot only arrives with ejection.
- The notes point to automated tests and bench images, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radio #aviation #devlog
