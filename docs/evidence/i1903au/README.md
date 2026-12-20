# i1903au: the pull walk planned by the controller (item 1903, item 1918)

Base: slice/i1903ar fbaa2b8736a (on bots 0018c68080d, the Den of Nalorakk spawn reconstruction of i1903al included).
Staging: `../i1903ai/den-key24.stage` (+24, affixes Fortified/Tyrannical/Xal'atath's Guile) and `../i1903ai/den-key2.stage`
(+2), one fresh party per suffix, no GM command after the stage. Three builds, each with its own fresh parties, run in
parallel per build (the builds are sequential: each needed the previous build's reading):

| build | tree | telemetry run_id | parties |
|---|---|---|---|
| 1 | d72e2e50ed6 | 2 | b (+24), a (+2) - interrupted by the next deploy |
| 2 | 6aaadb8ace6 | 4 | c, d (+24), e (+2) - `build2-run4-{c,d,e}.txt` |
| 3 | afdc6294485 | 5 | f, g (+24), h (+2) - `build3-run5-{f,g,h}.txt` |

Readings: `an.py DB RUN_ID SUFFIX` (i1903ar's reader plus the `walk_plan` rows). Offline: `offline-tests.txt`. Raw windows:
`RAW-WINDOWS.md`.

## Cause

`BotDungeonMgr::ChainGatherStep` walked the tank from chain creature to chain creature by `MoveChase`, straight on the
navmesh, in the chain's ordinal order (chain 21: route pull 10, then route pull 12, then route pull 11). The leg from Thornclaw
Gatherer 11000594 (4145.5, -5071.8) to Curious Yearling 11000608 (4160.0, -5153.5) crosses the patrol of Spirit of Hunger
11000565 (path 24585501, nodes (4167.0, -5071.4) to (4194.3, -5151.5)). The approach (`BotPullApproachOrders::Begin`) was planned
from the puller's own tick at the commit, and only for the walk to the head.

## Design

`BotPullApproachOrders` is the controller's pull-walk lane (`BotInstanceController::Update`, every 100 ms, like the keystone and
boon lanes):

- The commit (`PullerCommit`) only asks (`Ask`): not on an engaged pick, a ranged pull or a gather in progress; a gather is
  allowed when no member fights. The puller holds until the plan is made (bounded 5 s).
- `MakePlan` (controller): the chain the committed pack holds a spawn of (`bot_dungeon_pull_chain`, off-route spawns left out
  as before) joins the pack; the gather order is `BotPullApproach::GatherOrder` - route pull by route pull (the reference's
  order), nearest first inside one; without a route the chain's ordinal order. Without a chain the plan is one leg to the
  head. On a route run every leg is planned round every creature the pull does not take (aggro radius + 7 yd; a moving
  creature counts where it stands and where its current move ends), each leg checked on the navmesh; a straight leg whose
  navmesh path bends into a disk is planned again with that disk widened to the line. `Group.pull.walk_plan` (planned/ended)
  and `Group.pull.approach` (detour/blocked/blocked_straight, `when` = plan/leg_start/walking) rows.
- `Advance` (controller, each tick): closes the current leg when its creature fights the party (or after 10 s at it, or 30 s
  walking), re-checks the current leg's way from where the puller stands and plans it again when a creature stands on it (a
  patrol moved); with no way round the puller holds while a walking creature is in the way (up to 10 s, then the leg is
  skipped) and walks straight past a standing one. Each leg is a `pull_walk` order (`BotOrder::PullWalkFields`) to the puller.
  After the last creature the puller brings the pack to the members' wait point (`regroup` chain row), then `ChainEnd`.
