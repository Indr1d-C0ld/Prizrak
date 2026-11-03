PRIZRAK — node 5: weapons and the cockpit

Node 4 put an enemy on the ground that could see you, and stopped it at "ready to launch". Now it launches. The Prizrak shoots back too: two laser-guided bombs in its bays, the turret's laser to guide them, and a cockpit around all of it.

Four images go with this post:
- The bomb release, from the front cockpit view. The HUD flashes SGANCIO ("release") over the release index: KAB-500L ×2, 15.2 s of fall, 7 m short. This is a level release from about 1,000 m, with the autopilot holding altitude, not the planned pull-up described below. On the right MFD the turret is on the HAWK's HPI illuminator, 3.5 km out, but it reads MASCHERATA ("masked") because the bays are open and cover its view forward. The signature indicator reads 19.9 m², bays open, turret out.
- The impact, in the full-screen sensor view (F6). The KAB-500L has just hit the HPI of section A, and the laser is still on. The turret is looking back under the aircraft, past the vertical, and still holding the spot.
- Ten seconds later, same view: a column of smoke over the wreck, and the M192 launchers in their horseshoe berms.
- From the high view (F2): the white trail of a MIM-23B climbing towards the Prizrak. On the strip below, the SPO-15 shows MED at 10° with the lock light, and the PERICOLO ("danger") lamp is lit.
As always, 640×480 in 256 indexed colours, drawn by the engine itself.

THE HAWK FIRES
The I-HAWK battery has two sections. Each has one HPI and three M192 launchers with three missiles, so 18 missiles in all.
- At "ready to launch", a MIM-23B leaves a launcher of the section whose HPI is illuminating you. The launchers turn towards you while the HPI locks, and the launch comes with a puff of smoke.
- One at a time: the next missile goes 5 s after the previous one has burst or fallen, time enough to see whether it got you.
- No launch beyond 40 km or inside 1.5 km of the launcher, below 60 m above the ground, or above 17.7 km.
- A strong boost for 5 s, then a sustainer for 21 s more. For all 26 s it leaves a white trail you can see from far away, showing where it comes from and where it's going.
- The missile is aimed at the predicted meeting point, then homes on the HPI's echo by proportional navigation, up to 15 g. Its proximity fuse bursts within 15 m.
The key point: the missile is guided only while its HPI is illuminating you. If the HPI loses you, behind terrain, in the Doppler notch, or under a bomb, the missile flies straight and falls. The SPO-15's flashing lock light is your insurance: while it flashes, the missile can see you.
What a burst does depends on its distance: at 5 m it brings you down 93% of the time, at 10 m 74%, at 15 m 50%. Damage that doesn't kill you is written on the Ekran warning panel: skin first, then tank, hydraulics, severe. For now damage is only recorded. Later it will cost you signature and manoeuvre.

THE HIGHLIGHT: THE KAB-500L AND THE LASER
The Prizrak carries two KAB-500L, 500 kg semi-active laser-guided bombs. You light up the target with the turret, and the bomb falls on the spot.
- The bays open or close in 2.5 s (B). They're the price. From the first moment of opening to the last of closing, your radar signature is 10 times larger head-on and about 50 times larger from the sides and below. Open bays also cover the turret's view forward and down, which is what MASCHERATA means in the first image. Press release with the bays closed and they open, the bomb drops, and a second later they close by themselves.
- The laser (L) works only with the turret out, and the spot falls exactly where the stabilised line of sight meets the ground. It heats up: every second on is a second of heat, up to 40 s. At 40 it switches itself off and stays locked until it has cooled completely, which takes 60 s. The bomb guides only in its last seconds and needs about 12 s of spot before impact, so you switch the laser on after release, not before.
- The release index in the HUD is recomputed ten times a second with the same model that flies the bomb. A circle marks where the bomb would fall unguided, a diamond marks the designated target, and a dashed line joins them. Below sit the fall time and the miss distance along track. SGANCIO flashes when the miss is within ±250 m and the height is right, so the guidance can make up the rest.
- The planned attack is a 4 g pull-up from 120 m that releases at 20° of climb, at about 260 m. The bomb travels 4.57 km in 20.5 s while you close the bays, turn away and illuminate.

