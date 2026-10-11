# Item 441(a) - archaeology cross-map travel (slice arch441a)

Design: `BotQuestMgr::TravelToMap(bot, WorldLocation)` / `IsCrossMapTravelling` / `CancelCrossMapTravel` (public). It reuses the
route-travel plan machinery unchanged (`EstimateTravelTime` + `PickTravelMode`, the Taxi/Portal/Transit plan setup copied
in shape from `UpdateRouteTravel`, then `UpdateTravelPlan` every call); no second portal/boat code. A leg that ends without the
map changing counts as a failure (2 max, like the route travel); a leg that changes the map re-plans (multi-hop).
`BotArchaeologyMgr::ChooseCrossMapSite` (when the current map has no site with finds left) prices one candidate site per other
map with the same estimator and picks the cheapest reachable; the tick then calls TravelToMap (before the casting/flight
gates, so the plan sees the flight) and gates with "cross-map travel in progress". Failure -> 120 s back-off. bot-race-guard: ok.

Setup (Furybot): skill 794 inserted while parked, sites of map 0 set to progress 250 (exhausted) so map 0 has none, bot placed at
Menethil Harbor (map 0, -3792,-831). Trailbot (map 1107, Dreadscar Rift) is the stall case.

## Furybot: site choice, boat, arrival (Bots.log, no timestamps in this log; run 13:12-13:31 PDT 2026-10-11)
```
Bot 'Furybot' archaeology: no site on map 0; choosing own site 407 on map 571 (-84,-4999), estimated 632 s
Bot 'Furybot' cross-map travel to map 571 by transit: 632 s (boat 'Menethil Harbor, Wetlands and Valgarde, Howling Fjord ("Northspear")' (guid 10, entry 181688): walk 271 yd to the pier + 223 s wait ... + 270 s ride (dock 5 -> 36) ...)
Bot 'Furybot' archaeology: tick gated: cross-map travel in progress (pos -3792,-831, static ticks 1)
Bot 'Furybot' step 0 waiting at the pier: the transport is on its other map right now
Bot 'Furybot' step 0 aboard 'Menethil Harbor, Wetlands and Valgarde, Howling Fjord ("Northspear")' (dock 5)
Bot 'Furybot' step 0 riding 'Ship, Icebreaker (Northspear)' towards dock 36 (6218 yd from the landing pier, bot on map 0)
Bot 'Furybot' step 0 the transport left the pier
Bot 'Furybot' cross-map travel: arrived on map 571
Bot 'Furybot' archaeology: arrived on map 571 for site 407; resuming the dig loop
Bot 'Furybot' archaeology: heading to dig site 407 (nearest of its own, 563 yd away)
Bot 'Furybot' archaeology: survey #1 in site 407 at (13, -5089), cast result 0
```
Not shown: a find looted on map 571 within the cap (the bot was in combat / mid re-survey walk, "tick gated: in combat (pos 806,-5573)").

## Trailbot: the stall (map 1107)
Every other map is priced as unreachable; no site chosen, the goal idles with the usual no-site line:
```
Bot 'Trailbot' archaeology: site 24 on map 0 is unreachable (... portal n/a (no portal on map 1107 lands on map 0 within 1500 yd of the bot), transit n/a (no transport from map 1107 to map 0 ...), taxi n/a (no flight master node within 400 yd) ...)
```
Dreadscar Rift has no exit in the travel index (no portal / pier / flight master), so there is nothing to travel by.
