# i1903ci: the first gather's draw order, the party's approach to its stand, the tank's ground step, the ring retry (item 1903)

Base: `bots` with i1903cf, then rebased onto i1903cc (`aecf32d46f9`) and onto i1903cg + i1903ch (`d4cfa71404e`).
Staging: i1903cc's `den-key24.stage` / `den-key2.stage` as is (copies here), fresh suffixes, no GM command.
Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1, the +24 first gather. Baselines: i1903bz (5/24 tank deaths in the gather,
73% at the stand), i1903cc wave 8 (8/18, 49%; Earth Bolt on the tank 788k, 2.6 hits in the first 20 s; healer 113 yd).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 4 | stand-own pack last; party to the stand once its spot reads clear (on i1903cc) | ua-ui | uj |
| 2 | 5 | + party approach on the tank's trail, 40 yd from the stand's own pack | va-vi | vj |
| 3 | 6 | + 28 yd | wa-wi, wk-wm | wj |
| 4 | 7 | wave 3 rebased onto i1903cg + i1903ch | xa-xi, xk-xm | xj |
| 5 | 8 | + gather ring retry throttle (6 parties, ~4 min, the throttle check) | ya-yf | - |

## Changes

- The draw order (`BotPullApproachOrders::MakePlan`): a `Party` stand's own pack (a leg with a creature within 20 yd of
  the stand: the Earthwhisper Tender 11000528 and its Thornclaw Gatherer) is the gather's last leg, walked round on the way
  out and never drawn early by the later-leg ranged draw. Drawn second (as before), the Tender cast Earth Bolt at the tank
  from its spot for the whole walk (cf waves: 4-5 casts per draw at 20-45 yd from the tank; the tank kicked the first one
  and was out of reach after that). `walk_plan` rows carry `stand_own`.
- The party's approach (`BotDungeonMgr::ChainPartyApproach`): while the tank draws, a `Party` stand's wait point walks up
  the tank's trail to its point nearest the stand that is clear, 12 yd behind the tank, 28 yd from the stand's own pack
  and 25 yd from the drawn creatures (`party_approach` rows); it moves to the stand as the tank turns to draw the stand's
  own pack (`stand_turn`). Before, the members waited at the stop point 94 yd from the stand until the regroup.
  Wave 1 (stand taken once it read clear, at 0 s) walked the party across the draw: the healer died to Thornclaw
  Gatherers and Razor Dive in 2 of 9, the tank died in 5 of 9. Wave 2 (40 yd) left the healer 40-46 yd from the stand.
- The tank's ground step (`BotDungeonMgr::TankGroundStep`, from `TankHoldsSpotLocked` while `Chain.ChainFighting`): on 3+
  ground areas within 8 yd and one under it, the tank walks the pack 9-15 yd to the spot out of every area with the fewest
  near it (`ground_step` / `ground_step_done`, at most one per 6 s).
- Gather ring (`GatherRing`): a refused Ring of Peace cast waits 1 s before the next try.

## Results (first gather, chain 12; `tables/`)

| | cc w8 / bz | w1 | w2 | w3 | w4 | w5 |
|---|---|---|---|---|---|---|
| tank dies in the gather (`survival.py`) | 8/18 / 5/24 | 5/9 | 1/9 | **0/12** | **1/12** | 0/6 |
| tank health at the stand, median | 49% / 73% | 65% | 80% | 70% | **78%** | 76% |
| tank alive at stand +15 / +30 s | - | 2/4, 2/4 | 6/8, 4/8 | 12/12, 9/12 | 9/11, 8/11 | - |
| Earth Bolt on the tank in the draw, hits per party (`draw.py`) | 2.6 (20 s) | 0 | 0.1 | 0.2 | 0.0 | 0.3 |
| tank damage taken, first 20 s, median (`tankheal.py`) | 2.61M | - | 1.29M | 1.27M | 1.35M | - |
| draw stopped on `tank_health` | 26/27 (cf) | 4/10 | 5/10 | 7/13 | 6/13 | 1/6 |
| healer-tank distance in the draw, median / at stand -1 s | 113 yd / - | 50 / 12 | 66 / 46 | 65 / 27 | 65 / 29 | 66 / 37 |
| healer's healing on the tank, first 20 s, median | 0.07M | 0.17M | 0.14M | 0.15M | 0.12M | 0.15M |
| Tender casts in the stand window: begun / interrupted (`kicks.py`) | 7.2 / 47% (cf w3) | - | - | 6.6 / 67% | 5.9 / **76%** | - |
| route pull 10 (chain 21) stand | 0 | 0 | 0 | 1 (after a wipe) | **3** (xc, xi without a wipe) | - |
| audit24 party ratio /cs, all parties | 0.53 | - | - | 0.88 | 0.63 | - |

