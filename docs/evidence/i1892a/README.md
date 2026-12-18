# Item 1892: bot AI non-combat layers on a per-bot interval (slice i1892a)

Branch `slice/i1892a`, base `bots` 77b78255ec. Fix d60f304e3a: `BotAI::UpdateAI` runs the combat layers every map tick
and the non-combat layers when the bot's slow interval (`Bot.AI.SlowLayerIntervalMs`, default 100 ms, phase from the
guid) is due; conditional layers run every tick while `EngagedThisTick` holds (combat, a live movement claim, a party
assist). The quest controller also runs when its own 250 ms action throttle comes due (`BotQuestMgr::UpdateBot` reports
it through a new `nextActionMs` out parameter), so step execution keeps its cadence. Per-layer table: `layers.md`.

## Staging (identical on every side)

- slice `bots.conf`: `Bot.AutoLogin.Min = Max = 0`, `Bot.Stage.SkipFinderItemLevel = 1`; after slices add
  `Bot.AI.SlowLayerIntervalMs = 100`. Everything else as live (`Bot.Perf.Enable = 1`, window 60 s).
- `perf-load.stage`: the 80 questing bots of `i1869/questing-mixed.stage` (levels 15/20/25/30, dps gear provision), the
  Den of Nalorakk party of `i1877a/den.stage` (finder 3051), two harness-free idle parties of five (level 20, goal none,
  Stormwind). 95 bots + one template bot. No Dungeon Finder harness, no pool.
- Den copies for the rotation leg: `den.stage --suffix a..i` on i1892c (base) and i1892d (after).

| slice | build | role | staged | steady window (PST) |
|---|---|---|---|---|
| i1892b | 77b78255ec (base) | perf + questing + Den | 09:38:35 | 09:48:40-10:03:40 |
| i1892a | d60f304e3a (after) | perf + questing + Den | 09:38:35 | 09:48:40-10:03:40 |
| i1892e, i1892f | base | replicates (perf + questing + Den) | 10:11:20 | 10:21:20-10:36:20 |
| i1892g, i1892h | after | replicates | 10:11:20 | 10:21:20-10:36:20 |
| i1892c / i1892d | base / after | nine Den copies each | 09:30 / 09:36 | whole runs |

Each pair of sides ran at the same time on the host, so both saw the same host load.

## Per-tick cost (`botperf-*.tsv`, `windows-*.tsv`; 15 min each, 96 bots online)

ai_update, calls/min, mean us, p99 us (median window, worst), core % of one core:

| slice | side | calls/min | mean us | p99 | core % |
|---|---|---|---|---|---|
| i1892b | base | 565 294 | 16.95 | 256 (512) | 15.97 |
| i1892e | base | 569 274 | 16.95 | 256 (256) | 16.08 |
| i1892f | base | 567 270 | 17.40 | 256 (512) | 16.45 |
| i1892a | after | 564 508 | 14.22 | 256 (512) | 13.38 |
| i1892g | after | 564 896 | 14.89 | 256 (512) | 14.02 |
| i1892h | after | 568 858 | 13.95 | 256 (256) | 13.23 |
| **mean** | base / after | | **17.10 / 14.35 (-16.1 %)** | | **16.17 / 13.54 (-16.3 %)** |

Bots tick ~98 times a second here (MapUpdateInterval 10 on a lightly loaded map). The layers (i1892b vs i1892a; the
replicates agree within 0.4 points):

| timer | base calls/min | after calls/min | base mean us | after mean us | base core % | after core % |
|---|---|---|---|---|---|---|
| ai_spec_talent | 565 294 | 57 177 | 1.76 | 3.18 | 1.663 | 0.303 |
| ai_upkeep (two scopes per tick) | 1 130 014 | 1 127 483 | 0.42 | 0.15 | 0.787 | 0.281 |
| ai_goal | 564 979 | 563 732 | 0.32 | 0.09 | 0.297 | 0.087 |
| gear_update_bot | 565 007 | 57 099 | 0.31 | 0.78 | 0.290 | 0.075 |
| ai_pet | 565 007 | 96 556 | 0.14 | 0.19 | 0.136 | 0.031 |
| quest_update_bot | 476 503 | 81 530 | 3.17 | 16.15 | 2.518 | 2.195 |
| dungeon_update_bot | 565 267 | 108 224 | 1.42 | 6.73 | 1.335 | 1.214 |
| ai_questing_assist | 476 503 | 81 530 | 0.04 | 0.07 | 0.036 | 0.009 |
| rotation_update_bot (every tick) | 564 979 | 563 732 | 3.89 | 4.10 | 3.666 | 3.850 |
| ai_prelude (every tick) | 565 294 | 564 508 | 2.56 | 2.69 | 2.416 | 2.526 |
| ai_instance_party (every tick) | 23 064 | 23 867 | 31.85 | 33.02 | 1.224 | 1.314 |

