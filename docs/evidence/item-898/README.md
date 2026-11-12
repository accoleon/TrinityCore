# item 898 - Hyjal exit portals (slice-898)
Router events are in the slice's bots-events.sqlite (event ids below); `hyjal-portals.check` is the DB/log check.
- Horde, Zogrash L50, placed (5543,-3582,1567.7): planned found=true hops=9 from_uimap=198 (event 4608); hop 2 portal edge 40 = data_transit.lua:1412, "stepped into portal 'Portal to Orgrimmar' (entry 209081, spell 84506)", hop_done how=jumped at (1445.2,-4499.6,18.3) map 1 (event 4649).
- Alliance, Halsey L50: planned found=true hops=6 (event 5277); hop 2 edge 32 = :1352 "stepped into portal 'Portal to Stormwind' (entry 209080, spell 84505)", hop_done map_changed at (-8208.3,429.2) map 0 (event 5302).
- Bel'ameth: guide stage Emerald Dream Campaign step 177 planned found=true hops=3, hop 2 = edge 7 (:625, entry 420918, spell 433049) (events 6678, 6744); the executor's cast failed (see Blockers in the hand-back). `bots cast Halsey 433049` at the portal lands map 2444 (-1940.7,6875.3,183.2).
- Deepholm: `bots cast Halsey 84505` from map 646 -> map 0 (-8213.0,433.9,118.1); 84506 -> map 1 (1449.0,-4493.2,19.7).
- Edges 3767 -> 3772; exactly the five (:625,:1352,:1412,:2136,:2144), none removed.
