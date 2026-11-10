PRIZRAK — node 77: guided weapons that have to see their target first

Version 0.77.0.

The fifth node of the weapons programme: the Prizrak's air-to-surface guided weapons. They're game simulation models. Each seeker is a set of thresholds and times from the research files, at the level of detail the game needs and no finer. The numbers are the project's, from its build notes and handover. I didn't re-measure them.

The node was written in two sessions. The first stopped halfway, while tuning the TV seeker tests. The second picked up the parked work that evening and finished it.

Three images, drawn by the engine in 256 indexed colours, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_GUIDATE=<folder> prove -tc="guidate*"`:
- istantanee/nodo77_cercatore_kh29t_v0770.png: the cockpit with the right-hand screen enlarged ×2 on the Kh-29T's own seeker picture: 2.8° × 2.1°, 4.3 km, locked, launch allowed (ПР). On the HUD: "ATT-ZEM Kh-29T ×1", seeker locked, bays open.
- istantanee/nodo77_prg_kh58_v0770.png: the new HUD mode ПРГ with the Kh-58. A diamond marks the HAWK's CWAR, locked with a square, and the range scale shows the 70 km maximum and the 27 km estimate. "LANCIO CONSENTITO" means launch allowed. On the ARMA page: seeker head C, locator bands A and C, the radar in band C.
- istantanee/nodo77_prg_aggancio_v0770.png: the HUD cursor on the diamond, just after the lock: "ПРГ: AGGANCIATO, BANDA C, ONDA CONTINUA", locked, band C, continuous wave.

THE HIGHLIGHT: LOCK BEFORE LAUNCH, FROM INSIDE A BAY
The Kh-29T missile and the KAB-500Kr bomb are TV-guided. Their seeker has to lock on before launch, and on the Prizrak it looks out through an open bay. The routine: put the turret on the point, press AGG on the ARMA page to hand the point to the weapon, open the bays. The seeker takes the point and holds it, even on a moving vehicle. Launch is allowed only with the seeker locked, in range, and within the bay's own limits on bank and speed. The open bays are the open-bay signature, for as long as the lock takes.

What a TV seeker can't do, the game doesn't let it do. At night there isn't enough light, so it doesn't lock. Smoke, dust and cloud between it and the target break the lock, and after launch the weapon flies straight on. The bay itself limits the view: the project measured how far down and to the side each weapon can see from its place in the bay.

THE OTHERS
- KAB-1500L: the laser bomb's bigger sibling, released like the KAB-500L, with its own window. It's available from 1987, a date estimate. Its window was measured with real drops by the first session.
- Laser codes K1 to K5. You set the weapon's code at loadout and the laser's code in flight, with C− and C+ on the LASER page. With the wrong code the bomb doesn't see the spot and falls ballistic.
- Kh-58, the anti-radar missile. A passive locator, a declared fiction modelled on a real one, hears the defence's radars ahead in the bands you fitted on the ground. Its band limits are a game proposal. In the theatre band C hears the HAWK's radars, and the PAR is outside every band. It knows the type only of the HAWK's continuous wave. Range comes from the target list, or after a while from the change in bearing, with an error. It emits nothing. On the HUD, ПРГ mode shows a diamond for each radar heard, and you lock one with the cursor. If the radar goes quiet, the missile remembers it for 15 s. If it comes back in time the missile takes it again, and if not it flies to the last point, with an error, and doesn't reacquire.
- In flight a missile shows flame and smoke, and anyone at a battery can see it and raise the alert. To radar it's a new small echo.

THE ONE THAT WAS TAKEN OUT
The Kh-29L, the laser-guided version of the missile, is written, tested and out of the loadout, by the user's decision. Its seeker must lock on the laser spot before launch, from the open bay. But with the bays open the turret can't look forward and down, and the seeker can only look forward and down. On the Prizrak the two areas barely touch. The project measured it at several heights in the bay: at the most it gives a sliver of a few degrees, and a launch straight ahead then misses by over 300 m. Making it work would take an invented ejector lowered by 15 cm, so nothing was invented. Like the Kh-25 and Kh-23 before it, it's gone, and it can come back if someone else ever lights the target.

MISSILE SPEEDS
My node 73 post said the missiles flew slower than their published speeds. Now each one has its own drag table, an estimate tuned to published ranges. The Kh-29T comes close to its published speed. The Kh-58 reaches its published ranges from low and medium height, but not its published top speed or its longest range from high up. With the motor's published figures it can't, and the files say so.

By the notes all 564 tests pass. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it still flies the KAB-500L, and every reference tape replays faithfully.

CORRECTIONS
- My node 76 post said "air-to-air missiles are node 77". It turned out to be the air-to-surface guided weapons.
- My node 73 post said guidance types were only read and checked. Now TV, laser and anti-radar guidance fly.

WHERE WE ARE, HONESTLY
- The missile's echo and its flame don't yet enter the evidence chain or the debriefing. Seeing it only puts a battery on alert, and no AI reacts to it yet. That's for a later node, as is radars deciding to switch off.
- Many seeker values are estimates. The locator's bands and the HUD's bottom-edge rule are game proposals.
- The voice alerts still have no recording.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Weapons, seekers, codes and bay limits: public sources named in the project's research files 29 and 33, each value with its confidence grade or marked ESTIMATE. Locator and radar emissions: research files 02, 03 and 06. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #determinism #devlog
