PRIZRAK — node 53: stay unidentified for three minutes and someone comes up

Version 0.53.0.

The sky now has military traffic on both sides of the border, and an unknown track can start a chain that ends with a fighter beside you. The two sides behave very differently. The numbers are the project's, from its build notes and manual. Many are estimates. I didn't re-measure them.

One image, drawn by the engine in 256 indexed colours, from the project's bench minutes before the final build, not from a mission, with the Italian text as it is:
- istantanee/nodo53_chiamata_v0530.png: top left in red, a call on the guard frequency, "AEREO NON IDENTIFICATO, QUI LIMA ALPHA" (unidentified aircraft, this is Lima Alpha). The bench left the aircraft slow at about 9,700 m, so ignore the HUD's warnings. There's no fighter in the frame, and I have no good image of one.

THE HIGHLIGHT: TWO WAYS TO BE INTERCEPTED
A track that stays unknown on a military picture for over 3 minutes, moving above 25 m/s, starts it.

NATO identifies and escorts:
- The sector picks the nearest site, of any nation: Bitburg, Soesterberg, Wildenrath, Neuburg or Wittmund.
- The Alpha order comes in 1 to 2 minutes. They're on the runway in 5, or 10 from Neuburg and Wittmund, 15 s apart.
- Bitburg to Fulda is about 16 minutes, so half an hour from first contact, as in the research.
- They're steered to the track, not to you. If it's lost or wrong they go to the wrong place, and if it was a false echo they circle for 90 s and go home.
- Their radar uses the same physics as the others, so your signature counts. Then eyes: 5 km by day, 400 m at night with your lights off.
- The leader sits beside you, the wingman a mile back, and you're photographed and called on 121.5. They never fire in peacetime and don't cross the border.

The Pact, on its own side, doesn't know about the Prizrak:
- Slow, low and by day gets the helicopters from Nohra. Fast or high gets the duty pair from Köthen or Holzdorf.
- Once near you they ask what to do, and a Soviet officer decides in 1 to 3 minutes.
- Then flares ahead of you, a warning burst, and if that fails they get behind you and fire.
- A hit is an outcome with no ballistics: 1 in 5 per burst, with fragment damage, an estimate. They don't chase across the border.

That your own side would shoot was the project's proposal, and it's built that way, but the owner still has to confirm it. An agreed corridor exists in the engine, for missions to use later.

THE PEACETIME SKY
- On weekdays from 9 to 17, low NATO jets over northern Hesse: A-10s, Tornados and Phantoms, with a summer midday break and none on Sunday.
- The 11th ACR patrols the border day and night, with Cobras and Kiowas in pairs.
- Helicopters at Fritzlar, a distant AWACS, transports, and sometimes a reconnaissance aircraft along the border.
- Across the line, Soviet regiments on alternate days: flights of MiG-23s and MiG-27s, Su-24s in the evening, Mi-24s from Nohra to Ohrdruf.

You can listen in: channel 19 is STRAWBASKET guiding NATO fighters, 20 is KRUG guiding Soviet ones in metres, and 17 is Nohra tower. The Beryoza hears a fighter's radar, lighting up under 35 to 40 km. In tests, two hours of sky without being seen launched nobody. A border police helicopter straying slightly over can launch a pair on the other side, and the manual says that really happened. The tests also include historical cases: Bitburg, a MiG-23 in 1989 and a Piper in 1983.

CORRECTIONS
- The generator bug from my last post is fixed: at idle they now hold. It had been there since node 29.
- My last post said you won't hear a scramble. On the fighter channels you now can.
- Earlier posts said the fighters got no handover. They do now.
- The tape format is now PRZRPLY6. Older PRZRPLY5 tapes replay without military traffic and stay faithful, tried with a 0.52 tape.

The test pilot's fingerprint is now DB65FD3DABE0FE2B, with the same 25,479 steps. Without traffic data it's still 21310ECDE2A25405. By my count there are 336 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- None of it costs you anything afterwards yet. Evidence, attribution and escalation are the next node.
- The real routes weren't found. Volumes are from 1986, while areas and quantities are estimates. Soviet schedules come from after 1990, as a hint only. For Soviet units in Germany the reaction times weren't found, so the East German ones stand in. Unit names and frequencies are invented or old.
- NATO holds its fire even in the wartime mission, if the sky is open. That gets realigned later.
- No escort for aircraft in trouble, no Tango exercises and no regiment flush. Soviet SAMs don't fire.
- A Hawk still can't lock onto the wrong aircraft.
- The notes point to automated tests, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #aviation #military #devlog
