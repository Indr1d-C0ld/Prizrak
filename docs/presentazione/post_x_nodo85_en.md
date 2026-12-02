PRIZRAK — node 85: four steps from peace to war

Version 0.85.0.

Every mission now carries a conflict level, and you choose it: cold war, crisis, limited war or conventional war. It's a declared nod to the four situations of the 1988 F-19 Stealth Fighter, with a crisis added between peace and war. This node also fixes the NATO alert pair that took off four times, and rewrites the HUD's long warnings. The numbers are the project's, from its handover and README. I didn't re-measure them.

Four images, drawn by the engine in 256 indexed colours and enlarged without smoothing, with the Italian text as it is. The project's tests made them:
- istantanee/nodo85_ordini_guerra_limitata_v0850.png: the orders sheet, set to "SITUAZIONE: GUERRA LIMITATA" with the arrows at the top, "ORDINI 4 DI 6" on the right. Four orders are offered. "Porta aperta" is greyed out, "only in conventional war". Waldheide is greyed out too, with the reason in red: "IN GUERRA LIMITATA NON SI TOCCA: COLPIRLO VUOL DIRE ALLARGARLA", "in a limited war it's off limits: hitting it would widen the war".
- istantanee/nodo85_ordini_guerra_fredda_v0850.png: the same sheet in cold war, "ORDINI 0 DI 6". All six orders are greyed out, and each one says why: "not in peace: you only strike once the war has begun", or "only in conventional war".
- istantanee/nodo85_briefing_regole_guerra_limitata_v0850.png: the briefing's new second sheet, the rules for tonight in a limited war. The load is only what the target needs plus self-defence. On the ground you strike only the assigned target, inside the zone. In the air you fire only to defend yourself. Civilians and protected sites are untouchable. Emissions are forbidden unless authorised. If you're discovered, you carry on only if the target is worth it, and you answer for that decision.
- istantanee/nodo85_avvisi_hud_prima_dopo_v0850.png: four long HUD warnings before (left) and after (right), enlarged side by side by the project: a fighter on the left, a refused launch, a release and a tower's answer. Before, they ran to three, five and more broken lines. Now each fits in two lines of at most 16 letters.

THE HIGHLIGHT: THE SITUATION DECIDES WHAT YOU MAY DO
You pick the situation on the orders sheet, with the left and right arrows or a click. It's written in the mission files and on the tape. It can never go below the state of the world: if tension has already risen, crisis is the lowest step, and if the theatre is already at open war, conventional war is the only one. An order that isn't allowed at that step stays in the list, greyed out, with the reason in red. The order's title and its first point change with the step. The briefing's new second sheet holds the rules of engagement for that step, and the debriefing, the quick game and the mission editor all know the four values. In a limited war, today, the defences act exactly as they did at 0.84.3. Only the scoring treats it as a war, so the first release isn't scored as starting one.

THE REST
- The NATO alert pair that took off four times for one aircraft: each time the radar lost the track and found it again, the new track opened a new case. The cause was the old track's last measured speed: the last returns of a dying track, in a turn, gave more than twice the real speed, and it looked as if the aircraft had gone too far to be the same one. Now the controller takes a new track near the last point seen as the same aircraft, within an estimated tolerance. After the fix, one call, one pair, one contact. The tolerance is wide, so it can mistake one aircraft for another, as a real controller could. Pact fighters use the same code, but no test checks them inside a flight.
- HUD warnings: 575 phrases rewritten by hand as two lines of at most 16 letters. The log keeps every phrase whole. What drops off the glass, such as a release's altitude and miss distance, stays in the log.
- The tape format moves to version 9, with the conflict step in its header. Older tapes still read the same way.
- No new key: the arrows are the ones the loadout screen already uses.

By the notes all 816 tests pass, 13 of them new. The test pilot's fingerprint is unchanged since 0.76, B11DD66B7D36DB3C. All 31 reference tapes replay faithfully, one of them new.

CORRECTIONS
- My 0.84.3 post said the NATO alert pair took off four times in one mission and nobody had looked at why. It's found and fixed, as above.
- My 0.84.3 post said other long HUD warnings still broke into narrow lines by themselves. All of them now have a hand-written two-line form.

WHERE WE ARE, HONESTLY
- Today the sheet offers no mission at all in cold war or crisis. All five missions are strikes, and the mission format has no "photograph" or "overfly" objective yet. Those come with node 87.
- A limited war has no operations zone of its own yet, so the alert level applies everywhere. The zone comes with node 93.
- Scoring per step is node 86, starting now.
- The test pilot doesn't finish any of the five missions that start from the Sosna base, so each step was tested on 15 seconds of one mission, not on a whole flight. There's no debriefing image for a limited war for the same reason.
- The 575 short warnings are editorial choices and need re-reading in play.
- Nothing has been flown by hand. Everything comes from tests and images.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. The conflict steps and their rules of engagement are a game proposal built on the project's research. The other air traffic, radar, radio, landing, training, body, structure, weapon, damage, sound and voice sources are credited as in my previous posts and named in the project's research files. Sounds: CC0 originals from Freesound and two synthetic warner tones of the project's own. Radio voices: Piper voice models, CC0, public domain and CC-BY 4.0, listed in the project's voice credits.

Written in Italian first, unofficial, and every asset original except the CC0 sounds and the synthetic radio voices; the real-world data, the sounds and the voices are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #ColdWar #simulation #gamedesign #stealth #F19 #UIdesign #determinism #devlog
