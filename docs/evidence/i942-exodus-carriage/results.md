# Item 942 results: 24438 Exodus stagecoach port

Builds: run 19 = 8514b96bd6 (bot batch), run 21 = 26900886b8 (final: run 19 + node diagnostics).
This run: b24ddb8c1d (gate: rider/bot watch lines), 3350b9aea5 (final: the carried-ride fix).
Rows from `bots-events.sqlite` (archived; see RAW-WINDOWS.md), Bots.log lines from the archived window files.

## Bot rides (Exkc* = `carriage` mode, Exkf* = `floor` mode; all click 44928 and ride)

| bot | build | click 72767 | seated (root 43336) | node 30 seated | set_down -> Liam | move/leg seated..set_down | turned in 37065 | max yd from Liam set_down..turn-in | s set_down..turn-in |
|---|---|---|---|---|---|---|---|---|---|
| Exkca | 8514b96 | credited | yes | yes | 18.2 yd | 0 | yes | 254.2 | 96.3 |
| Exkcb | 8514b96 | credited | yes | yes | 18.3 yd | 0 | yes | 281.0 | 104.3 |
| Exkcc | 8514b96 | credited | yes | ride cut by a rebuild restart | - | - | yes (next boot) | - | - |
| Exkcd | 26900886 | credited | yes | yes | 18.1 yd | 0 | yes | 18.2 | 2.3 |
| Exkfa | 8514b96 | credited | yes | yes | 18.2 yd | 0 | yes | 281.0 | 108.1 |
| Exkfb | 8514b96 | credited | yes | yes | 18.1 yd | 0 | yes | 18.3 | 2.3 |
| Exkfc | 8514b96 | credited | yes | ride cut by a rebuild restart | - | - | - | - | - |
| Exkfd | 26900886 | credited | yes | yes | 18.2 yd | 0 | yes | 281.0 | 108.2 |

The only trip between click and turn-in on every bot is the one the guide's step 251 opens at the click (plan 908-913 yd);
the seated hold closes it as `carried` 249-259 ms later after 2.4-3.2 yd. Before the hold moved ahead of the charm
check, the same ride logged 930 move/leg events (Exkaa, trip 50).

**Open defect: the post-set-down excursion.** 4 of 6 completed bots are 254-281 yd from Liam (back up the road,
around (-1977, 1879)) within 38 s of the set-down, with no bot-issued movement event or Bots.log line in between,
then walk back and turn in ~100 s later. Exkfd's window: `set down from entry 44928 ... at (-2203.9, 1810.5, 12.8)`, then
nothing but `flight blocked` after the turn-in. Candidate: the exit spline `Unit::_ExitVehicle` launches
(Unit.cpp:13251) when the vehicle left is itself a passenger (caravan on harness); not proven.

