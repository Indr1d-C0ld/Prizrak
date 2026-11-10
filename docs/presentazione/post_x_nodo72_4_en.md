PRIZRAK — 0.72.4: switches that used to say NOT CONNECTED now do something

Version 0.72.4.

The cockpit had a handful of switches whose tooltip said NOT CONNECTED. Six of them now work: reduced radar power, the recorder, the computer's mode, the fuel sequence, the SPO-15 volume and the trim hat. The details are the project's, from its build notes and manual. I didn't re-measure them. The test pilot's fingerprint is unchanged, 104F47F961AB2EEA.

No images: the panels look the same, and what changes is what the switches do.

THE HIGHLIGHT: THE WAY HOME
The navigation panel's NAV / ATT / RIT selector now chooses where the computer steers you.
- NAV, the default, and ATT steer to the next waypoint. ATT doesn't change the attack symbols: the weapon system decides those.
- RIT means "return": everything points at the Sosna, the HUD's heading marker and triangle, the panel's first line, the NAV and SAU pages ("VERSO LA BASE", towards base), and the autopilot in ROUTE mode. At 3 km the autopilot switches to orbiting the base at that distance. The landing is yours.
- The flight plan stays where it was. Back in NAV you pick up at the next waypoint, and a waypoint only counts when you actually reach it.

The 3 km orbit is the game's own proposal.

THE REST
- POT.RID, on the radar panel: reduced power in every weather radar mode, 3 kW instead of 9, including terrain mapping and ground modes. Less range, and harder to hear for anyone listening. Until now only the RID mode did that.
- REG., the recorder's master switch: down, the tape stops, no marks are written, and the debriefing gets no turret picture, not even the one from 0.72.2 drawn off screen. The REG key on the recorder page can't restart it while the switch is down. The MARK button now really puts a mark on the tape.
- SEQ., the fuel sequence, AUT or MAN. In AUT the sequencer draws from all open tanks in proportion and the centre of gravity stays put. In MAN tanks empty one at a time, front tank first, and the centre of gravity moves aft, up to 37 cm after 3.1 t. The CG light goes out beyond 15 cm and now reads the real shift. Close the front pumps or go back to AUT. AUT stops it getting worse but doesn't put it right. A holed or closed tank also moves it, and the light says so. The order of the tanks is a game proposal, and 15 cm is an estimate.
- SPO-15 volume: the radar warner finally sounds in your headset. Two short rising notes when a new radar enters its list. Once you're locked, a trill every half second while the lock lasts. A rotating radar that drops out and returns each sweep gives the two notes every turn. 0 silences it, and it starts at half. The real tones weren't found, so these two are synthetic, the project's own, and they're sound only.
- The trim hat on the stick answers, but only to say it isn't needed: the fly-by-wire trims by itself.

Still not connected: STAZ., GETTO, PROGR., DISTURBO, LOCALIZZ., IFF emergency and IRST. Countermeasures, electronic warfare and the infrared tracker don't exist yet.

Tapes from before 0.72.4 replay with these switches disconnected, as they were then, so they stay faithful. The notes list the tapes re-checked: the four kept from 0.54, 0.67 and 0.70, and "Porta aperta" from the video's shot list.

CORRECTIONS
- In my 0.72.1 post I wrote that the SPO-15 was silent and its volume knob not connected. It now sounds, with the volume on the knob.
- The recorder: my 0.72.2 post said the debriefing now always gets a turret picture if a bomb is falling. That's still true, unless you switch the recorder off.

WHERE WE ARE, HONESTLY
- The notes don't say anyone has heard the SPO-15 tones in flight, and the tones are invented.
- Nobody has flown home on RIT by hand, since nothing has been flown by hand yet.
- Still no countermeasures, no IFF emergency code, no IRST, no career, and no whole mission run through to the score. The wider loadout and the cannon are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22. E-3 and APY-2: the project's research file 06. 1983 timetables: Departed Flights. Aircraft performance: Eurocontrol Aircraft Performance Database. Radio rhythm and read-back errors: FAA reports, by way of the research notes. Other air traffic, military, radio and radar sources are named in the project's research files 13 and 23. Gear load limits, landing and the training circuit: NASA test on the T-38 and MiG-21 and MiG-29 data, by way of the project's research file 25. Soviet regimental training, classes and minimum heights: the project's research file 05. Belly landing, ejection, ditching and search: research file 24. Base and authentication, including the Safronov and Rust cases: sources named in the project's research file 26. Structure, fatigue and damage: US military specifications and technical reports named in the project's research file 27. Helmet, visor and the pilot's body, with the FAA table of useful consciousness: research file 28. Sounds: CC0 originals from Freesound, listed by title, author and page in the project's sound credits, and two synthetic warner tones of the project's own. Radio voices: generated with Piper from the voice models ru_RU-denis, ru_RU-dmitri, de_DE-thorsten (Thorsten Müller) and en_US-joe, all CC0; en_US-norman and en_US-john, public domain (LibriVox, Bryce Beattie); de_DE-mls, CC-BY 4.0 (M-AILABS); en_GB-vctk, CC-BY 4.0 (VCTK, University of Edinburgh). They're listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #stealth #simulation #cockpit #avionics #devlog
