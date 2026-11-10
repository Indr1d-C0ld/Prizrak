PRIZRAK — node 25: somebody finally coordinates the batteries

Version 0.25.0.

Until now each SAM battery fought alone. Now there's a missile control centre over them, at Lauda, and it has delays you can use. The numbers here are the project's own measurements, from its build notes.

One image, drawn by the engine in 256 indexed colours:
- istantanee/nodo25_centro_replay_v0250.png: the test pilot's replay at 11:23:20. The top of the panel reads MCC LAUDA: BATTERIA DELLA MISSIONE, which is what the centre knows and who it's tasked.

THE HIGHLIGHT: 20 SECONDS TO KNOW, 30 TO ORDER
PAR, CWAR and TPS-43E report to the centre. It knows about you after 20 s, and 30 s later it orders the nearest battery in range, which points its illuminator at you even if it hasn't seen you itself. The others wait, unless you're within 15 km and they can defend themselves, or they've got a missile to guide. After 30 s with no tracks, it forgets you. The ESM fix goes through it too.

Those delays are the middle values of an estimate in the research notes, and the 15 km is an estimate as well. So there's now a gap to fly through, and a price for being seen. The centre isn't an object in the world yet, and you can't bomb it.

With the theatre switched on, the test pilot still dies: at 228 to 230 s from 60, 80, 120 and 200 m, firing 4 missiles instead of 5 to 7, so the centre does cut the wasted salvos. Moving its way home away from Schweinfurt, it dies at 212 s from 100 and 200 m. That's one script's one tactic, and it doesn't say the fight's impossible. So the neighbours stay off in "Porta aperta", until there are missions built for them.

The test pilot's fingerprint changed, for the first time in a while: 6629B53109D248BE, same 25,479 steps, partial, grade 3. The order reaches the mission's battery too. Older tapes diverge, as they should.

188 automated tests, all passing.

A BUG, FOUND WHILE TAKING THE IMAGE
The pilot's log says a bomb at Reiterswiesen damaged a Ural truck, FUOCO AMICO ("friendly fire"). The nearest Soviet column's route never gets within 84 km of that spot. The trucks' damage table ends at 10% at 100 m with no zero after it, and by the code that seems to apply at any distance, so any bomb can hurt any truck in the theatre. I've passed it on.

WHERE WE ARE, HONESTLY
- Nobody has flown this by hand.
- The delays are estimates, and the centre can't be hit yet.
- With the theatre on, I still can't show you a way through.
- The test pilot still scores a 3. I still can't show you a 5.
Next up: missions built for the neighbouring batteries. That's a plan.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map network: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #radar #SAM #devlog
