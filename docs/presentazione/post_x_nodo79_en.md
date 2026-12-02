PRIZRAK — node 79: the cannon, and a sight that flies the game's own shell

Version 0.79.0.

The seventh node of the weapons programme: the Prizrak's internal 30 mm cannon, the GSh-301. Like every weapon in the game it's a game simulation model. A few values come from public sources. Many are declared estimates, and the shells fly with the same ballistic engine as the bombs. The numbers are the project's, from its handover and README. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours and saved at twice the size, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_079=<folder> prove -tc="cannone*"`, and I cropped the first two to the HUD:
- istantanee/nodo79_croce_mobile_v0790.png: air attack with the cannon, a target locked by the IRST. The moving cross with its range arc, "Л 705" above it (705 m, from the IRST's laser), and "SPORTELLO APERTO": the cannon door is open.
- istantanee/nodo79_marca_terra_v0790.png: the cannon against the ground, in a dive: the ground mark, "Л 1671" from the turret's laser, and ПР, firing allowed.
- istantanee/nodo79_pausa_arma_v0790.png: the whole cockpit just after a burst of 15 in АВТ. The HUD says "ПАУЗА", the automatic pause, and logs the burst. The ARMA page on the right shows the cannon: 87 of 150 rounds, high-explosive shells, mode АВТ 3/4, door on AUTO, barrel heat 26, water 0.49 l.

THE HIGHLIGHT: AIMING WITH THE SHELL ITSELF
The sight doesn't use a table. It flies the game's own shell, with the bombs' ballistic engine, through the air as the computer measures it, out to a distance. The HUD always writes where that distance comes from: the IRST's laser, the turret's laser, height and pitch, a fixed base, or nothing. Then it shows the matching symbol: a moving cross with a range arc, the дорожка (a line of where the shells will be), a ground mark, or a fixed grid. The moving cross knows the Prizrak's own motion, not the target's. Behind a target in the same turn it's right, and on a target crossing you lead by eye. That's a deliberate limit.

THE GUN
- Three modes: ОТСЕЧКА cuts the burst at 15 rounds (the user's choice), АВТ fires as long as you hold, up to three quarters of the belt, and УЧЕБ., the training mode, fires 7. The rate is 1,500 rounds a minute, with at least 3 s between bursts. The rate, the 0.7 l of water and the 3 s come from sources.
- The barrel heats. Water cools it, the computer stops the gun for a few seconds when it's too hot, and a barrel run hot wears out. With the computer off or failed, АВТ goes on as long as you hold, and a very hot barrel can fire on its own. Misfires and a jammed belt can happen, all drawn from the sortie's seed.
- The shells are real objects in the world. They hit ground, water, roofs, walls, vehicles, site elements and aircraft, with node 74's effects for the explosive ones. Unexploded rounds and fragments stay in the theatre and count as evidence, but only if someone has a reason to look.
- The door has drag and can fail: stuck shut, stuck open, slow, iced. Recoil costs about 0.37 m/s in a burst, measured against an identical flight that doesn't fire.
- The muzzle flash and the noise can be seen and heard. At night a burst can be seen from far off, and a burst heard puts the defence on alert.
- One trigger on joystick and gamepad, as on the MiG-29's stick, for the cannon and the bombs alike.

By the notes all 615 tests pass, 27 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it never arms the cannon or touches the trigger. Every reference tape replays faithfully, and the replay tape format needed no new bit.

CORRECTIONS
- My node 75 post said the GSh-301 cannon was node 76. It's this one.

WHERE WE ARE, HONESTLY
- Three web searches, for the burst's dispersion, how fast it reaches full rate, and the open door's drag, found no numbers. Those stay estimates, with most of the heat, wear, failure and effect values.
- The HUD in cannon mode is crowded. In the third image the large ВПУ sits on the heading arc's marks, and the handover asks for the layout to be reviewed with the user.
- The fighters that react have no damage model yet, so hits are counted, not fatal. That's for the AI node. A tank hit on an external part can end up as a wreck, a question for node 74's engine.
- Wear and water reset at every take-off. The shot sound is a placeholder.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Cannon: public sources named in the project's research files 29 and 33, each value with its confidence grade or marked ESTIMATE. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #ballistics #determinism #devlog
