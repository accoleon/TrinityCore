# Item 1869 capacity run on the merged build (slice i1869g)

Build: `bots` a5d2cb5da1d + slice/i1869e (6869e160c24) + slice/i1869f (b88601f555d), merge commit b12c1d5b6b4. The only
conflict was BotPerf.h / BotPerf.cpp (timer ids and the name table): all five new timers kept, ids unique, name table in
enum order. Release build green (-Werror); offline suite: `docker exec -u root wow-i1869g-builder bash
/src/tests/run-offline-tests.sh /build/offline` -> "All tests passed (3669 assertions in 252 test cases)".
Configs as i1869d: `MapUpdate.Threads = 4`, `MapUpdateInterval = 10`, `MinWorldUpdateTime = 1`, `Bot.Perf.Enable = 1`,
`Bot.Perf.WindowSeconds = 60`, `Bot.AutoLogin.Min = Max = 0`. Load: i1869d's `questers.stage`, `den7.stage` x2,
`raids-3470-3421.stage` per step, `retire.sh` before each step, `driver.sh` here = i1869d's plus step 1 (T0 11:40:00).
Measured window per step: stage start + 2 min .. + 5 min (3 BotPerf windows). Same scripts (`step_summary.py`,
`sampler.sh`, `fastdiff.sh`), new `newtimers.py` and `decisions.py`. Step files: `step1.txt`..`step6.txt`.

## Step table (4 map threads) next to i1869d
"diff" = `server info` Update time diff, `fastdiff.sh` samples (n about 137 per step). world_tick = log2 bucket upper
bound (ms) of the per-window p95/p50 median window.

| step | online g / d | active g / d | world_tick p50 / p95 ms (g) | diff p50 / p95 / p99 / max (g) | diff p50 / p95 / max (d) | world_maps mean ms g / d | map_update_0 mean ms g / d | ws cores g / d |
|---|---|---|---|---|---|---|---|---|
| 1 | 301 / 301 | 268 / 240 | 0.13 / 8 | 1 / 2 / 31 / 32 | 1 / 2 / 30 | 0.80 / 0.81 | 3.6 / 3.5 | 1.39 / 1.55 |
| 2 | 579 / 576 | 493 / 491 | 0.26 / 16 | 1 / 15 / 23 / 70 | 1 / 14 / 32 | 2.7 / 3.0 | 7.1 / 7.2 | 2.51 / 2.60 |
| 3 | 799 / 797 | 650 / 674 | 16 / 32 | 10 / 23 / 90 / 93 | 13 / 29 / 100 | 7.6 / 12.0 | 10.1 / 12.6 | 3.14 / 3.13 |
| 4 | 987 / 983 | 767 / 765 | 33 / 33 (p95 median window 33, worst window 66) | 17 / 84 / 97 / 134 | 19 / 41 / 117 | 18.5 / 20.9 | 15.9 / 17.4 | 3.27 / 3.37 |
| 5 (extra) | 1121 | 749 | 33 / 66 | 20 / 37 / 56 / 60 | - | 19.6 | 18.0 | 3.12 |
| 6 (extra, see below) | 1082 | 513 | 16 / 33 (worst 66) | 15 / 43 / 54 / 58 | - | 15.7 | 15.8 | 2.83 |

(world_tick p95 "33" is the 16.4-32.8 ms bucket, "66" the 32.8-65.5 ms bucket; step 4 d was 64 in all 3 windows, g is 33 in
the median window and 66 in the worst one.)

Step 4 details, g / d: map tick period 19.7 / 22.0 ms; world_before_maps 1.11 / 1.12 ms; map_update_1 4.7 / 4.8 ms;
map_update_raid 1.37 / 1.73 ms per call; ai_update 21.2 / 25.1 us per call (106% / 112% of a core); host load1 4.6 / 4.5.
The 10 s sampler (`timeline.tsv`) reads diff p95 23 ms at step 4 while the 0.7 s samples read 84: `fastdiff.tsv` shows
isolated 75-134 ms samples about every 6-7 s through the step 4 window (15 of 137 samples), and one 70-93 ms sample per step
at steps 2-3; steps 5 and 6 have none above 60 ms. They are not attributed here (measurement only).

Step 6 is not a comparable step: the retire pass before it took 12 minutes (logging out the finished Den and raid groups
of five steps), so its load is 456 questers + 215 instance bots, not a growth step. It is listed only because step 5 read
under 50 ms on `fastdiff`.

