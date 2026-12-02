PRIZRAK — node 81: air-to-air missiles, and why you'd rather not fire them

Version 0.81.0.

The ninth node of the weapons programme: air-to-air missiles. Like every weapon in the game, they're game simulation models. Each is a point with thrust and drag, flown by the guidance law the game already had, with thresholds and times taken from the research files, and most of those values are declared estimates. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and saved at twice the size, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_081=<folder> prove -tc="aria-aria nel volo*"`:
- istantanee/nodo81_r73_irst_v0810.png: the cockpit with an R-73 selected. The IRST holds the target and has handed it to the missile's seeker: "CERC AGG Л" (seeker locked, range from the laser). The game's launch zone is on the bottom left, and "LANCIO CONSENTITO" (launch allowed) is on the voice line. The signature panel at the bottom right says "PORTA LATERALE": the side bay door is open and the rail is out.
- istantanee/nodo81_r27r_radar_v0810.png: the R-27R, with the radar locked in РНП. ПР, launch allowed, is at the top left, with the range from the radar and the zone. The bays are still shut.
- istantanee/nodo81_carico_v0810.png: the loadout screen for the "Porta aperta" mission, 17 October 1986. The R-27R is in main bay B1 on its ejector, and an R-73 and two R-60M are in the side bays on a rail launcher.
- istantanee/nodo81_esterna_eiettore_v0810.png: the outside chase view 0.8 s after the R-27R was ejected, with the missile's trail running down below the aircraft. From behind you can't see the open bays.

THE HIGHLIGHT: A SHOT YOU CAN TAKE, AND CAN'T TAKE BACK
The seeker always locks before launch. It takes the target from the IRST, the radar, the helmet sight or the aircraft's axis, and you hear its tone in your headset. The R-27R also needs the radar on the target and transmitting for the whole flight, so a radar-guided shot keeps you emitting until it ends. The launch zone isn't a table. The game measures it by flying its own missile, and it shows on the HUD's range scale, with ПР and ОТВ as for the bombs. A hit aircraft falls or is left damaged. The wreckage and the missile's remains stay in the theatre and are the heaviest evidence there is, and the remains count even if the missile missed or destroyed itself. In peacetime, shooting something down is escalation, which in this game is failure.

THE REST
- The R-27R leaves a main bay on an ejector. The R-73 and the R-60M leave the side bays on a rail launcher that swings out. That launcher is part of the invented aircraft and is declared fiction. Press the launch button once to swing the rail out, and again to fire. If you don't fire, it comes back in by itself.
- With a side door open, the signature goes up, and the RCS page says so.
- The rail and the ejector have their own times and can fail. Launch has limits on bank, speed and load.
- The R-13M is out of the loadout, with its data kept.
- One designated target for every weapon, of the right kind. An air target never goes to a ground weapon, or the other way round. The bombs behave bit for bit as before.
- The radar's search sector is now stabilised on the horizon, not on the nose. That fixes what my 0.80.1 post flagged.
- The seeker's tone is the existing warning buzzer at two pitches. It still needs tuning by ear.

By the notes all 668 tests pass, 20 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it never fires a missile or switches on the radar. All 23 reference tapes replay faithfully, the new 0.81.0 test pilot tape included. No new bit on the tape: the launch button was already there.

CORRECTIONS
- My 0.80.1 post said that at altitude a target could slip out below the radar's bars. With the sector on the horizon, the case in the catalogue now gets its track.

WHERE WE ARE, HONESTLY
- Two web searches found little: for the engine only a forum figure, and nothing reliable for the other missiles' flight times or for the ejector. Most values stay estimates.
- Head-on and low, the game's missile reaches further than the project expects a real one to. It's a point mass, and an oncoming target closes much of the distance itself. The zone wasn't trimmed by hand, and the manual says so.
- A hit is a probability on how close the warhead bursts, not the fragment model the bombs use.
- The NATO fighters that react and the AWACS in orbit can't fall yet. A hit leaves them "damaged" and the log says "NON CADE" (doesn't fall). Their damage is for node 82, the AI. A damaged airliner from the calendar squawks emergency and carries on with its flight plan.
- The side doors and the rail aren't in the 3D model, so the outside views don't show them.
- No tape has a real mission with a launch, because the test pilot doesn't fire. Losing a lock to the Sun or a cloud in flight, and seeing a launch at night, are written but have no test of their own.
- Nothing has been flown by hand yet. Next is node 82, the AI.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Missiles: public sources named in the project's research files 16, 17, 29 and 33, each value with its confidence grade or marked ESTIMATE. The side launcher is fiction. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #stealth #determinism #devlog
