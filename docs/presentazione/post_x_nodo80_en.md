PRIZRAK — node 80: a radar you'd rather keep switched off

Version 0.80.0.

The eighth node of the weapons programme: the Prizrak's air-to-air radar. On a stealth aircraft it's the loudest thing on board, so it starts switched off, and every second it transmits someone can hear it. It's a game simulation model on the radar equation the ground radars already use, with no second equation. It's modelled on the N010. That's a declared anachronism, because the N010 is later than 1986, and where it has no public figures the N019's are borrowed, said so in the file. The numbers are the project's, from its handover and README. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours and saved at twice the size, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_080=<folder> prove -tc="radar nel volo*"`, near the HAWK battery that fires in those tests, so you'll see PERICOLO and an engine fire:
- istantanee/nodo80_snp_v0800.png: the whole cockpit, radar transmitting in track-while-scan. The HUD shows "РЛС ИЗЛ СНП 50/4" (radar transmitting, СНП, 50° sector, 4 bars) and the tracks as small squares. The left screen's ВОЗД. page shows the range–azimuth picture with three tracks and 22 s of transmission so far.
- istantanee/nodo80_rnp_quadro_v0800.png: the ВОЗД. page enlarged, the radar locked on one target (РНП): distance 31.7 km, closing at 441 m/s.
- istantanee/nodo80_cannone_r_v0800.png: the cannon sight cropped from the HUD, taking its range from the radar for the first time: "Р 905" over the moving cross, "RADAR: AGGANCIATO · РНП", "D 0.91 Р".

THE HIGHLIGHT: EMITTING IS A CHOICE, AND IT HAS A PRICE
A three-way PUL switch on the right console turns it on: off, ready (ГОТ), transmitting (ИЗЛ). It takes 30 s to warm up. In ready it stays quiet, but it transmits for a lock you ask for and goes quiet again when you drop it, so you can get a distance with a few seconds on the air. That's a game proposal. Locks go to the silent sensor first: in ОПТ and helmet modes the IRST tries, and only if it sees nothing does the radar take over, saying so on the HUD. When the radar transmits, ground listeners and other aircraft's warning receivers hear the main beam where it looks and the side lobes elsewhere. Low power cuts the range and, more, the distance at which you're heard. Every second ends up in the debriefing and in the evidence, more heavily when locked.

THE MODES
- ОБЗ, the bar scan: echoes that last one frame. Sectors of 20°, 50° and 120°, with 1, 2 or 4 bars.
- СНП, track-while-scan: up to 10 tracks, the most threatening first.
- РНП, a single target tracked continuously, with memory and loss. With the gun armed in air mode it becomes АТК.
- 80 km on a fighter by the files, less from behind and looking down. A target flying across your line can vanish in the Doppler notch, and the terrain hides what's behind it.
- Handovers between IRST and radar, and from helmet to radar, each with its time. The radar never designates the ground.
- Tracks join the air list marked Р, and the IFF marks them like the others. You get the class after 2 s of lock, never the type.
- The cannon gets its range from the radar first, then from a laser, then from a fixed base. The IFF PERICOLO (danger) switch is connected, and using it leaves a clue to the east. The radar needs the generators, can fail and can be hit.
- No missiles yet, so no launch zone: that's node 81.

By the notes all 632 tests pass, 17 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it never touches PUL. Every reference tape replays faithfully, with no new bit on the tape and the flight core untouched.

ALSO TODAY, DOCUMENTS ONLY
Two new research files. File 34 covers Soviet air-to-air refuelling in the mid-1980s: what existed, what the pilot did, what NATO saw. My earlier posts listed refuelling as missing; now there's research for it, not a feature. File 35 covers little-known Cold War missions, as precedents for experimental missions, with documented facts kept apart from legends. Nothing enters the game for being there: the user decides.

WHERE WE ARE, HONESTLY
- Two web searches confirmed neither the N010's 80 km nor its 10 tracks. Its sectors, bars and times weren't found, so the N019's are used, and many values are estimates. Warm-up, low power and class recognition are game proposals.
- The HUD is crowded: with cannon and radar the cross, the arc, the range and a warning all sit in the centre. No text overlaps another, but symbols do. The radar's sector is written, not drawn. A 0.80.1 is expected.
- On the RCS page, the distance and signature columns run into each other ("102436,2" for 10 km and 2,436.2 m²). I've passed it on.
- No aircraft reacts yet to being locked: that's the AI node. The IRST still can't fail.
- Nothing has been flown by hand yet. Next is node 81, the missiles.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Radar: public sources named in the project's research files 02 and 33, each value with its confidence grade or marked ESTIMATE. Refuelling and missions: research files 34 and 35. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #radar #stealth #determinism #devlog
