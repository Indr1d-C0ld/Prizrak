PRIZRAK — node 82: the other side gets its weapons, and rules for using them

Version 0.82.0.

The tenth node of the weapons programme, and the first one about the other side. NATO's fighters and air defences now carry their own weapons, flown with the same ballistic and guidance engine as the Prizrak's, and they follow rules of engagement. Like everything else in the game these are game simulation models: masses, sizes and service data from the project's research files, many values declared estimates, and the engagement scheme a game proposal built on public manuals of the period. The numbers are the project's, from its handover and README. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian and Russian text as it is. The project's tests made them with `PRIZRAK_FOTO_082=<folder>`. The handover's outside views don't show the missile or the tracers, so I left them out:
- istantanee/nodo82_spo15_e_cabina_sotto_illuminazione_v0820.png: the cockpit while a Patriot battery tracks and fires. The SPO-15 warner has the MED and AGG (locked) lights on, PERICOLO (danger) is lit, and the HUD's warning zone reads "LANCIO MIM-104A Patriot DA Patriot di Hanau (2-43 ADA)": who launched, with what, from where.
- istantanee/nodo82_debriefing_chi_ha_sparato_v0820.png: the debriefing summary of "Porta aperta". One line says which battery fired, from which launcher, with what weapon, from how far, and under what permission: "WEAPONS FREE", because the aircraft wasn't identified as friendly.

THE HIGHLIGHT: WHO MAY FIRE, AND WHY
Every NATO unit now knows its level: peace, alert or war, from the mission and from the theatre's tension. In peace nobody fires at an aircraft that isn't attacking. The SAM sites track without an order to fire, fighters identify and escort, and the short-range guns stay in barracks. Anyone who is attacked answers at once, within a few kilometres. In alert, permissions come with delays drawn from the sortie's seed. In war, they're free. A unit that holds you and may not fire says so in the log: "tracked, not fired on". The debriefing writes who fired, with what, from where and with which permission.

THE REST
- Fighters carry AIM-9, AIM-7, Sky Flash and the gun. They have a radar warner and turn away from a missile they see. Hit, they fall or limp home.
- Nike Hercules and Patriot join the HAWK. Their radars go quiet for a while when they see an anti-radar missile coming. Now and then the HAWK tracks a wrong echo instead.
- Short range: Roland, Gepard, Chaparral, Vulcan, Stinger, Redeye and the 20 mm Rh 202, each with its own senses. Convoys' own weapons only fire back if attacked.
- The Prizrak survives better for its signature, not by a rigged chance. The same sensors see it later and closer than an ordinary aircraft. There's no hit probability anywhere: a shell hits if it passes through the aircraft's outline. For the NATO seekers the Prizrak now has an infrared signature too.
- Hits on the Prizrak damage components: shrapnel, blast, a direct hit. The SPO-15 hears the new radars in its bands.
- A tank can now be immobilised, not only destroyed. A missile's echo and its flame join the evidence.
- The Rapier stayed out, as decided.

By the notes all 696 tests pass, 28 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C: "Porta aperta" is a war mission, the HAWK had the same permission before, and none of the new units gets close enough to fire in its 480 seconds. All 24 reference tapes replay faithfully, the new 0.82.0 one included. No new key and no new bit on the tape.

CORRECTIONS
- My node 81 post said NATO fighters couldn't fall yet. Now they can.
- My node 78 post said the Prizrak had no infrared signature. Now it has one, for NATO's seekers.

WHERE WE ARE, HONESTLY
- No web search this time. Everything comes from the research files already in the project, and what they couldn't find stays a declared estimate.
- The long test where a real fighter pair escorts in peace and answers if attacked never got there: in 40 simulated minutes the pair didn't find the Prizrak. The same behaviour is tested outside the flight, not inside it. So there's no picture of a fighter launching.
- An AWACS being hit has code but no test, and the new units don't stay in the theatre between sorties or show on the map. The replay's top view doesn't draw the new missiles, and in flight they all wear the HAWK missile's 3D model.
- The debriefing line is long: it wraps over several lines and a word touches the page's right edge, as you can see. The image comes from a test scene with non-standard rules, noted at the bottom of the screen: they don't shoot you down.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. NATO weapons, air defence and rules of engagement: public sources named in the project's research files 04, 16, 23 and 30, each value with its confidence grade or marked ESTIMATE; the engagement scheme is a game proposal. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gameAI #airdefence #stealth #determinism #devlog
