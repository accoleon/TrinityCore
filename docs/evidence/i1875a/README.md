# Item 1875: map-thread lock contention (slice i1875a)

> **Landing note.** The timers used for these measurements (`BotPerf::TimedMutex`, commit 6200ead408) are on branch
> `hold/i1875a-timers` and are not landed. The two fixes (b618f8a04d, dc18796921 below) are landed on the rebased branch as plain
> `std::shared_mutex` / atomics without the timers; commit ids in the table are those on `hold/i1875a-timers`. The tables
> below were measured on the instrumented build and were not re-measured on the landed one.

Branch `slice/i1875a` on `bots` 8d48ae7a80 (item 1874 landed; the BotDungeonMgr.cpp split of item 1879 is not on bots).

| commit | what |
|---|---|
| 6200ead408 | BotPerf: `BotPerf::TimedMutex` contention and hold timers on 13 map-thread locks (arm A) |
| b618f8a04d | BotQuestMgr: `_statesMutex` is a shared_mutex, FindState shared, StateFor shared find then exclusive insert |
| dc18796921 | BotDungeonMgr: `_navHopsCount` / `_navApproachCount` let IsCrossing, UpdateCross, DropNavApproach, ReleaseChaseApproach skip `_navMutex` while no hop / approach exists |

## Timers

`lock_<name>_held`: every outermost hold, acquisition to release (its calls = acquisitions; a shared acquisition is a
zero-length call with `acted`). `lock_<name>_wait`: only a contended lock() (the first try_lock refused), from the
refusal until the lock is held. `lock_table.py` turns them into the per-lock table: acquisitions/min, contended/min,
mean contended wait, the median and worst per-window p99 of the contended waits (log2 bucket upper bounds), the wait's
share of one core and of ai_update's time.

Locks: BotDungeonMgr `_navMutex` (dungeon_nav), BotSteer `StateLock` (steer_state: SteerState, blocked runs, nav link
tables), BotQuestMgr `_stuckMutex`, `_moveToMutex`, `_statesMutex`, `_stopMutex`, `_teleportMutex`, BotMgr
`_tablesMutex` (bot_mgr_tables), BotVendorMgr `_stateMutex`, BotTravelMgr `_stateMutex`, BotGuideMgr `_cacheMutex`, BotAI
`g_chargePlanLock` (charge_plan), BotHazard `g_spotLock` (hazard_spot).

## Load and method

One slice, the whole load in its worldserver, arms rebuilt between (A = 6200ead408, B = dc18796921, A2 = 6200ead408
again), each arm on fresh bots (stage `--suffix`): `i1892a/perf-load.stage` (80 questing bots at 15/20/25/30, the Den
of Nalorakk party, two idle parties), `i1869/raids-3470-3421.stage` (two raid finder groups of 25 on map 3004) and ten
more Den of Nalorakk finder parties (`i1877a/den.stage --suffix ...`): 196 bots, 11 Den instances, 2 raid instances.
worldserver.conf as live (`MapUpdate.Threads = 4`, `MapUpdateInterval = 10`, `MinWorldUpdateTime = 1`); slice
bots.conf `Bot.AutoLogin.Min = Max = 0`, `Bot.Stage.SkipFinderItemLevel = 1`, `Bot.Perf.Enable = 1`. Steady window: 15
min starting about 12 min after the stage began.

| arm | build | staged (PST) | steady window (PST) | host load average during the window |
|---|---|---|---|---|
| A | 6200ead408 | 13:24:06 | 13:36:00-13:51:00 | 13 falling to 5 |
| B | dc18796921 | 13:54:27 | 14:06:27-14:21:27 | 4-7, then 15-21 from 14:15 |
| A2 | 6200ead408 | 14:22:49 | 14:34:49-14:49:49 | 13 falling to 4-7 |

