# i827-underworld - bots under the world: detector, recovery, roster scan

Slice `slice-827-underworld`, template DB revision e8a6e77137, Router as on live. Tatiara and Hadrian are not in
this template (`SELECT COUNT(*) FROM characters WHERE name IN ('Tatiara','Hadrian')` = 0), so their positions
were staged on roster bots: login case on Alex (parked; level 18 raised to 30 with `.character level Alex 30` so
Mount Hyjal fits), travel case on Gerrick (level 15, online).

## 1. Fresh-boot scan, before any staging
`.bots underworld` -> `  not checked: 4 (4 no_map)` / `underworld: 0 of 16 roster characters`
(no_map: an offline character whose map has no instance-0 Map object - 609, 1481, 2297 and, until a bot entered
it, map 1).

## 2. Login case (Tatiara's spot on Alex)
`.bots teleport Alex 5543 -3582 0.05 1` (parked: writes the exact position), `.bots login Alex`:
- Bots.log: `Bot 'Alex' Travel.underworld.recovered trigger=login map=1 from=5543.0,-3582.0,0.1 ground_z=1567.66 floor_below=-200000.00 nearest_poly_dist=-1.0 method=ground to=5543.0,-3582.0,1567.7 to_map=1`
- events 438/439 (attached, recovered), then after `.bots resume Alex` the next move, event 449:
  `Travel.steer.leg` caller vendor, path_type 1, from (5543.0, -3582.0, 1567.7).
- `.bots position Alex`: `ground: vmap 1567.66, no-vmap 1567.66, from top 1567.66` / `nearest poly box 3 yd: poly at (5543.0, -3582.0, 1568.0), 0.3 yd away` / `underworld: no`.
- Alex then logs out `route_stopped`: the Router has no route out of UiMap 198 (`found:false, expanded:49`) -
  a travel-graph gap, not this item.

## 3. Travel case (Hadrian's spot on Gerrick)
`.bots place Gerrick 0 -6217.5 -3771.7 244.1` -> events 155, 158, 159 `Travel.steer.blocked` at
(-6217.5, -3771.7, 244.1) (callers router, chase, router; every bearing path_type 8), event 160
`Travel.underworld.recovered` trigger=travel method=graveyard (ground 291.47 has no poly within 3 yd; nearest poly
19.3 yd, as in item 826), event 162 `Travel.steer.leg` path_type 1 from (-6289.9, -3493.1, 251.5).
The first place (20:16:27) was cut short by an unrelated `step_relog` (step 96 `objective_no_credit`); the
relog's login probe recovered him (event 115, trigger=login, method=graveyard) - the only recovery not staged
as its trigger, at the staged spot.

## 4. After both
`.bots underworld online` -> `  not checked: 1 (1 flying)` / `underworld: 0 of 1 online`;
`.bots underworld` -> `  not checked: 4 (1 flying, 3 no_map)` / `underworld: 0 of 16 roster characters`.

## 5. Every recovery this boot
`recovered-lines.txt` (6 lines: Alex login x4 - one per staging, Gerrick login x1, Gerrick travel x1); all at the
two staged points. `events.txt` is the events-DB extract cited above. `underworld.check` re-runs the DB/log checks.
