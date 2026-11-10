PRIZRAK — node 50: someone is watching the screen, and sometimes they don't notice

Version 0.50.0.

This is the project's first agent: an air traffic controller, with enough ways to get things wrong. Radars now see things that aren't there, tracks get swapped, and the other side of the border has radars too. Nearly every probability and most eastern radar positions are estimates. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench before the tag, with the Italian text as it is:
- istantanee/nodo50_quadro_v0500.png: the replay, with the panel top right now listing four pictures: MCC Lauda, Frankfurt, Cottbus and ZGS Fuerstenwalde.
- istantanee/nodo50_debriefing_v0500.png: the debriefing. ZGS has an unanswered echo at 11:20:28, MCC Lauda only at 11:22:57, and the last line reads "Echi notati dai centri: 2, falsi 1" (echoes noticed by the centres: 2, 1 false).

THE HIGHLIGHT: AN UNKNOWN ECHO IS NORMAL
One controller per centre, checked once a second.
- The civil one ignores a track younger than 35 s. After that the chance of noticing runs from 0.5 down to 0.1 a minute, depending on how many tracks are around. A jet cutting active routes within 30 km gets 1.2 a minute.
- Once noticed, there's a 35% chance of warning a flight within 25 km that's heading towards it, turning it 30 degrees for 3 minutes. The flight arrives late, and the next leg doesn't know yet.
- There's a 30% chance of calling the military if they're in the room (weekdays, 06:45 to sunset, a 1972 figure), and 10% if not. The call takes 2 to 10 minutes, and then the western defence goes on alert without knowing where you are.
- The military one looks at any track that stays unknown, and passes it to a sector that doesn't exist yet.

None of them know who's behind the echo.

THINGS THAT AREN'T THERE
Each radar makes about 4 false echoes an hour, lasting 30 to 180 s. A battery takes the nearest track, evaluates that one, and points its illuminator there. There's nothing behind it, so it doesn't lock or fire, but the illuminator is busy while you pass.

Near another aircraft, tracks get confused. Within 1.5 km of an airliner your track can end up under its label and vanish, then reopen later as a new one. One flight in 200 has an announced transponder failure, is known only by being where its plan says, and flying close can lend you its name.

THE OTHER SIDE
Cottbus (civil) and ZGS Fürstenwalde (military, with P-37, P-18 and P-19 radars) now have pictures of their own. Western aircraft don't answer their interrogator. Each side only worries about silent tracks on its own side of the border. Metric radars see you far better than NATO's, because your coating doesn't work there. ZGS usually sees you from the first minute of "Porta aperta", and does nothing, which for now is just a debriefing line. What a Soviet centre should do about an unknown aircraft that's secretly its own is still undecided. The project's proposal is that it doesn't know and shoots, unless the mission has an agreed corridor.

THE FINGERPRINT
It went from 254FA3ED5B1DB2E4 to 57150A3D8045AE5F, with the same 25,479 steps. Without the traffic data it returns to 21310ECDE2A25405. The project warns that the reference pilot is a single draw. Before a fix, a false echo near the battery shot it down, and a false echo can still change the outcome. By my count there are 296 tests in the tree. The commit doesn't state a test result, and I didn't run them.

CORRECTIONS TO MY LAST POST
- I said the extractor made no false alarms or track swaps, that every transponder worked, and that there were no East German or Soviet radars. All of that has now changed.
- Its image showed 22 s as an unknown track for MCC Lauda. This one, the same mission, shows 2 s, and the exposure times differ too. The notes don't explain that case, and I didn't look into it.

WHERE WE ARE, HONESTLY
- You don't hear any of this in flight. Radio comes later, and it's all debriefing lines for now.
- One controller per centre, no sectors, no fatigue. The fighters and sectors get no handover.
- Airliners still don't taxi, can't be hit and can't be collided with. A Hawk still can't lock onto the wrong aircraft.
- There are no eastern SAMs, and no radars on the Baltic or beyond the eastern edge.
- The notes point to automated tests, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Other air traffic and radar sources are named in the project's research files 13 and 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radar #AI #devlog