Reference: tank 53-68% before the stand, healer 57-103 yd mid-gather and 17 yd at -1 s, Tender 5/5 interrupted.

Rotten Ground at the stand per party, k/s (`ground.py`; cf w2 / w3 in brackets): w3 Brewmaster 10.7, Arms 23.2, Outlaw
11.1, Feral 20.6; w4 Brewmaster 3.8 (17.7), Arms 14.1 (7.3 / 17.9), Outlaw 10.7 (18.9 / 17.3), Feral 4.7 (7.1 / 7.4),
Restoration 10.6. Ground steps: 82 in waves 3-4 over 23 tanks. The melee numbers move within the earlier waves' spread.

Gather ring (`tables/ring-casts.txt`): refused casts 59-83 per wave (up to 15 within 1 s for one tank) before, 0 in wave 5.

## Still open

- The stand fight: every +24 party still wipes, 7-65 s after the stand (w4 median ~40 s). First deaths in w3: the healer in
  5 of 12, killed by Keen-Eyed Striker Razor Dive 1238439 at stand -2..+5 s (it now stands near the stand, in the Strikers'
  reach); w4 (with i1903cg's projection) healer stand-window deaths 4 of 12.
- The draw still stops on `tank_health` (45%) in 6-7 of 13: the threshold is not the cause in i1903cf's runs (Earth Bolt
  was); with the Tender last the gather draws route pull 5 (Keen-Eyed Strikers, Territorial Matriarch), whose melee and
  Razor Dive take the tank there, and the walk back is 33-57 yd.
- The walk length (17.6 s against 10.4 s: the Provoke draw stop and the secure stop) is not changed here.
- Ring of Peace in the stop lane: the stop table keeps spells whose hold applies a stun, incapacitate or fear; Ring of
  Peace is a knockback area with no such effect, so a stop-lane entry needs a ground-target executor and a knockback
  class in the table. Not done.

Readers: i1903cc `ours_extract.py`, `survival.py`, `tankheal.py`, `audit_extract_ours.py`, `audit24.py`, `gather.py`,
`burst_*.py`; i1903cf `kicks.py`, `ground.py`, `pack.py`; new `draw.py` (the draw per party: plan, chain rows, Tender casts,
Earth Bolt on the tank, healer distance). Tables: `tables/w{1..5}-*.txt`, `audit-w3/`, `audit-w4/`.

## Wave 6: the lane move (run_id 10, za-zi +24, zj +2)

`ChainPartyApproach`, `TankGroundStep`, `PullPackStacked` and `PullStandWalkMs` moved out of `BotDungeonMgr`:
`BotPullApproachOrders::PartyApproach` / `PackStacked` / `StandWalkMs`, `BotTankOrders::GroundStepper::Step` (state in
`BotTankOrders::State::GroundStep`, per tank, reset when the chain id changes). Thresholds, rows and telemetry names are unchanged.
Tables: `tables/w6-{survival,draw,ground,kicks,burst}.txt`.

| | w4 | w6 (9 parties) |
|---|---|---|
| tank dies in the gather | 1/12 | 0/9 |
| tank health at the stand, median | 78% | 88% |
| Earth Bolt hits on the tank in the draw, per party | 0.0 | 0.0 (zj +2: 1) |
| healer-tank distance in the draw, median | 65 yd | 68 yd (10 parties) |
| route pull 10 (chain 21) stand | 3/12 | 2/10 (zb, zj) |
| `party_approach` / `stand_turn` / `ground_step` rows | present | 106 / 5 / 18 |
| Tender casts interrupted | 76% | 46% (kicks.py) |
The `pack_stacked` gate has no row of its own: the burst casts in `tables/w6-burst.txt` start 5-9 s after the stand, at the collapse.
