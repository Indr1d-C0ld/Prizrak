PRIZRAK — 0.82.1: NATO's missiles from a primary source, and the pictures node 82 couldn't take

Version 0.82.1.

A correction stage after node 82. Three NATO air-to-air missiles are retuned on a primary source, a real defect in fighter ground control is fixed, the alert pair is now tested inside a real flight, and flames and tracers are finally drawn. Like everything else in the game, the weapons are game simulation models. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing. The project's tests made them with `PRIZRAK_FOTO_0821=<folder>`, using a new test camera that looks at a chosen subject instead of following the Prizrak:
- istantanee/nodo82_1_caccia_in_scorta_in_pace_v0821.png: peacetime. The leader of the alert pair from Bitburg has found the Prizrak and flies close by, escorting. No shot, no missile: WEAPONS HOLD.
- istantanee/nodo82_1_caccia_che_lancia_visto_da_fuori_v0821.png: the same fighter from behind and above, 0.7 s after it fired in self-defence, once the Prizrak had shot at its wingman. The missile is the small flame ahead of the nose, and the Prizrak is at the top right. Small, but there.
- istantanee/nodo82_1_sam_nuovo_in_volo_v0821.png: a Patriot six seconds after launch, its flame over the town.
- istantanee/nodo82_1_pezzo_corto_raggio_che_spara_coi_traccianti_v0821.png: a Gepard from behind, with its tracers climbing towards the Prizrak.

THE HIGHLIGHT: THE TOP SPEED WAS THE WRONG QUESTION
Node 82's tests compared AIM-9, AIM-7 and Sky Flash with the published top speeds, from a subsonic launch, and to get close some data had been bent. Searching for the missiles' motors turned up a primary source: the USAF Armament Division's Weapons File of 1984, an unclassified document on air-launched weapons. It changes the reading. A rocket motor adds speed on top of the launching aircraft's, so the published maximums hold at the top of the launch envelope, not from a subsonic launch. With the motors from that source and the drag already in the research files, speed, burn time and ranges now agree with no further tuning. The tests were changed, not the missiles bent. The Sky Flash comes out clearly slower than before. The Redeye got the same treatment. The Patriot wasn't touched: two families of sources disagree, and picking one is a game decision, so it's left to the user.

THE REST
- A real defect in ground-controlled interception. When the Prizrak passed from one NATO radar to another, its track died and was born again next to the old one under a new number, and for an instant the dying track had an impossible speed. The fighters stayed tied to the old number, flew off after a ghost, came home, and another pair took off a quarter of an hour later. Now a track reborn close by, just after the old one died, is the same aircraft, and impossible speeds are ignored. The fix sits behind a new replay rule.
- The alert pair is now tested inside a real flight: scramble, radar contact, a visual sighting, identification ("can't tell the type: photograph it"), an escort in peace without firing, and then self-defence when the Prizrak's cannon damages the wingman. The test fails if they don't get there.
- Also tested now inside a flight: an AWACS in orbit being hit, which leaves its orbit with the radar off; the step from alert to weapons tight to weapons free after an attack; and a stray round from a convoy's small arms hitting the Prizrak's systems, sometimes but not always.
- Flames and tracers were never drawn at all. Each particle lived exactly one step and was removed at the end of that same step, before anyone could draw it. That covered NATO tracers, every missile's flame, engine surge and an engine on fire. It's drawing only, and old tapes now show them too.
- A second HAWK launch in the same step now gets its own launcher in the debriefing.

By the notes all 702 tests pass. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C: in "Porta aperta" no NATO fighter fires, and no fighter's track changes number. All 25 reference tapes replay faithfully, the new 0.82.1 one included.

CORRECTIONS
- My node 82 post said that in 40 simulated minutes the alert pair never found the Prizrak. There were two causes. The test's Prizrak wasn't circling but flying straight south for 400 km, and the interception had the defect above. Both are fixed, and so is the missing picture of a fighter launching.
- My node 82 post said an AWACS being hit had no test. Now it has one.

WHERE WE ARE, HONESTLY
- Some figures were only readable as search-engine excerpts, and one catalogue figure for a motor was dropped as physically impossible. Propellant masses and the AIM-9's drag stay estimates, the drag raised to match a lower-confidence source.
- Only Bitburg's pair has been tested inside a flight, so the retuned Sky Flash and AIM-7 haven't been seen launched by a fighter in a real flight yet. Fighters firing in alert, inside a flight, are still tested only outside it.
- In the test, the wingman is placed on the cannon's aiming cross: the rounds are real, the aim isn't. The AWACS is hit through a test hook, not by a launched weapon.
- The impossible track speed is still born in the radar picture, where controllers and the map can see it. Fixed only where the fighters read it.
- A missile against a target flying straight always arrives, even when slow: there's no minimum guiding speed.
- The replay's top view still doesn't draw the new missiles, and the long debriefing line still touches the page edge.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. NATO missiles: USAF Armament Division, Weapons File (1984, unclassified); A. Parsch, Designation Systems; C. Kopp, "The Sidewinder Story" (1994); the federal stock catalogue; and the project's research file 30, each value with its confidence grade or marked ESTIMATE. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gameAI #airdefence #bugfix #determinism #devlog
