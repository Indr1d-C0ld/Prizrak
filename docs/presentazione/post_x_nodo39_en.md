PRIZRAK — node 39: wind, storms, ice, contrails, and a weather radar that gives you away

Version 0.39.0.

The weather from node 36 now has teeth. Wind moves the aircraft, thunderstorms exist, ice forms, you leave contrails, rain weakens enemy radars and haze weakens your laser. There's also a new device: a weather radar, and it's the least stealthy thing on board. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, from the project's bench run before the tag:
- istantanee/nodo39_radar_meteo_v0390.png: the new MET page in METEO mode at 50 km, tilt +2.0, with two cells on the screen. IZL means it's transmitting.

THE HIGHLIGHT: THE GROZA
It's modelled on the Soviet Groza family, X band, and it can fail and has its own switch. Modes: GOTOV (ready, not transmitting), METEO, RID (3 kW instead of 9), KONTUR, ZEMLIA (ground map) and SNOS (drift). Scales run from 30 to 250 km, with tilt of ±15° and a sector of ±45° or ±20°.

To read it, you get three greens from weak to strong. In KONTUR the strongest core turns black with a bright edge, a hole. Black with no edge is shadow: the beam doesn't get past a strong cell, so there may be another behind it. That isn't clear air, and a test checks it.

The catch: at 9 kW a listener in the main lobe hears you from hundreds of kilometres, as the beam sweeps. It stays off until you press MOD.

The weak point: no source the project read puts a Groza on a tactical attack aircraft, so here it's plausible fiction. Soviet sources don't give dBZ thresholds either, so those are estimates.

THE REST OF THE WEATHER
- Wind: it grows with height up to a jet at 10.5 km (25 m/s, October median at Meiningen) and veers 30°. The autopilot crabs to hold its track, the HUD velocity vector shows your path over the ground, and the NAV page reads VENTO 240/12 while the Doppler works.
- Thunderstorms: they're born in cold fronts, more in summer, and live 30 to 60 minutes. Inside you get strong turbulence and 600 m of visibility, and the turret and laser stop. Lightning shows from far off and disturbs the low-light channel at night.
- Ice: it forms in cloud between 0 and −20 °C, but friction warms the surface 24 K at 850 km/h, so it's a problem for slow flyers. It only adds drag. Its effect on absorbent coatings isn't known, so the signature doesn't change.
- Contrails: by Schmidt-Appleman, usually above 8 to 9 km in October. You can't see yours. From the ground they're seen from tens of kilometres, but not without a Moon. You learn of it in the debriefing.
- Rain on radars: by ITU-R P.838. In X band, which the HAWK illuminators use, a storm blinds them beyond the cell, while S band doesn't notice. So you can fly behind a cell.
- Haze on the laser: by Kim's law, there and back. With 3 km of visibility it reaches a few thousand metres, with 10 km about twelve. Past that the image says FOSCHIA. The 2% threshold is an estimate.

By the project's notes, all 251 tests pass and the test pilot's fingerprint hasn't moved, because Porta aperta stays in still air.

WHERE WE ARE, HONESTLY
- The big limit: bombs don't feel the wind, and the release logic doesn't know about it. So in a strong wind an unguided bomb misses, and by a lot, while the laser-guided KAB corrects. It waits for the loadout and release work, which stays on hold.
- Nobody has tried any of this by hand.
- No hail, snow or misting, and rain makes no echo on enemy radars.
- Ice doesn't touch engines or probes.
- Fronts still have no geography, and a change of regime happens all at once.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #weather #avionics #radar #devlog
