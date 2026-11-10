PRIZRAK — node 52: the sky talks, and no sentence comes without a reason

Version 0.52.0.

The R-862 radio now listens to the civil sky, with twenty preset channels plus the guard frequency. Every sentence comes from something that really happened in the simulation. This version also closes most of what the last post listed as missing. The numbers are the project's, from its build notes and manual. Many are estimates. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench minutes before the final build, not from a mission, with the Italian text as it is:
- istantanee/nodo52_radio_v0520.png: the radio strip top left, "RHEIN CONTROL, SCANDINAVIAN 401," caught as it's being written.
- istantanee/nodo52_piazzale_v0520.png: a low pass over an airport with the new concrete apron and taxiway, the tower and airliners on the ground.

THE HIGHLIGHT: NOTHING IS SAID FOR ATMOSPHERE
Each sentence comes from a milestone in a flight's plan or from a decision. If you hear CLIPPER 630 told to descend to level 90, that aircraft is descending to level 90, and you can go and look. Orders change the plan only once the crew has read them back, so a flight that lost its radio doesn't turn. The automated tests compare what's said against the plan. Read-back errors, repeats, swapped callsigns and two people talking at once, which makes a squeal, all run at the rates in the research file.

WHAT YOU HEAR DEPENDS ON WHERE YOU ARE
Radio goes in a straight line and the Earth is curved. Each link is a ray against the real terrain. Fly low and you hear pilots up high but not their controllers: half a conversation, and you work out the order from the read-back. Climb and the ground comes in. Behind a ridge the voice gets dirty and loses words, then closes.

The text appears in a strip across every view: amber from the ground, green from pilots, red on guard. In your headset there's a mumble with hiss and clicks, and real voices come later.

IF THEY NOTICE YOU
You won't hear "scramble". You hear the effects: a controller warning of unknown traffic, a pilot describing an aircraft close by with no lights. After the military is told, there's sometimes a call on 121.5 to an unidentified aircraft, giving the position the track has, not your real one. It may even be a false echo. Key 5 on the throttle transmits if you've lowered the SILENZIO lever. Whoever's on frequency hears a click and asks who it is, and it stays in the debriefing. You can't answer in words.

LAST POST'S GAPS, CLOSED
- Flights near you now really fly. Under 40 km one banks at up to 25 degrees and chases its plan. Under 8 km, up to four at a time use your own 6-degree flight model with rough airliner numbers. So "a flight has no state" from node 48 now holds only for the distant ones.
- If a crew sees you, within 1500 m by day or 300 m at night with lights off, it takes 5 to 12 s to understand, turns away for about 20 s, tells the controller and comes back.
- A flight that's hit now spins down and reaches the ground in a couple of minutes, with a blast, fire and damage to the world. Its later flights don't happen, and the radio keeps calling it.
- Diverted aircraft go home empty once their airport reopens, with a callsign starting in 9.
- Fog comes in patches by airport, for the airports only. What you see from the cockpit is still one fog for the whole theatre.
- Airports get an apron and taxiway, in an estimated layout, because the real ones weren't found.

The test pilot's fingerprint is now 242DC677BDC6BAD8, with the same 25,479 steps. Without traffic it's still 21310ECDE2A25405. By my count there are 324 tests in the tree. The commit doesn't state a test result, and I didn't run them. Older posts need a footnote too: the Morse is no longer the only sound, and the radio controls my node 44 post called not connected now work.

WHERE WE ARE, HONESTLY
- That the R-862 can hear the civil band is a design choice, still to be confirmed. No source says so, and all the listening depends on it.
- The frequencies aren't from 1986. The latest found is from 1975, some are invented, and the sectors are reconstructed rectangles. The QNH is an estimate.
- Radio traffic is what the flights produce: 3 to 4 transmissions a minute on Frankfurt tower, as in the research, but only 2 to 3 on ground and radar, which is below it, and about one en route. The project won't add sentences with nothing behind them.
- Tapes from 0.48 to 0.51 open, but may no longer be faithful.
- Concrete doesn't flatten the terrain. No ground vehicles on the runway and no air-to-air chat.
- Sector and fighters still get no handover, and a Hawk still can't lock onto the wrong aircraft.
- A real bug in this version, there since node 29: with the throttle at idle, at any height, the generators drop out and the screens go dark. A radio bench image at 9000 m caught it, where the throttle needed for level flight sits at idle. The fix is ready for 0.53 but not committed yet.
- The notes point to automated tests and bench images, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, radio and radar sources are named in the project's research files 13 and 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radio #aviation #ATC #devlog
