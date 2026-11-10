PRIZRAK — node 45: an options page that only offers what already works

Version 0.45.0.

The game has a real options page now. It holds only settings that already have an effect, so there are no difficulty sliders waiting for a game mode that doesn't exist. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, from the project's bench before the tag, with the Italian text as it is:
- istantanee/nodo45_opzioni_v0450.png: the page, with the settings on the left and the control test and axis curve on the right.

THE HIGHLIGHT: THE CONTROL TEST
On the right a crosshair moves under the same law as the turret, driven by the numeric keypad, a stick or the mouse held inside the box. Below it is the axis curve for the current settings. So you can tune dead zone, curve and speed by watching the thing move, rather than taking off to find out. These only change the controls. The turret's real limits stay as they are. A flight also replays the same under any settings, because the tape stores the slew command after they've been applied.

WHAT'S ON THE PAGE
- Tooltips on or off, and how long the pointer waits before one appears, from 0.25 to 2 s.
- Output: sharp at whole multiples with bands around it, or smoothed across the window.
- The Morse volume from 0 to 10, for now the only sound in the game.
- Turret: normal or inverted trackball, sensitivity, mouse lever, top speed, slow key, dead zone, curve, key tap and key ramp.

It opens from the orders card, with the OPZIONI line or the O key. Your choices are kept for next time, and a "factory settings" button puts everything back.

A CORRECTION TO MY LAST POST
I described a frame appearing around each control as you pass over it. It's gone, because the project's owner found it too invasive. Now you get the tooltips and a brief flash when a click lands. The frames in my last post's image survive only as a debugging mode.

The test pilot's fingerprint hasn't moved. By my count there are 271 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- Tested with automated tests and one bench image, not by hand. Nobody has actually tuned the turret on this page yet.
- It doesn't open in flight, as there's no pause. The I and F10 keys still work there.
- Keys can only be changed in the file.
- Difficulty and game rules will come with the quick game.
- When you run with --replay, the options aren't read.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #UI #devlog
