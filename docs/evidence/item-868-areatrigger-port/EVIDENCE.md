# Item 868: areatrigger hop end-to-end, the lost trigger port, the bounded re-send

Slice `slice-868`, base `bots` 3dfa971e34. Bots: Halsey (guid 9, human warrior 13), Fanley (guid 10, human paladin 13),
Kevyn (guid 11, human hunter 7). Times are UTC (`Bots.log` with `Appender.Bots` flags 19 on this slice; the earlier
windows have no timestamps, their console output carries PST wall time).

## Part 1 - areatrigger hop over edge 46 (trigger 527), step chosen from data

Data: `bot_travel_edge` kind 3 rows are 39 (7999), 46 (527), 108 (2173), 109 (2175). Edge 46 is Darnassus
(9946.5, 2621.1) -> Rut'theran (8386.4, 1000.1), same map, 2255 yd apart. `bot_guide_step` rows on map 1 in Rut'theran
with a non-empty `quest_objectives` set and a Darnassus predecessor: `Daily Guides\Classic Dailies\Darnassus\Darnassus
Fishing Dailies` step_order 4 (`click` GO 208831 Teldrassil Clam, `collect` item 69910 x10, quest 29321, objective
257065; 101 clam spawns at x 8049..8626, y 750..1547). Step 3 stands at the fishing trainer (9839, 2434) in Darnassus,
220 yd from trigger 527's centre (9947.5, 2630.0, r 10).

Staging (`part1-walk-in.sh Halsey 1`): `.bots goal Halsey none`, `.bots teleport Halsey 9838.5 2431.6 1315.8 1`,
`.bots goal Halsey questing`, `.bots quest Halsey add 29321`, `.bots guide stage Halsey 4 <key>`.

Final build (63da848610), `final-Bots.log`:
```
2026-11-03_20:20:28 INFO Bot 'Halsey' staged at guide 'Daily Guides\Classic Dailies\Darnassus\Darnassus Fishing Dailies' step_order 4 (index 12)
2026-11-03_20:20:42 INFO Bot 'Halsey' enters area trigger 527 (map 1)
2026-11-03_20:20:43 INFO Bot 'Halsey' leaves area trigger 527 (map 1)
2026-11-03_20:20:50 INFO Bot 'Halsey' landed at 8198,957,-21 (0 yd from the target), ground z -21
2026-11-03_20:20:50 INFO Bot 'Halsey' looted gameobject 'Teldrassil Clam' (entry 208831) for item 69910 of quest 29321
```
Telemetry (`tools/telemetry/telemetry slice-868 hops 56`, times PST):
```
trip 56  bot Halsey  attempt 78  outcome arrived
    64    1  walk    walk   11-03 12:20:28.403  done     arrived    32.1      14.1        184.2   195.9  0.94       0.2        2
    65    2  portal         11-03 12:20:42.731  done     jumped     10.0       0.3       2255.0  2255.0  1.00    2255.0        0
    66    3  walk    walk   11-03 12:20:43.237  done     arrived    33.1       6.5        184.2   184.2  1.00       0.6        1
11-03 12:20:42.984  1893  Travel.executor.hop_done   {"hop":2,"hops":3,"kind":"portal","edge_id":46,"edge_kind":3,"ms":253,"how":"jumped"}
11-03 12:20:49.769  1900  Travel.executor.trip_close {"trip_no":3,"outcome":"arrived","detail":"","ms":21365,"hops_done":3,"hops":3,"replans":0}
```
The same staging passed on the unmodified base (trip 17, 11:48 PST, hop 2 edge 46 `jumped`, `arrived` 3/3; hop 1 was
flown, `travelling by air: 218 yd`) and after the first fix (trip 46, 12:06 PST). Two staged runs between them did not
reach the router (Part 3c).

## Part 2 - the lost port: reproduced and traced

