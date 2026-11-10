PRIZRAK — nodes 60 to 62: coming home, a body that can faint, and sound with a place in the world

Version 0.62.0.

One release, one tag: the pilot's body (correction 0.59.1), landing (60), belly landing and ejection (61), sound (62). The numbers are the project's, from its build notes and manual, and many are estimates. I didn't re-measure them. The commit says plainly what nobody has checked: the sounds haven't been listened to, nothing has been flown by hand, and no mission has been run through to the score.

Two images, drawn by the engine in 256 indexed colours, from the project's bench with the 0.62.0 copy, with the Italian text as it is:
- istantanee/nodo62_ossigeno_v0620.png: the oxygen panel, which now does something: valve, flow lamp, gauge and PRESSUR. switch.
- istantanee/nodo62_opzioni_v0620.png: the GENERALE tab with the new FINE DELLA MISSIONE and PARTENZA rows.

I have no image of the landing guidance, the chute, the seat or the canopy. The bench has no command for them, and my one try at a final approach only showed sky.

THE HIGHLIGHT: A MISSION NOW ENDS STOPPED ON A RUNWAY
From the Sosna, the mission finishes when you've stopped on a runway, not at the last waypoint. An option brings the old ending back.

The ; key puts guidance on the HUD: the Sosna, then the three nearest runways, then off. You don't look for the runway, you fly to a diamond through the Soviet box pattern, the korobochka:
- Past the runway, then 7 km to the side, at 600 m and 600 km/h.
- Downwind to 12 km before the threshold: below 500 km/h, gear down.
- Onto the axis: flaps 20, 450 km/h. On final, flaps 30.

Inside 8.3 to 35 km, below 1130 m, the PRMG receiver gives two bars, and you fly towards them. The glidepath is 2°40′: 201 m at 4 km, 64 m at 1 km. It only receives, so it gives nothing away. Only the Sosna and Warsaw Pact bases have it, and elsewhere you land by eye.

Touching down, up to 1.5 m/s is good, up to 3 hard, and past 4.5 the legs fail. Then the drag chute, below 320 km/h or it tears, once only. It stays where you drop it. At 20 t with flaps 30, from touchdown, the project measures 1070 m without the chute and 670 m with it. Its research estimated 1159 and 684.

Brakes heat up: weaker past 450 °C, half at 800. The rim warms later, and at 190 °C the plug lets go and the tyre goes flat, even minutes afterwards.

You can also land elsewhere. Ask by radio, which can be heard. Stopping at a friendly base is half a mission, and many people saw you. Stopping on the other side is the end. Motorways and main roads hold your wheels, hard grass rarely breaks a leg, and a soft field soon does, nosewheel first.

BELLY AND EJECTION
Without gear the hull touches at seven points, and the first contact decides. Descent, speed over stall, pitch, roll and sideslip each get one of four classes. The worst one wins, and two "serious" make a crash. Then you slide: 1240 m from 280 km/h at 18 t on the Sosna, 690 m with the chute. The research said 1020 and 560. The aircraft's drag is lower than it assumed.

Fuel dump: 600 kg a minute, it stops at 800 kg, and it leaves a trail.

Ejection is Right Ctrl twice within 2 s. The K-36DM is zero-zero, so it works stopped on the ground, but not in a low dive. The seat has two stages, and your injuries depend on how you left. The canopy, the seat and the wreck stay where they fell. On the far side there's a man in an unmarked suit, and nothing can be denied any more.

THE PILOT'S BODY
Short g costs nothing, because the blood's reserve lasts a few seconds. Held:
- 5 g: nothing, ever.
- 6 g: grey after about 20 s.
- 7 g, the flight control's limit: dark at about 15 s, unconscious at about 38 s.
- 9 g, if you raise the limit: unconscious in 8 to 9 s.

Unconscious means a black screen and nobody at the controls for 10 to 15 s, while the flight control brings you back to 1 g. The research points to about 24 s, and 10 to 15 is the owner's choice.

A helmet at 7 g weighs 14 to 21 kg, so changing view takes three or four seconds. Without oxygen, useful time follows the FAA table: 25 minutes at 5500 m in the cabin, 4 at 7600, 17 s at 12,200. Everything is open by default. A nearby flash takes your night vision for a few minutes, where the real thing takes half an hour. The glass has scratches that light up near the Sun, and the visor fogs in the cold. Fainting and slow hands are simulation and go on tape. The rest is drawing. It can be limited to vision only or turned off.

SOUND
35 sounds at 44.1 kHz, with stereo, even levels and a limiter. 30 are CC0, with licences re-read from each page, and 5 are synthesised by the project. A blast comes from its direction, lower with distance and late, at 340 m/s: you see the flash, then you count. Thunder too. Aircraft, helicopters, columns and wartime sirens are mostly heard from outside, and the cockpit eats the highs.

CORRECTIONS
- My last post said a landing without gear is always a crash. Now it's the classes above. Forest, buildings and water still end the flight.
- It said stopping from 200 km/h takes about 480 m. The manual now says about 575 m, with no note on why.
- It said the owner's better-quality originals were planned for this node. They aren't in. These are Freesound's high-quality previews, because the originals need an access the project doesn't have. Better than before, still not what was asked for.
- No ejection and no sounds from the world: both done.

TWO SMALL DEFECTS
I've told the project about these:
- In the image, FINE DELLA MISSIONE and PARTENZA sit under the SONORO heading.
- The oxygen gauge's tooltip still says it doesn't get used up, while the manual says the gauge shows what's left.

By the project's notes all 429 tests pass, the test pilot's fingerprint hasn't moved, DB65FD3DABE0FE2B, and old tapes stay faithful.

WHERE WE ARE, HONESTLY
- No landing yet with a real stick. The tests use a scripted pilot.
- No runway lights: at night you land the Sosna on instruments.
- Only the Sosna is levelled. Levelling the others would break old tapes.
- No ditching, and nobody in the living world goes looking for the pilot or the wreck.
- Volumes are still to be set by ear. In the image the effects volume reads 0 where the code's default is 8. The Morse reads 0 too, so it may be a setting saved on the bench. I didn't look into it.
- Loadout and release are still on hold.
- Next: music, then quick game and editor. The owner also asked for a filter that smooths jagged edges and keeps the 640×480 and the palette.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits and landing: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Belly landing and ejection: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 previews from Freesound, listed by title, author and page in the project's sound credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds; the real-world data and the sounds are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #gameaudio #aviation #devlog
