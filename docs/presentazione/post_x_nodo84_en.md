PRIZRAK — node 84: friendly fire, and the end of the weapons programme

Version 0.84.0.

The twelfth and last node of the weapons programme. The Soviet and East German air defences now carry their own weapons, with real trajectories, and a chain of command. They're on your side, but your aircraft is a secret, and that's the risk. Like everything else in the game these are game simulation models, and the rules of engagement are a game proposal built on the project's research. The numbers are the project's, from its handover and README. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours and enlarged ×2 without smoothing, with the Italian text as it is. The project's tests made them with `PRIZRAK_FOTO_084=<folder>`. The Pact's launchers have no 3D model of their own yet, so I picked these two:
- istantanee/nodo84_sam_del_patto_in_volo_v0840.png: one of ours, a Kub missile, climbing over an East German town towards the Prizrak. It wears a borrowed 3D model; the flame and smoke are its own.
- istantanee/nodo84_debriefing_fuoco_amico_v0840.png: the debriefing after "Porta aperta" with a test Kub battery placed in the Prizrak's way, off the corridor. "Friendly fire: the protection didn't work. What was missing: out of the corridor; IFF off or with the wrong code." Then the line saying which battery fired.

THE HIGHLIGHT: THEY KNOW A SORTIE IS FLYING, NOT WHAT IT IS
The Soviet command at Wünsdorf knows there's a sortie, with its corridor and its time window. It doesn't know what's flying. East Germany knows nothing: its sites see an unknown track, ask Wünsdorf, wait, and Wünsdorf tells them not to fire. Inside the plan nobody engages you, at any tension level. If you answer on the Parol' IFF with the day's code, the sites that can hear Parol' don't fire either. Step out of the corridor or the time window, or give the wrong code, and the protection is gone. In peace a fighter comes to look: it flies alongside, calls on the emergency channel, fires flares ahead of you, then a warning burst. Only then comes the order. The old wing-rock signal still works: rock your wings with the fighter close, and with your lights on at night, and it may understand you're one of ours and go home. In a crisis the division orders fire once the track is unknown. In war, unknowns are fired on. The debriefing of a friendly-fire shot says what was missing.

THE REST
- Weapons by name: Buk, Kub, Osa, Krug and S-75; Strela-10, Strela-2M, Strela-3 and Igla-1; Shilka and ZU-23-2. MiG-23s carry R-60M and the gun, MiG-21s the R-13M. Each has its own senses, stocks and reloads, deployed as in 1986 where the sources say.
- The SPO-15 hears the Pact's radars too, and the launch warner sees their missiles' flames. Their infrared seekers have classes for node 83's flares.
- Answering on Parol' near the border is an emission, and NATO can hear it.
- IFF PERICOLO now stops launches from the sites that hear Parol', and starts a rescue.
- A NATO aircraft crossing the border meets the same weapons, in peace and in war.
- One web search, on unit histories, IFF interrogators and reload times, confirmed the East German Kub and Krug regiments of 1986. The Buk's and Shilka's interrogators weren't found.

By the notes all 752 tests pass. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. In "Porta aperta" two Buk launchers hold it at 8–10 km and don't fire: it's a planned object, inside its corridor and window. All 28 reference tapes replay faithfully, including one with a Pact engagement. No new key, bit or cockpit light.

TWELVE NODES, ONE PROGRAMME
Nodes 73 to 84 built the weapons programme in order:
- one ballistics engine for everything that falls or is fired;
- damage that breaks parts;
- four bays and a loadout screen;
- one chain from seeing a target to releasing;
- guided weapons that must see their target;
- passive air-to-air sensors;
- the GSh-301 cannon;
- a radar you'd rather keep off;
- air-to-air missiles;
- NATO's weapons and rules;
- countermeasures;
- and now our own defences.

Every weapon in the game, on both sides, now flies on the same engine. Every shot leaves evidence, and every one has a reason written down: who fired, with what, from where, and with what permission. The rule underneath is the one the game began with: this is the Cold War, and escalation is failure. The test pilot's fingerprint hasn't changed since 0.76, and the older tapes still replay. What's missing is the hand: nobody has flown any of it with a stick yet.

CORRECTIONS
- My node 83 post said the Warsaw Pact's defences knew nothing of countermeasures. Their infrared seekers now have classes for flares.

WHERE WE ARE, HONESTLY
- The Pact's launchers have no 3D model: Kub and Shilka don't show, the others borrow one, and the missiles wear the HAWK's.
- Some missiles' thrust and drag were tuned to match published speeds, and declared so in the files. Three figures still don't quite fit, and the handover names them.
- Inside a real flight, the IFF lock-out, PERICOLO, a crisis over the convoys and a code expiring at midnight aren't tested yet. Neither are MiG-21s firing or a real shoot-down of the Prizrak by our own side: the tests fly with "they don't shoot you down".
- At night with its lights off, the Prizrak is never seen by the fighter, so it's neither recognised nor engaged. That's how the model comes out, and it's there to be judged.
- The fighter sits on the right; international procedure puts the interceptor ahead on the left. Friendly jamming and border helicopters aren't done.
- The debriefing lines still touch the page's right edge, and the last one falls off the bottom, as you can see.
- Nothing has been flown by hand yet.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Warsaw Pact air defence: public sources named in the project's research files 13 and 32, with unit histories from rwd-mb3.de and other open pages, each value with its confidence grade or marked ESTIMATE; the engagement chain is a game proposal. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gameAI #airdefence #stealth #milestone #devlog