Recipe `lost-port-repro.sh <bot> <rounds> 1`: stage step 4 at the trainer; once the bot moves, `.bots teleport` it into
527's centre (9947.5, 2628.0, 1316.5); 2 s later read `.bots position`. Temporary trace (`AT-TRACE`, removed before
63da848610) at every return of `WorldSession::HandleAreaTriggerOpcode`, at `HandleMoveTeleportAck`, and at
`BotMgr::AcknowledgeTeleport` when the bot has a live spline.

Base binary plus trace, round 4 (`prefix-trace-Bots.log` lines 1109-1118):
```
1109 INFO Bot 'Fanley' teleported to (9947.5, 2628.0, 1316.5) map 1
1112 INFO AT-TRACE Bot 'Fanley' trigger 527 entered true: teleport about to start (tpstate 0 pos 9946.5,2626.5,1317.6 map 1 alive true combat false moving true)
1113 INFO AT-TRACE Bot 'Fanley' trigger 527 entered true: TeleportTo returned true (tpstate 3 pos 9946.5,2626.5,1317.6 map 1 alive true combat false moving false)
1114 INFO AT-TRACE Bot 'Fanley' teleport ack with a live spline: at (9946.5,2626.5,1317.6) spline to (9775.8,2394.7,1314.4) motion 8
1115 INFO AT-TRACE Bot 'Fanley' teleport ack: (9946.5,2626.5,1317.6) -> (8380.6,998.5,29.1)
1118 INFO Bot 'Fanley' leaves area trigger 527 (map 1)
console, 2 s later: Bot 'Fanley' is online at (9899.3, 2558.1, 1315.1) map 1, orientation 4.43.
```
No return in the handler rejected it: the handler reached `Player::TeleportTo(at->Loc)`, which returned true and left
the bot in `WaitingForTeleportAck` (tpstate 3); TeleportTo interrupted the spline (`moving false`). Between that call
(world thread, `ReportAreaTriggers`) and the stand-in's ack on the next `BotMgr::Update`, the bot's map update started a
new point walk (motion 8, POINT) from the old position toward (9775.8, 2394.7). `HandleMoveTeleportAck` relocates the
bot and leaves that spline alone, so the next map update moves the bot back along it: 2 s later it is at
(9899.3, 2558.1), on the line from 527 to (9775.8, 2394.7), in Darnassus. When the pull-back lands inside the trigger
before a scan sees the bot outside, `presence.Inside` still holds 527 and the enter is never sent again (slice-867at's
case); when it lands outside (this round) the leave is logged and the port is still lost.
A second form: `TeleportTo` only deactivates the top movement generator (`MotionMaster::InterruptOnTeleport`), and it
resumes after the ack toward its pre-teleport point. With goal `none`, Halsey kept moving toward its last Darkshore leg
after a GM port to the trainer ((9780.7, 2382.1), then (9676.4, 2271.6) on two consecutive `.bots position` reads,
build a4bd50035d). The idle bot in slice-867at was ported because it had no movement to restart.

## Part 3 - the fix

a) `BotMgr::AcknowledgeTeleport` (near teleport): before the ack, a bot not on a taxi with a live spline or an
active-slot movement generator gets the spline interrupted, its movement flags reduced as TeleportTo does, and
`MotionMaster::Clear(MOTION_SLOT_ACTIVE)`; the line `drops movement planned before its teleport` names it.
Post-fix race hit (build a4bd50035d, `postfix-trace-Bots.log` 1859-1866, the 16th GM port of that boot):
```
1860 INFO Bot 'Halsey' enters area trigger 527 (map 1)
1862 INFO AT-TRACE Bot 'Halsey' trigger 527 entered true: TeleportTo returned true (tpstate 3 pos 9947.5,2628.0,1316.5 ...)
1863 INFO Bot 'Halsey' drops a walk started while its teleport waited for the ack: at (9947.5, 2628.0, 1316.5), spline to (9777.5, 2396.9, 1313.7), motion 8; the teleport lands at (8380.6, 998.5, 29.1)
1864 INFO AT-TRACE Bot 'Halsey' teleport ack: (9947.5,2628.0,1316.5) -> (8380.6,998.5,29.1)
1866 INFO Bot 'Halsey' leaves area trigger 527 (map 1)
console, 2 s later (round 10, 12:00:50 PST): Bot 'Halsey' is online at (8419.0, 993.5, 30.0) map 1
```
Final build, 10 rounds (`final-lost-port-repro-console.log`): every round reads a Rut'theran position 2 s after the
port, `(8418.2, 993.3, 30.3)` in round 1 through `(8419.2, 993.5, 29.9)` in round 9. In `final-Bots.log` each 527 enter
is followed by the ack's drop and the leave, e.g.
```
2026-11-03_20:21:43 INFO Bot 'Halsey' enters area trigger 527 (map 1)
2026-11-03_20:21:43 INFO Bot 'Halsey' drops movement planned before its teleport: at (9947.5, 2628.0, 1316.5), motion 8, no live spline; the teleport lands at (8380.6, 998.5, 29.1)
2026-11-03_20:21:44 INFO Bot 'Halsey' leaves area trigger 527 (map 1)
```
Race rate at the 527 ack: base 1 live spline in 4 rounds (Fanley); a4bd50035d 1 in 18 rounds (Halsey); final build 0
live splines and 6 deactivated POINT generators in 10 rounds.