The earlier exploratory windows (four-slice spread and the windows under the host's 18 worldservers) are discarded.

## Per-lock table (`locks-A.tsv`, `locks-B.tsv`, `locks-A2.tsv`)

| lock | acquisitions/min A / B / A2 | contended/min A / B / A2 | mean contended wait us A / B / A2 | contended p99 us (median window, worst) A / B / A2 | wait % of a core A / B / A2 | wait % of ai_update A / B / A2 |
|---|---|---|---|---|---|---|
| quest_states | 4542700 / 4484665 / 4569290 | 119629 / 0 / 119677 | 1.39 / 0.00 / 1.37 | 8 (16) / 0 (0) / 8 (16) | 0.2769 / 0.0000 / 0.2727 | 0.701 / 0.000 / 0.755 |
| dungeon_nav | 1804413 / 523888 / 1574042 | 27620 / 6183 / 21182 | 4.78 / 10.79 / 4.74 | 16.0 (32) / 128 (512) / 16 (32) | 0.2198 / 0.1112 / 0.1673 | 0.556 / 0.276 / 0.463 |
| bot_mgr_tables | 23114432 / 20867083 / 24072658 | 13658 / 14557 / 13360 | 1.59 / 2.28 / 1.40 | 8 (32) / 16 (128) / 8 (16) | 0.0361 / 0.0553 / 0.0311 | 0.091 / 0.137 / 0.086 |
| vendor_state | 957081 / 952426 / 977074 | 8421 / 7146 / 8487 | 1.62 / 2.25 / 1.41 | 8 (32) / 16 (256) / 8 (32) | 0.0227 / 0.0268 / 0.0199 | 0.057 / 0.066 / 0.055 |
| quest_move_to | 1146469 / 1133057 / 1158922 | 5213 / 4840 / 5425 | 0.49 / 1.01 / 0.44 | 8 (16) / 8 (32) / 8 (8) | 0.0042 / 0.0082 / 0.0040 | 0.011 / 0.020 / 0.011 |
| charge_plan | 130580 / 125815 / 126735 | 175 / 161 / 153 | 2.26 / 4.25 / 1.97 | 8.5 (32) / 12.5 (3135) / 15 (256) | 0.0007 / 0.0011 / 0.0005 | 0.002 / 0.003 / 0.001 |
| steer_state | 75351 / 68282 / 88325 | 122 / 115 / 175 | 2.73 / 2.68 / 1.89 | 8.0 (512) / 11 (290) / 8 (16) | 0.0006 / 0.0005 / 0.0006 | 0.001 / 0.001 / 0.002 |
| hazard_spot | 196083 / 157554 / 181728 | 141 / 112 / 134 | 1.13 / 1.74 / 1.21 | 8.0 (55) / 12 (233) / 8 (16) | 0.0003 / 0.0003 / 0.0003 | 0.001 / 0.001 / 0.001 |
| quest_teleport | 75397 / 67701 / 68790 | 25 / 29 / 24 | 1.74 / 2.66 / 1.64 | 5 (139) / 7 (270) / 6 (175) | 0.0001 / 0.0001 / 0.0001 | 0.000 / 0.000 / 0.000 |
| quest_stop | 90054 / 78423 / 88197 | 4 / 1 / 1 | 1.00 / 5.27 / 1.44 | 3.0 (6) / 0 (54) / 0 (9) | 0.0000 / 0.0000 / 0.0000 | 0.000 / 0.000 / 0.000 |
| travel_state | 33 / 43 / 37 | 0 / 0 / 0 | 0.00 / 0.00 / 0.00 | 0 (0) / 0 (0) / 0 (0) | 0.0000 / 0.0000 / 0.0000 | 0.000 / 0.000 / 0.000 |
| quest_stuck | 311 / 263 / 310 | 0 / 0 / 0 | 0.00 / 0.00 / 0.00 | 0 (0) / 0 (0) / 0 (0) | 0.0000 / 0.0000 / 0.0000 | 0.000 / 0.000 / 0.000 |

## Changed paths and ai_update (`botperf-A.tsv`, `botperf-B.tsv`, `botperf-A2.tsv`)

| timer | calls/min A / B / A2 | mean us A / B / A2 | core % A / B / A2 |
|---|---|---|---|
| ai_update | 1146469 / 1133057 / 1158921 | 20.68 / 21.35 / 18.69 | 39.519 / 40.315 / 36.098 |
| ai_prelude | 1146469 / 1133057 / 1158921 | 2.77 / 3.05 / 2.75 | 5.290 / 5.751 / 5.302 |
| ai_instance_party | 333450 / 290744 / 300684 | 20.50 / 21.90 / 19.42 | 11.392 / 10.610 / 9.730 |
| dungeon_update_bot | 450815 / 407288 / 417926 | 10.97 / 11.78 / 10.13 | 8.242 / 7.996 / 7.056 |
| dungeon_cross | 333450 / 290744 / 300684 | 1.28 / 1.11 / 1.10 | 0.714 / 0.540 / 0.553 |
| dungeon_stall_probe | 332349 / 289648 / 299585 | 0.90 / 1.02 / 0.77 | 0.500 / 0.493 / 0.386 |
| dungeon_tail | 332349 / 289648 / 299585 | 3.57 / 3.74 / 3.46 | 1.980 / 1.803 / 1.728 |
| quest_update_bot | 85937 / 80329 / 82077 | 12.18 / 11.68 / 10.68 | 1.745 / 1.563 / 1.461 |
| rotation_update_bot | 1145583 / 1132001 / 1157911 | 4.61 / 5.02 / 4.33 | 8.801 / 9.473 / 8.348 |
| ai_spec_talent | 117445 / 116496 / 116913 | 2.83 / 3.58 / 2.90 | 0.555 / 0.695 / 0.566 |
| bot_sessions_loop | 37124 / 33377 / 38828 | 69.69 / 77.54 / 69.57 | 4.312 / 4.313 / 4.502 |

## Regression

### Questing (`regress-A.tsv`, `regress-B.tsv`, `regress-A2.tsv`, steady windows)

| arm | turn-ins/h | bots with a turn-in | accepted/h | Guide.step.stuck/h | parked/h |
|---|---|---|---|---|---|
| A | 592 | 17 | 648 | 0 | 0 |
| B | 672 | 20 | 764 | 0 | 0 |
| A2 | 588 | 18 | 632 | 4 | 0 |

B is +13.9 % over A and +14.3 % over A2, upward and outside the +-10 % band. One slice per arm: each window holds
147-168 turn-ins from 17-20 bots, so one Poisson standard deviation is about 8 %; the difference is about 1.6 of them.
Neither change touches a quest decision (a shared find returns the same node; the count gates return the answer the
locked find returns), so this is read as the single-slice noise the item 1892 run saw in the same direction.

### Den of Nalorakk (`encounters-*.txt`, `den.check`)

Every arm: 11 parties, 33 closed kills (The Hoardmonger, Sentinel of Winter, Nalorakk x 11), 0 closed wipes on map 2825,
no ASSERTION / Segmentation / FreezeDetector. `observe i1875a check --since-boot den.check` on arm B: 5 passed, 0 failed.

### Raids (map 3004, raid finder)

| arm | Nek'zali the Soulcoiler | The Twin Fangs (group 2) | The Twin Fangs (group 1 after Nek'zali) |
|---|---|---|---|
| A | kill 139.9 s, 0 deaths | kill 195.7 s, 0 deaths | kill 217.9 s, 0 deaths |
| B | kill 142.6 s, 0 deaths | kill 180.6 s, 0 deaths | kill 200.4 s, 0 deaths |
| A2 | kill 141.8 s, 0 deaths | kill 176.8 s, 0 deaths | kill 188.5 s, 0 deaths |

