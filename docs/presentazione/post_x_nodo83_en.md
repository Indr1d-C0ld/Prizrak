PRIZRAK — node 83: countermeasures that save the aircraft and give you away

Version 0.83.0.

The eleventh node of the weapons programme: countermeasures. Flares, chaff, an onboard jammer and a missile launch warner, for both sides. Like everything else in the game they're game simulation models, kept at the level the project's plan sets: a seeker looks at the brightest centre in its field, a chaff cloud is an echo, a jammer is a threshold. Nothing finer than the game needs. The numbers are the project's, from its handover and README. I didn't re-measure them.

Three images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them with `PRIZRAK_FOTO_083=<folder>`, from a "Porta aperta" tape where the test pilot presses the countermeasures key every 20 seconds:
- istantanee/nodo83_bengala_di_notte_da_fuori_v0830.png: night, outside view. The Prizrak dropping flares, two lines of burning points falling behind it.
- istantanee/nodo83_bengala_di_notte_da_lontano_v0830.png: the same a little later, after four salvos. That's what anyone on the ground sees.
- istantanee/nodo83_debriefing_contromisure_v0830.png: the debriefing summary. "Countermeasures: 18 flares and 24 chaff dropped. No missile followed a flare. Launch warner: 1 launch seen. The cost: one flare, seen by the mission's battery, and 2 more times: they're in the evidence."

THE HIGHLIGHT: GEOMETRY, NOT DICE
Flares and chaff are real objects in the world, whoever drops them. An infrared seeker, ours or theirs, points at the centre of what it sees in its field. So a flare works or not because of where it is and when it burns. Seen from the side it can pull a missile away. From behind it works only if you turn. With the afterburner lit it struggles to beat your own engines. Seekers come in a few classes from the research files, and the later ones are harder to fool. A chaff cloud is an echo among the others in the sky. It fools radars that look at distance, not those that look at speed, because a cloud that hangs still sits in their blind spot. The onboard jammer, modelled loosely on a Soviet deception set, breaks some radars' lock. But some radars and semi-active missiles simply point at the noise. In the game the jammer helps little, and the handover says that's what the research files' data give, not a choice.

THE PRICE
Every countermeasure is a signal. Flares at night are seen from far off, chaff stays on the radars, and a jammer can be heard. They save the aircraft and burn deniability, and whoever sees them adds to the evidence. In the image above, a whole sortie's flares were wasted against a radar-guided missile, and the debriefing says so: no missile followed a flare, yet the flares were seen.

THE REST
- A launch warner (ПУСК light, voice, the bearing in the log) sees the flame of an infrared missile behind you. It also lights PERICOLO.
- The countermeasures panel's programme selector and the jammer switch are now connected, with programmes of one to eight flares and an automatic mode. All game proposals.
- A new key, Caps Lock, fires the programme, as the LANCIO button does. It takes bit 60 on the replay tape, leaving 61–63 free. The manual's key appendix has it.
- NATO fighters drop flares and chaff against our missiles too: our R-73 and R-60M can be pulled away.
- Missiles now stop guiding below a minimum speed, and a warhead's blast has a duration, not just a peak.
- The Patriot now flies on its source's motor, as the user decided after 0.82.1. It's faster, and at its declared maximum range it arrives too slow to guide, so its useful range in the game is shorter. That hasn't been measured yet.
- The replay's top view now draws chaff clouds, flares and node 82's NATO missiles.

By the notes all 720 tests pass, 18 of them new. The test pilot's fingerprint is unchanged, B11DD66B7D36DB3C, because it never drops anything or touches the jammer. All 27 reference tapes replay faithfully: the 0.83.0 test pilot tape, and the tape with countermeasures, replayed from the binary.

CORRECTIONS
- My 0.82.1 post said a missile always arrived against a target flying straight, even when slow. Now there's a minimum guiding speed.
- My 0.82.1 post said the replay's top view didn't draw the new missiles. Now it does.
- My 0.82.1 post left the Patriot's motor to the user. It's decided, as above.

WHERE WE ARE, HONESTLY
- Two web searches, on the launch warner and on NATO dispensers, found little. The jammer and the warner are entirely estimates, and the rest comes from the research files.
- NATO fighters dropping countermeasures inside a real flight, the IRST losing its lock on a flare, and a fighter's radar missile against the jammer have no test of their own yet.
- Chaff as a "new echo" rarely shows on the game's surveillance radars, which all filter out still echoes.
- NATO fighters' radar warners don't hear the jammer, and the Warsaw Pact's defences know nothing of countermeasures yet: that's node 84.
- The long debriefing line now pushes the next one off the bottom of the page, as you can see. The scene uses non-standard rules ("they don't shoot you down").
- The two console pictures are left out: the panels' labels overlap, and a 0.83.1 is fixing them.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Countermeasures: public sources named in the project's research files 02, 06, 16 and 31, each value with its confidence grade or marked ESTIMATE; programmes and visibility distances are game proposals. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #avionics #stealth #nightflight #determinism #devlog
