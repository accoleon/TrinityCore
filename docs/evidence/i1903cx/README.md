# i1903cx: gather size chosen by projected kill and survival time (item 1903)

Base: bots 2c7dd28f540 (i1903ct). Staging: `den-key24.stage` / `den-key2.stage` here (i1903ct's, unchanged), fresh suffixes
per wave, nine +24 parties and one +2 copy per wave, no GM command. Reader: `capacity.py DB RUN [--minutes 30]` over the
slice telemetry (`Group.pull.capacity`, `Group.run.keystone`, `Group.pull.route_pull`, `Group.wipe.wipe`).

| set | run_id | build | parties | window |
|---|---|---|---|---|
| `wave1-capacity.md` | 3 | ccb35ddd0ce: first gate (stepped fight, pass = the tank's pool never empties) | qa-qi (+24), qj (+2) | ~10 min (cut by the rebuild) |
| `wave2-capacity.md` | 4 | f4391ce60d3: pass = kill time x1.5 <= survival time at full count | ra-ri, rj | 30 min |
| `wave3-capacity.md` | 5 | 17f9d6c4f6c: + candidates closed over the assistance radius | sa-si, sj | 30 min |

## Design as built

- **Where.** `BotGatherCapacity` (new controller lane, `src/server/game/Bots/BotGatherCapacity.{h,cpp}`), its state a board on
  `BotInstanceController` (`GatherCapacity()`), its tick in `BotInstanceController::Update` (once a second). The one call site
  is `BotPullApproachOrders::MakePlan`: after `FindChain` (not on a carry gather) it calls `BotGatherCapacity::Choose`, which
  trims the chain's spawns. Nothing in BotDungeonMgr beyond a `friend class BotGatherCapacity` line (the `Run` type is private).
- **Candidates.** The chain's living creatures grouped by route pull (`bot_dungeon_route_pull`), in route order. A candidate is
  a prefix of those route pulls, starting at the committed pack's route pull(s), closed over the creature assistance radius
  (at least 10 yd): a later route pull with a creature that close to a taken creature is taken with it. The full chain is the
  ceiling.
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
