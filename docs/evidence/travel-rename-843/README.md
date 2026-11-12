# Travel subsystem rename - staged A/B (item 843)

Run A: the slice's first build, the bots tip `96d50622ce`. Run B: the slice tip `06ec2cd1ca` (the executor in
BotTravelMgr, the Travel keys renamed; the slice's bots.conf carries the new names). Same slice, same compiled travel
data, pool off (`Bot.AutoLogin.Min = Max = 0`), `Bot.Vendor.Enabled = 0` in both runs (a vendor detour interrupted the
first T1 walk; off in both runs so the trips are the travel code alone).

Staging per trip (`stage.sh`): the bot on goal questing is staged on the step where it stands (`.bots guide stage`),
set to goal none, GM-teleported to the start, the event/trip ids are marked (`marks.tsv`), then goal questing: the step
plans its trip from the start point.

| trip | bot | start | step | run A result |
|---|---|---|---|---|
| T1 taxi | Wgwarr (worgen warrior; the start fast-forward made it level 14) | map 0 (-9438, 86, 57) | Elwynn Forest (1-70) step_order 8 | 3 hops: walk, edge 970 kind 11 (Goldshire -> Stormwind, boarded at Bartlett the Brave), walk; closed `teleported` at the taxi landing (see below) |
| T2 cross-map portal | Jayson (human monk, `character level` 90) | map 1116 (3840, -4041, 27) | Human Starter step_order 1 | 9 hops, edge 87 kind 1 Portal to Stormwind `map_changed`, `arrived` |
| T3 no route | Wgwarr | map 1 (5543, -3582, 1568) | Feralas (15-70) step_order 0 | `Travel.plan.planned` found:false, route stop `no_route` |
| T4 teleported mid-trip | Wgwarr | map 0 (-8841.06, 489.66, 109.61), the T1 last walk hop's start (the Stormwind flight master) | Elwynn step_order 8 | GM teleport during hop 1/1 walk: `executor.teleported`, `trip_close teleported`, the step plans again |

T4 starts at the T1 last walk hop's own start: in T1 that hop opens while the bot is still on the taxi (see below), so
a GM teleport "during the last walk hop" of T1 itself would land mid-flight.

## Result

`python3 -I ab_compare.py <bots-events.sqlite> marks.tsv A B` -> `ab_compare.out`: T1 equal (14 lines), T2 equal (41),
T3 equal (1), T4 equal (8); `RESULT: equal`, exit 0.

T4 was staged three times on run B. The first two (`B4a`, `B4b` in `marks.tsv`) differ from A by
`flight.leg how=fly result=refused` (and `B4b` by `executor.mount`) - `t4_same_binary_prestate.out` diffs them against
the third B stage, all on the same binary: TryFlyTo writes a refusal once per remembered target
(`BotTravelMgr::_flightByBot`), and `mount` only when the bot is not riding; in A the pre-stage walk from the flight
master had mounted the bot and set that memo just before the mark (event 1101), in B4a the bot started near Osric and
in B4b a Forest Spider fight dismounted it. The third B stage reproduced A's pre-state (the pre-stage walk from the
flight master, event 1997) and is equal to A.

## Keys (run B's build)

- `keys.check` (`observe slice-843 check --since-boot`, `keys.check.out`): 0 `was renamed to` in Server.log and in
  Bots.log on the boot with the new names.
- `Bot.Travel.Executor.Enabled = 0` + `reload config`, T1 staged (`K0` in `marks.tsv`, events > 2117): 0
  `Travel.executor.trip_open`, 0 `Travel.plan.*` for the bot in 45 s (17 Guide.step.open: the steps walk on their own).
- Only `Bot.Travel.Enabled = 0` (new key removed) + restart: Server.log holds one
  `WARN Bot config key 'Bot.Travel.Enabled' was renamed to 'Bot.Travel.Executor.Enabled'; the old key is ignored`, and
  T1 staged (`K1`, events > 2249) opens trip 57 (3 hops, edge 970 kind 11 boarded).

## Live patch

`bots.conf.live-patch.txt` is `rename_conf.py` applied to live's current `configs/bots.d/bots.conf`: the seven keys renamed,
the WalkValidator block moved under `Bot.Travel.Executor.WalkValidator` after the Flight keys, the two NavLink keys moved
out of the Dungeon list into the Travel section with a comment block each. Values unchanged.

## Run C (simplified tip `3c1a0e173d`, run_id 7)

Build: `run.build` = `3c1a0e173d95`. Staged as run B (T1, T2, T4, T3; `C` lines in `marks.tsv`; `ab_compare_C.out`):
T1 equal (14 lines), T2 equal (41), T3 equal (1), T4 equal (8); `RESULT: equal`, exit 0.
Staging notes: after the restart Wgwarr was parked (offline), so its first T1/T4 marks had no events; it was logged in
(`bots resume`/`bots login`) and T1 restaged. T4 needed the pre-state again: the first stages differed only by
`executor.mount`/`flight.leg how=fly result=refused`, and a stage with the step moved on planned a taxi trip; the equal
stage re-staged Elwynn step 8, walked the bot from the flight master 12 s (mounts, sets the refusal memo), then
teleported back and marked (stale marks removed from `marks.tsv`).
Span rows (run 7, closed trips): trips 29 with 0 NULL `walking_ms`, 0 NULL `odometer_yd`; their hops 40, 0 and 0 NULL.
`was renamed to` in Server.log since boot: 0. `./check.sh --fast`: 60 passed, 1 failed (`slice-rules.ts`, the dispatched-run
environment case).

## Run D (span-id fix, tip `bd69dd5c6f`, run_id 9)

Build: `run.build` = `bd69dd5c6ff1`. Run 8 was the first boot of this tip (Wgwarr/Jayson parked, an unsettled T1/T4 stage
mixed in); the worldserver was restarted and run 9 is the staged run D (`D` lines in `marks.tsv`, `ab_compare_D.out`):
T1 equal (14 lines), T2 equal (41), T3 equal (1), T4 equal (8); `RESULT: equal`, exit 0.
Staging notes: the bots log in only on the second `bots login`; a stage needs `bots goal none` plus ~3-5 s before the
next stage, otherwise the earlier trip is still open at the mark (extra plan/trip events) and an online bot's teleport
lands after the mark. T2's first attempt differed only in the order of `flight.leg landed` against `executor.hop_done` of
hop 3 (landing 0.2 s earlier than the hop's arrival check: a tick race, no code difference); the restage was equal.
T4's refusal memo is a 30 s per-target memo (`BotTravelMgr.cpp` flight leg): the stage is equal only when the mark and
the 7 s window fall within 30 s of a refusal on the same target, so the pre-walk ran 5 s and the mark followed 7 s later.
Segment span ids (`segment_spans.out`; columns in_trip trip_wrong trip_stale hop_wrong hop_stale): runs 1-5 give 0 0 0 0,
run 7 gives 3 5 2 19 (the defect), run 9 gives 643 in a trip, 0 0 0 0.
Span rows (run 9, closed trips): 63 trips with 0 NULL `walking_ms`, 0 NULL `odometer_yd`; their 83 hops, 0 and 0 NULL.
Trip outcomes of run 9: arrived 9, cleared 17, hop_failed 1, teleported 36.
`was renamed to` in Server.log since boot: 0.
