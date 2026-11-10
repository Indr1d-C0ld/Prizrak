PRIZRAK — node 58: the aircraft can now break itself, and it warns you first

Version 0.58.0.

Six parts of the airframe now have a load, a strength and stages of failure. Nothing fails without a cause, and a symptom always comes first. American standards stand in, because the Soviet ones weren't found, and every T-6S figure is an estimate. The numbers are the project's, from its build notes, manual and research file 27. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, with the Italian text as it is:
- istantanee/nodo58_zone_v0580.png: from the project's bench at the time of the final build. Parts removed by a bench command, not broken in flight. Left, a wing gone, with a white burst the notes don't explain, since the manual says broken parts make no smoke. Right, one fin gone.
- istantanee/nodo58_preset_v0580.png: one run of the 0.58.0 copy. It shows a defect, described below: the PRESET row under STRUTTURA, on the GENERALE tab.

THE HIGHLIGHT: FIVE STAGES, ALWAYS A SYMPTOM
Inner wings, outer wings and fins each go through these:
- Healthy: a creak above 90% of limit load. Over the limit a sharp bang, and SOVRACCARICO on the HUD.
- Deformed, above 1.2 times the limit: a 3 Hz tremor, and the aircraft pulls and drags a little.
- Cracked: a jolt at every pull. The crack grows with load: almost nothing at 1 g, and failure in a couple of minutes at 5.5 g.
- One load path lost: it holds 60%, and flutter starts sooner.
- Failed, around 1.6 times the limit on that particular part, or when the crack reaches the end: the piece leaves, and you see it from outside too.

Two identical aircraft don't fail at the same point, but the same aircraft always does. Each process gets one number from the seed, with no dice per step, so it doesn't depend on frame rate.

WHAT DRIVES IT
- Wing load: g, mass and roll, and pulling while rolling is the worst case. The flight control allows 7 g up to 21.65 t, then mass times g stays constant, so 5.8 g at 26.1 t.
- Flutter: a 12 Hz hum that grows, then the part goes within a couple of seconds. Healthy it starts at 116 kPa, past the limit, minus 20% in transonic. It follows remaining stiffness, so a fin with a lost load path enters it at normal pressures. Slow down and it stops.
- Fire: a burning engine heats the inner wing and fin on its side. Nothing up to 200 °C, 30% strength at 300 °C.
- Fatigue: counted only on load reversals. A hard sortie costs about 0.4%, so it breaks nothing by itself in a campaign, but it stays with that airframe. Each aircraft starts at 5 to 30% of its life. One zone in 200 is out of drawing, like the longerons on some F-15s, with a hidden crack that shows under load.

WHAT YOU LOSE
Half an outer wing costs lift, roll control and 420 kg. Hands off at 720 km/h that's 50 degrees of roll in 10 s. A fin costs nearly half the directional stability. An inner wing means you almost certainly don't get home. A failing wing opens its tank. Mass, centre of gravity and inertia all change, and every lost piece is evidence.

Three presets: REALISTICA by default, INDULGENTE with wider margins and no hidden defects, INDISTRUTTIBILE. There's fine tuning for strength, cracks, flutter margin and fatigue. All of it goes on tape and in the debriefing. Tapes up to 0.57 replay as indestructible, as they were flown. Readings are on the right display: STAT, CONF, STRU.

ALSO IN THIS VERSION
Authentication grows, on the owner's approval:
- Can't answer? With a fighter inside 3 km, make three roll reversals past 15 degrees in 20 s, with lights on at night. It understands 7 times in 10, an estimate, and goes home.
- One sortie in 5, the code changes in flight between minutes 2 and 7. With the radio off you won't know.
- Strictness: usually a minute before they ask. One day in 8 is an exercise, with 3 minutes and more time to answer. In an alarm or a crisis it's 15 s and straight to the emergency code. The exercise case draws on Rust in 1987.

Fixes: closing a fuel tank no longer makes you lighter, tank capacities now match the project's data, and the g limit now follows mass.

A DEFECT IN THIS VERSION
The manual puts the structure preset on the VOLO tab. In this build it's on GENERALE, and I've told the project. The fine tuning is on VOLO, under the DANNI heading. It looks like a one-line slip in the options code.

CORRECTIONS TO MY LAST POST
I said losing your radio off a safe route left nobody able to tell you're friendly, and that a fighter with wing-rocking was only an idea. It's built now.

The test pilot's fingerprint hasn't moved, DB65FD3DABE0FE2B with 25,479 steps, and a healthy structure changes no bit. One doubt, like last time: tank capacities and the g limit changed and the fingerprint didn't. The notes don't say why, and I didn't look into it. By my count there are 395 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- Broken zones don't carry to the next sortie, only fatigue does.
- No smoke from parts, no pieces falling in the world, and no sound, so symptoms are on the panel, in the view shake and in the log.
- Fuselage, gear and tail have no stages yet. Engines and tanks keep their old damage, not the research file's rates.
- Soviet strength standards and Su-27 and MiG-29 manuals weren't found. The fatigue curve comes from the F-4 procedure, rescaled.
- The notes point to automated tests and bench images, and don't say anyone has flown this by hand.
- Loadout and release are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits: NASA test on the T-38, by way of the project's research file 25. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #aerospace #aviation #devlog
