PRIZRAK — 0.58.1: engines that die slowly, repairs that don't hold, and first sounds

Version 0.58.1.

A correction release that closes nearly everything my last post listed as missing, and the game now makes noise. The numbers are the project's, from its build notes and manual, and they're estimates. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, from the project's bench about half an hour before the final build, with the Italian text as it is:
- istantanee/nodo58_1_volo_v0581.png: the VOLO tab, with the structure PRESET now where the manual says it is, and the new MOTORI E SERBATOI A STADI line.

I have no image of a falling piece, and of course a picture carries no sound.

THE HIGHLIGHT: YOU DECIDE HOW LONG THE ENGINE LASTS
A hit on an engine now depends on where it passes. Out of 100, 10 destroy it, 20 leave an oil leak, 25 take the compressor and the rest graze it. On top of that, 35 start a fire, as before.
- Oil: it drains in a few minutes. Below a quarter you have 30 s without damage, then the bearings heat, the aircraft shakes and smokes, and the engine seizes. That's about 3.5 minutes at full throttle and much longer at idle, so you bring it home at idle. Negative g starves even a healthy engine, after 10 s.
- Compressor: surges drop the thrust for 1.5 s with a flame, more often at high revs and incidence. From the third on it can quit, and it holds 80% of revs.
- Ingestion: one piece in four that comes off goes into an intake, and that compressor is gone.

TANKS
Holes vary. Small ones sometimes seal themselves in 15 s. A full tank that's hit can burst from hydraulic ram, and the fuel goes into the intakes. Fire starts 15 times in 100, double in a nearly empty tank full of vapour. It burns until it explodes, about 90 s when full and half that in vapour, or until the fuel runs out, and it heats the structure. Fuel leaving one side moves the centre of gravity.

AFTER THE FLIGHT
Inspection and repair now keep the aircraft on the ground: 24 hours for deformation, 72 for a crack, a week for a lost load path, a month for a failed part. An inner wing or the fuselage can't be repaired. A repaired zone holds 95% for good. One crack in five escapes inspection and waits for your next sortie.

WHAT FALLS
Fuselage and tail now have stages too, making eight zones. Losing the tail takes both fins, and losing the fuselage is the end. A hit gear leg works loose and the wind finishes it, in under a minute at 540 km/h. Pieces really fall, tumbling, from 3000 m in under a minute, and the evidence lies where they land. A piece of your wing in the West is a far bigger problem than one in the East.

FIRST SOUNDS
A mixer and 19 CC0 sounds: engine in the cockpit and whine outside following revs, wind following speed, afterburner, breathing in the mask, switches, gear, flaps, airbrake, blasts, fragments on metal, the creak and the bang. They're low-quality previews, to be replaced. The creak is a slowed-down switch for now. So not every asset is original any more, and the closing line below changes to say so.

CORRECTIONS TO MY LAST POST
- The defect I reported is fixed: the preset is on the VOLO tab.
- No carried damage, no falling pieces, no sound, no stages for fuselage, gear and tail, old damage on engines and tanks: all of that has changed.

Tapes before 0.58.1 replay with the new engine and tank stages off, and stay faithful. By the project's notes all 406 tests pass and the test pilot's fingerprint hasn't moved, DB65FD3DABE0FE2B with 25,479 steps, and sound is outside it.

WHERE WE ARE, HONESTLY
- A fallen piece is evidence, but nobody in the living world goes to find it yet.
- No warning voice for the pilot, no sounds from the world outside, no music and no ejection.
- In a bench shot of the 0.58.1 copy the effects volume reads 0, while the code's default is 8. I didn't look into why, so I can't say what a new player hears first.
- My fingerprint doubt from last time still has no note behind it.
- The notes point to automated tests and bench images, and don't say anyone has flown or listened to this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits: NASA test on the T-38, by way of the project's research file 25. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Sounds: CC0 previews from Freesound, listed by title and page in the project's sound credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds; the real-world data and the sounds are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #gameaudio #aviation #devlog
