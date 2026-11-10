PRIZRAK — node 78: seeing other aircraft without being heard

Version 0.78.0.

The sixth node of the weapons programme, and the first one that looks at the air. No new weapon: these are the passive air-to-air sensors the missiles and the cannon will use later. They are an infrared search and track (IRST), a helmet sight, close-combat modes and an IFF interrogator. They're game simulation models, each a set of ranges, angles and times from the research files, many of them estimates. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours, with the Italian and Russian text as it is. The project's tests made them, and I cropped and enlarged them without smoothing:
- istantanee/nodo78_opt_2x_v0780.png: the new air-attack HUD, ATT-VOZ, in the ОПТ close-combat mode, enlarged ×2. A circle on the axis, a target locked by the IRST ("IRST: AGGANCIATO · ОПТ"), and on the right "D 2.00 Л": distance 2 km, from the laser rangefinder.
- istantanee/nodo78_vozd_3x_v0780.png: the new ВОЗД. page on the left screen, enlarged ×3, with the air list. Four IRST tracks: one fighter that answered the IFF (N, CAC), one big aircraft (GRA), two not recognised (---). No aircraft type anywhere.
- istantanee/nodo78_shlem_v0780.png: the whole cockpit in the ШЛЕМ mode, enlarged ×2. The helmet ring sits out on the right, past the HUD glass, 24° off the nose ("ШЛЕМ +24 +0").
- istantanee/nodo78_avviso_2x_v0780.png: the 0.77.1 test release warning, enlarged ×2, now on three lines between the speed and altitude tapes.

THE HIGHLIGHT: AN INFRARED EYE THAT NOBODY HEARS
The IRST is modelled on the OLS-27, one system only, switched on from a lever on the right console. In clear air it detects a fighter at 50 km from behind and 15 km head-on. With 5 km visibility that drops to 20 and 9. A cloud on the line blinds it, and rain and haze shorten it. The Sun and sunlit clouds give false targets. It searches in three windows, each with its own cycle, from a wide one that takes 18 s to a narrow one. A lock holds while the target crosses slower than 25°/s, and it keeps a memory for 3 s. The laser rangefinder only measures between 0.3 and 3 km. Outside that you get the direction alone. The nose hides what's below it, measured on the aircraft's own model. Every aircraft in the world now has an infrared signature by class, aspect and engine setting. The fighter's is tuned to the published ranges, and the rest are order-of-magnitude estimates. The IRST, the helmet and the laser emit nothing that anyone hears.

THE REST
- Close-combat modes with the ` key: ВС (a vertical band that locks by itself in 1–3 s), ОПТ (a circle), ШЛЕМ (the helmet ring, ±60°, up to 20°/s) and Фи0, which says "no seeker" until the missiles come. Nothing launches yet.
- The HUD has a real air-attack mode, ATT-VOZ: tracks, cursor, the locked target and its distance with its source.
- The ВОЗД. page lists the air: the IRST's tracks and the ones passed from the ground by the eastern command posts the engine already had. You can filter by class. An aircraft's type never shows. A track is unknown until it's identified, and even then you get only the class.
- IFF interrogation with the / key, on the Parol' system. Only those who carry Parol' answer. Not East Germany's MiG-21s, not civil aircraft, and never NATO. Who stays silent stays unknown and doesn't become an enemy. In peacetime nobody fires at an unknown. But asking is an emission. NATO's listeners can hear it, and it goes into the log and the debriefing.
- The fix for what I passed on after 0.77.1: the HUD warning now sits between the two tapes, in every mode. The test checks text over scales too, now in 1,980 HUDs.

By the notes all 584 tests pass, 17 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it never switches on the IRST, changes mode or interrogates. Every reference tape replays faithfully, and the 0.78.0 test pilot tape has joined them.

CORRECTIONS
- My 0.77.1 post said a warning line crossed the altitude scale. Fixed, as above.

WHERE WE ARE, HONESTLY
- Two web searches, for the IRST's false targets and the helmet's handover time, found no numbers. Both stay declared estimates, and so do many other values. The ring's place in the view and recognising a class are game proposals.
- Nobody reacts yet to being locked or interrogated. A NATO aircraft asked with Parol' doesn't know it. That's for the AI node.
- A long warning can briefly cover the ВС band or the ОПТ circle. With the arrow keys the helmet never reaches its 20°/s; it does with a stick or hat.
- The Prizrak itself has no infrared signature yet: nobody looks for it that way.
- Nothing has been flown by hand yet. Next are 0.78.1, with the HUD glass drawn, and node 79, the GSh-301 cannon.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. IRST, helmet and IFF: public sources named in the project's research files 32 and 33, each value with its confidence grade or marked ESTIMATE. Infrared signatures and the atmosphere: research file 06. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #infrared #determinism #devlog
