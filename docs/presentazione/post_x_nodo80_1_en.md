PRIZRAK — 0.80.1: a HUD with a place for everything, and a clear centre

Version 0.80.1.

A correction stage after node 80, the one my last post said was coming. The HUD is reorganised, the radar got the tests it was missing, and the projection unit under the HUD glass has controls. No new key, no new bit on the replay tape. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, each a before/after pair: 0.80.0 on the left, 0.80.1 on the right. They are drawn by the engine in 256 indexed colours, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_0801=<folder> PRIZRAK_FOTO_0801_SUFFISSO=dopo prove -tc="riordino dell*,pagina RCS*,unità dell*"`, and the "before" images came from a separate 0.80.0 build. I used the side-by-side pairs from the handover as they are:
- istantanee/nodo80_1_cannone_radar_prima_dopo_v0801.png: the worst case, the HUD glass at 3×. The cannon is armed, IRST and radar are both locked, and there's a voice line and a long test warning. Before, the warning sat over the sight in the middle of the glass. After, the centre holds only symbols. The warning takes five short lines at the bottom left, with a bar on its edge. The sensor status is at the bottom right, and "RADAR: EMISSIONE" (radar transmitting) is on the voice line.
- istantanee/nodo80_1_irst_radar_prima_dopo_v0801.png: IRST and radar locked on the same target. Now each has its own mark, the IRST's circle with the radar's square inside it, and there are two distances at the bottom left: "D 0,90 Р" from the radar and "D 0,92 Л" from the laser.
- istantanee/nodo80_1_unita_hud_prima_dopo_v0801.png: the face of the projection unit below the glass, enlarged. Before, it was blank. After, it has four controls: ЯРК (brightness), СЕТ (grid), Д/Н (day/night filter) and ФКП (the photo recorder's lens and light).
- istantanee/nodo80_1_pagina_rcs_prima_dopo_v0801.png: the RCS page. "PAR 102436,2" is now "PAR 10 2436", with a gap between the columns.

THE HIGHLIGHT: FIXED ZONES, AND NOTHING WRITTEN ON THE SIGHT
Until 0.80.0 each part of the HUD wrote wherever it found room, and a line that would collide moved down. Now the glass has fixed zones, the same in every mode:
- top left: the mode, the weapon, and the go/no-go cue (ПР, ОТВ, SGANCIO);
- top right: the route;
- above the tapes: the flight values, which are throttle, Mach and G on the left, and speed, vertical speed and range on the right;
- bottom left: firing data (three lines) and warnings (up to five lines of 16 letters);
- bottom right: sensor status (seven lines), and the voice line below it.
The centre and a narrow channel below it carry no text at all: sight, marks, the ОПТ circle and the ВС band. A test checks that on 229 HUDs in 16 scenes. The horizon and the pitch ladder still move with the world, so when they leave the centre they can meet text, and the text wins, as before. The tapes are shorter, 74 points instead of 88, to make room at the bottom.

THE REST
- When the radar transmits, its status line is always the first one, highlighted, with a filled mark in front of it that blinks twice a second. That's a game proposal: by day the HUD's bright green and normal green are hard to tell apart.
- The radar's search sector is now drawn as a small bar beside "РЛС ИЗЛ ОБЗ", showing the width, the bars and the sweep. The "50/4" figures left the HUD and stay on the ВОЗД. page.
- Many HUD labels are shorter, for example "TORRETTA: CABRA" (turret: pull up) and "CABRATA AUTOM." (automatic pull-up). The log, the Ekran strip and the debriefing keep the full text.
- The projection unit's four controls are clickable, with the usual labels. Brightness has four steps. The grid switch is the same thing as the grid key, and it follows the key. The day/night filter dims the symbols and drops their dark outline. The photo recorder light is lit while it's taking pictures. Brightness and the filter only change the drawing. A web search found nothing on what the real ILS-31 had on its face, so the controls, their names and their effects are all a game proposal.
- Seven new radar tests cover things node 80 hadn't checked: a failure caused by time on the air, rain shortening the range, the real air traffic from the calendar, a lock from the HUD cursor, the debriefing lines, and a tape recorded with the radar on and replayed faithfully. One of them found a real defect. A ground listener was meant to log the strongest evidence when it hears you transmit while locked, but in practice it almost never did. It's fixed now behind a replay rule, since it changes the mission's verdict, not the flight.

By the notes all 648 tests pass, 16 of them new. One existing test changed in three places, because it looked for positions the reorganisation moved. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, and every reference tape replays faithfully, the new 0.80.1 one included.

CORRECTIONS
- My node 80 post said the RCS page columns ran together. That's fixed. The 2,436 m² it showed was right, though, and so was the 284.9 m² in the same picture. The tests fly into the HAWK battery's fire, and the logs show a fragment jammed the bays open and hits on the skin multiplied the signature by 30. The figures work out to the decimal. Nobody opened the bays.
- My node 80 post said the radar's sector was written, not drawn. Now it's drawn.

WHERE WE ARE, HONESTLY
- Nobody has flown the new HUD yet. All the project has looked at are still pictures, by day only. Whether five short warning lines and the values above the tapes read well in flight is for a pilot to say.
- The big changes are for the user to judge. The go/no-go cue is now far from the sight, the flight values are at the top, and the warnings are split into short lines.
- If everything is on at once, a status line can find no room and isn't written, and the last one in the order is "AGG", the warning that a radar has you locked. That never happens in the 16 scenes, but the order may need changing.
- The radar's search sector follows the aircraft's nose, not the horizon. At altitude, with the nose 6–7° up, a target at the same height can slip out below the four bars as it closes. It's in the manual now, and proposed for the catalogue.
- The day/night filter makes the symbols harder to read against a bright sky, by design.
- Next is node 81, the missiles.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. HUD and radar: public sources named in the project's research files 02, 10 and 33. The HUD zones and the projection unit's controls are a game proposal. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #HUD #radar #UIdesign #devlog
