PRIZRAK — 0.83.1: every label in the cockpit back inside its frame

Version 0.83.1.

A drawing correction after node 83, asked for by the user. Every label on every cockpit panel has been put back in order, and a test now checks them. The numbers are the project's, from its handover and README. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours and saved at twice the size, with the Italian text as it is. Each shows the same console as it was (top) and as it is now (bottom), below a red line, from the handover's comparisons:
- istantanee/nodo83_1_confronto_console_d_v0831.png: the right console. Before, the switch positions sat on the knobs and on each other ("SPE ATT ING", "SP 1+2"), "NAV" and "TERRENO" ran outside their frames, the sensor labels sat on the frame line, and the oxygen panel read "FRED CALD". After, the positions sit on an arc around each knob, every name is inside its frame, and "FREDDO" and "CALDO" are written whole.
- istantanee/nodo83_1_confronto_console_s_v0831.png: the left console. Before, "FERMO PC" was written across the throttle guides, "ACCENS." sat on the frame, the light switch positions crowded each other, and "SILENZIO" left its frame with the cover open. After, the knobs are spaced out, the labels line up, and the throttle legend has "RADAR EMISSIONE" and "CAMPO TORRETTA" in full.

THE HIGHLIGHT: SEVEN RULES AND A TEST THAT CHECKS THEM
The rules are written in the code:
- a label stays inside its frame and touches nothing else;
- a rotary selector's positions sit on an arc at the same radius, and the pointer points at a written position;
- the captions in a row share one line;
- a word has one abbreviation in the whole cockpit;
- a label that doesn't fit is moved or abbreviated, never shrunk or cut;
- a label doesn't move when its control changes state.

Every panel label now goes through one layout routine that measures it from the actual ink. The test checks every view in 21 states: every selector in every position, every light on and off, the throttles along their whole travel, the longest readings the flight can write. It compares the boxes with each other, and also checks that under every box the drawing without labels is pure background, which catches knobs, light halos, lines and screws that aren't in the boxes. On its first pass it found about forty defects that hadn't been seen by eye.

ONE SURPRISE
The plan assumed tapes record actions, not clicks. They record clicks, as screen points. Moving a control would make an older tape that clicked it diverge. So the old control layout is kept word for word, and a new replay rule sends older tapes' clicks to the controls where they were then.

By the notes all 727 tests pass, seven of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, and all 26 reference tapes replay faithfully.

CORRECTIONS
- My node 83 post left out the two console images because the panel labels overlapped. They're the ones above, now in order.

WHERE WE ARE, HONESTLY
- Three spots pass the rules but still look tight by eye: around the bays selector, around NAV, ATT, RIT, and around the jammer's SPE, ATT, ING.
- The radar's seven-position mode selector still has no labels on its arc, because they don't fit. The chosen mode is written below it.
- The SPO-15, the signature panel and the inside of the screens are drawn elsewhere and don't go through the new layout.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #cockpit #pixelart #UIdesign #testing #devlog
