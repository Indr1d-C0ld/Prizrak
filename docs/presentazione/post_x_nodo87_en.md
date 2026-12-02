PRIZRAK — node 87: the first missions without bombs

Version 0.87.0.

Until now, cold war and crisis had nothing to fly: every mission was a strike. Node 87 adds the first two without weapons, and they're the ones the game opens on. In "Poligono in casa" ("Range at home") you measure your own aircraft against your own side's radars. In "Misura" ("Measurement") you fly towards the border, without crossing it, to find the height at which a NATO radar starts to see you. The method is history. That the Soviets did it with a low-signature aircraft is fiction, declared as such in the manual. The numbers are the project's, from its handover and README, and the radar figures come from the game's own model, not from real performance. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours at twice the size, with the Italian text as it is. The project's tests made them. The flights are flown by a test pilot built for these legs, starting in the air and ending at the last waypoint, so each debriefing says "non-standard rules" and the sortie coefficient is 0:
- istantanee/nodo87_ordini_guerra_fredda_v0870.png: the orders sheet as it opens, "SITUAZIONE: GUERRA FREDDA", "ORDINI 2 DI 8". The six strikes are greyed out with their reasons. Order 15, "Poligono in casa", is selected: "your signature against the Seebergen battery, in four legs". Under it, order 16, "Misura": "towards the border without crossing it: at what height the Wasserkuppe sees you". Both are night missions without weapons.
- istantanee/nodo87_briefing_poligono_in_casa_v0870.png: special order no. 15, 22:30. "Peace. The Seebergen battery and the Inselsberg station know about the flight. Nobody else." Four legs at 2500 m, closed by 22:52: head-on and clean; tail-on with the turret out; head-on with the bays open; a turn showing the belly. IFF off, so they measure the echo. Empty bays. The circuit east of Erfurt is on the map.
- istantanee/nodo87_frase_della_stazione_v0870.png: at night, after the first leg. The range station, call sign POLIGONO, reports on the radio: "TRATTO 1: VISTO / A 42 KM SNR-75", leg 1, seen by the battery's fire-control radar. The strip below gives the next leg: "turn left: the battery behind you, heading 090. Turret out".
- istantanee/nodo87_debriefing_poligono_in_casa_v0870.png: the debriefing. Four valid legs out of four, RIUSCITA ("success"), mark 5, with the circuit flown on the map.

THE HIGHLIGHT: A MISSION WHOSE TARGET IS YOURSELF
A leg is a short stretch with conditions: height, aspect, bays, turret, IFF off. Each one has a tolerance, and those tolerances are game proposals. The leg counts if it closes by itself and every measurement stays within them. The outcome is valid legs out of legs asked, in place of targets destroyed. After each leg of "Poligono in casa", the station says on the radio whether the battery saw you, and from how far. In "Misura" nobody tells you anything in flight: you find out in the debriefing. That's also where a new page appears for these missions, a table of detection distances. For every leg and every radar it gives the hits, the first and last distance, and how the aircraft was at the first hit: bay, turret, aspect. Those numbers are the model's, untouched. In the test flights, opening the bay made the battery see the Prizrak from much further away, and in "Misura" the NATO radar went from not seeing it at all to seeing it between the lowest leg and the next.

THE REST
- "Poligono in casa" is offered in cold war and in crisis. "Misura" is offered only in cold war: in a crisis "you don't go and show yourself at the border".
- "Misura" fails if you cross the border, if the other side's fighters get airborne, or if someone takes a photograph. One short crossing with no evidence is a mark of 2, not 1.
- Both missions go into node 86's judgement without changing it: same base mark, same penalties.
- The empty-bay take-off is now tested in flight.
- In the debriefing, self-defence now counts only fire from the other side. A shot from your own side no longer counts as "they fired first".
- No new key.

By the notes all 832 tests pass, eight of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 33 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My node 85 and node 86 posts said the sheet offered no mission in cold war or crisis. It now offers two in cold war and one in crisis.
- My node 86 post said an empty-bay take-off hadn't been flown. It has now, for the first 90 seconds. An empty-bay landing hasn't.

WHERE WE ARE, HONESTLY
- Neither mission has been flown whole from the Sosna base: the test flights start in the air and end at the last waypoint. Nothing has been flown by hand. The tolerances are tuned on the test pilot, and nobody knows yet whether a person can hold 530 m above sea level at night at 600 km/h.
- A known defect, to be fixed: the fourth leg of "Poligono in casa" asks for the bay closed but doesn't check it, and in the test flight it was measured with the bay still open.
- During "Poligono in casa" the Pact chain still treats you as it did at node 84: the battery holds you and doesn't fire, Seebergen asks Wünsdorf, and the radar warner sounds the whole time. That's odd for a test "at home".
- Failing "Misura" because of fighters or a photograph is tested only on the table.
- I've left the detection tables out of this post on purpose. They're the game's own model, but they are still tables of radar distances.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The two missions, their legs and tolerances are a game proposal built on the project's research; a Soviet low-signature aircraft is fiction. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #stealth #radar #gamedesign #missiondesign #determinism #devlog
