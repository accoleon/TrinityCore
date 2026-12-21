# i1903dc: the off-route Spirits of Hunger at +24 - fidelity, how retail parties avoid them, the patrol rules (item 1903)

Base: slice/i1903db c13ee9cbc46 (the forced-pull plan, not yet on bots). Staging: `../i1903cx/den-key24.stage` /
`den-key2.stage` as is, fresh suffixes, one build per wave, no GM command (wave 1 ta-ti +24, tj +2; wave 2 ua-ui +24, uj +2).
The waves ran one after the other because wave 2 is a different build (wave 1 = f04b98468e1, wave 2 = e296ecb6845).

Readers: `ref_spirits.py SPAWNS` (the 24 stored Den of Nalorakk logs: each Spirit unit's first hit, position, nearest spawn),
`mdt_fit.py SPAWNS.tsv` (Mythic Dungeon Tools clones fitted to the world spawns), `patrols.py DB RUN` (Spirits fought, adds,
hold spots drawn across a patrol, patrols counted by the capacity lane, forecast `from_pull`), `../i1903cz/capacity2.py`,
`../i1903db/summary.py`, `../i1903db/spirit.py`.

## 1. Fidelity: the seven Spirit of Hunger spawns are retail's

- Mythic Dungeon Tools lists 7 Spirit of Hunger clones in 7 packs; fitted to our spawns (`mdt-spirits.txt`, 130 clones within
  20 yd, median 7.7 yd) every one lands on a spawn of ours: g16 -> 11000541 (5.5 yd), g13 -> **11000518** (6.3 yd), g12 ->
  11000503, g24 -> 11000625, g20 -> 11000593, g3 -> path 24585500's north end (11000504's patrol), g23 -> (4164, -5116) = path
  24585501's node 0 (**11000565's patrol**).
- The 24 stored logs (`ref-spirits.txt`; Warcraft Logs x = -world y, y = world x): 11000625 is hit in all 24 runs (0-9 yd from the
  spawn, 85-158 s); 11000504 in 11 (on its path, 28-69 s); a second Spirit on path 24585501's south half ((4140-4188,
  -5116..-5154), 116-157 s) in six runs at +4..+15 (+4, +5, +6, +9, +10, +15): the patrol 11000565 exists with that path.
  No run at +16..+25 fights it; no run fights 11000518 before 700 s.
- The reference video (Outlaw, key 1:37-2:07): the party stands on the route 10-12 pack west of the patrol's line; at 1:45 an
  untouched Spirit stands east of the fight.

No spawn, position or path is wrong: no world migration.

## 2. How retail avoids them, and the controller's rules

The +16..+25 runs hold route pulls 10-12 at (4130, -5124), 32 yd west of path 24585501 (the patrol's aggro reach is 18.5 yd),
and walk past 11000518. Ours fought the patroller in 15 of 18 round-2 parties: the tank's hold spot was on its own trail east of
the path, the route 11 Spirit pack was drawn across the path, and the healer stood on it (`Group.pull.add` victim Kukokarn at
(4162, -5094), 7-15 yd from the patroller, killed by its melee).

Built (generic, every dungeon):

- **Hold spot not drawn across a patrol** (`BotDungeonMgr::PickHoldSpot`, BotDungeonMgrHold.cpp): a candidate whose line from
  the head comes within a waypoint patrol's aggro reach is refused; the head's own point is the last candidate. Row fields
  `patrols`, `draw_crossed`, `at_head`, `crossed_spawn`. Route 11 now holds at (4125, -5121), the reference's spot.
- **Members off a patrol's path** (`BotDungeonMgr::PatrolStandSpot`, called from `BotAI::UpdateCombatPosture` beside the sight
  pull and shelter spots): a fighting non-tank member standing where an un-engaged patrol's walk reaches within 15 s moves to its
  slot 3 yd from the tank (or the tank's point) when that spot is out of the patrol's reach. Row `Group.pull.patrol_stand`.
- **The gather plan counts the patrol** (`BotGatherCapacity::Choose` and `Forecast`, `PatrolJoiners`): a waypoint patrol whose
  path reaches the pack's centre (with the party's spread) before the projected kill joins the candidate's projection (health and
  incoming). Row field `patrols` on `decide`, `:p<spawn:entry:s>` in `forced_pulls`.
