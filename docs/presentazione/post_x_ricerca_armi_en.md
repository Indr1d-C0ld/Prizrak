PRIZRAK — research before code: weapons, ballistics and damage

No version number this time. This is a stage, not a node: the research that opens the weapons programme, nodes 73 to 80. No code has changed yet, and node 73 has only just started. The details are the project's, from its plan and four new research files, written in Italian.

Two images, drawn by the engine in 256 indexed colours, with the Italian text as it is. These are documents, so the images show what the game has today, from the 0.73.0 build, one node later:
- istantanee/ricerca_armi_hawk_v0730.png: the HAWK battery near Reiterswiesen in the Prizrak's TV sensor at ×3.5, from 120 m and about 1 km out: launchers, radars and trucks. The research found it's an American battery. Taken with `prizrak --da 50.1635,10.0742,120,45 --vista sensore --istantanea-volo <file> 6`.
- istantanee/ricerca_armi_kab_v0730.png: the cockpit on the attack run, with the ARMA page on the right-hand screen: the two KAB-500L, the launch zone from 2.3 to 5.4 km and a 15-second fall. Taken with `prizrak --da 50.180508,10.022447,1000,90 --attacco --pagine 0,1 --istantanea-volo <file> 4`.

THE PLAN
Eight nodes, one at a time, because they touch the same files:
- 73: common ballistics for everything that falls or is fired, with wind and air density from the weather.
- 74: warheads and damage on bodies, vehicles and aircraft, with fire and secondary explosions.
- 75: the Prizrak's loadout and bays, with a loadout screen before take-off.
- 76: the internal cannon.
- 77: the Prizrak's air-to-air missiles.
- 78: NATO's weapons and their AI: fighters with real missiles and guns, short-range air defence, doctrine.
- 79: countermeasures, ours and theirs.
- 80: our own side's air defences and fighters, and the risk of being shot down by them.

The level of detail is set in writing: a game simulator. Point-mass trajectories with drag by Mach number, guidance at the level of game behaviour, effects from published formulas and public tables. No classified data, no real operational procedures, nothing finer than the game needs.

THE HIGHLIGHT: WHO WAS ALLOWED TO SHOOT
Four research files, about 45,000 words between them: the Prizrak's armament, NATO's weapons and rules of engagement, effects and countermeasures, and the Soviet and East German defences. The findings that matter most for the game aren't numbers. They're about who could decide what:
- In peacetime, air policing over West Germany belonged to the three Western powers until October 1990. The Luftwaffe's alert F-4Fs couldn't scramble against a track over Hesse. Only Americans or British could. The game will change accordingly.
- US Army air defence manuals of the early 1980s give an example: under WEAPONS TIGHT, a lone aircraft, very low, around 300 knots, that can't be identified and isn't attacking, is not engaged. It's tracked. The research file notes that this is exactly the Prizrak at night.
- On our own side the danger is different. Around the Prizrak's base and its road to the border, two Soviet networks and two East German ones overlap. That's an estimated 200 to 300 anti-aircraft weapons for one army on a 50–80 km front, some of them with no IFF at all. For a secret Soviet aircraft the risk isn't being shot down on purpose. It's being shot down by mistake. In peacetime only a Soviet officer at Wünsdorf could open fire.

CORRECTIONS TO THE PROJECT'S OWN FILES
Each research file starts with what the earlier files got wrong. Some examples:
- The HAWK batteries in Hesse in 1986 were American and Belgian, not German. The one near Reiterswiesen in "Porta aperta" is American.
- In 1986 the Bundeswehr still had the Redeye, not the Stinger.
- A rocket-boost figure for a Soviet runway bomb turned out to belong to a Second World War weapon, and a related detail came from a script for a game mod. Both are struck out, and there's no serious source to replace them.
- The KAB-500L, the one weapon in the game today, weighs 534 kg, not 525. The often-quoted 450 kg warhead traces back to a single site, and the research file uses 360.
- The bay launcher for the R-27 carries only the radar-guided R-27R, not the infrared R-27T, so the user took the R-27T and the R-24 out of the bays.

Every value carries its source and a confidence grade: A for a primary source or two independent ones, M for one reliable source, B for a weak one. Anything else is marked ESTIMATE or GAME PROPOSAL.

THE MANUAL'S THIRD VOLUME
In the same commit, seven chapters of the manual's history volume, about 13,000 words: the two games this project grew from, the Prizrak itself, Soviet frontal aviation, NATO air defence in the 1980s, the theatres, ranks, classes and decorations, and Cold War incidents. Chapter 7, on the weapons, will be written from these four files.

WHERE WE ARE, HONESTLY
- Three lines of research were stopped by a safety filter and were not resumed, rephrased or moved elsewhere, as the plan requires: the opening fuzes of the RBK cluster bomb dispensers, the shaped charges of submunitions, and the motor and warhead of the Rapier missile. The Rapier defended RAF bases to the north-west, outside the Fulda sector, so it stays out of the engine.
- Because of that, the user has taken cluster bombs and dispensers out of the Prizrak's weapon list.
- Many performance values are declared estimates. "Ready for the engine" in these files means there's enough to write a data file with its estimates marked, not that the value is true.
- None of this flies yet. Until node 73 lands, the game has the same two weapons as before: the KAB-500L and the HAWK's missile.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Weapons, units, doctrine, effects and countermeasures: public sources named in the project's research files 29 to 32, among them US Army field manuals of the 1980s, the 1961 THOR fragment equations, Rothermel's fire spread model with Anderson's fuel models, NRL work on chaff, nikemissile.org, GlobalSecurity, Wikipedia and Russian- and German-language references, each with its confidence grade. Earlier research files and the full list of game data sources are credited in my previous posts and in the project's files.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data are credited above.

#flightsim #gamedev #indiedev #ColdWar #simulation #research #militaryhistory #ballistics #airdefence #FuldaGap #devlog
