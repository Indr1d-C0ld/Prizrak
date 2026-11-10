PRIZRAK — 0.77.1: a cursor that stays on the glass, and warnings that wrap

Version 0.77.1.

A correction stage after node 77. No new features and no weapon data changed: in the weapon files only the comments moved. The numbers are the project's, from its handover and README. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_0771=<folder> prove -tc="aggancio: il cursore dell'HUD resta*,aggancio: sull'HUD un avviso*"`, and I cropped them to the HUD:
- istantanee/nodo77_1_cursore_prima_dopo_v0771.png: the bottom of the HUD in ground attack, before and after, with the cursor pushed all the way down. On the left, the old limit: the cursor is at −18°, below the glass, and you can't see it. On the right, 0.77.1: it stops on the bottom edge, over the nose.
- istantanee/nodo77_1_avviso_att_zem_v0771.png: a test release warning of 75 letters, "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO −1234 M", on two lines, with the "·" drawn as a dot.
- istantanee/nodo77_1_avviso_prg_v0771.png: the anti-radar mode ПРГ with the locator off, and a launch warning on two lines, kept left of the range scale.

THE HIGHLIGHT: THE CURSOR DOESN'T LEAVE THE GLASS
Node 76's HUD cursor could go down to −18°, but the glass ends at −12.4°. Below that you were moving something you couldn't see. Now it stops at −11.5°, the same edge node 77 gave the ПРГ diamonds. That figure is a game proposal. The project changed the limit, not just the drawing: the cursor designates the ground point under it, and drawing it on the edge while it sat lower would have designated a point you can't see. A target lower than that can't be picked from the HUD any more, but you couldn't see its diamond there either. Because the cursor's position enters the simulation, older tapes replay with the old limit, behind a new replay rule.

THE REST
- Long HUD warnings now wrap, up to three lines of 40 letters, instead of running off the sides. The log, the Ekran strip and the debriefing keep the full text, and no message was rewritten: there are dozens of long ones, many carrying names from the data. The project collected 62 real ones, and all fit whole.
- In ПРГ a warning longer than 19 letters used to cover node 77's range scale. Now it sits to its left, up to four lines of 28 letters.
- The HUD's phosphor font had no "·" or "…", and every "SGANCIO … · QUOTA …" came out with question marks. Both are in now. Fonts don't enter the data fingerprint.
- Manual and data comments now match the measurements. For the Kh-58 the files had two different measurements written as one, with its game flight profile and in level flight. Now both are written, each with its name, and both are still estimates.
- Things no document said are now in the manual. The KAB-500Kr goes two to a main bay. Launch allowed (ПР) is a cue, not a lock-out. A guided weapon's fuze isn't chosen from the cockpit. The mission editor doesn't keep a hand-written loadout when it saves.

By the notes all 567 tests pass, three of them new. One draws 1,152 HUDs with every warning length up to 130 letters. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it never takes the cursor below −11.5°. Every reference tape replays faithfully, and the 0.77.1 test pilot tape has joined them.

CORRECTIONS
- My node 77 post didn't name the locator panel's key, but the node's handover said F7. It's F9, the right console. The manual now says so.

WHERE WE ARE, HONESTLY
- In the bottom corners the cursor square sits under the fixed HUD texts, which partly cover it. At the bottom centre it's drawn over the nose: the game's "glass" is the HUD rectangle.
- In the second image the first line of the warning crosses the altitude scale's line. The tests check that no text falls on another text, not on a scale. I've passed it on.
- The editor losing a hand-written loadout is a real defect, small, left for later. So is the KAB-500Kr's retarded mode, which is in its file but can't be chosen.
- Nothing has been flown by hand yet. Next is node 78, IRST and helmet: passive air-to-air sensors.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Weapons and seekers: public sources named in the project's research files 29 and 33, each value with its confidence grade or marked ESTIMATE. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #pixelfont #determinism #devlog
