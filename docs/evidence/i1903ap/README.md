# i1903ap: keystone start and guide boons planned by BotInstanceController (item 1903, first step of item 1918)

Base: bots 9cbf695b3c6 (i1903ag's boons landed). Stage: `den-key2.stage` (i1903ai's, +2). Copy a ran on c7bc39e7b37, copy b
(`--suffix b`) on b4b5fca70fe (walk orders kept through the start, boon decided only after the start). No GM command after
the stage; no fight staged (the run's own walk clear pulled the Thornclaw Gatherer patrol on the way to the incense, as
before).

## Design

- `BotKeystoneOrders` (controller lane, `BotInstanceController::Update` every 200 ms): decides holder and Font, evaluates
  the party's readiness (`BotDungeonPrepRules::KeystonePrepStage` per member, party stage = lowest), writes the
  `Group.run.keystone` rows and advances the phase. Orders (kind `keystone`, `KeystoneFields.Step`): walk (holder,
  puller), buff (one caster per missing raid buff), consume (each member, once the party is buffed), drink / eat
  (resources stage, `KeystoneTopUpOf`), ready_check and countdown (leader), answer (each member, ready from the
  controller's read), insert (holder, fires at the countdown's end). Executor: `BotKeystoneOrders::Execute`, called from
  the member's tick where `UpdateKeystone` was.
- `BotBoonOrders` (controller lane, every 250 ms): the boon decision (need, spawn, user able, stall, gave up) is
  `run.Gates.Boon*`; the puller reads it (`BotDungeonMgr::BoonOf`) and walks the party there (`BoonWalk`); once the
  puller stands by the spawn the controller picks the user (`BoonUserBetter`) and issues a `boon` order; the user's tick
  walks, casts the form, clicks (`BotBoonOrders::Execute`). Landed = every living member carries the aura; missed after
  the 5 s settle or a refused click; 5 tries per spawn.
- `BotRaidBuffs`: the raid buff table shared by the keystone lane and the healer hold.
- Pure rules and tests: `KeystoneTopUpOf`, `BoonUserBetter` in `BotDungeonPrepRules.h`; `tests/game/BotDungeonPrepRules.cpp`
  7 test cases, 37 assertions pass (shim build of the test file; the catch2 target is not built here).

## Timeline (seconds from the `holder` row)

| run | buffs | consumables | ready | ready_check | answers | countdown | insert |
|---|---|---|---|---|---|---|---|
| i1903y (UpdateKeystone) | 0.07 | 31.1 | 66.2 | 66.2 | 66.2 | 66.2 | 71.2 |
| copy a | 0.2 | 21.2 | 56.2 | 56.4 | 56.8 | 57.0 | 62.0 |
| copy b | 0.2 | 14.5 | 44.6 | 44.8 | 45.3 | 45.5 | 50.5 |

The orders add one tick between the decision and the act (ready check, answers, countdown: 0.2-0.4 s). At the insert all
five members of each copy carry Battle Shout, Mark of the Wild, Skyfury, Well Fed, a flask and Void-Touched, 100% health
and mana (`keystone-rows-a.txt`, `keystone-rows-b.txt`). In i1903y Kukokarn had no Well Fed.

## Warding Incense (seconds from the `pick` row; i1903ag copy c: pick at the run's start)

| run | order | form (Bear Form) | click | landed (all five 1271545) |
|---|---|---|---|---|
| i1903ag copy c (BoonAct) | - | 45.1 | 45.6 | burn 49.6 |
| copy a | 112.3 (pick at the holder, during the start) | 113.5 | 114.0 | 118.0 |
| copy b | 38.5 | 39.8 | 40.3 | 44.3 |

Copy a decided the boon during the keystone start (pick row 72 s before the timer); copy b decides only after the start
(pick 0.2 s after `running`). `bots stats` lists 1271545 on all five members of both copies.

## Orders (`orders-a.txt`, `orders-b.txt`)

Every keystone and boon order went issued -> accepted -> (fired) -> landed; none refused, expired or missed. Copy a's
walk orders were issued twice (records erased 60 s after landing; fixed in b4b5fca70fe, copy b issues each once).

Files: `keystone-boon.check` (8/8 PASS on copy b, `keystone-boon-check-b.txt`), `keystone-rows-*.txt`, `orders-*.txt`,
`boon-rows-*.txt`, `den-key2.stage`.
