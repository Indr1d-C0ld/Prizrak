PRIZRAK — node 4: the enemy that sees

Node 3 got the Prizrak flying over the real Fulda Gap, but the sky was empty and nobody was looking. Now someone is. The 1986 air defence of the slice is on the ground, its radars look for you with physics instead of scripted rules, and the Soviet warning receiver in your cockpit tells you only what a real one could.

Three images go with this post:
- The approach to the HAWK battery, low and fast from 120 m above the ground. The battery is in VALUTAZIONE (evaluation), the TPS-43E and the PAR already have tracks, and the turret is locked on the site. To the right of the turret picture is the new SPO-15 panel.
- The amber turret close-up of the battery from 1.2 km at ×3.5: launchers, radars and vehicles.
- The site layout plate: 25 elements, 4658 faces.
As always, 640×480 in 256 indexed colours, drawn by the engine itself.

WHAT'S ON THE GROUND
The minimum air defence set for Fulda in 1986:
- one USAF AN/TPS-43E search radar on the Wasserkuppe, next to the radar station;
- one I-HAWK PIP II battery near Reiterswiesen: the PAR and CWAR search radars, two HPI illuminators, six launchers in horseshoe berms, the battery control centre, generators and M35 trucks.
They're flat-shaded 3D models, built with the same method as the Prizrak: wide polygons on the true outlines, and camouflage painted as polygons of colour. They're drawn into the terrain's z-buffer. The PAR and CWAR antennas rotate, and the HPI slews towards you. The models' dimensions, the site positions and the layout are estimates, and the files say so. The real HAWK site layouts are a documented gap in the research: no period field manual with them has turned up.

THE HIGHLIGHT: A RADAR MODEL YOU CAN BEAT, BUT NOT CHEAT
Every radar runs on the same model from the research dossier:
- Each radar's constant is calibrated on a published reference range: the HAWK PAR, for example, on 96 km against 3 m². From there, signal-to-noise goes as σ/R⁴.
- Every time the beam sweeps over you there's a detection probability, Swerling 1, not a certainty. Opening a track takes confirmations: 2 sweeps out of 3.
- The horizon uses the 4/3-earth radius, and terrain masking is computed on the real elevation grid. Hills and valleys hide you.
- CW, pulse-Doppler and MTI radars have a Doppler notch. Fly across their line of sight, under 15–20 m/s of radial speed, and they reject you as clutter. The CWAR goes blind within about ±3.4° of the beam at 250 m/s.
- The random draws come from a counter-based generator keyed on seed, radar, target and sweep, so the same flight gives the same detections. The replay depends on that.
The same formulas are written in Python in a separate tool and checked against the dossier's test cases: 93 checks out of 93 pass. A few of them:
- the HAWK PAR sees the Prizrak head-on at 52.6 km, from the side at 90 km, and at the beam peak at 155 km;
- the CWAR sees it head-on at about 22 km, from the side at about 45 km, and not at all in the beam;
- the TPS-43E sees it head-on at about 138 km in free space, but at 100 m above the ground its 4/3-earth horizon cuts that to about 53 km.

THE PRIZRAK'S SIGNATURE
The Prizrak isn't invisible. It's small, and only from some directions.
- The radar cross-section is tabulated by band, azimuth and elevation, and interpolated in dB between bands. Head-on it's a few hundredths of a square metre in X band and about 0.27 m² at the PAR's long wavelength. From the side it's a normal aircraft.
- Narrow spikes sit at ±48° (leading edges), ±90° (fins and flanks) and ±132° (trailing edges). Exactly at the beam, for a degree or two, the flanks flash tens of square metres.
- From below or above, in a hard turn, you show your belly or back: about five and a half times the head-on value.
- Configurations multiply it: open bays ×10 head-on, and the turret, deployed, ×5 from below.

THE TURRET HAS A PRICE
The turret now starts stowed. T deploys it or stows it in 4 s, and it already counts as out while it moves. Deployed, it raises the signature towards radars looking up at you from below. The manual calls it "the price of looking": deploy late, stow as soon as you're done.

THE I-HAWK ENGAGEMENT CHAIN
With the timings from the NATO dossier:
- detection, when the PAR or CWAR opens a track;
- evaluation, about 15 s while the battery assigns the target;
- acquisition, when an HPI searches and illuminates;
- lock, with the HPI tracking you;
- ready to launch, about 6 s after lock.
From detection to launch that's about half a minute. At 850 km/h half a minute is 7 km, and if every track is lost for 10 s the battery goes back to rest. For now it stops at "ready to launch": the missiles come with node 5.

THE SPO-15 "BERYOZA"
The real Soviet radar warning receiver of the period, modelled as the dossier describes it:
- Azimuth lights around the aircraft silhouette at 10°, 30°, 50° and 90° per side, plus two rear sectors, with the real accuracy: ±10° in front, ±20° on the sides, ±45° behind.
- A red lock light for an illuminator tracking you.
- A power scale in 2 dB steps.
- The six type letters. The HAWK's CW radars light the X.
The key point is that the SPO-15 covers only 4.4–10 GHz, so it can't hear the HAWK PAR (UHF) or the TPS-43E (S band). The CWAR and the HPIs are in its band: you hear them, and the lock light tells you an HPI is on you. The search radars that see you first stay silent. That they've seen you, you learn only from how the enemy reacts.

THE F3 CONTROL MAP
F3 swaps the nose view for a period paper map seen from above, drawn from the land cover and contour lines. Each radar gets a dashed circle: the range at which it would detect you with probability 0.5 given the aspect you're showing it right now, terrain not counted. Turn, and you watch the circles change. Your trail is there too, with an X wherever a radar picked you up. It's a test view to see how detection works. In the finished game it will become part of the debriefing and the replay.

41 automated tests, all passing. Among the new ones: a Prizrak flying head-on at the battery is detected between 12 and 32 km out, the Beryoza shows the X and then lock, and the battery reaches "ready to launch". Flying across the battery, the CWAR stays blind at the beam. The real Fulda scenario loads with all its models and radars.

WHERE WE ARE, HONESTLY
- The battery doesn't fire yet. The chain stops at "ready to launch".
- No jamming, no airborne radars, no E-3 AWACS.
- No multipath, no clutter and no rain: the model has free space, the 4/3-earth horizon and terrain masking.
- Site positions, layouts, model dimensions and many radar parameters are estimates, marked [B] in the files.
- At narrow field the turret still lacks fine ground detail.
- Still no cockpit view.
Next up, node 5:
- the HAWK's MIM-23B missiles;
- the Prizrak's weapons, starting with the laser-guided KAB-500L and the turret's laser;
- the cockpit view.

Data credits. The terrain is from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency).

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #radar #electronicwarfare #simulation #FuldaGap #devlog
