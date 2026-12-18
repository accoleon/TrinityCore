# i1872a: BotDungeonMgr::UpdateBot cost (dungeon_update_bot)

Branch `slice/i1872a`, based on `slice/i1869a` at 041f3fba97 (the BotPerf instrumentation; `bots` does not contain it).

## Staging (identical on every side)

- slice `bots.conf`: `Bot.AutoLogin.Min = Max = 150` (questing pool), `Bot.Dungeon.QueueWithoutPlayer = 1`,
  `Bot.Dungeon.DungeonId = "2362 2361"`, `Bot.Dungeon.PartiesPerDungeon = 3`, `Bot.Stage.SkipFinderItemLevel = 1`
  (the Den party's finder entry); everything else as live.
- `lfg-6.stage`: 30 level-40 finder bots (6 tanks, 6 healers, 18 damage) for the harness's 6 all-bot parties.
- `den.stage` (= `bots:docs/evidence/i1877a/den.stage`): the geared level-90 Den of Nalorakk finder party (3051).
- Den rotation copies: `den.stage --suffix a..h` on slices with no pool and no harness (`AutoLogin 0`, `DungeonId 0`).

| slice | build | role |
|---|---|---|
| i1872b | 041f3fba97 (base) | before: perf window, questing, harness parties, Den copy |
| i1872a | 490e335859 (base + sub-timers) | the cost split |
| i1872d | 8fce35974c | intermediate (no head-reach reuse tolerance), Den copy |
| i1872f | 2fd4c1034d | intermediate (0.05 yd puller tolerance), Den copy |
| i1872e | 4a65b55f6e | diagnosis: head-reach reuse count in the stuck episode |
| i1872g | 5e099d1191 | after: perf window, questing, harness parties, Den copy |
| i1872h / i1872i | 041f3fba97 / 5e099d1191 | 8 Den copies each, rotation leg |

Windows: staging + 10 min to staging + 30 min. Base i1872b 01:44:00-02:04:00 PST, after i1872g 02:54:30-03:14:30 PST.
Both windows include the same load event: about 10 min after staging the Ruby Life Pools (2521) parties stand stuck
below Kokia Blazehoof (the next route anchor is 204 yd above; `Group.stuck` `cohered_idle`), and their tanks run
`PickNextPack` every tick against the creatures of the floor above, which are inside the 60 yd 2D pull range.

## The cost split (i1872a, `botperf-split.tsv`, `botperf-split-calm.tsv`, `windows-split.tsv`)

% of one core, mean us per call. 01:46-01:58 (stuck episode included) / 01:52-01:58 (after it):

| timer | calls/min | core % (episode) | mean us | core % (calm) |
|---|---|---|---|---|
| dungeon_update_bot (whole) | 687 663 | 36.67 | 31.99 | 4.14 |
| dungeon_puller (tank only) | 29 448 | 33.02 | 672.7 | 0.92 |
| - dungeon_pick_next_pack | 25 586 | 30.33 | 711.3 | 0.09 |
| dungeon_tail (ending..cohesion) | 182 614 | 1.26 | 4.14 | 0.95 |
| dungeon_pack | 182 614 | 0.71 | 2.33 | 0.71 |
| - dungeon_credit_kill_book | 182 614 | 0.65 | 2.14 | 0.66 |
| dungeon_leave_run (not in a run) | 504 935 | 0.33 | 0.39 | 0.31 |
| dungeon_cross | 182 728 | 0.27 | 0.89 | 0.24 |
| dungeon_wipe | 182 614 | 0.23 | 0.76 | 0.22 |
| dungeon_driving_check | 687 663 | 0.15 | 0.13 | 0.14 |
| dungeon_sync_run | 182 728 | 0.12 | 0.40 | 0.11 |
| dungeon_ensure_run | 182 728 | 0.11 | 0.35 | 0.10 |
| dungeon_stall_probe | 182 614 | 0.11 | 0.35 | 0.08 |
| dungeon_completion / dungeon_guide | 182 614 | 0.04 / 0.02 | 0.12 / 0.05 | 0.03 / 0.01 |

`path_door_search` (the pathfinder, mostly PickNextPack's head path test) was 14 % in the same window. Inside the tail,
`dungeon_cohesion` (`LogPartyCohesion`, tank only) is 1.0-1.4 % and `dungeon_conjure` 0.1 % (measured from i1872d on).
In the episode (i1872e diagnosis build, `dungeon_head_reach`) the head path test was 112k calls/min at 380 us per
pathfinder call: 95 % of PickNextPack. The refusal tests were 8 us per candidate, the near-boss gather 18 us per call.

## Changes

1. Outside a run (75 % of the calls): BotAI keeps `_dungeonMayHoldRunPlace`; `UpdateBot` gives the place up once
   (`LeaveRun`) and drops the flag when `BotInstanceRegistry::CountBot` holds no place for the bot, so the tick no
   longer takes `_navMutex` (ClearNavState) and the registry mutex. The group test runs before `IsDrivingRun`.
   A place is only made by the bot's own `EnsureRun` or moved with its group's run while it holds one.
2. `CreditKillBook` once per world tick per run (`Run::BookCreditTickMs`, the game time): every member of an instance
   ticks inside the same map update.
3. `PickNextPack`: the candidate's pack (`LinkedPack`, LOS tests over its pool) is built only after the density,
   near-boss and reach tests, none of which read it.
4. `PickNextPack`: the near-boss test gathers the alive, out-of-combat encounter bosses once per call (range + 130 yd
   + 50 yd, phase-agnostic) and applies `NearUnengagedBoss`'s own per-boss tests per candidate (`NearUnengagedBossAmong`).
5. `PickNextPack`: `Run::HeadReachCache` keeps each head's `PullPointReach` answer (reach, path points) for 500 ms while
   the puller has moved at most 0.5 yd and the head at most 2 yd (a walk over 500 ms) with the same melee reach. This is
   the one change that can change a decision: a head that walked 2 yd within 500 ms keeps its earlier path answer.
   Measured: 88-93 % of the head tests reuse an answer in the stuck episode (`dungeon_head_reach` acted).
6. BotPerf sub-timers for every step above (`dungeon_*`).

Not done, and why:
- SyncRun / EnsureRun / ResolveGuide once per world tick: 0.10-0.12 %, 0.10 %, 0.02 % of a core; SyncRun's death book
  feeds the wipe cascade in member order, so moving it buys nothing measurable for a real ordering risk.
- The stall probe's `_navMutex`: 0.08-0.11 % of a core in the split (mean 0.26-0.35 us), 0.07 % after; the outside-a-run
  tick no longer takes the same mutex (`ClearNavState` in every LeaveRun).
- `LogPartyCohesion` (0.9-1.4 %, now the largest in-run part after the puller): it is a logging-only shape sample
  that must run `PartyGathered` (two-way eye-height LOS per member) every tank tick to catch the transition tick;
  throttling it moves the `Group.lead.regroup` rows against the pull rows. Left for a decision.
- The root of the stuck episode (2D pull range takes creatures 200 yd above/below; `PickNextPack` asks them every tick)
  is behavior, not cost.

## Before / after (`botperf-base.tsv`, `botperf-after.tsv`, `windows-base.tsv`, `windows-after.tsv`)

20 min each, BOTPERF window 60 s; p95/p99 = median window's log2 bucket bound (worst window); bots online median 120 / 116.

| timer | side | calls/min | mean us | p95 us | p99 us | max us | core % |
|---|---|---|---|---|---|---|---|
| dungeon_update_bot | before | 679 616 | 17.89 | 16 (64) | 64 (4096) | 92 666 | 20.26 |
| dungeon_update_bot | after | 665 698 | 5.07 | 16 (64) | 64 (256) | 51 232 | 5.62 |
| ai_update | before | 679 705 | 37.58 | 128 (256) | 256 (4096) | 1 460 951 | 42.56 |
| ai_update | after | 665 844 | 21.49 | 64 (128) | 128 (512) | 233 657 | 23.84 |
| path_door_search | before | 31 885 | 126.66 | 32 (512) | 160 (512) | 8 791 | 6.73 |
| path_door_search | after | 13 245 | 38.91 | 32 (512) | 96 (512) | 8 156 | 0.86 |

dungeon_update_bot: -72 % mean, -72 % core; the worst window's p99 from 4096 to 256 us. The intermediate build
8fce35974c (i1872d, `botperf-mid-8fce359.tsv`): 13.57 us mean, 14.85 %.

## Regression (`regress-base.tsv`, `regress-after.tsv`)

| measure | before | after | delta |
|---|---|---|---|
| Guide.quest.turned_in /h (bots) | 1161.0 (50) | 1062.0 (46) | -8.5 % |
| Guide.step.stuck /h | 90.0 | 90.0 | 0 % |
| Pool.park.parked /h | 48.0 | 48.0 | 0 % |
| 2520 parties pulls / kills | 42/0, 45/0, 46/0 | 45/0, 45/0, 44/0 | same (no kill either side) |
| 2521 parties pulls / kills | 8/9, 8/11 | 7/9 | re-formed parties, same pack |
| Den party in window pulls / kills | 43 / 92 | 43 / 89 | |

Den of Nalorakk finder party (whole run, `Group.run.end`):

| slice | build | ended_by | pulls | deaths | wipes | seconds | killed | bosses |
|---|---|---|---|---|---|---|---|---|
| i1872b | base | finished | 30 | 0 | 0 | 1387 | 147 | 3/3 |
| i1872d | 8fce35974c | finished | 31 | 0 | 0 | 1298 | 147 | 3/3 |
| i1872f | 2fd4c1034d | finished | 32 | 0 | 0 | 1344 | 154 | 3/3 |
| i1872g | 5e099d1191 | finished | 31 | 0 | 0 | 1300 | 147 | 3/3 |

Boss kill lines (i1872g Server.log): The Hoardmonger kill 19.4 s, Sentinel of Winter kill 21.1 s, Nalorakk kill 26.4 s,
0 deaths each. Base i1872b: 0:16, 0:21, 0:39. Every Den copy on i1872h and i1872i killed all three bosses.

## Rotation leg (`rotation-runs.tsv`, `rotation-compare.tsv`, `encounters/`)

Nine Den runs per side (base: i1872b + 8 copies on i1872h; after: i1872g + 8 copies on i1872i), every one a full
clear with 0 deaths and 0 wipes (24 of 24 boss kills on each Den slice). Per run the three boss kills are pooled by
duration; `rotation-runs.tsv` has every run. Mean of the nine runs, its run-to-run standard deviation, and the pooled
(sum damage / sum duration over all 27 kills) delta:

| spec | base dps (sd) | after dps (sd) | mean delta | pooled dps delta | pooled cpm base / after (delta) | Welch t |
|---|---|---|---|---|---|---|
| Hunter-BeastMastery | 120 406 (7 %) | 115 433 | -4.1 % | -4.6 % | 48.1 / 48.0 (-0.1 %) | -1.23 |
| Mage-Arcane | 99 126 (15 %) | 96 965 | -2.2 % | -3.0 % | 40.8 / 41.9 (+2.7 %) | -0.24 |
| Druid-Guardian | 67 074 (8 %) | 70 153 | +4.6 % | +4.8 % | 78.5 / 80.1 (+2.0 %) | +0.94 |
| DeathKnight-Frost | 50 271 (10 %) | 54 555 | +8.5 % | +8.5 % | 57.0 / 59.6 (+4.5 %) | +1.78 |
| Druid-Restoration (its damage) | 13 983 (8 %) | 14 898 | +6.5 % | +5.9 % | 42.2 / 42.4 (+0.4 %) | +1.24 |

Casts per minute are within 5 % for every spec. Damage is outside 5 % for the Frost death knight (+8.5 %) and the
Restoration druid's own damage (+5.9 %); both differences are inside one run-to-run standard deviation (8-10 %) and not
significant (Welch t 1.78 and 1.24 at n = 9 + 9). No rotation code is in the diff; the encounter fights are the same
three bosses with the same party, so the spread is fight-to-fight variance (short kills, 16-39 s). A 5 % band on
these kills needs about four times the runs per side.

## Files

`lfg-6.stage`, `den.stage`; `botperf_summary.py` (from i1869), `botperf_windows.py`, `regress.py`, `rotation_compare.py`,
`rotation_runs.py`; the TSVs above; `encounters/<side>-encounter-<n>.{txt,json}` (telemetry encounter reports);
`RAW-WINDOWS.md` (archived telemetry databases).