The non-combat layers went from 7.1 % to 4.2 % of a core. What is left of them is the quest controller's own
step execution (2.2 %, the 250 ms throttle's acted calls, kept on purpose) and the in-instance run controller of the Den
party. The every-tick layers (rotation 3.9 %, prelude 2.5 %, instance party 1.3 %) now hold most of ai_update.

## Regression

### Questing (`regress-sides.tsv`, `regress-base.tsv`, `regress-after.tsv`)

| window | base turn-ins/h (per slice) | after | delta | stuck/h base / after | parked/h base / after |
|---|---|---|---|---|---|
| steady 15 min | 508, 512, 528 (mean 516) | 644, 640, 568 (mean 617) | **+19.6 %** | 0 / 0 | 1.3 / 4.0 |
| whole run, staging + 25 min | 586, 672, 646 (mean 635) | 699, 682, 658 (mean 679) | **+6.9 %** | 0 / 0 | 86.6 / 87.4 |

`Guide.step.stuck` is 0 on every slice (the questing-mixed bots at fixed levels log none in 25 min). The steady
window's turn-in rate is outside the +-10 % band, upward. What was read:
- Per quest, the accept-to-turn-in time is unchanged: median after/base ratio 0.98 over the 27 quests done at least
  three times on each side (quests 69911, 69912, 66589, 67700: 74.1/74.2, 15.6/15.7, 86.2/86.4, 98.5/98.9 s).
- Step failures are the same on both sides (whole run: `stop` 36/35/38 vs 36/34/40, mostly `hop_failed` and
  `no_route`; `relog` 31/23/26 vs 26/31/19). The same bot reaches 0, 6 or 15 turn-ins on different slices of the
  same side (Siofra 15/6/8 base, 6/12/0 after; Franklin 6/6/15 base, 15/15/15 after): which bots pass a chain is
  random per run, and the difference between the sides is in how many bots pass the long level-20 priest chain
  (quests 70122-70124: 34 completions over the three base slices, 39-42 after) and the warriors' chain.
- Not established: whether the interval itself causes the higher pass rate (no layer that the change touches is
  slower on the base side by a mechanism found in the code). The test that would answer it is in the report's Next.

### Den of Nalorakk (`den-runs.txt`, `den-boss-lines.txt`)

Every run on both sides: `ended_by finished`, 3/3 bosses, 0 deaths, 0 wipes.

| side | runs | seconds (median, min-max) | pulls | killed |
|---|---|---|---|---|
| base (i1892b + 9 on i1892c) | 10 | 1305 (1234-1388) | 28-32 | 141-153 |
| after (i1892a + 9 on i1892d) | 10 | 1314 (1299-1408) | 29-32 | 143-155 |

Perf-slice boss kills (Server.log `BotEncounterReport`): base The Hoardmonger 21.3 s, Sentinel of Winter 22.0 s, Nalorakk
31.8 s; after 18.2 s, 28.3 s, 29.2 s; 0 deaths each.

### Rotation leg (`rotation-leg.tsv`, `rotation_leg.py`, `encounters/`)

Ten Den runs per side (30 boss kills each). Per run the three kills are pooled by duration; mean of the runs, run-to-run
standard deviation, pooled delta, casts per minute and Welch's t on the per-run damage:

| spec | base dps (sd) | after dps (sd) | mean delta | pooled delta | cpm base / after (delta) | Welch t |
|---|---|---|---|---|---|---|
| DeathKnight-Frost | 53 676 (9.3 %) | 52 968 (8.6 %) | -1.3 % | -1.0 % | 57.9 / 58.9 (+1.8 %) | -0.33 |
| Druid-Guardian | 64 081 (11.3 %) | 65 472 (8.8 %) | +2.2 % | +2.1 % | 77.2 / 79.2 (+2.5 %) | +0.48 |
| Druid-Restoration (its damage) | 14 170 (9.4 %) | 14 835 (10.8 %) | +4.7 % | +4.5 % | 43.6 / 44.1 (+1.1 %) | +1.01 |
| Hunter-BeastMastery | 115 224 (10.3 %) | 122 066 (10.9 %) | +5.9 % | +6.0 % | 47.9 / 48.0 (+0.3 %) | +1.21 |
| Mage-Arcane | 99 470 (10.5 %) | 104 907 (14.3 %) | +5.5 % | +4.9 % | 44.3 / 43.7 (-1.3 %) | +0.94 |

Casts per minute within +-5 % for every spec; |Welch t| < 2 for every spec: the decided rule passes.

## Guards

- `python3 tools/tests/bot-conf-keys.py --ref slice/i1892a`: `FAIL code key Bot.AI.SlowLayerIntervalMs
  (src/server/game/Bots/BotAI.cpp:715) is missing from bots.conf` until the live conf gains the key (expected).
- `python3 tools/tests/bot-state-teardown.py --ref slice/i1892a`: `PASS trinitycore slice/i1892a: 0 finding(s)`.

## Files

`layers.md` (the per-layer table), `perf-load.stage`; `botperf_summary.py`, `botperf_windows.py`, `regress.py` (from
i1872a), `regress_sides.py`, `rotation_leg.py`, `rotation_runs.py`, `rotation_compare.py`; `botperf-<side>[-<slice>].tsv`,
`windows-<side>[-<slice>].tsv`, `regress-*.tsv`, `rotation-leg.tsv`, `den-runs.txt`, `den-boss-lines.txt`,
`encounters/{base,after}/<slice>-encounter-<id>.json`; `RAW-WINDOWS.md` (archived telemetry databases).