- `Execute` (the puller's tick, from `PullerFightPack`): walks the order's waypoints, then opens the pull on the head
  (`OpenOn`, the opening leg) or draws the creature (auto attack and the walk into it, the gather leg).
- Removed from BotDungeonMgr: `ChainBegin`, `ChainGatherStep`, the approach state (`Pull.Approach*`); `ChainEnd`,
  `ChainTrailStep`, `ChainGatherOwnsMovement` (the members' wait) stay. Offline tests `tests/game/BotPullApproach.cpp`
  (9 cases, 61 assertions).

## Reference (Rq8vjW6TXLaMwYPA#1; `../i1903d/ref-units.jsonl`; pooled 24 runs `../i1903al/place-24.tsv`, `positions-hits-12.tsv`)

- **Spirit of Hunger 11000565 is never pulled with route pulls 10-12.** The reference fights two Spirits of Hunger: the first
  at 28.1 s at (4300.8, -5077.4) and the second, 11000625, at 122.2 s at (4120.5, -5124.6) (raider.io: 2 killed). Of the 24
  pooled runs, 21 first hit a Spirit at 11000625's spawn, none at 11000565's spawn; one run hit a Spirit at (4168.6, -5133.7), the
  south end of 11000565's patrol. The plan goes round it.
- The reference's order inside the pull is route pull 10 (114.8 s, (4195, -5062)), route pull 11 (120.7 s, (4160, -5153)), the
  Spirit pack 11000625/620/622 (122.2 s, (4120, -5124)), route pull 12 (132.9 s, (4139, -5081)): `GatherOrder` by route pull
  gives 10, 11, 12. The route (`bot_dungeon_route_pull`, MDT route PJQtgX6) does not hold 11000625/620/622, so the gather leaves
  them out (`RouteWalksPast`); the reference takes them in this pull.
- **Spirit of Hunger 11000504** is still a patrol on the new spawns (MovementType 2, path 24585500: (4300.1, -5078.0) north to
  (4316.6, -5015.4) and south to (4299.5, -5130.6)). The reference's first Spirit is first hit at 28.1 s at (4300.8, -5077.4),
  the path's node 0, 7 s after route pull 2's first hit (21.4 s, (4335-4341, -5016)): the reference takes route pulls 1-8 as one
  sweep (21-29 s) with the patrol in it. The patrol joining route pull 2's fight is what the reference does; nothing was changed.

## Results

Route pull 10 (guide chain 21; reference 14 units at 114.8-132.9 s):

| party | build | planned | engaged | off the plan | deaths | note |
|---|---|---|---|---|---|---|
| e (+2) | 2 | 14 (order 10, 11, 12) | 17 | Spirit 11000518 @8.3 s (tank, leg 0 straight: the walk passed 12.1 yd from it with a 3 yd gather margin), Spirit 11000565 @29.8 s (Arms member, after the gather) | 0 | the margin and the straight leg were fixed in build 3 |
| h (+2) | 3 | 14 | 16 | Spirit 11000565 @42.3 s (Arms member, 0.6 s after the gather ended at the members' wait point (4147.1, -5105.2), 25 yd from the Spirit's node (4162.1, -5090.8)), its Effigy | 0 | leg 0 round 11000518 (4 waypoints); leg 10 round 11000565 (2 waypoints) |
| f (+24) | 3 | 14 | 14 | none: 11000518 gone round (3 waypoints), leg 5 held 1.6 s for 11000565's patrol then walked, leg 10 round it (2 waypoints) | 5 (wipe) | tank at 42% health at 34.6 s of the gather (`tank_health`); Feral and Outlaw died at 614-617 s to the drawn Thornclaw Gatherers |
| g (+24) | 3 | - | - | - | 5 at route pull 3 | the patrol gate's pull of route pull 3 with Spirit 11000504 (pack 4) wiped; not at route pull 10 when the run ended (618 s, route pull 10's pack 4 next) |

Pulls before route pull 10 engaged their pack exactly except where a patrol walked in (`build3-run5-*.txt`). Every opening leg was
planned by the controller (`walk_plan` planned -> ended `opened`, 9-93 ms after the commit).

Time to The Hoardmonger: +2 party h pulled it at 490.6 s (i1903aq 604 s, reference 270 s) and killed it in 26.2 s, no death
(`encounter-1-h-plus2.txt`; no stored Mythic+ reference for encounter 3207 at this difficulty, so `--ref` is not available). +24:
not reached (f wiped at route pull 10 at 583-629 s; g wiped at route pull 3).

## Still open

- The +24 party cannot hold the 14-unit route pull 10 even when the plan engages exactly the 14 (party f): the tank falls to
  42% within the gather and two damage dealers die to the drawn creatures before the fight is set. The reference holds it; bot
  damage and the Spirit fight length (i1903ar) are the readings for that.
- After the gather the fight is held at the members' wait point; the drawn pack's walk there and the melee chase round it can
  still bring a member within reach of Spirit of Hunger 11000565 on its patrol (party h). The wait point is checked against the
  patrol's reach when it is chosen (`ClearOfUnengaged`), not the walk of the pack to it.
- The route has no 11000625/620/622; the reference takes that Spirit pack inside this pull (122.2 s). Adding it to route pull 12
  is a guide change (`dungeon_guides/den-of-nalorakk.guide`, route line 12).
- At +24 the patrol gate puts Spirit of Hunger 11000504 into route pull 3 (party g, wipe; i1903ar run 1-2 the same); the reference
  fights it inside the 21-29 s sweep with route pulls 1-8.
- Route pull 13 (chain 11, reference pull 1 of another run): leg 0 from 148 yd was blocked by Keen-Eyed Striker 11000579 standing on
  every way round and was walked straight (`blocked_straight`); 7 extra creatures engaged (party h pull 10).
