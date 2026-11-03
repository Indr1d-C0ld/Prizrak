PRIZRAK — node 3: the Prizrak flies, and its computer keeps it flying

Node 2 put the real Fulda Gap on screen, but the aircraft over it was on rails: a scripted circle at 250 m. That's gone. The Prizrak now flies on its own physics, under a Soviet-style fly-by-wire, with a HUD, an autopilot, and the ground-stabilised turret that node 1 promised.

An image accompanies this post. The Prizrak is rolled to 86° over the Rhön, nose 11° below the horizon, hands off the stick after rolling right and pulling hard. The green HUD is over the nose view. Below it, the amber turret picture reads "TV · STAB", locked on a point of ground 5.83 km away, next to the flight readouts. As always, 640×480 in 256 indexed colours, drawn by the engine itself.

THE FLIGHT MODEL
A full six-degrees-of-freedom model, in the engine's core:
- A rigid body in body axes, with attitude as a quaternion, integrated with RK4 in two sub-steps of 1/120 s for every 1/60 s simulation step. The ISA standard atmosphere runs up to 20 km.
- Aerodynamic coefficients are built up term by term. Lift has a vortex component with a Mach factor. Drag due to lift grows faster past a lift coefficient of 0.55, follows Raymer's form in supersonic flight, and wave drag comes on top. Pitch stability is negative in subsonic flight and positive in supersonic. Directional stability fades at high angle of attack.
- Two engines with spool-up dynamics: about 4 s from idle to full dry power at sea level, longer at altitude. The afterburner lights only at full power, after about a second. Thrust falls off with altitude and Mach, and fuel burn follows Mattingly's form, so mass and inertia change as the tanks empty. The test sortie starts with 4650 kg of fuel, half a full load.
- Hit the ground and it's over: SCHIANTO on screen, R to start again west of Fulda, 500 m above the terrain, heading for the Wasserkuppe.
- It's deterministic. The build uses -ffp-contract=off, so the compiler never fuses a multiply and an add into one instruction, which would round differently. Same inputs, same flight: that's the base for the replay.

All the aircraft data, from aerodynamics and masses to engines and expected performance, live in one commented file, data/aerei/prizrak/aereo.toml. The control laws live in another, comandi_volo.toml. A separate tool reads aereo.toml and checks it, with a point-mass model, against 19 expected figures from the research dossier. All 19 pass:
- top speed at sea level 1250 km/h, set by the dynamic pressure limit (thrust alone would reach M 1.11);
- M 1.70 at 11 000 and 15 000 m, the design limit for the intake and the coating (thrust alone would reach M 1.82 at 11 000 m);
- just over M 1 at sea level without afterburner;
- climb about 220 m/s at sea level (230 expected, within tolerance);
- ceilings about 14 900 m dry and 16 700 m with afterburner;
- sustained turn 16.2 °/s at 1000 m, held back by the 7 g limiter, and 11.7 °/s at 5000 m;
- fuel burn 5.4 kg/km at 100 m and 2.2 kg/km at 11 000 m in cruise.
It's not a duelling fighter, and isn't meant to be. It climbs and turns worse than a MiG-29. Its job is to go far and not be seen.

THE HIGHLIGHT: THE SDU-6S FLY-BY-WIRE
The faceted shape that keeps the Prizrak off radar also makes it unstable in pitch. Without a computer it would diverge in a second or two. In the USSR of 1983–89 there was exactly one operational fly-by-wire: the SDU-10 of the Su-27, analogue, in the pitch channel, on an aircraft deliberately unstable in subsonic flight. The fictional SDU-6S takes its philosophy from that system.
- Pitch is a g command, not a tailplane command. Stick centred means 1 g, so the aircraft holds its flight path. Full back is +7 g, full forward −2.5 g. An inner loop works on pitch rate, with a conditional integrator and anti-windup.
- The α limiter caps the pitch rate so incidence never passes 24°, even slow and in full afterburner. Near the limits the HUD writes ANGOLO CRITICO ("critical angle") or SOVRACCARICO ("overload").
- The gains scale with dynamic pressure, like the real system's gains scheduled on speed and altitude.
- Roll is a rate command, with up to 200 °/s requested at full stick. Let go and the aircraft stops rolling and stays banked. That's what the image shows: in a steep bank with the stick centred the flight path sags, the vario reads −43 m/s, and you have to pull to stay level.
- A yaw damper coordinates the turns. The pedals are only for fine corrections.
- The control surfaces move through first-order actuators with a rate limit of 60 °/s.