b) `BotMgr::ReportAreaTriggers`: the last teleport trigger entered stays unconfirmed until a scan finds the bot outside
it; while the bot stays inside and is not teleporting, the enter is re-sent every `AREA_TRIGGER_PORT_RETRY_MS` (2 s),
at most `AREA_TRIGGER_PORT_RETRIES` (5) times, then held until the bot leaves. The 10 s re-entry detector still reports
a leave-and-re-enter. Demonstration: Kevyn, solo, logged in inside AQ40's trigger 4010 (`areatrigger_teleport` 4010 ->
map 531, a raid; `Instance.IgnoreRaid = 0`), final build:
```
2026-11-03_20:20:09 INFO Bot 'Kevyn' enters area trigger 4010 (map 1)
2026-11-03_20:20:11 INFO Bot 'Kevyn' re-sends its enter of teleport trigger 4010 (map 1, retry 1/5): still inside at (-8230.4, 2005.3, 129.9), not teleported
2026-11-03_20:20:19 INFO Bot 'Kevyn' re-sends its enter of teleport trigger 4010 (map 1, retry 5/5): still inside at (-8230.4, 2005.3, 129.9), not teleported
2026-11-03_20:20:21 INFO Bot 'Kevyn' stays in teleport trigger 4010 (map 1) after 5 re-sent enters: its port never started; no more re-sends until it leaves
```
The handler return that refuses 4010 was not traced (no AT-TRACE at `Map::PlayerCannotEnter`).

c) Found on the way, fixed:
- Trip executor: a port while the walk hop toward an areatrigger hop's source is still open (edge 46's source lies 9 yd
  into 527's 10 yd sphere) was dropped as `teleported mid-trip`; it now closes the walk hop `ported` when the bot lands
  within 25 yd of the next areatrigger hop's destination, and portedOnTheWalk closes that hop. Observed before the
  change: trip 40 (12:02 PST, `route dropped: teleported mid-trip (hop 1/9 walk)` right after `enters area trigger
  527`). Not re-observed after it (the race did not recur in the runs above).
- A trip closed `teleported` left `TravelStartedStep` on the step, so `CheckTravel` never planned again and the step
  steered straight at its point (trips 43, 52: no hop_open, `Travel.steer.leg` rows through the air off Teldrassil). The
  close now resets it; trip 56 above is the first staged run after it.

## Not covered
- Fanley and Kevyn lost Darnassus' floor between boots (`bots position`: `ground: vmap -200000.00`, `navmesh (map 719):
  nearest poly none`) while Halsey kept it; their walks then ran through the air. Not investigated (terrain swap / phase).
- A GM teleport of a bot on a taxi keeps the flight (the drop skips `IsInFlight`), which polluted one staged round.

## Acceptance check
`tools/observe/observe slice-868 check --since-boot acceptance.check` on 63da848610: 7 passed, 0 failed.
