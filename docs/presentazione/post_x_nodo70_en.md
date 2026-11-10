PRIZRAK — 0.70.0: clouds with a shape, storms where the radar sees them, and an editor that writes the orders

Version 0.70.0.

A version of fixes and growth, not a new node: clouds with volume, tied to the weather radar, an editor that now changes the target, the forces, the weather and the order's text, wheels that sit on the runway, and ground objects that sit on the ground you see. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, with the Italian text as it is:
- istantanee/nodo70_nubi_v0700.png: bench frames with the cloud layers forced, about an hour before the final build. Left, a cumulus field from above. Right, a thunderstorm from the cockpit.
- istantanee/nodo70_editor_v0700.png: "Porta aperta" opened in the editor and changed on the bench: target Wildflecken, cold front with storms, tension at alert.

THE HIGHLIGHT: ONE SKY FOR THE EYE AND THE RADAR
Until now a cloud was a flat layer. Now each layer takes the shape of its kind, from its height and thickness:
- Cumulus: domes with volume, a flat dark base, the side away from the Sun in shadow, bright lumpy tops. You see them one behind another, far off.
- Stratus: broad waves, darker from below where it rains.
- Cirrus: thin threads along the wind. They never cover everything and hide nothing.

A thunderstorm is a cumulonimbus as tall as its cell, with the anvil pushed by the upper wind, in the spot where the weather radar shows the cell. It grows and dies with it. Under the base falls a grey veil of rain, only where the radar sees rain. Eye and radar read the same weather, and a test checks it.

The shape is for the eye only. How much a cloud blocks the turret, the laser and the light hasn't changed, so tapes stay faithful. CLOUD DETAIL in the options: FULL by default, or SIMPLE, with flat cumulus and less cost. Storms always keep their volume. By the project's one measurement, on one machine, full cumulus costs 35–50 ms a frame instead of 15–30.

THE EDITOR GROWS
- Target: any of the real NATO-side targets in the theatre, the same as the quick mission. B goes on the target, the initial point 13 km before it on the attack run, and the task line rewrites itself.
- Forces: defences, and tension from the theatre's own up to "some questions", alert or crisis. At alert, fighter control decides on an unknown track three times faster. In crisis the scramble order comes in half the time. It holds for this flight only, unless the flight itself tips the theatre into war.
- Weather: the theatre's own at that hour, or a fixed regime, from still clear air to a cold front with storms. Turbulence from the surface wind, in half-metre steps.
- Order text and name, typed by hand: 24 lines of 34 characters, with placeholders the game fills in. A new name is a new mission, and the old one stays.
- Swapping: COPY and PASTE through the system clipboard, as text you can drop in a message. Drag a mission file onto the window and it opens in the editor. Drag a tape and it goes with the replays. A file the game can't read is refused, and the game says so.
- Tapes now carry their mission. A tape of a mission that isn't the game's own, from the editor, a quick mission or a friend, holds its file, so it replays as it was flown even if the mission changed later.

WHEELS AND THINGS ON THE GROUND
- The gear leg is now 2.33 m, not 2.0. Standing, the aircraft is 4.6 m tall, as in the project's design file. Before, it sat 33 cm too low and the wheels sank into the runway. Now the drawn wheel is where it touches, and the strut shortens on landing.
- From afar the terrain is drawn with larger triangles, so a vehicle placed on the true ground could sink or float. Now vehicles tilt with the slope they're drawn on, and buildings sit at their lowest corner, like a foundation. It's only looks: lines of sight, radar and hits still use the true ground.

CORRECTIONS
- In my last post I said the editor flagged the last waypoint of "Porta aperta" past the border, and guessed it might be by design. It wasn't. Point U sat on the border line itself. It's now 6 km on our side, and in the editor image, with the target changed, the check reads TUTTO IN ORDINE. Older tapes replay with the old point.
- That move changed the test pilot's fingerprint: 544F89B58F72AB35 is now 9627A97E61C7E08A, with 26,515 steps instead of 25,479. Expected, because the route changed. Older tapes also keep the old 2.0 m leg.
- Everything my last post listed as missing from the editor is here now, except bundles of several missions.
- The editor no longer drops the aiming point of the Waldheide mission when it saves.

The commit adds tests for the clouds and the radar, the editor, the gear and the ground objects. It gives no new total, and I didn't run them.

WHERE WE ARE, HONESTLY
- At 35–50 ms a frame with full cumulus, that machine draws about 20 to 29 frames a second. SIMPLE is there for that.
- In the cloud image the cumulus sides and the storm's edges still show long steps, and the image is from before the final build. I haven't seen the clouds in motion.
- The notes don't say whether anyone has tried the new editor pages with a real mouse and keyboard.
- Still no career, and the campaign can only be lost, not won.
- Nothing yet flown by hand, and no whole mission run through to the score.
- The wider mission loadout and the cannon are still on hold. The KAB-500L is the only weapon.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits and landing: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #weather #leveleditor #devlog