THE SAU-6S AUTOPILOT
Two modes for now, both taken from real Soviet systems:
- Return to horizon (H): from any attitude, inverted included, it levels the wings and brings the flight path to level. It's the button for when you no longer know where the sky is.
- Barometric altitude hold (Q): it levels the wings and holds the altitude you had when you pressed it.
Move the stick past a small threshold and the autopilot lets go.

CONTROLS AND HUD
- Keyboard: arrows for the stick, comma and full stop for the pedals, = and - for the throttle, Tab for the afterburner. With keys the stick doesn't jump to full deflection: it moves while you hold the key and recentres when you let go.
- Joystick: axes 0 and 1 are the stick by default. Pedals, throttle and the turret's mini-stick are assigned in the controls file from node 2, by reading the axis index off the bench diagnostics.
- Gamepad: left stick flies, right stick slews the turret, triggers are the pedals, d-pad up and down is the throttle.
- The HUD is green and in Soviet units, km/h and metres. It shows heading, the aircraft reference, the velocity vector, and a pitch ladder that rolls with the aircraft, dashed below the horizon. Indicated speed and Mach are on the left, barometric altitude and height above ground on the right, g and α at the bottom left, throttle and afterburner at the bottom right. Autopilot modes and warnings sit in the centre, and TERRA flashes when you're below 150 m and descending.

THE TURRET, NOW GROUND-STABILISED
Node 1 promised it: "let go and the turret stays on the spot of ground it was looking at". Now it does. Release the slewing control and the turret locks onto the point of terrain on its line of sight, then tracks it while the aircraft flies and turns underneath. The MFD shows "TV · STAB" and the range to that point. In the image it's still holding its spot of the Rhön at 86° of bank, 5.83 km out.

RENDERING AT ANY BANK
The terrain renderer from node 2 splits the view into bands drawn in parallel, and horizontal bands work badly when the horizon is vertical. Past 45° of bank the bands now turn vertical. On my bench (a 24-thread Xeon E5-2696 v2), nose view with HUD at 640×236 plus the turret at 256×192 now draws in 12–18 ms depending on attitude, with 25 000–50 000 triangles. The "2.9 ms" and "0 fps" in the image are the same headless artefact as last time: the snapshot is the first frame drawn, so the running average holds one frame and there's no screen to count.

34 automated tests, all passing. New since last time: the ISA atmosphere, level flight, the limiters, roll, the autopilot, the engines and the stabilised turret.

WHERE WE ARE, HONESTLY
- The flight starts already airborne. There's no landing gear yet, so no take-off and no landing.
- No cockpit view yet: you fly from the nose view with the HUD.
- Still no objects on the terrain: no roads, buildings, vehicles or SAM sites.
- At narrow field the turret still sees only the 90 m grid, so the fine detail a TV turret would pick out isn't there.
- The aircraft is fictional, and so are its numbers. They're design estimates from the research dossier, built on real Soviet and Western data, and tuned until the expected figures pass. The performance tool checks the data tables with a point-mass model, not the 6-DOF code itself, which has its own tests.
Next up:
- the cockpit view, built from the cockpit layout file;
- landing gear, take-off and landing;
- objects on the ground;
- the radar, and the Beryoza warning receiver.

Data credits. The terrain is from Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). The shape of the engine thrust curves comes from the F100 engine file of the JSBSim project (GNU LGPL 2.1), rescaled to AL-31F-class thrust.

As before: written in Italian first, unofficial, and every asset original; the real-world data are credited above.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #flightdynamics #flybywire #FuldaGap #devlog
