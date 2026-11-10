PRIZRAK — node 26: five sets of orders, and one 5 at last

Version 0.26.0.

The game now opens on a sheet of orders instead of dropping you into its only mission. There are four new missions, all with the whole theatre switched on. And the test pilot finally scored a 5, once, which I'd been saying I couldn't show you. The results here are the project's own, from its build notes and manual.

One image, drawn by the engine in 256 indexed colours:
- istantanee/nodo26_waldheide_v0260.png: the briefing for order 13, Waldheide. The photo shows the shelters, and the order warns you to pass west of Kitzingen, outside its 15 km. The sheet of orders itself has no snapshot mode, so it isn't pictured.

THE HIGHLIGHT: THE ORDERS
- 9, Porta aperta: the two HPIs at Reiterswiesen, with only the mission's own defence on.
- 10, Cintura nord: the two HPIs of the Belgian battery at Flechtdorf, going wide to the north past the Wasserkuppe radar.
- 11, Occhio spento: the TPS-43E on the Wasserkuppe, with Wildflecken 13 km away.
- 12, Colonna di Hersfeld: 2 vehicles of the 11th ACR's 3rd squadron, which keeps moving while you plan.
- 13, Waldheide: a bomb within 60 m of the Pershing II site, at the far end of the theatre.

Clicks or number keys choose, Enter goes to the briefing, and finishing a mission brings you back. Routes, timings and objectives are game proposals, not history. The sites are real as far as we know them. Mission objectives can now be another site, a column or a point on the ground.

HOW HARD ARE THEY?
The test pilot flew them from 60 to 800 m, with its one tactic:
- Occhio spento: success, grade 5, at 300 m.
- Cintura nord: first HPI hit, then it crashes flying home low. On a straight route it was shot down earlier, because the TPS-43E saw it and the centre sent Flechtdorf. That's why the route goes wide.
- Colonna di Hersfeld: at 500 and 800 m it comes home with one vehicle of two, grade 3. It only drops one bomb.
- Waldheide: at 60 m the bomb reaches the site, then it crashes on the way back. Any higher and it's shot down halfway.

So the 5 happened once, on one mission, at one height. After the TPS-43E got its damage table, only that height was re-measured, so read the rest of that mission with care. The pilot doesn't correct, change route or defend itself. A low grade from it doesn't make a mission impossible, and a high one doesn't make it easy by hand. The difficulty labels are impressions.

FIXED
The truck bug from the last post: their damage table stayed at 10% at any distance, in 0.24 and 0.25. And the TPS-43E had no damage table at all.

190 automated tests, all passing. Porta aperta's test pilot is unchanged: 6629B53109D248BE.

WHERE WE ARE, HONESTLY
- Nobody has flown any of this by hand. That's the big one now, with five missions waiting.
- At Waldheide the site doesn't break, because catalogue structures have no damage yet. What counts is where the bomb lands.
- Soviet and East German SAMs still aren't live, and the control centre still can't be bombed.
Next up: the project's confirmed order goes on to loadout and cannon. That's a plan.

Data credits. Copernicus DEM GLO-90 (© DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018, provided under COPERNICUS by the European Union and ESA) and CORINE Land Cover 1990 (© European Union, Copernicus Land Monitoring Service, European Environment Agency). Map network: © OpenStreetMap contributors, ODbL.

Written in Italian first, unofficial, and every asset original; the real-world data are credited above.

#flightsim #retrogaming #gamedev #indiedev #cpp #SDL3 #VGA #pixelart #ColdWar #stealth #simulation #missions #devlog
