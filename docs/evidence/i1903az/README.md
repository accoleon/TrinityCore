# i1903az: route pull 10 at +24, ranged draws and the healer's reach in the chained gather (item 1903)

Base: slice/i1903ax 830ae16304c (not on bots yet). Staging: `../i1903ai/den-key24.stage` (+24, Fortified, Tyrannical,
Xal'atath's Guile) and `../i1903ai/den-key2.stage` (+2), one fresh party per suffix, no GM command after the stage. Three
builds, each with its own fresh parties run in parallel (sequential builds: each needed the previous build's reading):

| build | tree | telemetry run_id | parties |
|---|---|---|---|
| 1 | 64985dac868 | 4 | a, b, c (+24), d (+2) |
| 2 | 66008a3e4e7 | 5 | e, f, g (+24), h (+2) |
| 3 | 93438063587 | 6 | i, j, k, l, m (+24), n (+2) |

Readers: `../i1903ax/an.py DB RUN SUFFIX` + `spirit.py DB RUN SUFFIX` -> `build{1,2,3}-run*-*.txt`; `gather21.py DB RUN SUFFIX`
-> `gather21-all.txt` (route pull 10's gather per party) and `gather21-before-ax-c.txt` (i1903ax party c). Raw windows:
`RAW-WINDOWS.md`.

## Reference (Rq8vjW6TXLaMwYPA#1)

- Brewmaster casts 114-135 s: Keg Smash 114.0 on the Territorial Matriarch (route pull 10), **Provoke 117.6** (Thornclaw
  Gatherer), Keg Smash 119.9, ..., **Provoke 128.8** (Spirit of Hunger). The cast export carries no positions.
- Creature tracks (`../i1903d/ref-units.jsonl`, x = b, y = -a): route pull 10 first hit 114.8 s at (4195, -5062) and moves 10 yd;
  route pull 11 first hit 120.7 s at (4160, -5156) and moves **31-36 yd** to (4145, -5130); the Spirit of Hunger pack
  (4121, -5125) first hit 122.2 s, moves 15-21 yd to (4140, -5141); route pull 12's Gatherer (4139, -5082) first hit 132.9 s,
  moves **33 yd** to (4135, -5114). The tank draws route pulls 11 and 12 from one spot near (4142, -5135) at Provoke range
  (30 yd) and fights the whole pull there.
- First Spirit of Hunger fight (28.1 s): Feast of Misery 1238725 five ticks of ~1.0M party damage at 39-43 s (one Feast).
  Ours (i1903ax party d): Feast at 7 s after the pull, every 26 s, ~0.9-1.35M a tick (in band); our kill of the 44.3M-health
  Spirit takes 69.5-71.5 s (parties b, c) with three Starvation Effigies (killed 6-11 s after each spawn, `kill_first`
  works), against the reference's 28-34 s with one Feast. Party damage on the Spirit 0.50M/s (i1903ax d: Arms 168k, Outlaw
  134k, Feral 103k, Brewmaster 82k, Restoration 12k); the reference kills it at ~1.3-1.6M/s. The wipes at route pull 2/3 are
  the third and fourth Feast (each stronger) reached because the fight lasts 2-2.5x the reference: the per-spec damage gap
  (i1903q), not a Spirit mechanic. Party a and e wiped at route pull 3 when the Spirit patrol 11000504 and extra packs
  (Earthwhisper Tender 11000528, Thornclaw Gatherer 11000508, a Keen-Eyed Striker) joined (5 and 7 engaged against 3).

## Causes

1. **Walk into every creature.** `BotPullApproachOrders::Execute` walked each gather leg to the creature's spot and drew it with
   the walk and melee; the reference draws at 30 yd with Provoke.
2. **The members' wait point moved every 500 ms** (`ChainTrailStep`: the newest clear trail point 12 yd behind the tank), so the
   healer walked continuously (ax party c: 11 casts in 39 s, Healing Surge cannot be cast moving) and, when the trail points
   near the tank stood near undrawn creatures, stayed far behind (ax party c: healer 45-84 yd from the tank at 577-589 s,
   two Healing Surge `SPELL_FAILED_OUT_OF_RANGE`).
3. **The walk to the Spirit of Hunger pack woke route pull 12** (build 1 party b: three Thornclaw Gatherers on the tank at
   553-555 s, 84% -> 34% in 1.4 s, `tank_health`): `ReadThreats` left out every creature of the run's pack, so a later leg's
   creature was never walked round.

## Changes

- `BotPullApproachOrders.cpp` `RangedDraw`: a gather leg's creature within the taunt's range less 2 yd (Provoke 30 yd), in sight,
  taunt ready, is drawn with the taunt from where the puller stands (stop, face, cast, attack); `Group.pull.chain` rows
  `draw`/`draw_failed` (leg, spell, distance, wait_yd). A later leg's creature within 30 yd is drawn first while the current
  leg's creature is farther than 40 yd (`LATER_DRAW_*`). The leg after a draw drops its planned waypoints (planned from the
  creature before) and is checked from where the puller stands (`WalkLeg::Drawn`).
