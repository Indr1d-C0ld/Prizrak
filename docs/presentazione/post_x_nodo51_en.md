PRIZRAK — node 51: the airliners taxi, stack, divert, and can kill you

Version 0.51.0.

A flight plan now runs from stand to stand, and sometimes goes wrong. For the first time the civil sky can also hurt you. It's all still in the timetable, so a flight still has no state of its own. Most rates and timings are estimates. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench minutes before the final build, not from a mission, with the Italian text as it is:
- istantanee/nodo51_piazzole_v0510.png: an enlarged crop of a low pass over an airport, with airliners on the ground.
- istantanee/nodo51_regole_v0510.png: the MONDO tab, with the new IMPREVISTI DEI VOLI (flight incidents) line and the defaults still at REGOLE VERE.

THE HIGHLIGHT: YOU'RE NOT SAFE FROM THEM
- Collision: geometry, with no dice. If the two shapes touch, it's over for you and for them, and as the manual puts it, nothing can be denied any more. Nobody has TCAS in 1986.
- Near miss: under 300 m it goes in the debriefing. The other crew may see you, 70% by day and 10% at night with your lights off, both estimates. If they do, they tell the controller, who can pass it to the military.
- Wake: every flight within 60 km leaves two vortices for 170 s, sinking at 2 m/s to 275 m below its path. The Prizrak feels the air and the difference between its two wings, so it rolls. In a test, 80 m under an airliner, that was 4.8 degrees in 3 s with the fly-by-wire correcting. It's a strip formula, an estimate. Above the path nothing happens, so that's the place to sit if you want to stay close, which matters after node 49's hiding trick.

FROM STAND TO STAND
- Stand, taxi at 10 m/s, holding point, runway, a 1500 m take-off run, climb. On arrival a 3-degree final, touchdown, roll-out and taxi. The aircraft then sits switched off until its next flight. The stands are a row the project placed, because the data don't have the real aprons.
- Frankfurt takes a departure every 75 s and an arrival every 90 s, elsewhere 150 s. If there's no slot you wait.
- About one flight in three into Frankfurt stacks: 5 to 10 minutes for 25%, 15 to 30 for 5%, plus the queue.
- Cruise separation is 5 NM and 1000 ft. In climb and descent it's the controller's job, and one aircraft turns.

WHEN IT GOES WRONG
A flight may not operate, leave late with a ground fault, turn back, shut down an engine, divert for a sick passenger, hit a bird, lose its radio or go around. Emergencies squawk 7700. In fog, arrivals circle for up to half an hour and go to Cologne, Stuttgart or Nuremberg, and that aircraft's whole day then changes from there. A delay now carries to the next flight if the turnaround can't absorb it. The rates are largely modern or American, so only orders of magnitude: 8 of 585 flights on the test day. A rule multiplies them up to 100 times, because the real ones are rare.

CORRECTIONS TO MY LAST POST
I said airliners couldn't taxi or be collided with, and that the next leg didn't know about a delay. All of that has changed. I also said they couldn't be hit, and the manual now says a flight that's hit vanishes with the explosion, without falling.

The test pilot's fingerprint went from 57150A3D8045AE5F to F5ACF45433836DBB, with the same 25,479 steps. Without traffic it's still 21310ECDE2A25405. By my count there are 304 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- Flights still follow their plans, and turns and go-arounds are segments, not full physics. An aircraft near you doesn't react to you yet.
- Some separations are still lost: 2 samples in 33,000 on a test day.
- No positioning flights, and the whole theatre has one weather.
- Emergencies and lost radios are in the plan and transponder, but nobody says them aloud until the radio node.
- The sector and the fighters still get no handover, and a Hawk still can't lock onto the wrong aircraft.
- The notes point to automated tests, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Other air traffic and radar sources are named in the project's research files 13 and 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #aviation #ATC #devlog
