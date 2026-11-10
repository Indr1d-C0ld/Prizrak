PRIZRAK — node 46: a pause at last, every key yours, and a keyboard overlay to print

Version 0.46.0.

You can now stop a flight, reassign any key by pressing it, and print a sheet showing the controls you actually have. There's also a profile for one specific stick. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images:
- istantanee/nodo46_mascherina_v0460.png: the first sheet of the overlay with the default keys, rendered from the PDF the game wrote for this version, Italian labels as they are. Some labels don't fit their keys: BLOC SCORR runs into PAUSA, and BLOC NUM into the key next to it.
- istantanee/nodo46_joystick_v0460.png: the JOYSTICK tab with the stick's axes and buttons live, drawn by the engine in 256 indexed colours, from the project's bench about 40 minutes before the final build, not from a flight.

THE HIGHLIGHT: THE PAUSE
P stops everything. Esc does too, unless there's an enlarged zone to close first. Time doesn't pass, the mission doesn't count and the tape sees nothing. The menu offers resume, options, close the flight (which goes to the debriefing) and quit. Before this, Esc in flight just shut the program down.

KEYS AND AXES
- The options page now has tabs: general, turret, keys and buttons, joystick.
- Click the key or button column of a row, then press what you want. A key or button does one thing only, so if it was taken, the old action loses it and the page tells you. Esc is fixed, because without it you couldn't get back.
- Assign an axis by moving it all the way. Flip it, and set dead zone and curve for stick and pedals.
- The throttle lever only commands when it moves, so a resting lever doesn't make the throttles jump at the start of a flight.
- Changes go straight into a personal copy, and you can save more as profiles.

THE TCA SIDESTICK
The Thrustmaster TCA Sidestick Airbus Edition gets its own profile, which the system knows as T.A320 Pilot. The numbers were read off the owner's own device, one button at a time. The lower trigger releases and the black button above it fires the laser, so you designate with the finger that then releases. The red button on the head disconnects the autopilot, as on the Airbus, and that's a new action, recorded on the tape. The hat moves the turret aim. One oddity: the device holds "button 17" down with the lever fully back, so the page ignores it. The curve and dead zones are estimates.

THE OVERLAY
Three A4 sheets as a PDF, with the first also as SVG, written by the game's own code:
1. The whole keyboard in scale, with groups in colour.
2. The function key strip and keypad card at true size, to cut out. Print at 100%: a check square must measure 50 mm. The key pitch is the common 19.05 mm, and some keyboards differ a bit.
3. The joysticks, button by button.

It rebuilds itself every time you change a key, button or profile, with Italian or US labels.

A CORRECTION TO MY LAST POST
I said the options page didn't open in flight, because there was no pause, and that keys could only be changed in the file. Both stopped being true with this node. The factory settings button now works tab by tab, and for the controls it also removes your personal copy, but not your saved profiles.

The test pilot's fingerprint hasn't moved. By my count there are 273 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- Tested with automated tests using a fake device, and bench images. Nobody has tried it by hand, in a window, with the stick. The profile's numbers come from the real device, but flying with it is untested.
- The selector under the base and the buttons for the other hand aren't known, and can change the numbers. The page shows which number lights up, so you can reassign.
- Gamepads and dedicated keyboards still change only in the file.
- Tooltips and the HUD still quote the default keys, even after you change them.
- An old personal copy doesn't pick up the new actions' keys by itself.
- The joystick tab only edits the first one connected.
- With --replay, the options still aren't read.
- Loadout and release are still on hold, so that trigger has nothing to drop yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #joystick #devlog
