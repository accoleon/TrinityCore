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

## Round 2: same-binary A/B of `Bot.AI.SlowLayerIntervalMs` 0 vs 100 (tip eb22407acd, one build)

One build of eb22407acd (rev checked on every slice: `running revision ok ... eb22407acd59`), `perf-load.stage`, `Bot.AutoLogin` 0,
`Bot.Stage.SkipFinderItemLevel = 1`. Only `Bot.AI.SlowLayerIntervalMs` differs. Steady window = staging + 10 min .. + 25 min; whole run =
staging + 25 min. Raw data: `round2/botperf-*.tsv`, `round2/quest_*.py`; telemetry databases archived (see below).

| slice | interval | staged (PST) | bots | steady turn-ins/h | whole-run turn-ins/h | stuck/h (steady) | parked/h (steady) | ai_update mean us / core % |
|---|---|---|---|---|---|---|---|---|
| i1892a | 0 | 10:47:17 | 95 **reused** (state of earlier rounds) | 416 | 636 | 16 | 0 | 18.39 / 17.34 |
| i1892b | 0 | 10:47:17 | 95 created | 492 | 650 | 0 | 0 | 18.62 / 17.41 |
| i1892c | 100 | 10:47:17 | 95 created | 580 | 670 | 0 | 4 | 15.41 / 14.44 |
| i1892d | 100 | 10:47:17 | 95 created | 540 | 674 | 0 | 0 | 15.98 / 14.98 |
| i1892e | 0 | 11:19:50 | 95 created | 640 | 710 | 0 | 4 | 16.39 / 15.29 |
| i1892f | 100 | 11:19:50 | 95 created | 604 | 720 | 0 | 0 | 13.75 / 12.84 |
| i1892g | 0 | 11:19:50 | 95 created | 616 | 708 | 0 | 0 | 15.71 / 14.71 |

i1892a is excluded from the verdict: its stage log reads `reused` for all 95 bots (characters kept from round 1), so its quest chains run on a
different timeline (the priest chain 70122-70125 completes at a median 12 min against 19-21 min on every fresh slice; the warriors' chain
66589/66596/72240 is not turned in at all in its steady window; its 16 stuck/h are `Guide.step.stuck` events with a 21-33 min dwell carried over from the
old state). Every other slice is a fresh clone of the template.

Per side over the fresh slices (b, e, g at 0; c, d, f at 100):

| | 0 (every tick) | 100 | delta |
|---|---|---|---|
| steady turn-ins/h | 492, 640, 616 (mean 583) | 580, 540, 604 (mean 575) | **-1.4 %** |
| whole-run turn-ins/h | 650, 710, 708 (mean 689) | 670, 674, 720 (mean 688) | **-0.1 %** |
| Guide.step.stuck/h (steady) | 0 / 0 / 0 | 0 / 0 / 0 | |
| parked/h (steady) | 0 / 4 / 0 | 4 / 0 / 0 | |
| ai_update mean us | 18.62, 16.39, 15.71 (16.91) | 15.41, 15.98, 13.75 (15.05) | -11 % |
| ai_update core % | 17.41, 15.29, 14.71 (15.81) | 14.44, 14.98, 12.84 (14.09) | -10.9 % |

Spread inside one side (492 to 640 at 0, 540 to 604 at 100) is larger than the difference between sides. The same-interval slices staged at the
same moment (b/e/g at 0; c/d/f at 100) differ by up to 30 %.

Verdict: the interval does not cause the questing difference. With one binary and fresh bots the 0 side lands at 583/h steady, 689/h whole-run,
the same as the 100 side (575, 688). Round 1's "+19.6 %" was run-to-run variance: its base slices (508/512/528) were all low draws of
the same distribution (this round's 0 side spans 492-640) and the three after slices happened to land on the high part. The steady window is
sensitive because the 20 level-15 warriors' chain (quests 66589/66596/72240/67700) and the level-20 priests' chain (70122-70125) complete
inside it as a lump: a slice where 8 of the 20 priests pass the chain turns in ~35 fewer quests than one where 11 pass.

Mechanism-level read (no step skipped, no check bypassed; layer timers are 15-minute sums):
- `quest_step_exec` calls/min (one per executed quest step): 0 side 3998, 4724, 4373 (mean 4365); 100 side 4032, 4658, 4209 (mean 4300).
- `quest_target_layer` 5 661 vs 5 809 calls/min; `quest_skip_steps` 6 391 vs 6 301; `ai_questing_assist` acted calls track `quest_update_bot`.
- `quest_update_bot` runs on 472 638 calls/min at 0 and 82 777 at 100 (the 250 ms throttle plus the engaged ticks): the controller acts
  as often (4.3-4.4 k step executions/min) while skipping the ticks on which its own throttle would return early.
- Per-quest first turn-in times of the fresh slices match across sides (`round2/quest_first_times.py`): warrior chain 66577 at 5.7/5.7/5.8 min
  (b/c/d), 66589 at 7.2/7.4/7.4, 67700 at 9.1/9.3/8.4; priest chain 70122 at 19.9/20.9/19.0 min.

Rotation cost: `rotation_update_bot` 3.80 vs 4.31 us mean (not a questing layer; the every-tick side is not slower). Non-combat layer table
unchanged from the first measurement (ai_spec_talent 1.65 -> 0.33 % core, ai_upkeep 0.76 -> 0.30, ai_goal 0.31 -> 0.09, gear_update_bot 0.28 -> 0.08,
ai_pet 0.13 -> 0.03, quest_update_bot 2.70 -> 2.57).

### Den of Nalorakk, 100 side

i1892c, i1892d, i1892f (each its own Den party, finder 3051): three boss kills, 0 deaths, no wipe in every `BotEncounterReport` (c: Hoardmonger 18.1 s,
Sentinel 21.8 s, Nalorakk 39.9 s; d: 21.3 / 22.7 / 27.8; f: 3 closed kills). The 0 side i1892a, b, e, g also 3 kills each (a 17.9/21.5/26.4, b 18.9/20.9/29.7).
The run-level `ended_by` row was not re-derived; the evidence is the three closed kills per party with 0 deaths.

### Raw windows (round 2)

`$RUNTIME_ROOT/evidence/i1892a/bots-events-<slice>-r2-interval<0|100>.sqlite.zst` (final copy, `.backup` after the slice stopped; newest run_id per slice:
a 5, b 3, c 3, d 4, e 3, f 3, g 5):
a 2d402be7a76170a0d6ad25068f27b015, b c33f03451c9bef80a413510007e10e9f, c 35e4aaf718ca4e81d2ef395644e32fd1, d 069d8f4d81ead2346aba42a1906e6de8,
e 977d93e831d20765793ee966daffb8c8, f a4b73ec25ef9f4e390026cba04d2e46a, g 95335c13f5b374c72f91c3dd77a3ac3d.
