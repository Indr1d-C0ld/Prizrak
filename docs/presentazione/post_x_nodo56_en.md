PRIZRAK — node 56: flaps, airbrake and gear, and what they cost you on radar

Version 0.56.0.

The Prizrak can now change shape in flight: three-notch flaps, a dorsal airbrake and three independent gear legs. Each force acts where the part really is, so the pitch and roll follow by themselves. It's still flight only, and touching the ground is still a crash. The numbers and the shapes are estimates and proposals from the project's research file 25. They're the project's, from its build notes and manual. I didn't re-measure them.

Two images, both crops of one bench capture taken after the final build, drawn by the engine in 256 indexed colours, with the Italian text as it is:
- istantanee/nodo56_carrello_v0560.png: outside view with the gear down.
- istantanee/nodo56_leve_v0560.png: the throttle panel with the new flap lever and its position bar, the AER. airbrake lamp and the red CARR. EM. emergency gear handle.

THE HIGHLIGHT: THE DIRTY AIRCRAFT IS A BRIGHT ONE
Gear down adds 17 dB to the radar signature from the front and from below. The manual calls it the most visible thing you can do. The airbrake adds up to 10 dB from the front and 15 from above, and nothing from below. Getting down to land is now a stealth problem as well as a flying one.

AIRBRAKE
A 2.6 m² panel behind the cockpit. W held opens it, or a click on throttle key 2 latches it. It opens to 50 degrees in 3 s and closes in 2.
- At 900 km/h and idle it gives about 0.59 g, against 0.20 without it. 900 to 500 km/h takes about 34 s.
- Above 1000 km/h the air pushes it down, leaving about 26 degrees at 1250.
- Above 15 degrees of incidence it closes itself, and reopens below 12 if you keep asking.
- A slight nose-up and a 10 Hz shake.

FLAPS
X and Y move one notch: up, 15, 30. Full travel takes 6 s, double on one hydraulic system, and with none they stay put.
- 15 degrees: CL +0.07, CD +0.006, limit 650 km/h indicated.
- 30 degrees: CL +0.14, CD +0.024, limit 500 km/h indicated.

Over the limit the air blows them back, so at 650 km/h with the lever at 30 you have 15. A jammed flap that can't yield is damaged at 1.25 times the limit and torn off at 1.5. One down and one up makes it roll, and the flight control fights it as long as it can.

GEAR
C, about 8 s: door opens, leg drops, leg locks, door closes. Each leg has its own green and red lamp, and adds drag and a nose-down pull.
- Raising it above 500 km/h gets slower, and above 575 it stops until you slow down.
- Doors open above 550 suffer, and at 650 a door goes.
- Lowering it above 650 jams the leg until you slow down.
- A leg out above 800 is torn off.

The limit is indicated speed corrected for Mach, from a NASA test on the T-38, so it comes sooner at height.

If a fragment breaks a main leg's hook, that leg falls and stays out. In the air that's little: Cn 0.0014, a sixteenth of an engine failure at 350 km/h, about 0.2 degrees of sideslip with the flight control on. The real danger will come on the ground. The emergency handle is one gas bottle: each leg unlocks at 70% between 280 and 450 km/h and 30% outside that, up to three tries, each try and alternating g adding 20%. It doesn't retract again.

About 3% of the fragments reaching the systems hit these parts, an estimate. A piece that falls is evidence for whoever is underneath, and that goes into the evidence chain from node 54.

CORRECTIONS
- The manual used to say the gear moved without the flight feeling it and that the airbrake wasn't in the flight model. Both have changed.
- The plan is now split: 57 on the ground, with take-off from the tower, 58 landing, 59 belly landing and ejection, 60 quick game and editor.
- Fixed: a restart still felt the previous flight's drag, and a rounding in the jump to a tape's end.

By the project's notes all 366 tests pass and the test pilot's fingerprint hasn't moved, DB65FD3DABE0FE2B with 25,479 steps. That's by design: with everything retracted the new code adds nothing, so the fingerprint says the old flight is intact and says nothing about the new parts.

WHERE WE ARE, HONESTLY
- Nothing on the ground yet: no rolling, no brakes, no drag chute. You still start in the air.
- A leg jammed by lowering it too fast doesn't break the hydraulics, as the T-38 test says it should.
- The signature doesn't scale with how far the airbrake is open. The bay under it isn't drawn, and the 10 Hz shake is sampled at 60 Hz.
- A fallen piece counts as evidence, but you can't see it on the ground yet.
- The notes point to automated tests and bench images, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits: NASA test on the T-38, by way of the project's research file 25.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #aerodynamics #aviation #devlog
