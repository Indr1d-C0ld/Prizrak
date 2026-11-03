PRIZRAK — node 2: the real Fulda Gap, drawn in software, 256 colours at a time

Node 1 laid the foundations: a deterministic core, the 256-colour canvas, and a turret you can steer with a keypad, a mouse, a hat or a stick. It ended with a list of what came next: the controls file, the software 3D renderer, the real terrain around Fulda. All three are in.

An image accompanies this post: the new test flight scene. Up top, the nose view, banked over the real terrain of the Rhön between Fulda and the Wasserkuppe. Below, the amber TV picture of the turret looking at the same ground, the slewing indicator, and the flight and renderer readouts. As before, 640×480 in 256 indexed colours, drawn by the engine itself.

THE CONTROLS FILE
Everything the player touches now lives in one commented file, data/comandi/comandi.toml.
- Keys are read by physical position (SDL3 scancodes), so the bindings hold with num lock on or off and with any keyboard layout.
- Dedicated keyboards are recognised by part of their name: the cheap USB numpad from node 1 can become the turret panel, if the system tells it apart from the main keyboard.
- Joystick axes, hat and buttons are bound by device name. To find which axis is your throttle's mini-stick, the bench diagnostics show the live value of every joystick axis; you write that index in the file.
- Gamepads have their own section: right stick for the turret, d-pad like the keypad, shoulders for the field of view, left trigger for slow slewing.
- The slewing tuning (dead zone, curve, step size) sits in the same file.
Delete the file and the defaults apply, identical to it. Get a line wrong and the program stops and tells you which line and which name.

THE TERRAIN: 120 × 122 KM OF REAL GROUND
The vertical slice is set around Fulda in 1986, so the ground has to be the real one.
- Elevation comes from the Copernicus DEM GLO-90, resampled onto a 90 m grid of 1334 × 1360 cells, from 50.05° to 51.15° N and 9.05° to 10.75° E. The Wasserkuppe comes out at 944 m and Fulda at 269 m; twelve reference heights check out within 12 m.
- Land cover comes from CORINE Land Cover 1990, the closest source to 1986 for Germany: 7784 polygons rasterised and reduced to eight classes, from fields and pasture to broadleaf and conifer forest, towns, industry and quarries. The potash heaps of the Werra valley are in there as industry.
- CORINE only draws water where it's at least 100 m wide, so the Fulda, Werra, Haune, Fliede and Sinn weren't there. They're traced from the terrain itself: pits filled so water always finds a way out, flow routed downhill cell by cell, and every cell draining at least 50 km² becomes river. The five rivers are continuous and pass through the towns they should.
- A preparation script downloads the sources and builds the files, and a second one reads them back and checks heights and rivers. No administrator rights needed, as for the rest of the build.
Credits, as the sources require: Copernicus DEM GLO-90 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA. CORINE Land Cover 1990 © European Union, Copernicus Land Monitoring Service, European Environment Agency (EEA).

THE HIGHLIGHT: A SOFTWARE RENDERER IN 256 COLOURS
No GPU does the drawing. The renderer is the "dithered Gouraud with a light texture" worked out in the style guide's terrain plate, now ported from the Python prototype into the engine.
- Triangles of the grid, a z-buffer, attributes corrected for perspective.
- Each pixel's colour: the land class is read with a half-cell offset, so field and forest edges come out ragged instead of square; field grain (70 × 220 m) and tree crowns (30 m) add texture; light and haze come from the palette's colormaps, 32 light levels and 16 fog levels, blended with a 4×4 ordered (Bayer) dither. That's how 256 colours give smooth shading and distance.
- The sky is drawn in bands by elevation, and follows the bank.
- Level of detail by distance: the terrain is cut into blocks of 32 cells, and each block's step grows with distance until a cell stays under 10 pixels on screen. Vertical "skirts" along block edges hide the cracks between neighbours with different steps.
- Clipping on a near plane at 1 m, so you can fly low without holes opening in the ground.
- The view is split into horizontal bands drawn in parallel, each with its own frustum, discarding on its own the blocks that don't touch it.
On my bench (a 24-thread Xeon E5-2696 v2), the whole test flight, nose view at 640×236 plus the turret at 256×192, about 47 000 triangles, draws in about 13 ms per frame.

THE TEST FLIGHT
Press F2, or just start the program: it now opens here, and F1 goes back to the turret bench.
- A coordinated right turn on a 10 km radius at 220 m/s (792 km/h), at a steady bank of about 26°, over the Rhön between Fulda and the Wasserkuppe.
- The path follows the terrain, keeping at least 250 m above the highest ground in the next 2 km, so it never dives into valleys or hits a ridge. That's why the readout in the image says 352 m: there's higher ground ahead.
- The turret looks out of the same aircraft at the same terrain, through the same renderer, turned into the vidicon's amber picture: 8 levels, dithered, with crosshair, zoom, azimuth and elevation. Every slewing source from node 1 works here, on real ground.
- It also runs headless: twenty seconds of flight, a snapshot, and the mean drawing time over 60 frames. The "1.2 ms" and "0 fps" in the image are artefacts of that headless run: the snapshot is the very first frame drawn, so the on-screen running average holds a single frame and there's no screen rate to count. The 13 ms above is the measured mean.

WHERE WE ARE, HONESTLY
- There's no flight model yet. The aircraft's path is a scripted function of time: a circle, nothing more.
- No objects, roads or buildings yet. Towns are only a colour on the ground.
- At narrow field the turret sees only the 90 m grid, so up close the ground is big flat patches: the fine detail a real TV turret would pick out is still missing.
- The turret is still tied to the aircraft's axes. The ground-stabilised line of sight promised in node 1 comes with the next node.
- GLO-90 is a surface model from 2011–2015, so tree crowns and buildings are in the heights, and the potash heaps stand at today's height, taller than in 1986. The land cover is from around 1990, not 1986.
Next up: the Prizrak in flight, with a flight model, the ground-stabilised turret, and the view from the cockpit.

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #FuldaGap #stealth #simulation #softwarerendering #Copernicus #devlog
