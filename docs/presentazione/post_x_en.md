PRIZRAK — a Cold War stealth strike sim, from the other side of the Iron Curtain

In 1988 MicroProse gave us F-19 Stealth Fighter: a secret American jet nobody had seen, flying alone at night into Libya, the Gulf, the North Cape and Central Europe. In 1991 F-117A Nighthawk Stealth Fighter 2.0 replaced the rumour with the real aircraft. I spent countless nights with both on MS-DOS, and now I want to build their spiritual successor. It won't be a remake: it will be an original game that pays tribute to them, with its own code, art, missions and name.

The twist: you fly for the Soviet Union.

There's a historical irony behind it. The theory that made stealth possible is Soviet. Pyotr Ufimtsev published his method of edge waves in Moscow in 1962; Lockheed used it to calculate the facets of Have Blue and the F-117, while in the USSR it ended up mostly on ballistic missile warheads. Prizrak ("ghost") imagines the USSR taking its own theory back.

THE AIRCRAFT
Prizrak (OKB code T-6S, NATO reporting name "Fathom") is a fictional Soviet stealth strike fighter, credibly inspired by real 1980s programmes such as Sukhoi's T-60S and Mikoyan's MFI. It is not "an F-117 with a red star". Soviet designers had less computing power for faceting, so the jet relies on more conservative shaping and lots of ferrite absorbent coating. Its radar signature is worse than the Nighthawk's, but it is supersonic (Mach 1.7), rugged enough for dispersed and semi-prepared strips, and it carries its weapons in internal bays. Opening those bays makes its radar cross-section spike. Like the F-19, it's a single seater: you do everything.

ERA AND THEATRES
1983–1989, hypothetical war only, no real conflicts. Three theatres built on real terrain elevation data: Central Europe (Fulda Gap, the Rhön, the Rhine), the Northern Flank and Baltic (Norway, Kola, Denmark) and the Southern Flank and Iran (Turkey, Black Sea, Iran, Gulf). As in F-19, there are three tension levels: Cold War (covert, deniable reconnaissance, where being seen is a political failure), limited war and conventional war. You're not a lone wolf: you are the tip of a Soviet front air operation, with other regiments, jammers and ground control acting around you under the same rules you follow.

RADAR IS THE HEART OF THE GAME
- Every NATO radar and SAM is modelled with its real parameters: the full radar equation, rotating beams with cumulative detection probability scan after scan, Swerling target fluctuation, and track initiation before fire control.
- Real engagement chains: I-HAWK, Patriot, Nike Hercules, Roland, Rapier, Gepard, E-3 AWACS, F-15s and F-16s. Every handoff takes time, and that time is your window.
- Physics that matter: radar horizon, masking by real terrain, low-level multipath, ground clutter, rain attenuation, and RCS that changes with aspect and frequency band. Long waves see stealth better.
- The Doppler notch: turn perpendicular to a pulse-Doppler radar and you vanish in its clutter filter. But you show your flank, where your signature is a hundred times bigger.
- Your threat receiver is the real SPO-15 "Beryoza", with all its limits: it doesn't cover the AWACS radar's S band. An AWACS can watch you without you ever knowing.
- Your own radar betrays you. The 1980s USSR had no low-probability-of-intercept radar, so every sweep of your attack or terrain-following radar shows up on NATO's ESM screens.
- Electronic warfare with jamming, burn-through range, home-on-jam, chaff, flares and anti-radiation missiles. NATO's AI uses emission control, shoot-and-scoot and backup radars against you.
- AI is fully symmetric: same physics, same sensors, same limits. No cheating.

SOVIET SENSORS, SOVIET WEAPONS
The USSR was roughly a decade behind on thermal imaging, so in 1987 you have TV and laser designation (Kaira family), low-light TV and an IR search and track, but no real FLIR. Moon phase, flares and time of day matter. Weapons are real and dated: KAB-500L and KAB-1500L laser-guided bombs, KAB-500Kr TV-guided bombs, Kh-25ML, Kh-29L/T, Kh-58 and the late Kh-31P, BetAB runway penetrators, and R-60M, R-73 and R-27R/T for a genuine fighter role. You can go after AWACS orbits, tankers and recon aircraft. Anything that entered service after 1989 is out.

WORLD, WEATHER, FLIGHT
- A 6-degrees-of-freedom flight model with Soviet-style fly-by-wire and autopilot modes, including automatic terrain following.
- Dynamic weather built on 1980s climate data. Contrails follow the Schmidt-Appleman criterion: over Fulda in January at 9,000 m you'll leave a trail even in dry air. You can see a contrail from 80 km away and the aircraft from only a few.
- Thermal crossover at dawn and dusk, real Sun and Moon positions, smoke from earlier bombs blocking your laser, wind drifting your bombs.
- Component-level damage for every vehicle, and terminal effects that depend on choosing the right weapon for each target.

MISSIONS, CAREER, REPLAY
- Typewritten Soviet briefings with secrecy stamps, intelligence that can be outdated or wrong, and a 1:200,000 General Staff map with your working map drawn in coloured pencil over it.
- An RCS-aware route planner that shows detection risk along every leg, emission windows and contrail altitudes.
- A Soviet-style debriefing, the "razbor polyotov", graded 2 to 5.
- Full deterministic replay with a god's-eye view: radar beams sweeping, detection probabilities climbing, and your RCS lobes overlaid. You'll see exactly which antenna turn gave you away.
- A career with real VVS ranks, military pilot classes (3rd, 2nd, 1st, "sniper pilot") that unlock night and bad-weather sorties, real Soviet orders and medals awarded as rarely as in reality, lots of themed achievements, and personal and global statistics.
- An advanced mission editor with sandboxed scripting, plus seed-based quick missions you can share.
- Rules of engagement that matter, from positive identification and collateral damage to the neutral airspace of Finland and Sweden on the northern route.

LOOK AND SOUND
- Late-VGA/SVGA aesthetic, pushed to the 1993–95 ceiling: 640×480 in 256 indexed colours, with our own software renderer.
- Doom-style light and fog colormaps, Bayer dithering, Gouraud shading through dither, and modern smooth animation on top of a fixed-step simulation.
- A Soviet cockpit with metric instruments, blue-grey and turquoise panels, and the Soviet attitude indicator convention, where the aircraft symbol rolls and the horizon stays put.
- All fonts drawn from scratch on the proportions of the GOST 2.304 drafting standard, plus phosphor, typewriter and stencil faces, and careful faux-Cyrillic for stamps and titles.
- Maps in Soviet convention: your forces in red, NATO in blue, the reverse of every Western sim.
- FM synthesis music (OPL) and Sound Blaster-era effects, synthesised from physics: turbine spool, wind, actuators, threat tones.

WHERE WE ARE
The research phase is done: ten technical dossiers (about 9,000 lines) on Soviet stealth, sensors, weapons, NATO air defence, VVS doctrine, radar and EW physics, weather, terrain, flight dynamics and period graphics. Every figure carries a source and a confidence rating. The first style-guide test plates are rendered: palettes and colormaps, fonts, day and night cockpit, the real Rhön terrain in three lights, and the target seen through four sensors.

Italian first, English once the game is complete. It's a labour of love, a tribute to the MicroProse classics. It's unofficial and not affiliated with MicroProse or any rights holder, and every asset is original.

More soon.

#flightsim #retrogaming #MSDOS #VGA #ColdWar #stealth #gamedev #indiedev #MicroProse #F19 #F117
