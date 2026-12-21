# i1903cx: gather size chosen by projected kill and survival time (item 1903)

Base: bots 2c7dd28f540 (i1903ct). Staging: `den-key24.stage` / `den-key2.stage` here (i1903ct's, unchanged), fresh suffixes
per wave, nine +24 parties and one +2 copy per wave, no GM command. Reader: `capacity.py DB RUN [--minutes 30]` over the
slice telemetry (`Group.pull.capacity`, `Group.run.keystone`, `Group.pull.route_pull`, `Group.wipe.wipe`).

| set | run_id | build | parties | window |
|---|---|---|---|---|
| `wave1-capacity.md` | 3 | ccb35ddd0ce: first gate (stepped fight, pass = the tank's pool never empties) | qa-qi (+24), qj (+2) | ~10 min (cut by the rebuild) |
| `wave2-capacity.md` | 4 | f4391ce60d3: pass = kill time x1.5 <= survival time at full count | ra-ri, rj | 30 min |
| `wave3-capacity.md` | 5 | 17f9d6c4f6c: + candidates closed over the assistance radius | sa-si, sj | ~15 min (worldserver SIGSEGV, below) |
| `wave4-capacity.md` | 7 | 1abe048bf30: wave 3's build + the In Flames crash fix | ta-ti, tj | 30 min |
| `wave5-capacity.md` | 8 | 87301aba1be (rebased on bots 60477331c1c, i1903cu landed): + candidates step pack by pack | ua-ui, uj | 30 min |

## Design as built

- **Where.** `BotGatherCapacity` (new controller lane, `src/server/game/Bots/BotGatherCapacity.{h,cpp}`), its state a board on
  `BotInstanceController` (`GatherCapacity()`), its tick in `BotInstanceController::Update` (once a second). The one call site
  is `BotPullApproachOrders::MakePlan`: after `FindChain` (not on a carry gather) it calls `BotGatherCapacity::Choose`, which
  trims the chain's spawns. Nothing in BotDungeonMgr beyond a `friend class BotGatherCapacity` line (the `Run` type is private).
- **Candidates.** The chain's living creatures grouped by route pull (`bot_dungeon_route_pull`), in route order, each route
  pull split into its packs (one formation, or creatures within the assistance radius of each other; ranked by distance
  from the puller; rows name a pack `pull.rank`). A candidate is a prefix of those packs, starting at the pull head's pack,
  closed over the creature assistance radius (at least 10 yd): a later pack with a creature that close to a taken creature
  is taken with it. The full chain is the ceiling. A trimmed pull drops the left-out creatures from the committed pack.
- **Projection per candidate** (0.5 s steps, 300 s horizon): party damage `D(n) = Σ member single-target damage x n^0.6`
  (lust x1.3 for 40 s while a member can cast it and the tank is not sated), 30% on the lowest creature and the rest spread;
  creature health is the live creature's (Mythic+ scaling already applied). The tank's incoming damage reaching health is
  `1.3 x k x Σ living creatures' maximum health` (k per unit of creature maximum health, so key level and Fortified carry
  through), against sustain `S` (healing received a second) and the tank's maximum health as the pool. Survival time =
  pool / (incoming at full count - S), infinite when S covers it.
- **Gate.** The largest candidate whose kill time x1.5 is inside its survival time and whose stepped fight at 1/1.5 damage
  never empties the pool; else the smallest candidate (`minimum`). A trimmed gather leaves the chain out of `ChainsDone`, so
  the next commit on a leftover pack gathers the rest of the chain through the same test; a trimmed gather that leaves a
  `Party` stand's own pack out is fought at the puller's start point instead of the stand.
- **Seeds.** Member damage: `BotOutputModel` single-target rate x2.5. k: 16.8k a second per creature at +24 (i1903ct's
  first stand, ~286k from 17 creatures) scaled by `ChallengeModeRun::GetLevelMultiplier`, over the candidates' mean
  maximum health. S: 15% of the tank's maximum health a second.
- **Learning.** Every fight of the run (first creature fighting the party to the last, or the tank's death) is sampled once
  a second: creature health lost, the tank's `BotHealPredict` window (damage taken, healing received), creatures fighting.
  At its end the damage multiplier, k and S move toward the measured values (weighted by seconds, prior 20 s, cap 120 s;
  S only from fights where the tank's mean health was under 90% or its lowest under 50%, else only upward). A wipe on a
  chosen gather multiplies the sustain scale by 0.7 (floor 0.2); a kill with the tank never under 35% grows it x1.15 to 1.
- **Rows.** `Group.pull.capacity` `decide` (candidates `n:kill/survival` and pass, chosen, ceiling, route pulls, reason,
  projected kill, survival, incoming and damage, the model), `outcome` (kill/wipe/reset against the projection),
  `learn` (a fight's measurement and the model after it).
- All numbers are code constants in `BotGatherCapacity.cpp`; no `Bot.*` key.

## Results (`waveN-capacity.md`; +24 parties, 30 min from each key start)

| wave | first gather chosen (route pulls) | first gather kill / wipe / reset | wipes per party (median, max) | where (route pull: count) | route pull at 30 min | +2 copy |
|---|---|---|---|---|---|---|
| i1903ct waves 1-3 (no gate) | 17 (1-8) | 0 / 9 / 0 per wave | - | 1: every party | 10 (after recovery) | full gather |
| 1 (stepped-pool gate, ~10 min) | 14 (1-6) | 0 / 8 / 0 (+1 open) | 1, 3 | 1: 9, 2: 2 | 1 (6 of 9) at the cut | 17/17, kill 42 s |
| 2 (kill x1.5 <= survival) | 8 (1-4) | 4 / 3 / 2 | 2, 3 | 1: 5, 4: 1, 5: 1, 11: 11 | 12 (6 of 9), 11 | 17/17, kill 39 s |
| 3 (+ assistance closure, ~15 min) | 8 (1,2,3,6,8) | 8 / 0 / 1 | 1, 3 | 4: 4, 5: 1, 11: 9 | 11 (5), 12 (3), 10 at the crash | 17/17, kill 39 s |
| 4 (= 3, 30 min) | 8 (1,2,3,6,8) | 6 / 2 / 1 | 2, 2 | 1: 2, 4: 3, 11: 8, 12: 1 | 12 (8 of 9), 11 | 17/17, kill 35 s; Hoardmonger 485 s, Sentinel 1173 s |
| 5 (+ packs, rebased) | 9 (1-4, 8.1) | 7 / 2 / 0 | 1, 2 | 1: 2, 5: 1, 10: 3, 11: 5 | 12 (9 of 9) | 17/17, kill 40 s; Hoardmonger 444 s, Sentinel 1159 s |

Route pull 12 is the last route pull before The Hoardmonger: route pulls 13 and 14 are carried into its pull, so a party
past route pull 12 is on the gates, the boon and the boss (no +24 party killed The Hoardmonger within 30 min).

Projection error, closed +24 decisions, median (min-max), measured / projected:

| wave | decisions kill/wipe/reset | incoming on the tank, kills | incoming, wipes | party damage, kills | party damage, wipes | kill time (kills) |
|---|---|---|---|---|---|---|
| 2 | 28/10/8 | 1.05 (0.40-2.01) | 1.00 (0.42-1.81) | 0.80 (0.57-1.36) | 0.37 (0.11-0.50) | 0.90 (0.63-1.16) |
| 3 | 24/12/2 | 1.06 (0.38-2.02) | 0.93 (0.20-1.80) | 0.80 (0.39-1.16) | 0.33 (0.07-0.79) | 0.83 (0.59-1.97) |
| 4 | 38/11/4 | 1.00 (0.36-2.37) | 0.96 (0.15-2.15) | 0.81 (0.38-1.47) | 0.38 (0.10-0.66) | 0.82 (0.33-1.42) |
| 5 | 34/10/1 | 1.06 (0.45-3.04) | 0.90 (0.47-1.74) | 0.77 (0.43-1.34) | 0.36 (0.11-0.46) | 0.87 (0.62-1.53) |

Kill time is measured from the first creature of the decision fighting (it includes the draw), so a ratio under 1 means the
projection is slow; the party's damage in a wipe falls to a third because its members die.

## Findings

- **The first gather now holds.** 8 of 9 (wave 3), 6 of 9 (wave 4) and 7 of 9 (wave 5) +24 parties kill it, against 0 of 9 in
  every i1903ct wave and wave 1. Taking route pulls 1-4 by route order alone (wave 2) woke route pulls 6 and 8: Thornclaw
  Gatherer 11000520 (route pull 3) stands 4 yd from Keen-Eyed Striker 11000500 (route pull 8), and the party fought 11 of
  the 8 chosen; the assistance closure takes them in (wave 3).
- **Wave 1's rule was wrong**: a stepped fight whose incoming falls as creatures die passed a 165 s projected kill with 40 s
  survival at full count; all eight measured +24 first gathers wiped. The rule as the task states it (kill time x1.5 inside
  survival at full count) is the one built.
- **The remaining wipes are not the tank.** Deaths by role over waves 2, 3 and 4 (`Combat.death.died`): Arms 31/27/34, Outlaw
  29/22/26, Feral 29/21/21, Restoration 28/19/26, Brewmaster 16/13/17; the projected incoming on the tank matches (median
  0.90-1.00 in wipes). The model's survival is the tank's only; damage on the other members (Spirit of Hunger's Feast of
  Misery 1238687 on 5 targets, Starvation Effigy, area spells) is not projected, so the 3-creature Spirit of Hunger pack of
  route pull 11 (11000625 with 11000620, 11000622) passes with infinite survival and wipes parties (wave 5).
- **The route pull is no longer the floor** (wave 5): route pull 11 is two formations 45 yd apart (Territorial Matriarch
  11000619 with four Curious Yearlings; the Spirit of Hunger pack), each now its own candidate. Wave 4 lost 8 parties on route
  pull 11 (taken whole as the minimum); wave 5 lost 5 there and 3 on route pull 10.
- **Worldserver crash (wave 3)**: SIGSEGV at 09:07:49 UTC, core 369080 (deleted after the read), backtrace
  `ObjectAccessor::GetUnit <- at_monk_in_flames::Pulse <- at_monk_in_flames::OnUpdate <- AreaTrigger::Update`. `Pulse`
  iterated `at->GetInsideUnits()` by reference while Aflame kills (and so removes) units from it; it now iterates a copy
  (15f4545cf4c). No crash in waves 4-5 (two 30 min soaks, nine Brewmasters each).

## Still open

- Survival of the party, not only the tank: the incoming damage on every member (learned per creature entry, from
  `BotHealPredict` windows of all members) against the healer's capacity and mana.
- Incoming per creature entry: one k per party fits the mean (median 1.0) but spreads 0.4-3.0 per decision (a Territorial
  Matriarch pack hits harder per health than Thornclaw Gatherers).
- Party damage is projected 20% high in kills (0.77-0.81): the seed's AoE shape (n^0.6) and the draw time are not separated.
- The pull head fixes the minimum: a committed head inside a large linked set (wave 3, party sb: route pull 4 with 5, 6, 8)
  forces a 10-creature `minimum` pull with 9.9 s projected survival.
- `Party` stand: a trimmed gather that leaves the stand's own pack out fights at the puller's start; wave 5's first gather
  (route pulls 1-4 and pack 8.1) leaves route pull 6 and the Tender of route pull 8 by the stand.
