# Quest controller tick cost (slice i1874a)

Branch `slice/i1874a`, base `bots` 73e9d6581b.

| commit | what |
|---|---|
| d0767a4453 | BotPerf sub-timers in the quest controller (the measured base): `quest_pre_throttle`, `quest_act_<action>`, `quest_diag_step`, `quest_entries_search`, `quest_resolve_coord`, `quest_step_creature_floor`, `quest_route_lookup`, `quest_gossip_reenter`. The per-entry creature searches go through `BotQuestDetail::NearestOfEachEntry` / `CreaturesOfEntries`, which still run one search per entry here. |
| c7124e3a5a | the fixes: 14222 phase watch removed, DiagStep arguments only with `Bot.Questing.Debug` on, one grid visit per entry list, gossip re-entry from the spawn index, step creature floor keyed by (step, map) and built outside the lock, route cache keyed without formatting |
| 401f9d86bd | the step creature floor's spawn list from a per-map 64 yd cell index instead of a walk of all 541 025 creature spawns |

## Staging (identical on every side)

- slice `bots.conf`: `Bot.AutoLogin.Min = Max = 0`, `Bot.Stage.SkipFinderItemLevel = 1`; everything else as the slice
  template (`Bot.Perf.Enable = 1`, window 60 s, `Bot.Questing.Debug = 0`).
- `perf-load.stage` (copied from `i1892a/perf-load.stage`): the 80 questing bots of `i1869/questing-mixed.stage`
  (levels 15/20/25/30), the Den of Nalorakk finder party of `i1877a/den.stage`, two idle parties of five. 95 bots plus
  the template bot. Each side is a fresh slice (fresh characters).
- Base slices run d0767a4453 (the timers only), after slices run 401f9d86bd. Every slice of a round was staged in the
  same second, so all saw the same host load.

| round | base | after | staged (PST) | steady window (PST) |
|---|---|---|---|---|
| 1 | i1874c | i1874d | 11:12:53 | 11:23:00-11:38:00 |
| 2 | i1874e, i1874f | i1874g, i1874h | 11:45:01 | 11:55:00-12:10:00 |

i1874a and i1874b were the exploration slices (timer split during warm-up, the equivalence runs below); their numbers
are not in the tables.

## Per-tick cost (15 min steady per slice, 95-96 bots online; three slices per side, `split.tsv`)

Mean over the three slices of each side (`botperf-<side>-<slice>.tsv` per slice, `windows-<side>-<slice>.tsv` per window):

| timer | calls/min base / after | mean us base / after | mean change | core % base / after | core change |
|---|---|---|---|---|---|
| ai_update | 564058 / 564682 | 16.41 / 15.51 | -5.5% | 15.424 / 14.595 | -5.4% |
| quest_update_bot | 475389 / 475257 | 3.67 / 2.83 | -22.7% | 2.903 / 2.244 | -22.7% |
| quest_step_exec | 4859 / 3927 | 186.42 / 149.02 | -20.1% | 1.507 / 0.981 | -34.9% |
| quest_resolve_coord | 3528 / 2713 | 143.59 / 88.62 | -38.3% | 0.841 / 0.403 | -52.1% |
| quest_step_creature_floor | 2835 / 2432 | 102.18 / 24.01 | -76.5% | 0.475 / 0.098 | -79.4% |
| quest_pre_throttle | 475389 / 475257 | 0.77 / 0.75 | -2.6% | 0.609 / 0.590 | -3.1% |
| quest_target_layer | 6266 / 5159 | 41.49 / 39.24 | -5.4% | 0.430 / 0.338 | -21.4% |
| quest_act_kill | 3157 / 2771 | 78.00 / 79.62 | +2.1% | 0.411 / 0.369 | -10.2% |
| quest_entries_search | 9380 / 8105 | 1.94 / 2.07 | +6.9% | 0.030 / 0.028 | -6.7% |
| quest_diag_step | 4687 / 3854 | 1.56 / 0.25 | -84.2% | 0.012 / 0.002 | -86.1% |
| quest_track_progress | 169451 / 143627 | 0.07 / 0.03 | -59.1% | 0.020 / 0.007 | -62.7% |

Per slice (core % of one core): quest_update_bot base 2.699 / 3.197 / 2.812, after 1.930 / 2.428 / 2.375;
ai_update base 14.260 / 16.287 / 15.725, after 13.029 / 15.282 / 15.474.