Rotation code is unchanged: no rotation leg.

## Reading

- Over the 0.2 %-of-a-core rule on arm A: `quest_states` (0.28 % / 0.27 % of a core, 2.6 % of 4.5 M acquisitions/min
  contended) and `dungeon_nav` (0.22 % / 0.17 %). Every other lock is at or under 0.055 % of a core with a median
  contended p99 of 8-16 us; they are left alone. The BotMgr tables lock is taken 23 M times a minute, almost all on the
  world thread (BotMgr::Update's per-bot `_bagsEnsured` check, AcceptResurrectRequest and LandFromStoppedLeap, three per
  bot per world tick at ~620 world ticks/s), and is contended 0.06 % of the time.
- After: `quest_states` has 0 contended acquisitions (wait 0.27 % of a core -> 0). `dungeon_nav` acquisitions fall 67-71 %
  (1.80 M / 1.57 M -> 0.52 M a minute) and its wait from 0.22 / 0.17 % to 0.11 % of a core; the locks still taken are the
  longer holds (UpdateStallProbe, the steer link copies), so the contended mean and p99 rise, under a host load that rose
  to 15-21 in B's last six minutes.
- ai_update is not measurably reduced: 20.68 / 18.69 us on the two A arms against 21.35 us on B. The two identical A arms
  differ by 10 %, while the lock waits removed add up to about 0.4 % of a core (1 % of ai_update). The every-tick
  timers that no commit touches (rotation_update_bot, ai_spec_talent, bot_sessions_loop) are 9-26 % slower on B than on
  both A arms, the host-load signature, not a code one.

## Raw windows

`RAW-WINDOWS.md`.
