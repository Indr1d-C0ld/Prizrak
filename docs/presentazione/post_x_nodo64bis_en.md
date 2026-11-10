PRIZRAK — node 64 bis: the engine directs its own trailer

Version 0.68.0.

Node 64 proper, the quick game, isn't done yet. This "bis" came first: an intro that plays at every start, and a promotional video. Both are filmed by the game's own engine from a shot list in plain text, so you're seeing the game and not a mock-up. The numbers are the project's, from its build notes. I didn't re-measure them. The commit says plainly that nobody has watched the intro on a real screen, or listened to the audio of the intro or the video.

Attached: the video (see the note at the end on which file).

THE HIGHLIGHT: A DIRECTOR INSIDE THE GAME
A new module reads a list of shots from a text file. A shot can be:
- a flight placed where it's needed;
- the test pilot's mission, or a recorded tape at a chosen second;
- the options pages;
- a title card.

It joins them with dither dissolves, typewriter text and cinema bars. Change the file and you change the film, without touching the program. The recorder runs the shots at 30 frames a second straight into ffmpeg. A script then frames the 4:3 picture in 16:9 at 1920×1080 and adds the caption boxes and the music.

THE INTRO
About a minute at every start, with its own piece, "intro", building up, on MT-32 or Sound Blaster like the rest of the score. The text is in Italian, typed out over the theatre, the Sosna at night and the cockpit. Any key, a click or Esc skips it. A launch switch turns it off for people working on the game.

THE VIDEO
Every part of the game so far, each shot with an English caption and the main theme underneath. The flying shots come from the test pilot's "Porta aperta" tape. The video stays outside the repository and is remade with one command. The one attached was re-shot with the next version, 0.69.0: 5 min 48 s, with two extra shots for the quick game and the editor, which are my next post.

CORRECTIONS
For many posts I've ended with "loadout and release are still on hold". That was too broad. What's on hold is the wider mission loadout and the cannon. The laser-guided KAB-500L, released from the internal bay with its release window, has been in the game all along, and the video shows it.

In the first cut of the video, the CONTROLS shot showed the TASTI tab almost empty. The video is recorded without a window, and the options page had no controls attached. I reported it. It was fixed in 0.68.1, and the attached cut shows the full list.

By the project's notes all 447 tests pass, the test pilot's fingerprint hasn't moved, 544F89B58F72AB35, and tapes stay faithful.

WHERE WE ARE, HONESTLY
- The intro and video audio haven't been checked by ear. The same goes for the music and the radio voices from the last version.
- Still no flying by hand, and no whole mission run through to the score.
- Next: the quick game, then the editor.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits and landing: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #trailer #MT32 #devlog

---
Note for posting (not part of the post): the full video, extra/video/prizrak_promo_720p.mp4 (89 MB, re-shot at 00:19 on 8 November), runs 5 min 48 s, which needs an X account that allows videos over 2 min 20 s. Otherwise attach extra/video/prizrak_intro.mp4 (64 s, 1920×1080, Italian text) and change "Attached: the video" to "Attached: the intro".
