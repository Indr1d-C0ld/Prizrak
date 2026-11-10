PRIZRAK — node 36: the weather arrives, and the batteries get eyes

Version 0.36.0.

Until now the sky was always clear. Now six weather regimes follow one another, and clouds stop the turret and the laser. Each battery also has someone watching the sky, so a radar-quiet aircraft can still simply be seen. The numbers here are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, each from two frames of the project's own bench run before the tag, with weather and aircraft placed by hand:
- istantanee/nodo36_nubi_nebbia_v0360.png: left, broken cloud after a front, by day. Right, fog lying in the valleys with the hills standing out of it.
- istantanee/nodo36_tv_ir_v0360.png: two separate moments on the turret. Left, the TV marked NUBE ("cloud"), with the point held in memory. Right, the thermal channel from lower down, with no cloud in the way.

THE HIGHLIGHT: THE WEATHER
Clear, low stratus, pre-frontal, warm sector, cold front and post-frontal follow in a cycle of 5 to 6 days, with random durations, tuned to October hours at Fulda from ERA5:
- Low cloud of 5/8 or more: ERA5 47%, game 50%.
- Clear, under 2/8: ERA5 15%, game 9%.
- Rain: ERA5 15%, game 21%.
- Fog: ERA5 7%, game 6%.

So clear sky and rain are still off: the game has less clear sky and more rain than the real thing. Only October is tuned. The weather depends only on day and hour, so a tape replays with its own sky.

The briefing gives a forecast like PREV. 7/8 BASE 350 VIS 6 VENTO 3, and it can be wrong as a 1986 forecast could: the base is off by a class one time in five, the visibility one in four.

The generator wasn't picked to give a nice 17 October. With the file's seed that day comes out clear, so the eclipse is visible. The weather worsens from the 18th. Porta aperta keeps its fixed sky by choice.

WHAT CLOUD DOES
- A cloud on the line of sight stops the turret and laser, thermal included. The image says NUBE, the point goes to memory for 8 s, and the laser doesn't get through. Fly under the layer and you can see, but closer and faster.
- Overcast cuts Sun and Moon to a quarter at 8/8 and halves starlight, so TV and low light suffer.
- In rain the thermal contrast almost vanishes, and overcast keeps it small all day.
- Fog forms on clear, windless nights, from after 01:00 until mid-morning.

THE EYES
Each battery now watches the sky once a second, by Andrews' model: how big you look, how far away, the visibility, the light on your aircraft. If you're seen, the battery goes on alert and the control centre knows where you are, even without radar. You only learn of it in the debriefing.

By day at 1.5 km you're seen in under a minute, and in the dark at 3 km you aren't. At night the afterburner shows from far away. Flares now work against you too. Cloud and terrain hide you. The aircraft's areas and the observers' constants are estimates. Columns don't look yet.

SMALLER THINGS
- A flash in the low-light channel blinds it for half a second and leaves a mark on the tube for 15 s, 6 s after a flare. It changes only the picture, not the tracking.
- The thermal channel gets white-hot and black-hot.
- The red lamp is now a real knob on the left console, 0 to 3, leaving 60%, 40% or 25% of the light outside.

The test pilot's fingerprint hasn't moved, because Porta aperta's sky is fixed and its eyes spot it only after the radars have, at 11:23:03. By my count there are 234 tests in the tree. I didn't run them.

WHERE WE ARE, HONESTLY
- No mission with real weather has been flown from start to finish. The weather makes the other five missions harder in a way no flight has tested.
- The lamp knob, the tube mark and the polarity haven't been tried by hand.
- Fronts have no geography, so one state covers the whole theatre, and a regime changes all at once.
- Wind doesn't move the aircraft or the bombs. That waits for the loadout work.
- No icing, contrails, rain on the radars, haze weakening the laser or thunderstorm cells.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #weather #devlog
