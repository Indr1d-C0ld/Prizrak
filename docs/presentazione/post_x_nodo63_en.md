PRIZRAK — node 63: a soundtrack in minor keys, and the radio finally speaks

Version 0.67.0.

Node 63 ships as 0.67.0, because 0.66 was already taken and versions only go up. It brings music, real voices on the radio, and the fix for the dither defect I reported last time. The numbers are the project's, from its build notes and manual. I didn't re-measure them. The commit says plainly that nobody has listened to the music or the voices yet, and that the Russian still needs a native speaker.

Two images, from the project's bench before the final build, with the Italian text as it is:
- istantanee/nodo63_bordi_v0670.png: the same frame as last time, drawn by the engine in 256 indexed colours. Left, bare pixels. Right, BORDI LISCI with the fix: the dither stays dither.
- istantanee/nodo63_opzioni_v0670.png: the GENERALE tab, with the new MUSICA section, VOCI DELLA RADIO, and the new MISSIONE heading from the fix I asked for.

THE HIGHLIGHT: ONE SCORE, TWO SOUND CARDS
Six pieces written for the game, all in minor keys:
- Theme: menus and options.
- Briefing: before take-off.
- Stealth: in flight, as long as nobody locks on.
- Action: when the PERICOLO light comes on, and half a minute after it goes off.
- Victory and defeat: the debriefing, depending on the outcome.

It crossfades between pieces in 2.5 s. SCHEDA SONORA plays the same score in one of two styles: a Roland MT-32, with its reverb, or Sound Blaster FM. They're the project's own imitations of those machines, not recordings of them, with no samples and no quotes. Alt+M turns the music on or off at any time, and the choice is kept.

THE VOICES
On air, people speak the local language: Russian for our side, German for East German civilians, English in the West. The subtitle strip stays in Italian and says the same thing. The voices are synthetic, made with Piper from openly licensed voice models and joined word by word. Callsigns and numbers come digit by digit, as on a real radio. A phrase the phrasebook doesn't know stays a mumble, and where reception is poor, words drop out. The project says it covers all 8,691 phrases of one day of radio traffic. VOCI DELLA RADIO turns them off and brings back the old mumble.

CORRECTIONS
- The dither defect from my last post is fixed. Smoothing now recognises the 4×4 dither by its 4-pixel period. On the project's frame, dither pixels touched by smoothing fall from 12,343 to 1,453 out of 78,154, all where dither meets another colour. The manual now says so.
- The manual's cost for smooth edges goes from about 2 ms a frame to about 5.
- The radio is no longer only a mumble.

By the project's notes all 444 tests pass, the test pilot's fingerprint hasn't moved, 544F89B58F72AB35, and tapes stay faithful. Neither music nor voices enter the simulation.

WHERE WE ARE, HONESTLY
- Nobody has listened to the music or the voices. Levels and balance are still to be set by ear.
- The Russian is the project's own, rough, and still needs a native speaker to check it.
- In the image, MORSE DELL'ARK and VOLUME EFFETTI read 0 while the music shows its default 7. Both defaults in the code are 8, so it looks like a bench setting, but I didn't check.
- Still no flying by hand, and no whole mission run through to the score.
- Loadout and release are still on hold.
- Next: quick game, then the editor.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits and landing: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #chiptune #MT32 #SoundBlaster #devlog
