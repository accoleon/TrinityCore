# BotWalkValidator - server-side walk validation of bot spline legs

Slice `slice-i914w`, branch `slice/slice-i914w`. Code: `src/server/game/Bots/BotWalkValidator.{h,cpp}`,
wired in `BotSteer.cpp` (every MoveTo candidate), `BotDungeonMgr.cpp` (conjure-take walk, nav-link hop),
`.bots walkcheck|walkprobe|walkstats` in `BotCommands.cpp`, BotPerf timer `walk_validate`.
Config: `Bot.Steer.WalkValidator = 2` (0 off, 1 log only, 2 enforce). The log-only mode launches every leg
the navmesh offers, so it is the counterfactual arm on the same binary.

## Findings

1. **The Galthis leg is refused.** Replayed (`.bots walkcheck`): `(10999,951,1335) -> (11039.1,948.6,1231.5)`
   gives `verdict=below_ground segment=1 at=(11000.0,950.9) ground_z=1335.3 line_z=1332.4` in 12-19 us. The
   same shape arose naturally: Sarsam (Night Elf Starter step 14, quest 28727) stood at the Galthis spot
   `(10999.2,951.2,1334.7)` and quest steering offered a 2-point path_type 4, 111.8 yd leg to z 1230.3;
   it was refused at step 1 (4 `Travel.steer.walk_reject` rows, `telemetry-lines.txt`).
2. **Counterfactual in the cave (log-only arm).** The validator flagged a `step_up` leg at
   `(10971.2,910.9,1341.1)` (ray hit at z 1343.3); with mode 1 it launched, and the spline carried Sarsam from
   the cave floor to z 1355.7, 1370.3, 1379.2 and left it inside rock at `(11016,858.5,1375.9)` (ground 1359
   under it, NOPATH from there, `steer.blocked` every 10 s). Enforce arm: 141 events, z 1334.7-1340.8, none
   outside the floor band.
3. **Same through-floor class on open terrain.** Westfall tower `(-11131.5,552)`: a guide objective point at
   ADT z 31.6 under the tower's 35.96 floor. Log-only arm: Halsey went under the floor (66 events at z < 34,
   min 31.6). Enforce arm: 0 events under the floor (z 36.7-42.5), but the step is unreachable without
   clipping, so it is a refused-leg storm (36 `steer.blocked`, 358 refusals in 6 min) until the step's own
   budget ends it.
4. **Githyiss not killed.** Sarsam (druid 4, then 7) and Elrond (DH 8, then 35 via `.character level`) died
   3 times per attempt to Webwood Spiders (`max hp 4379`, bot max hp 380/518/8360; at 35:
   `time to kill 215.0 s vs time to die 17.2 s`). Combat, not movement; no navigation stop in the cave.

## Regression windows (final build, 6 min each, same bots)

`windows.sql` over the archived telemetry; columns legs | blocked | walk_reject events | walk_escape |
legs with a would-be refusal.

| bot | enforce 1793836950300-1793837310375 | log-only 1793837326109-1793837686181 |
|---|---|---|
| Fanley (Westfall) | 26 / 1 / 8 / 0 / 1 | 40 / 0 / 8 / 0 / 16 |
| Halsey (Westfall) | 0 / 36 / 358 / 0 / 0 (tower target under the floor) | 59 / 0 / 10 / 0 / 14 |
| Sarsam (cave) | 10 / 25 / 2 / 0 / 0 | 4 / 40 / 1 / 0 / 1 (stuck in rock after the counterfactual leg) |
| route stops (hop_failed) | 0 | 0 |

Kevyn was stopped (objective_no_credit) and Elrond parked (goal none) during both windows.

## Cost (exact per judged leg, `.bots walkstats`)

| window | bots | legs | legs/s | p50 us | p90 us | p99 us | max us | mean us | core % |
|---|---|---|---|---|---|---|---|---|---|
| final enforce | 3 active | 767 | 2.12 | 11.8 | 15.8 | 102.0 | 213.9 | 12.7 | 0.0027 |
| final log-only | 4 | 91 | 0.25 | 19.5 | 92.7 | 165.8 | 165.8 | 35.7 | 0.0009 |
| earlier log-only (766 s) | 4-5 | 230 | 0.30 | 17.7 | 118.0 | 588.8 | 621.6 | 56.3 | 0.0017 |

A judged leg costs about one GetHeight and two line-of-sight calls per step (`steps_per_leg` 6-58).
Thread: BotSteer::MoveTo runs from BotAI::UpdateAI -> BotQuestMgr::UpdateBot inside Player::Update, i.e. on a
MapUpdater worker (MapUpdate.Threads = 4); every bot of one map shares that map's thread. No 50-bot window was
taken; extrapolating the measured rates (0.1-0.4 legs/s per bot, ~2 legs/s for a bot in a refusal storm) and
means (13-56 us), 50 bots on one continent cost 0.1-1.1 ms of map-thread time per second (< 0.12 % of a core),
worst single leg ~0.6 ms. No worker pool is needed.

## Fidelity gaps

See the header comment of `BotWalkValidator.cpp`: point walker (no radius), slope from height deltas, server
vmaps only (M2s without collision and GOs outside the dynamic tree are not seen), obstacles up to the jump apex
(1.64 yd) are crossed, chase/follow generators are not judged.
