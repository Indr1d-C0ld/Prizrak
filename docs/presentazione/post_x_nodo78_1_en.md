PRIZRAK — 0.78.1: the HUD glass you can finally see

Version 0.78.1.

A drawing-only correction. Until now the HUD's "glass" was an invisible rectangle: the symbols floated in the windscreen, and since 0.77.1 the cursor stopped at an edge you couldn't see. The numbers are the project's, from its handover and README. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours, with the Italian and Russian text as it is. The project's tests made them as BMP files, and I converted and cropped them:
- istantanee/nodo78_1_vetro_quattro_v0781.png: the front view four times, above the instrument panel. Day, dusk and night with the HUD on, and day with the HUD off: the glass stays, empty, with its frame.
- istantanee/nodo78_1_avviso_2x_v0781.png: ground attack with the long 0.77.1 test warning between the tapes, enlarged ×2 without smoothing. The frame is just outside the outermost symbols.
- istantanee/nodo78_1_vista_alta_v0781.png: the raised view, enlarged ×2, where the arms run longer down to the projection unit on the panel.

THE HIGHLIGHT: A COMBINER IN FRONT OF THE PILOT
There's now a combiner in front of the pilot, a glass plate modelled loosely on Soviet HUDs of the period. It has a free top edge, two thin side posts, a crossbar and two arms down to the projection unit. The plate matches the HUD's field point for point. No symbol has moved by a pixel, the field is neither wider nor narrower, and the frame sits wholly outside it, so it covers no text or scale. Inside, the windscreen's light dither goes one step darker, without new dots between the letters. The symbols read as before by day, at dusk and at night. With the HUD off or failed you see the empty plate. It's also why the designation cursor stops where it does: at the edge of the glass.

The shape is a game proposal. Two web searches, in Russian and English, found no field, measurements or drawing of the real ILS-31 combiner, so the frame's widths, the corners and the tint are the project's own. From the side views and consoles the plate is out of sight, and the outside view doesn't show it: the 3D model has no HUD.

THE OTHER FIX
The landing guidance marker, "ESTERNO" and "INTERNO" (the outer and inner markers), used to sit one pixel below the last warning line, so the two overlapped. Now it's drawn last and steps down until it touches nothing. With no warning it stays where it always was. The new test fails 276 times without the fix.

The glass costs about 0.15 ms a frame, under one per cent. By the notes all 588 tests pass, four of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, and every reference tape replays faithfully, older ones included, since it's drawing only.

WHERE WE ARE, HONESTLY
- The pitch ladder's numbers are clipped at the edge of the glass, so a "30" can show by half. That's how a collimated symbol behaves, and the manual now says so.
- A long warning still crosses the horizon line and can break the ВС band or the ОПТ circle for its four seconds, as in my node 78 post. The project proposes leaving it, and a dashed redraw is offered for the user to decide.
- The bottom rows of the field sit over the dark nose, a geometry that was already there. The look of the frame and the tint are a matter of taste.
- Nothing has been flown by hand yet. Next is node 79, the GSh-301 cannon.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. HUD: public descriptions named in the project's research file 10; shape and size of the glass are a game proposal. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #pixelart #cockpit #devlog
