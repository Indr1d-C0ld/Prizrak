PRIZRAK — node 76: one chain from seeing to releasing, and the wind the computer thinks there is

Version 0.76.0.

The fourth node of the weapons programme, and the one that ties the cockpit together. Until now the turret was the only way to point at anything, and only the KAB-500L could be released armed. Now there's one designation chain for every sensor, real HUD modes with a cursor, a real ARMA page, a station selector, a two-stage trigger, and armed release of free-fall and retarded bombs. The weapons are game simulation models. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours, with the Italian and Russian text as it is, from a 0.76.0 build:
- istantanee/nodo76_arma_3x_v0760.png, from the project: the new ARMA page on the right-hand screen, enlarged ×3 without smoothing. It shows the four stations B1, B2, L and CAN with their state, the KAB-500L, one at a time, the turret's range at 12.4 km, the height, a 6.3-second fall, and the wind the computer has measured, 273° at 7 m/s. Below are the soft keys ВЗР (live or safe), ОТС (cannon cut-off), ВПУ (cannon ready) and ЗЕМ (air-to-ground). Taken with `prizrak --istantanea-missione <file> 150 --pagine 0,1`, then cropped.
- istantanee/nodo76_hud_2x_v0761.png, from the project: the HUD 140 s into "Porta aperta", enlarged ×2, in the new mode ATT-ZEM, ground attack. The mode line, "ATT-ZEM KAB-500L ×1", sits below the heading tape. It's from 0.76.1, a drawing-only correction made right after this node. Taken with `prizrak --istantanea-missione <file> 140`, then cropped.
- istantanee/nodo76_debriefing_v0760.png: the test pilot's debriefing, now with wind on "Porta aperta": 7 min 59 s, the bomb at 0 m, PARTIAL, grade 3. Taken with `prizrak --istantanea-debriefing <file>`.

THE HIGHLIGHT: ONE CHAIN, ONE TARGET
Every sensor now feeds the same kind of track: searching, tracking, locked, memory, lost. There's only ever one designated target. A handover goes only between sensors that can see the same kind of thing. The turret sees only the ground, and radar and helmet only the air. Sensors from later nodes answer "NOT CONNECTED". The turret itself behaves exactly as in 0.75. The chain reads it without steering it.

The HUD has its modes: navigation, ground attack, air attack, cannon and a grid. In the nose view and ground attack, a cursor on the HUD picks one of the target diamonds. With the turret out it slews there and locks, and with the turret in, the diamond becomes the target with the list's error. The project's choice is that the keypad still steers the turret whenever its TV picture is on the right-hand screen. Without that, the keypad would have been taken away from the turret. That's a game proposal.

RELEASE
- The F7 panel's station selector is connected: B1, B2, the side bays, the cannon. Master arm is blocked with the gear compressed.
- The trigger has two stages. The first opens the cannon door on AUTO, and the second says why it won't fire yet. The cannon fires in a later node.
- Free-fall and retarded bombs from the loadout can now be released armed, singly or in series from the station's bay. Missiles and TV-guided weapons answer "NOT YET CONNECTED".
- The release cue flies the game's own bomb through the computer's air: the day's temperature, and the wind as the Doppler and the inertial platform measure it, with their errors, not the true wind. That answers the open question in my node 73 post. For free-fall bombs the cue allows 15 m along track and 30 m across, a game proposal. With 15 m both ways the cue never came, because the measured wind's error moves the predicted impact 15–25 m sideways.
- The KAB-500L now predicts with the measured wind too, and leaves the bay at the aircraft's speed over the ground. Until 0.75 it left with its airspeed, without the wind. That's a correction behind the new replay rule.
- Two spoken alerts, "release allowed" and "lock lost", are only text on the HUD with a buzzer for now. There are no voice recordings. That needs an Italian female voice under a free licence, and it hasn't been decided.

"PORTA APERTA" WITH WIND
The test mission used to fly in still air. Now it has wind, because the release cue can handle it. The test pilot releases at 223 m and the KAB lands 0 m from the point. The first HAWK missile is launched, but its HPI is destroyed before it arrives, and section B illuminates without launching. So no fragments hit engine 1 this time, and the flight home is shorter. The new fingerprint is B11DD66B7D36DB3C, with 28,776 steps instead of 33,203 and the same outcome. By the notes all 547 tests pass, and every reference tape replays faithfully. The 0.75 and 0.76 test pilot tapes have joined the reference set.

CORRECTIONS
- My node 75 post said the ARMA page cut the side bays' line in half. Fixed: it's one pixel higher, older tapes show it whole too, and a test draws 1,120 versions of the new page with no line outside it.
- My node 73 post said the release cue doesn't know about wind. Now it knows the measured wind, which is what a real computer would know.

WHERE WE ARE, HONESTLY
- In 0.76.0 the longer mode line in ground attack ran over the heading tape's numbers. 0.76.1 fixes it: the HUD's fixed texts no longer enter the heading tape's band or each other, and a new test checks 385 HUDs. That's drawing only, and the fingerprint is unchanged.
- The measured wind's errors, the safe-release height formula and the HUD designation error are estimates. The cursor's field, the release tolerances and several timings are game proposals.
- The cannon modes and ВПУ are only on the ARMA page, because the F7 panel has no room. The manual says so.
- Nothing has been flown by hand yet. Air-to-air missiles are node 77.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Weapons, release heights and fuzes: public sources named in the project's research file 29. Weather on trajectories: research file 31. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #determinism #devlog