## Gate: the mover after the set-down (b24ddb8c1d, bots Exkga/Exkgb/Exkgc, `carriage`)
The rider is sampled once a second for 45 s after `ExitVehicle()` (StagecoachRiderWatch, on the rider's event queue).
Displaced Exkgc against undisplaced Exkga, same build, same set-down point:

```
Exkga watch t+0s at (-2204.0, 1810.5, 11.8) mm_type 16 mm_slot 1 mm_prio 128 spline_final 1 ... movinfo_transport 0
Exkga watch t+1s at (-2207.8, 1810.3, 12.1) mm_type 8 mm_slot 1 mm_prio 64 spline_final 0 spline_id 24870 spline_dest (-2222.1, 1809.6, 11.8) vehicle 0 vehicle_base 0 trans 0000000000000000 ... state_move 1 movinfo_transport 0
Exkgc watch t+0s at (-2204.0, 1810.4, 11.8) mm_type 16 mm_slot 1 mm_prio 128 spline_final 1 ... movinfo_transport 0
Exkgc watch t+1s at (-2200.5, 1808.3, 12.4) mm_type 8 mm_slot 1 mm_prio 64 spline_final 0 spline_id 45012 spline_dest (-1954.6, 1896.0, 14.6) vehicle 0 vehicle_base 0 trans 0000000000000000 ... state_move 1 movinfo_transport 0
Exkgc watch t+42s at (-1956.4, 1892.7, 14.5) mm_type 8 ... spline_id 45012 spline_dest (-1954.6, 1896.0, 14.6)
Exkgc watch t+43s at (-1955.8, 1894.4, 14.5) mm_type 8 ... spline_id 50222 spline_dest (-2030.8, 1871.4, 3.1)
```
The field that differs is the active POINT generator's spline destination. No vehicle, transport or exit-spline
state remains on either bot (vehicle 0, trans empty, movinfo_transport 0). The bot-side watch shows no early return
(halted/stopped/forced_rest/assist_hold/finished 0, travel_plan 0, step 252).
Telemetry: every bot issues router leg 1 to (-1711.06, 2467.81) 250 ms before `ride seated` (dst = step point
(-2221.95, 1809.73)). At the set-down Exkga logs `Travel.steer.leg` leg 1 to Liam in the same tick as the plan.
Exkgc logs `Travel.plan.planned` and then no leg until `leg 2` at +42.5 s.
**Cause (bot-side):** the pre-ride POINT generator stays in the active slot under the ride. After the exit spline
it resumes and re-paths toward its stale point (-1711, 2467), and the path ends partway at (-1954.6, 1896.0).
`BotSteer::MoveTo` (BotSteer.cpp:439-524) sees the same target (Liam is 0.14 yd from the stored step point), a point
move running, and a far leg whose point is more than LEG_REPLAN_YD away, so it returns without issuing a leg or an
event. Exkga/Exkgb escaped only because their exit spline still held the slot when the step ticked (a race).
Not the core: `Unit::_ExitVehicle` is unchanged.
**Fix (3350b9aea5):** when a bot is seated on a carried ride, `DriveControlledVehicle` removes a POINT generator from
the active slot and calls `BotSteer::Forget` (new: erases the steer state and blocked runs). The set-down calls
`Forget` again.

## Final bot rides (3350b9aea5; Exkha/b/c `carriage`, Exkhd/e/f `floor`) - ride-metrics.py on bots-events.sqlite
```
bot | click | seated entry/root | set_down (x, y) yd_to_Liam | move/leg seated..set_down | max leg yd click..turn-in (path_len / d2 / trip plan) | max yd from Liam set_down..turn-in | s set_down..turned_in
Exkha | credited | 44928/43336 | (-2203.8, 1810.5) 18.3 | 0 | 82.4 / 913.1 / 913.1 | 18.8 | 2.0
Exkhb | credited | 44928/43336 | (-2203.8, 1810.5) 18.3 | 0 | 82.4 / 913.1 / 913.1 | 18.9 | 2.3
Exkhc | credited | 44928/43336 | (-2204.0, 1810.5) 18.1 | 0 | 82.4 / 913.1 / 913.1 | 18.3 | 2.0
Exkhd | credited | 44928/43336 | (-2203.9, 1810.5) 18.2 | 0 | 83.2 / 908.1 / 908.1 | 18.8 | 2.0
Exkhe | credited | 44928/43336 | (-2204.0, 1810.5) 18.1 | 0 | 83.2 / 908.0 / 908.0 | 18.3 | 2.3
Exkhf | credited | 44928/43336 | (-2203.9, 1810.5) 18.2 | 0 | 83.2 / 908.0 / 908.0 | 18.5 | 2.0
```
The longest walk leg between the click and the turn-in is 83.2 yd (path_len). The 908-913 yd figures are the d2 and
plan of the single trip that step 251 opens at the click. The seat closes it as `carried` 251 ms later, after the
first leg only. Gate build for comparison: Exkgc reached 281.0 yd from Liam and turned in 108.2 s after the set-down.
All 6 final riders log t+1s `mm_type 8 ... spline_dest (-2222.1, 1809.6, 11.8)` (acceptance.check row 16).
Manor floor: Exkhd/e/f walk from (-1603, 2536, 127.7) and click 44928 at (-1668.1, 2527.9), (-1668.1, 2527.8),
(-1668.0, 2527.6). This boot has 0 `hop_failed` events on Exkh* and 0 `hop_failed.*from .*-16[01][0-9]`.

## Player client run 3 (3350b9aea5, Mabel) - client-ride.test exit 1
Seated `WTH reply req=7 player=Mabel ok=1 json={"results":[{"v":1}]}`. The harness logs nodes 1-13 with Mabel
seated, the last one `node 13 at (-1814.7, 2246.2, 89.3) rider 'Mabel' seated rider_at (-1814.5, 2247.7)`. After that
it logs no node 14, no `died`, no `despawns`, and its caravan logs no `left seat`. At +60 s the client reads
`WTH reply req=8 player=Mabel ok=1 json={"results":[{"v":0,"x":-1844,"y":2211}]}`, and again at +~3 min `{"v":0,"x":-1843.9,"y":2211.5}`.
The rider leaves the ride between nodes 13 and 14 on the client, and the server logs no exit hook and no
further waypoint. Not iterated (brief).

## Manor floor
Floor bots Exkfa, Exkfb, Exkfc, Exkfd walked from (-1603, 2536, 127.7) to 44928 and clicked it (click positions
(-1669.3, 2529.6), (-1668.1, 2527.8), (-1668.0, 2527.8), (-1669.3, 2529.6)), 0 `hop_failed` on Exkfa/b/d; Exkfc has
one `hop_failed` from its relog after the rebuild restart, not on the manor floor. `hop_failed.*from .*-16[01][0-9]`
over the final boot: 0. Cause and poly-ref lines: `floor-polyref-lines.txt` (57cf2528f8).

## Counterfactual (baseline 40294e64e6, run 1)
`2026-11-06 02:42:59 Guide.interact.click {"step":248,"entry":44928,...,"result":"credited","kind":"spell_click",...}`
`2026-11-06 02:42:59 Travel.executor.trip_open {"trip_no":46,...,"to_x":-2221.94,"to_y":1809.72,...,"plan_len_yd":913.11328125,...}`
Excfa later logs `hop_failed ... from map 654 (-2084, 2041, 114) to map 654 (-2222, 1810): walk hop 1/1 'walk' ...
made no progress for 45 s (269 yd left)` on every boot.

## Player client (Mabel, account 1, Worgen druid 4) - client-ride.test
- Run 1 (8514b96): seated `WTH reply req=12/13 ... {"v":1,"x":-1668,"y":2524}`; harness reached node 30 with Mabel seated,
  then `'Mabel' set down at (-218.9, -272.8, 101.1)`; client after: (-242.2, -248.3). Not at Liam.
- Run 2 (26900886-dirty diag build): seated `WTH reply req=5 player=Mabel ok=1 json={"results":[{"v":1}]}`; rider and caravan
  positions agree to ~1.5 yd at nodes 1-13, caravan charmer 0 and mover none; no line after node 13; 130 s later
  `{"v":0,"x":-1841,"y":2214}` - out of the vehicle between nodes 13 and 14, harness gone, no log line for either.

## Crash fixed during this run
`~Unit ASSERTION FAILED: !m_playerMovingMe` on the riding caravan 44928 at node 33's despawn (unit-assert-caravan.log):
the carriage AI's `PassengerBoarded` called `SetClientControl(me, false)`; the seat does not charm the caravan, so no
`RemoveCharmedBy` reset the mover. Removed in 90a1fd2b67; no assertion since.

## Harness spellclick 46598 (second unit)
`Unit::HandleSpellClick` (Unit.cpp:12968) checks `IsFitToRequirements` and the spellclick conditions but no npc flag,
so any player in range could send CMSG_SPELL_CLICK at another player's harness 43336 (user_type 0). The migration adds
`conditions` 18/43336/46598 `CONDITION_TYPE_MASK 64 NegativeCondition 1` (clicker is not a player); accessories (creatures)
still board. The bot click paths (BotTravelMgr.cpp:1131, BotQuestMgr DriveVehicleLeg) apply the same conditions.
Not exercised with a second live player.
