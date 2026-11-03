PRIZRAK — node 1: the engine's foundations, and a turret you can steer without a thumb stick

Last time I introduced Prizrak: an original Cold War stealth strike sim flown from the Soviet side, a fictional T-6S "Fathom" alone over Central Europe at night, with radar at the heart of the game. That post was all design and research. This one is about the first code.

An image accompanies this post: the engine's test bench, rendered without opening a window. It shows the amber TV picture of the turret looking down at a test SAM site, the crosshair, azimuth and elevation, and on the right the gimbal indicator with the turret's diagnostics. Everything in it is 640×480 in 256 indexed colours, drawn by the engine itself.

SINCE LAST TIME
Before writing code, the design grew in one important direction. Reconnaissance is now a core pillar of the game, not a side mission. In Cold War sorties it is the Prizrak's main job, and a mission only succeeds if you see what command asked for, bring it home on film, and aren't seen doing it.
- A recon pod "Rakurs" (fictional, modelled on the real BKR-1 and KKR systems) goes into the main weapons bay instead of bombs: panoramic camera, 1000 mm long-focus oblique camera, IR line scanner and passive ELINT. The bay stays closed and the sensors look out through small shuttered windows, which still raise your radar signature when open.
- Every target has a typewritten target folder with reference imagery: an old satellite pass, ground photos, an agent's pencil sketch, each with its source, age and quality. The reference is rendered by the engine from the simulated world as it was days earlier, so a nine-day-old satellite photo shows the site nine days ago, with that pass's light, grain and clouds. Spotting what changed is up to you, in flight and afterwards.
- Back at base you work at a light table, with film strips, a loupe and a blink comparator against the folder. The game never tells you "that's it": the truth comes out at the debriefing.
- Intelligence has a value: coverage, quality, correctness, how fresh it is when it reaches the report, and whether you were seen. A photo that proves the folder wrong is worth more than one that confirms it, and your photos become reference material for later briefings.
The research grew too, from ten dossiers to nineteen: NATO, Iranian and Gulf aviation; NATO and Iranian land and naval forces; Soviet friendly forces with IFF and friendly fire; civilians and neutral airspace; targets, structures and a living world; blast and damage physics; weapon release, manoeuvres and animation; Cold War reconnaissance; and the remaining details of the world, down to potash heaps, radio masts and spy ships.

NODE 1: THE FOUNDATIONS
The engine is C++20 on SDL3, built with CMake. What's there today:
- A deterministic core. The simulation advances in fixed steps of 1/60 s with its own deterministic random generator, and drawing uses the state interpolated between two steps. Animation is smooth at whatever rate your screen runs, and the result doesn't depend on it. This is the base for the full replay promised in the first post.
- The 256-colour canvas. A 640×480 indexed framebuffer that loads the palettes and the light and fog colormaps straight from the style guide (day, dusk, night and night cockpit), and the fonts drawn on GOST 2.304 proportions, plus the phosphor, typewriter and stencil faces. On screen it scales at crisp integer multiples or with a sharp bilinear filter.
- Input from everything: keyboards told apart by device, the numeric keypad read by physical position, the mouse, gamepads and joysticks.
- The turret's mechanics: limits, rates, acceleration, fields of view.
- The test bench in the image, which also runs headless: three seconds of test slewing, then a snapshot.
- 16 automated tests, all passing: clock, random generator, slewing, turret, palette, fonts, canvas and the determinism of the scene.
Nothing is installed system-wide. CMake, Ninja and SDL3 sit in the project's own tools folder, so the whole build needs no administrator rights.

THE HIGHLIGHT: STEERING THE TURRET
On real aircraft the line of sight of the targeting turret is moved with a small dedicated control: a thumb mini-stick on the throttle or, on the Su-24M, the navigator's handle. Most players don't have one. So the engine takes four sources, usable together, and reduces them all to the same command, tuned so they feel like the same piece of equipment.
- It's rate control, not position control, as on the real thing: how far you push decides how fast the line of sight moves, not where it goes.
- The rate scales with the field of view. Full command moves the picture one field per second in any field: 1°/s in the narrow field, up to the turret's 15°/s limit in the wide one. The narrow field is precise without a "fine" button.
- The line of sight will be ground-stabilised: let go and the turret stays on the spot of ground it was looking at, not on the aircraft's heading, so you can glance at another instrument and come back to the same point. That part arrives with flight; on the bench there's no aircraft yet.
- The turret has mass: about 60°/s² of acceleration and 15°/s top speed (estimates), so the picture starts and stops with a moment of inertia.
The sources:
- Analogue axis: a throttle mini-stick, a gamepad's right stick, a free joystick axis. Closest to the real thing, with a dead zone and an exponential curve.
- Numeric keypad: eight directions. A short tap is a step of 1/16 of the field; held, the rate ramps up.
- Joystick hat: same as the keypad.
- Mouse "trackball": hold the button and drag the ground, like the trackballs on the radar consoles of the period. There's also a lever variant, where the offset from where you pressed acts as a stick deflection.
A cheap USB numpad can become a dedicated turret panel: the whole turret under one hand, without letting go of the stick. Keys are read by physical position, so it works whether num lock is on or off. The bench's diagnostics show how many keyboards the system sees and which one the last keypad press came from, to find out whether a separate numpad can be told apart from the keyboard's own and given its own layout. That depends on the system and still needs checking. If it can't be done, both keypads do the same thing, which is fine too. The replay will record the final, quantised slewing command, not the raw devices, so a replay flown with the mouse looks the same to someone who uses the keypad.

WHERE WE ARE, HONESTLY
These are foundations, nothing more. There's no flight yet, no 3D world, no cockpit; the bench terrain is procedural, and the test site exists only to have something to look at. Joystick axes show up in the diagnostics, but their mapping comes with the next node. Next up:
- the controls file, which maps keys, buttons and axes, joystick axes included;
- the software 3D renderer, with the real terrain around Fulda;
- the Prizrak in flight.

As before: written in Italian first, unofficial, and every asset original.

More soon.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #devlog
