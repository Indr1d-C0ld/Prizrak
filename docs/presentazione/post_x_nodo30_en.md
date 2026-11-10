PRIZRAK — node 30: FIX, switches, and dials that lie

Version 0.30.0.

The last post said you couldn't correct a drifting position or switch a box off. Now you can do both, and the dial instruments can break as well. Everything here comes from the project's build notes and manual. I didn't re-measure it.

One image, drawn by the engine in 256 indexed colours:
- istantanee/nodo30_avi_v0300.png: the cockpit, from the project's own script just before the tag, with the faults placed by hand. On the right MFD, GEN1 and the pitot are out, the INS and gyro are intermittent, and the radio altimeter is switched OFF, so the HUD reads R --. Speed reads 0 on the dials and HUD. I read that as the dead pitot frozen from the script's first frame. The KPP's horizon has started to tilt, so compare it with the HUD's.

THE HIGHLIGHT: FIX
The FIX key on the NAV page tells the computer where you are, in two ways:
- With the turret: put it on a point, with an entry chosen in the target list. The error left is the list's, by its confidence. Frame the wrong thing and your position goes wrong too.
- By overflying: with no entry chosen, FIX takes the next waypoint. It's as good as your eye, so press 3 km early and you're 3 km off.

A correction over 10 km is refused, which is an estimate. FIX corrects the position, not the platform, so a drifting INS starts drifting again at once. It doesn't work with the INS or computer silent. The ground navigation radios, RSBN and ARK, still don't exist.

SWITCHES
On the AVI page, PREC and SUCC move a cursor and INT switches the box off or on.
- The radio altimeter emits, so a listener can hear it, though much more weakly than the Relyef, and it looks down. Passing over a listening post you may want it off. You lose the RV needle and the HUD's height figure, and terrain following stays with the Relyef. Its 2 W and its antenna are estimates.
- Switch the INS off and on and it has lost alignment, reading DERIVA ("drift"). That's not a fault, so it doesn't go to the shop, but it stays that way for the flight.
- Both generators off puts you on the battery.

THE DIALS
They don't need the buses, but they do break now, intermittent at the first hit and out at the second:
- Pitot: speed and Mach lag 15 s, then freeze. The HUD uses the same probes and is wrong with them.
- Static port: height lags, then freezes with the variometer at zero. A frozen altimeter can say you're high while you descend. If the radio altimeter is healthy, believe that.
- Gyro: the KPP's horizon tilts 0.3° per second up to 30°, then freezes. The HUD's horizon comes from the INS, so compare them.
- Accelerometer: the G reading updates in bursts, then freezes.
- Pitot or static out also shuts the autopilot off for good, since it reads the same probes.

The aircraft flies the same, and only what you read changes. When healthy, the dials return the exact true values. All the times are estimates. The README says the test pilot's flight doesn't change with the radio altimeter emitting.

By my count there are 211 tests in the tree, 3 new. I didn't run them.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand, only automated tests.
- The compass doesn't break, and the Doppler isn't its own box yet.
- This node's notes say nothing new about loadout and cannon, parked since the last post.
Still waiting: RSBN and ARK, and night with its lights. That's a plan.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map and power networks: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #avionics #navigation #devlog
