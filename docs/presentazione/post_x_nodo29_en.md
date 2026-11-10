PRIZRAK — node 29: the navigation can lie to you now

Version 0.29.0.

Shrapnel used to hurt the airframe, the engines and the turret. Now it also reaches the electrics and nine avionics boxes, and losing one costs what that box does. Everything here comes from the project's build notes and manual. I didn't re-measure it.

One image, drawn by the engine in 256 indexed colours and cropped:
- istantanee/nodo29_avi_v0290.png: the new AVI page on the right MFD, from the project's own script, with the faults placed by hand. GEN1 is out, the INS and SPO-15 are intermittent (TRATTI), the computer is out, and the left MFD is black because that's its fault.

THE HIGHLIGHT: A POSITION YOU CAN'T TRUST
An intermittent inertial system drifts 180 m per minute, and the CART map, F3, the HUD's waypoints and the autopilot's route all use where it thinks you are. With 2 km of error, the autopilot takes you 2 km to the side of the point and the computer calls it passed. You can notice by looking outside, or from the ERR figure on the AVI page, which a real pilot wouldn't have. That figure is a help from the game. There's no way to correct the error yet, because realigning on a known point doesn't exist. With the INS fully out you get NAV PERSA ("nav lost").

HOW IT BREAKS
Each shrapnel hit has a 20% chance of also taking a box. The first hit makes it intermittent, dead about a third of the time. The second puts it out. A generator stops at the first hit. These hits have their own random draw, so they don't change the airframe's damage.

- Computer: no release cue, no consent, no route autopilot, no slewing from the list. The bomb still falls, by eye.
- Autopilot: all modes gone. Relyef: no terrain following. Radio altimeter: the needle sits at zero.
- HUD: empty glass. Each MFD: black, keys included. SPO-15: no radar warning.

POWER
One generator per engine, and one is enough, but a shut-down engine gives none. With neither you're on a 20-minute battery. All the boxes go quiet and the laser goes off, leaving the standby instruments, the Ekran and the warning lights. After 5 s without power the INS loses alignment, and it keeps drifting even when power returns. When the battery runs out, the fly-by-wire aircraft stops answering the stick.

Between sorties, an aircraft with a hit box spends 12 hours in the shop. All of these values are estimates, since there's no data for an aircraft that doesn't exist.

By my count there are 208 tests in the tree, 4 new. I didn't run them.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand, only automated tests.
- You can't switch a box off by hand, the Doppler isn't its own box, and the dial instruments don't break.
- A silent radio altimeter doesn't take out the Relyef, and neither emits less when damaged.
- Loadout and cannon, which my last posts called next, aren't here. They're parked in a git stash, because a response on the release and guidance code was stopped by a safety filter, the build notes say. So 0.29.0 still carries only KAB-500Ls.
Still waiting: those two, and night with its lights.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #avionics #devlog