- **`Run.PullRoute.LastPull` in chained gathers**: the forecast raises it to the highest route pull of the committed pack.
- The patrol rules live in the controller's patrol lane `BotPatrolOrders` (BotPatrolOrders.{h,cpp}): `Reaching` (the shared helper), `DrawPatrols` / `DrawCrossedBy` (the hold spot's draw test, called from `BotDungeonMgr::PickHoldSpot`), `Joiners` (the capacity lane's joiner test), `StandSpot` (called from `BotAI::UpdateCombatPosture`); the per-member stand state is `BotInstanceController::PatrolState()`, keyed group then member. `BotDungeonMgr` holds no patrol logic.
- Guide: a patrol note for route pulls 10-12 (`root-guide-patrol-note.patch`, comment lines only; the guide is in the root
  repo, not applied here).

## Results: two +24 waves (9 parties + a +2 copy each, 30 min from each key start)

| | i1903db round 2 (18, ra-ri, sa-si) | wave 1: hold spot + capacity (9, ta-ti) | wave 2: + members off the path (9, ua-ui) |
|---|---|---|---|
| Spirits fought per +24 party (distinct creatures damaged) | 4.4 (80/18) | 3.7 (33/9) | 3.4 (31/9) |
| Spirit adds: 11000565 / 11000518 / 11000504 (rows) | 15 / 1 / 18 | 11 / 2 / 2 | 2 / 1 / 7 |
| wipes per party, mean (max) | 1.06 (3) | 1.11 (2) | 0.56 (1) |
| where (route pull: wipes) | 1: 3, 2: 1, 4: 3, 11: 12 | 2: 2, 4: 2, 11: 6 | 2: 2, 4: 3 |
| deaths (+24) | 165: Spirit 125, Matriarch 15, Striker 15, Gatherer 10 | 69: Spirit 51, Matriarch 7, Striker 4, Gatherer 4, Tender 2, Yearling 1 | 37: Spirit 16, Matriarch 8, Striker 7, Tender 6 |
| deaths per party | 9.2 | 7.7 | 4.1 |
| route pull at 30 min | 12: 15, 11: 3 | 12: 9 | 12: 9 |
| The Hoardmonger (+24) | none | none | none |
| +2 copy: The Hoardmonger kill (key s) | 520 / 460 | 483 | 535 |
| Spirit time to die, killed fights (median) | 72.2 s | 72.5 s | 63.9 s |
| Feast channels per party (median, +2 included) | 15 | 14 | 10 |

Wave 1 moved the hold spot to the head (2-3 per party drawn across a patrol) but the healer stayed where the party stood, on the
path: the patroller still joined 11 times. Wave 2's member rule moved members 55 times over the run (`patrol_stand moved`: 11000504 34, 11000565 15, 11000508 6;
`no_spot` 144: 11000504 77, 11000565 67, where the tank's own point is in the patrol's reach): 11000565 joined twice, route
pull 11 no longer wipes.

## Still open

- No +24 party reaches The Hoardmonger in 30 min: all stand at route pull 12 (last route pull 582-1128 s, the reference kills
  The Hoardmonger at 270 s); the first gather and route pull 4 take the wipes now.
- 11000504 (route pull 7) joins pulls 1-4 as an add in 7 of 9 wave-2 parties; it is on the route and the reference fights it in
  the first gather, but its add rows come before the gather's stand.
- `patrol_stand no_spot` (144 rows): the tank's own point is in the patrol's reach (11000504 at the first gather's stand, 11000565
  at route pull 11's Curious Yearlings); the member rule has no spot of its own there.
- The capacity lane counts a patrol in few decisions (wave 1: tb, tc, tf; wave 2: uj) and in most forecasts; a patrol that is
  itself a route pull's creature (11000504 route pull 7, 11000508 route pull 6, 11000603 route pull 12) is counted as a joiner of
  an earlier pack as well as in its own pull: the joiner test does not yet skip creatures of the section's own route pulls.

## Wave 3: the patrol lane build (9 parties + a +2 copy, va-vi +24, vj +2, 30 min)

Build 39098eff221 (rebased onto bots dbd492521e0; the patrol rules moved out of BotDungeonMgr into `BotPatrolOrders`; the capacity
joiner test skips creatures of route pulls, so 11000504 route 7, 11000508 route 6 and 11000603 route 12 no longer count as joiners of
an earlier pack). Run_id 5 of the archive. Tables: `w3-patrols.md`, `w3-capacity.md`, `w3-spirit.md`.

| | wave 2 (ua-ui) | wave 3 (va-vi) |
|---|---|---|
| Spirits fought per +24 party | 3.4 (31/9) | 3.8 (34/9) |
| Spirit adds: 11000565 / 11000518 / 11000504 (rows) | 2 / 1 / 7 | 1 / 0 / 9 (11000565 also once in vj, +2) |
| wipes per party, mean (max) | 0.56 (1) | 0.22 (1) |
| where (route pull: wipes) | 2: 2, 4: 3 | 11: 2 (vc at 574 s, forced 3-creature pull next to a 346 s Spirit fight; vi at 548 s, a capacity pull of 6 that 11000565 joined) |
| deaths (+24) | 37: Spirit 16, Matriarch 8, Striker 7, Tender 6 | 20: Spirit 10, Matriarch 5, Striker 3, Tender 2 (2.2 per party) |
| route pull at 30 min | 12: 9 | 12: 8, 11: 1 |
| The Hoardmonger (+24) | none | none |
| +2 copy: The Hoardmonger kill (key s) | 535 | 480 |
| Spirit time to die, killed fights (median) | 63.9 s | 69.4 s (38 fights) |
| Feast channels per party (median, +2 included) | 10 | 11 |
| `patrol_stand` rows | moved 55, no_spot 144 | moved 101 (11000504 80, 11000508 21), no_spot 440 (11000504 436, 11000508 4) |
| decisions / forecasts counting a patrol | few decisions, most forecasts | none (every patrol on the path is a route pull creature or in the pack) |

The wipe rate stays below wave 2's and the patrol stand rows are present, 11000565 joins one +24 party of nine. Two wipes fall at route
pull 11 (wave 2: none; wave 1: 6); neither is a patrol join except vi's. The forecast's `from_pull` values are higher (15 in 6 parties)
because the forecast no longer adds the route-pull patrol to an earlier pack.
