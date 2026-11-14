# item 1003 - Bel'ameth portal network (slice i1003)
`belameth-portals.check` is the DB/log check. Landing z = vmap ground from `.bots position` (+0.2 on landings, ground on spawns).
Casts (`bots cast Halsey <click spell>`, result 0, `bots position` read-back, vmap ground under the bot):
- hub -> world, from Bel'ameth: 433013 -> map 0 (-9041.0, 917.6, 153.4) [mage tower top floor, vmap 153.22, navmesh 153.4; the lower floor is 112.55]; 433018 -> map 1 (5534.2,-3624.9,1567.2) vmap 1567.01; 433023 -> map 1 (7413.9,-449.6,0.9) vmap 0.74 (aura 433021); 433025 -> map 1220 (2284.8,6584.3,140.7) vmap 140.48; 433173 -> map 1 (-4300.2,2304.4,10.0) vmap 9.79.
- world -> Bel'ameth, from the portal spawn point: 433038 (Darkshore), 433056 (Val'sharah), 433175 (Feralas), 433911 (Stormwind), 433049 (Hyjal, item 898) -> map 2444 (-1940.7, 6875.3, 183.2), vmap 183.01. Orientation 1.03 (0 for 433049: item 898's row).
- Spawn z: Darkshore 0.4 (vmap 0.31), Val'sharah 147.3 (vmap 147.28), Feralas 10.6 (the vmap hit at 29.0 is a roof; the floor 10.54 has a navmesh poly 10.6).
Travel compiler (`compile_travel.py --db` against the slice world DB vs a copy with the new rows removed): emitted edges 3773 -> 3782, added exactly data_transit.lua:611 613 615 617 619 621 623 627 629 (625 unchanged), 0 removed, none of the ten in dropped.tsv.
Router (bot Halsey, events in the slice's bots-events.sqlite):
- Stormwind -> Bel'ameth: trip 2 hop 2 edge 10 (:617), "stepped into portal 'Portal to Bel'ameth' (entry 620476, spell 433911)" (event 5479), hop_done how=map_changed at (-1940.7,6875.3) map 2444 (event 5486).
- Bel'ameth -> Stormwind: trip 7 hop 2 edge 9 (:615), "stepped into portal 'Portal to Stormwind' (entry 420909, spell 433013)" (event 6463), map_change to map 0 (-9041, 917.59, 153.4) (event 6468); the trip closed "cleared" 6 s later, no hop_done row.
Bots.log: 0 lines for `did not start a teleport` and `cast result 129`.