The active questers differ per slice (quest_update_bot acted, the calls past the 250 ms throttle: base 7201 / 7105 /
6237 per min, after 5292 / 6269 / 5796; pair 1's after slice had eight more level-20 priests stopped at the Dun Morogh
start, below), so the per-call means are the measure; the closest-activity pair, i1874f (base, 6237 acted/min) and
i1874g (after, 6269), gives quest_update_bot 2.812 -> 2.428 % (-13.7 %), quest_step_exec 1.383 -> 1.128 %, resolve
0.734 -> 0.464 %, step creature floor 0.402 -> 0.119 %.

### What each finding measured

| finding | change | measured |
|---|---|---|
| step creature floor (Q.P5, Q.P6 for this path) | (step, map) key, built outside `_snapMutex`, no per-call copy, 64 yd cell index instead of the 541 025-spawn walk | quest_step_creature_floor 102.2 -> 24.0 us per call (-76.5 %), 0.475 -> 0.098 % of a core; it is most of the drop in quest_resolve_coord (143.6 -> 88.6 us) and quest_step_exec (186.4 -> 149.0 us) |
| DiagStep arguments (Q.P3) | built only with `Bot.Questing.Debug` on | quest_diag_step 1.56 -> 0.25 us per site, 0.012 -> 0.002 %; the 13 sites whose detail is `DescribeTravelTarget` no longer run a ResolveCoordinate (quest_resolve_coord calls 3528 -> 2713 per min) |
| nearest creature of several entries (Q.P9) | one grid visit per entry list (`NearestOfEachEntry`, `CreaturesOfEntries`) | quest_entries_search 0.030 -> 0.028 %: 9 380 calls/min at ~2 us; most calls name one entry, which still makes one search. Not a cost at this load |
| 14222 phase watch (Q.P1) | removed with its State fields and the Gilneas step-open fields | runs only on map 654; no bot of the load is there (quest_pre_throttle 0.609 -> 0.590 %, unchanged) |
| gossip re-entry pick (Q.P4) | per-entry spawn index instead of the spawn store | quest_gossip_reenter: 0 calls in every window (no quest of the load reaches it) |
| route cache key (Q.P12) | (source, key, faction) looked up with string views | quest_route_lookup: under 1 call per min after warm-up; not a tick cost here |

## Equivalence of the rewritten searches (exploration slice i1874a, `entries-verify.patch`, `floor-verify.diff`)

A build that ran the old code beside the new one on every call and logged the comparison, on perf-load.stage:

```
observe i1874a logs --log Bots.log --since-boot --grep '...' --match count
1971	VERIFY nearest_of_each.*same=1
0	VERIFY nearest_of_each.*same=0
1305	VERIFY creatures_of_entries.*same=1
0	VERIFY creatures_of_entries.*same=0
41	VERIFY step_floor_fill.*same=1
0	VERIFY step_floor_fill.*same=0
```

`same` compares the returned creature per slot / the whole ordered list / the whole ordered spawn list field by field
(maps 0 and 2444, 1-7 spawns per fill). The verify code is not on the branch.

## Behavior that changes

- PreferStepCreatureFloor (the floor rule `step-creature` of ResolveCoordinate): the spawn list was cached by step
  alone and filtered by the map of the first bot that resolved the step. A bot resolving a step of another map (a bot
  in Stormwind resolving a Waking Shores step while it travels) cached that map's spawns (usually none), and the rule
  then never applied to that step for any bot until a restart. Now each (step, map) has its own list, so a step on map
  2444 resolved first from map 0 still gets its creature's floor on 2444. The list a given (step, map) gets is the one
  the old code built for that map (verified above).
- DiagStep sites with a `DescribeTravelTarget` detail no longer call ResolveCoordinate while debug is off. That call
  refreshed the per-bot walk-floor cache (5 s / 10 yd) and could load the step point's grid; the next real resolve now
  does that itself.
- `Guide.step.watch kind=phase` and the Gilneas fields of `Guide.step.open` (`phases`, `aura_76642`, `area`, `x`, `y`
  from step_order 35 on map 654) are no longer written; `docs/bot-events.md` lines 329 and 334 (root repo) still list
  them.
- A spawn a GM adds after the first use of the cell index is not in it (as with the existing creature spawn index).

## Regression

### Questing (`regress-sides-*.tsv`, `quest-ratio-*.tsv`)

