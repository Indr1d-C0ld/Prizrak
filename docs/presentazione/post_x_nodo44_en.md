PRIZRAK — node 44: every switch answers, and the dead ones admit it

Version 0.44.0.

The cockpit panels were mostly drawings. Now every control and instrument in every cockpit view responds to the mouse, and each has a tooltip that says what it does and where it's covered in the manual. The numbers are the project's, from its build notes and manual. I didn't re-measure them.

Two images, drawn by the engine in 256 indexed colours, from the project's bench before the tag:
- istantanee/nodo44_comandi_v0440.png: the two side consoles with the frames the engine can draw around everything you can touch. That's a debugging mode, and in play a frame only appears as you pass over a control.
- istantanee/nodo44_cartellini_v0440.png: four tooltips, on the attitude indicator, a fuel tank, the start panel and the navigation panel, with the Italian text as it is.

THE HIGHLIGHT: NON COLLEGATO
Controls with a system behind them now drive it. The ones without still move and stay where you put them, and the HUD writes NON COLLEGATO (not connected), while the tooltip says why. That's the honest part: the panel no longer pretends. Not connected today:
- Stations and jettison, waiting for the loadout work, along with the rest of the release controls.
- Drag chute and undercarriage, because you can't take off or land yet. The gear moves in 8 s with its lights, but the flight doesn't feel it.
- Airbrake, which isn't in the flight model.
- Radio, IFF, jammer, IRST, oxygen mix and pressurisation.

THE ONES THAT WORK
- Generators and battery. With neither the controls are dead, because this is a fly-by-wire aircraft.
- Tank pumps. Switch one off and that tank's fuel doesn't reach the engines until you switch it back on.
- Engine restart, with the pump and the AVVIO button.
- The weather radar's selector, with its real modes replacing the old ARIA, TER and MAP labels. The Relyef sits under a red cover.
- Turret in or out, TV or thermal, and FIX on the navigation panel.
- The cabin temperature knob, which works against misting, an estimate.
- A stopwatch, and flare and chaff salvos. The counters go down, but missiles don't react to them yet.

HOW IT BEHAVES
Levers flip on a click. A selector turns forward if you click right of centre, back if left. Throttles drag. Clicking an instrument gives its exact reading for 6 s as that instrument shows it, so a broken gauge gives you a wrong number.

Hold the pointer still for half a second and the tooltip appears, on controls, dials and panels. It stays off the world, the HUD, the map and the MFD screens, where it would cover what you're looking at. Turn tooltips off with the I key or a line on the orders card. The choice is kept between games, but there's no real options page yet.

The trigger is only another way of giving the existing release command. The release code wasn't touched. The test pilot's fingerprint hasn't moved. By my count there are 271 tests in the tree. The commit doesn't state a test result, and I didn't run them.

WHERE WE ARE, HONESTLY
- Tested with automated tests and bench images, not by hand. For a node that is all about a human hand on a mouse, that's the gap that matters.
- The HUD and the world aren't controls. The HUD switches off from the AVI page.
- Loadout and firing are still on hold.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map, power networks, roads and world objects: © OpenStreetMap contributors, ODbL, with the project's derived world files under the same licence. Beacon data: Military Airfield Directory (mil-airfields.de), read through the Internet Archive. Broadcast transmitters: Wikipedia. M485 flare and Tu-16 bay tanks: GlobalSecurity and FAS. Weather tuning: ERA5 (Copernicus Climate Change Service), by way of the research notes. Weapon, cartridge and unit dimensions and masses: public sources named in the project's research files and in each model's record. Blast: Kingery-Bulmash, Swisdak and Jarrett, by way of the research notes. Groza radar: Russian-language sources named in the project's research file 22.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #cockpit #avionics #devlog