- `BotPullApproachOrders.cpp` `Leash`: attacked and under 80% health, the puller farther than 32 yd from the members' wait point
  walks back to within 24 yd before it walks on (`pull_leash`, row `leash`; `Run::PullState::WalkLeashing`). It never fired in
  these runs (the tank stayed within its reach of the wait point once the wait point kept still; see below).
- `BotPullApproachOrders.cpp` `ReadThreats`/`WalkThreats`/`MakePlan`: a leg's threats include the later legs' creatures that do
  not stand within their own disk of the leg's creature (its pack mates come with it); `MakePlan` reads the threats per leg.
- `BotDungeonMgrPullChain.cpp` `ChainTrailStep`: the members keep their wait point while the tank stands within 24 yd of it and
  the point stays clear (`BOT_DUNGEON_CHAIN_WAIT_KEEP_YD`).

## Check: route pull 10's gather (`gather21-all.txt`)

| party | key | build | gather | first tank hit -> end | why | tank lowest | tank taken | healer heals | healer farthest | draws | after |
|---|---|---|---|---|---|---|---|---|---|---|---|
| ax c (before) | +24 | 8bae6aee | 39.0 s | 23.4 s | tank_health | 41% | 198k/s | 28k/s | 84 yd | 0 | wipe |
| b | +24 | 1 | 27.6 s | 12.8 s | tank_health | 34% | 136k/s | 28k/s | 82 yd | 1 | wipe (route pull 12 woken) |
| c | +24 | 1 | 36.5 s | 21.6 s | tank_health | 23% | 218k/s | 81k/s | 37 yd | 1 | wipe |
| i | +24 | 3 | 42.6 s | 28.9 s | tank_health | 39% | 282k/s | 43k/s | 55 yd | 2 | wipe |
| j | +24 | 3 | 38.5 s | 22.9 s | tank_health | 44% | 152k/s | 60k/s | 44 yd | 1 | wipe |
| k | +24 | 3 | 35.3 s | 21.1 s | tank_health | 35% | 272k/s | 57k/s | 41 yd | 1 | wipe |
| l | +24 | 3 | 35.7 s | 23.7 s | **gathered** (16 units) | 57% | 148k/s | 130k/s | 41 yd | 2 | wipe 0.8-9 s after |
| m | +24 | 3 | 41.3 s | 28.8 s | tank_health | 44% | 294k/s | 72k/s | 39 yd | 1 | wipe |
| d | +2 | 1 | 38.5 s | 23.1 s | gathered | 95% | 27k/s | 8k/s | 39 yd | 1 | no death |
| h | +2 | 2 | 45.1 s | 29.8 s | timeout | 87% | 41k/s | 14k/s | 48 yd | 2 | no death |
| n | +2 | 3 | **28.2 s** | **13.5 s** | gathered (19 units) | 98% | 20k/s | 7k/s | 51 yd | 2 | no death |

Reference: route pull 10 first hit 114.8 s to route pull 12's 132.9 s (18 s); the tank survives 958k/s. The +2 party n's 13.5 s
from the first tank hit to the gathered pack is under it. The healer's farthest distance is a 0.5 s sample of the walk (the
members' trail); at +24 the healer stays within its 40 yd reach except moments in transit (ax c: 47-84 yd for 12 s).

Deaths before route pull 10 at +24: parties a, e wiped at route pull 3 (extra packs joined), f at route pull 2 (Spirit of
Hunger, 4 Feasts), g at route pull 7 (Territorial Matriarch pack), i lost three members at route pull 8 and reached route pull 10
at 715.9 s. Build 3: 5/5 +24 parties reached route pull 10; none survived it.

Time to The Hoardmonger (+2, reference 270 s): d 548.8 s (kill 31.5 s), h 510.0 s (kill 32.5 s), n 598.1 s (kill 33.8 s), no death.
No +24 party reached it.

## Still open

- **Tank intake against healing at +24**: in the gather the tank takes 150-294k/s and the healer heals 43-130k/s (ax: 28k/s);
  with the healer in reach the tank still falls under 45% in 4 of 5 build-3 parties. The reference tank takes 958k/s and
  survives: our tank's own healing and the Restoration Shaman's throughput are far below retail (per-spec talent gaps,
  i1903q/i1903aw). The heal planner's band was not the cause in these readings (the `heal/nothing` rows of ax c fall when
  the tank stood out of range); not changed.
- **The fight after the gather at +24**: party l gathered 16 units at 57% and wiped within 9 s: the party's damage (3-5x under
  the reference, i1903q) cannot kill 16 +24 creatures.
- **Gather length**: the first leg is a 110-116 yd walk from the previous pull's spot (13-14 s) and patrol holds (Spirit of
  Hunger 11000565, up to 10 s, `hold: true`) add to it; the +24 gathers last 35-43 s.
- **Spirit of Hunger** (route pull 2/3): fight length 69.5-71.5 s against 28-34 s; damage gap, see above.
