PRIZRAK — node 86: the same bomb, four different verdicts

Version 0.86.0.

Node 85 let you choose the situation: cold war, crisis, limited war or conventional war. Node 86 makes the debriefing judge you by it. The same act now scores differently at each step, and every penalty names the rule you broke, the same rules the briefing gave you on its second sheet. Like everything in the game this is a game model: the penalties are game proposals, declared as such in the manual. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours at twice the size, with the Italian text as it is. The project's tests made them, on a deliberately short test flight: "Cintura nord", the aircraft still on the runway, one test bomb set off on a NATO radar that isn't the assigned target, and the flight stopped after four seconds. Because it's stopped, the base mark is 2 out of 5, and the outcome reads FALLITA, "failed".
- istantanee/nodo86_stesso_volo_guerra_fredda_v0860.png: in cold war. "Rule 'On the ground': weapon used in cold war: you don't strike, ever. Mark 1." Then "Rule 'Deniability': the evidence points to suspicion. Mark −1". Final mark 1, "pessimo", "very bad".
- istantanee/nodo86_stesso_volo_guerra_limitata_v0860.png: the same flight in a limited war: "Rule 'On the ground': unassigned military target (AN/TPS-43E), and 4 others. Mark −1". From 2 down to 1.
- istantanee/nodo86_stesso_volo_guerra_convenzionale_v0860.png: the same flight in a conventional war. No penalty line, only "target not hit". Mark 2.
- istantanee/nodo86_guerra_allargata_fuori_zona_v0860.png: limited war again, with a second test bomb outside the operations zone. The first line is "The war has widened because of this flight: a hit outside the zone." Then "Rule 'Beyond the border': a hit outside the zone of operations. Mark 1."

THE HIGHLIGHT: THE SITUATION IS PART OF THE ORDER
In cold war and in crisis you don't strike, ever: any weapon used on the ground is a mark of 1, and in a crisis air-to-air is allowed only in self-defence. Once a war has begun, a bomb is judged by where it falls and what it breaks. In a limited war an unassigned military target costs a point, but a hit outside the zone, or on a protected site, widens the war. That's a mark of 1, the debriefing writes it first, and the theatre goes to open war. In a conventional war an unassigned military target costs nothing, and earns nothing either. Evidence left to the enemy also weighs by step: on the same flight, a photograph and a silhouette in NATO's hands cost 2, 2, 1 and 0 points at the four steps. Once a war has begun, only evidence on the aircraft itself counts, not the fragments of your own bombs.

THE REST
- The limited war now has a zone for judging, the "Fulda sector", from the Sauerland to the Tauber. It's one zone for all four missions, because it belongs to that war and not to any one mission.
- In a crisis, the tension you add counts one and a half times.
- A sortie coefficient sits next to the outcome: 1 with standard flight rules, 0 in red with the aids on. There's no career to weigh it in yet, so for now it's only shown.
- In cold war and in crisis, the default load is empty bays and an empty gun. If you load weapons anyway, the loadout screen warns you in red that you'll answer for it in your mark, and still lets you take off.
- The debriefing's long remarks now wrap before the sheet's edge.
- No new key.

By the notes all 824 tests pass, eight of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C, and its "Porta aperta" mark is still PARTIAL 3. All 32 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My node 85 post said scoring per step would be node 86. It's here.
- My node 85 post said a limited war had no zone of its own yet. It now has one for judging. On the map and for the defences it's still to come.
- My 0.84.1 post said the summary page's long lines ran off the right edge. They now wrap inside the sheet.

WHERE WE ARE, HONESTLY
- The zone isn't drawn on the map and doesn't change what the defences do. That's node 93.
- The penalty values are game proposals.
- The in-flight tests are four-second flights with a test bomb. No whole flight has been judged at any step except conventional war, and the full mark of 5 in a limited war is tested only on the table.
- Some of the briefing's rules aren't judged yet: identification criteria and authorisation by radio don't exist in the game, and neither do emissions as a rule of their own or jettisoning the load.
- An empty-bay take-off hasn't been flown.
- The sheet still offers no mission in cold war or crisis. Those come with node 87.
- Nothing has been flown by hand.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The conflict steps, their rules of engagement, the zone and the penalties are a game proposal built on the project's research. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gamedesign #stealth #debriefing #determinism #devlog