| window | base turn-ins/h (c, e, f) | after (d, g, h) | change of the means | stuck/h | parked/h base / after |
|---|---|---|---|---|---|
| steady 15 min | 688, 664, 500 (617) | 400, 672, 628 (567) | -8.2 % | 0 / 0 | 0 / 0 |
| whole run (staging + 25 min) | 772, 746, 622 (713) | 561, 722, 713 (665) | -6.7 % | 0 / 0 | 81, 91, 88 / 100, 91, 91 |

Round 2 alone: steady +11.7 % (582 -> 650), whole run +5.0 % (684 -> 718); pair 1 alone: steady -41.9 %, whole run
-27.3 %. The spread is the load's known gates, not a per-quest slowdown:
- per quest, accept-to-turn-in time is unchanged: median after/base ratio 1.002 over 15 quests (pair 1, whole run)
  and 0.988 over 19 quests (round 2); e.g. 66577 10.4/10.4 s, 67700 100.2/98.6 s, 69911 74.1/73.9 s;
- pair 1's gap is the level-20 dwarf priests: 12 of 20 on i1874d (4 on i1874c) stopped at their first route hop
  (`hop_failed ... walk hop 3/19 'walk' to (-5613, -2271, 424) made no progress for 45 s (35 yd left, d3_nopath)`,
  2 min after staging; the same line stops 4 / 7 / 5 priests on c / e / f and 12 / 7 / 8 on d / g / h); the travel code
  is not touched;
- the 70122-70124 chain (Explorers in Peril, ~700 s per quest): pair 1 after slower (1.23 / 1.19 / 1.11), round 2
  after faster (0.96 / 0.95 / 0.99).

### Den of Nalorakk (`den-runs.txt`, `den-boss-lines.txt`, `den.check`)

Every slice: `ended_by finished`, 3/3 bosses, 0 deaths, 0 wipes.

| side | slices | seconds | pulls | killed |
|---|---|---|---|---|
| base | c, e, f | 1325, 1334, 1314 | 32, 30, 29 | 151, 152, 143 |
| after | d, g, h | 1271, 1372, 1285 | 30, 30, 31 | 144, 150, 152 |

`observe <slice> check --since-boot den.check` on i1874e-h: 5 passed, 0 failed each.

### Rotation leg

Not run: the diff touches no rotation or target code (the target layer's own code is unchanged; the kill step's
creature searches return the same creatures, verified above).

## Not done

- Q.P6 / Q.DUP1 (one BotSpawnIndex for the five spawn indexes): the five (`GetCreatureSpawnIndex`,
  `HasGameObjectSpawnOnMap`, `SpawnsWithOwnScript`, `SpawnedGameObjectSpellCredits`, the new cell index) are each built
  once; merging them saves start-up scans and memory, not tick cost. The remaining whole-store walks are cached per key
  (`VehicleLegPointHasSpellClickSpawn` per step, the respawn lookups per credit entry) or run once per quest give-up.
  Left to the BotQuestMgr structure item.
- The rest of quest_resolve_coord (floor probes, the walkable-floor path search: about 0.3 % of a core after) and
  quest_pre_throttle (0.59 %) are outside the review's findings.
- `Bot.Questing.Debug` is read through `BotQuestDetail::QuestDebugOn()` (one `sConfigMgr` read per DiagStep site);
  the cached value is item 1870's `sBotConfig->Questing.Debug`, which the rebase puts in that one function.

## Guards

- `python3 tools/tests/bot-conf-keys.py --ref slice/i1874a`: `ok    283 conf keys match 267 code literals`.
- `python3 tools/tests/bot-state-teardown.py --ref slice/i1874a`: `PASS trinitycore slice/i1874a: 0 finding(s)`.
- Code comments: no item numbers, dates or run stories in the diff (read by hand).

## Files

`perf-load.stage`; `botperf_summary.py`, `botperf_windows.py`, `regress.py`, `regress_sides.py` (from i1892a),
`quest_ratio.py`, `split_table.py`; `botperf-<side>-<slice>.tsv`, `windows-<side>-<slice>.tsv`, `split.tsv`,
`regress-sides-*.tsv`, `quest-ratio-*.tsv`, `den-runs.txt`, `den-boss-lines.txt`, `den.check`;
`entries-verify.patch`, `floor-verify.diff` (the equivalence builds); `RAW-WINDOWS.md`.