WHAT A BOMB DOES TO A BATTERY
The KAB bursts on the ground, and every element of the site has its own vulnerability table, by role. The tables are built from blast pressure (Kingery-Bulmash) and fragments, with one draw per element per hit. The consequences are what matter:
- a destroyed radar goes dark;
- a destroyed HPI stops illuminating, so the missiles of its section lose guidance and the section stops engaging;
- a destroyed launcher loses its missiles;
- without the control centre the battery can't evaluate new targets.
A KAB 7 m from the HPI of section A almost always destroys it, has a good chance of damaging the PAR 53 m away, and leaves section B's HPI, 120 m off, untouched. The battery keeps one section. Closing it takes the second bomb. Wrecks are drawn flattened and blackened, and each one sends up a column of black smoke that the wind bends; generators, launchers and trucks also go up in a fireball.
The effects use the palette's fire ramp: fireballs from white through yellow and orange to red, then smoke; dust clouds from ground bursts; grey puffs from missile bursts in the air; nozzle flames and missile trails. They're dithered particles tested against the terrain's z-buffer, they fade into the haze with distance, and they're deterministic like everything else.

THE SAME NUMBERS TWICE
The munitions are point masses: drag from a Cd-by-Mach table and the ISA atmosphere, staged thrust, mass falling as the motor burns, vector proportional navigation with a g limit and a seeker cone. They're integrated at 240 Hz, and the proximity fuse checks the point of closest approach inside each sub-step. A Python tool rebuilds the same model line by line and checks the weapon and damage data against the research dossiers. All 47 checks pass. The engine's own tests repeat two cases and get the same numbers: the KAB in a 20° pull-up, 4.57 km in 20.5 s, and the MIM-23B meeting a target at 40 km in 58 s at up to Mach 2.6.

THE COCKPIT
The cockpit layout file from the design work is now wired to the flight:
- F1, the front view: the world under the canopy, the HUD collimated with it, the left MFD on the map page, the right MFD on the turret picture, the SPO-15, the signature indicator, the flight instruments, and the glare shield with the Ekran and fuel.
- F2, the high view: the world on 640×420, with the gaze lowered so the aircraft's axis falls in the middle of the HUD, and a strip with the essentials.
- F3, the control map.
- F6, the sensor view: the turret picture full screen.
- F7, the full panel: engines with rpm, gas temperature and hydraulics; fuel by tank; the station selector with the bombs left; the bay selector; and the standby instruments.
- F8 and F9, the side consoles, looking out 75° to the side and 25° down. The turret bench moves to F11.
The instruments come from the flight model. The mouse "trackball" grabs the turret picture wherever a view shows it. The SPO-15 now sits in the cockpit's threat panel, with our own abbreviations in place of the Cyrillic type letters: the HPI lights MED, the CWAR SCO. Its power scale is now 10 lights at 3 dB steps. Below it, the signature indicator shows your X-band signature as a rose by 30° sectors, with the bays and turret as they are right now.

56 automated tests, all passing.

WHERE WE ARE, HONESTLY
- Every game value here is an estimate, marked as such in the files. That covers the missiles, the bombs, the vulnerability tables and the site's damage. They're tuned on the research dossiers, not exact historical data. To fly 40 km in the dossier's time, the MIM-23B's supersonic drag is set deliberately low. The file says so: it's a game calibration, not aerodynamics.
- The laser spot is perfect and the bomb's guidance has no noise, so it misses by under a metre. The 7 m CEP of the dossier will have to come from spot jitter and turret tracking, which aren't in yet. Laser codes, the rangefinder, and cloud or smoke blocking the beam aren't in either.
- Damage to the Prizrak is only recorded, and so is damage that doesn't destroy a site element.
- The side consoles don't work yet, the MFD pages are fixed, and countermeasures and lights are drawn but not usable. No night and no cockpit zoom yet.
- No mission yet: no briefing, objectives or outcome. You fly the slice and attack.
Next up (proposal): the "Porta aperta" ("Open door") mission, playable from start to finish with minimal briefing, debriefing, objectives and outcome; an external view; zooming into the cockpit's zones; then the replay with the detection bubbles.

Data credits. The terrain is from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #cockpit #FuldaGap #devlog