## Counts
- 17 ms: diff p95 is 15 ms at step 2 (579 online, 493 active) and 23 ms at step 3 (799 online, 650 active): the 17 ms p95
  crosses between 493 and 650 active (579-799 online), the same bracket as i1869d (491-674 active).
- 50 ms: the world_tick p95 bucket is 16.4-32.8 ms in the median window of step 4 (987 online, 767 active; one of 3
  windows 32.8-65.5) and 32.8-65.5 ms at step 5 (1121 online, 749 active; diff p50 20, p95 37 on `fastdiff`, 55 on the 10 s
  sampler). By `fastdiff` p95 the 50 ms line is crossed at step 4 (84, from the periodic spikes), not at steps 5 (37) or 6 (43).
  i1869d crossed it at step 4 (983 online, 765 active) on the bucket. Reading by world_tick bucket: i1869d at 765 active
  (step 4), g at 749 active (step 5, 1121 online) - the world_tick p95 bucket moved up one step in online count (983 -> 1121)
  at the same active count. The ceiling of the 3000-online goal is not reached by either build.

## New timers (calls and acted per BotPerf window, mean us, p95 bucket, core share; `newtimers-steps1-4.txt`, `newtimers-step5.txt`, `newtimers-step6.txt`)
| timer | step 4 calls / acted% / mean us / cores | step 5 | step 6 |
|---|---|---|---|
| unit_aura_update (map threads) | 3.00M / 57.1% / 6.37 / 0.32 | 3.21M / 55.4% / 6.65 / 0.36 | 3.74M / 50.6% / 5.19 / 0.32 |
| creature_move_caps (map threads) | 35.5M / 0.0% (588 acted) / 0.13 / 0.075 | 34.1M / 0.0% (193) / 0.13 / 0.072 | 35.7M / 0.0% (222) / 0.13 / 0.074 |
| hazard_scan | 436k / - / 8.1 / 0.059 | 442k / 7.5 / 0.055 | 325k / 7.3 / 0.040 |
| dungeon_party_gathered | 255k / 29.0% / 10.3 / 0.044 | 208k / 27.3% / 11.0 / 0.038 | 143k / 28.7% / 11.1 / 0.027 |
| rotation_kick_spell | 225k / - / 0.51 / 0.002 | 202k / 0.52 | 119k / 0.55 |
| ai_update | 3.00M / - / 21.2 / 1.06 | 3.21M / 19.1 / 1.02 | 3.74M / 12.9 / 0.80 |
(core shares are the core_pct column of the windows, % of one core / 100.) unit_aura_update is the largest new line
(0.32-0.36 core; the aura loop still runs the full update for 51-57% of the calls), creature_move_caps costs 0.07 core with
the floor-height read acting on 0.0% of its calls.

## Decisions unchanged (step 4, same window length 3 min; `decisions-d-step4.txt`, `decisions-g-step4.txt`, `decisions.py`)
Type = bots with an event on map 3004 (raid) / 2825 (Den of Nalorakk) / else quester, rates per bot-minute of the type.

| type | bots d / g | Guide.step.done per bot-min d / g | Rotation casts per bot-min d / g |
|---|---|---|---|
| quester | 500 / 501 | 3.73 / 3.37 | 7.91 / 7.44 |
| Den | 280 / 280 | 0.019 / 0.020 | 25.99 / 26.56 |
| raid | 150 / 150 | 0.002 / 0.002 | 18.79 / 17.21 |
Group run ends: d `3316 finished x2`, g `3316 finished x2`; Group.pull.kill 1657 / 1634; boss kills d and g identical
(Sentinel of Winter x14, The Hoardmonger x2, The Twin Fangs x2).
Run-to-run noise at the same steps 1-3 (`decisions-steps1-3.txt`, both directions): quester step.done per bot-min d / g
6.45 / 5.30, 4.94 / 5.86, 4.74 / 4.37; Rotation casts per bot-min Den 33.9 / 33.1, 19.9 / 20.4, 26.3 / 26.6; raid 16.5 /
18.5, 17.0 / 15.5, 16.0 / 16.5. The quester differences at step 4 (-10% step.done, -6% casts) lie inside that spread; the
Den and raid rotation rates and all run results are the same within +-8%. The questers are fresh level 1 bots on both sides,
so their quest pace is the noisy line, not a behaviour difference found here.
