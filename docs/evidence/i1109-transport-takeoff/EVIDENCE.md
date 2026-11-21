# Item 1109: transport take-off for coordinate-less / other-map steps, adoption of a bot restored aboard, StepTargetAboard cache, client view of the attach

Bot Jayson (guid 18, staged mode), The Skybreaker (gameobject 192242, spawn map 623, transport counter 19), Icecrown (25-70).
Binaries: c13caf2de3 (changes 1-3, telemetry run_id 2) and aa47c9ee05 (+ take-off past the transport model's GeoBox, run_id 3).
Event ids below are `bots-events.sqlite` rows (RAW-WINDOWS.md). Staging helpers: deck-point.py, sample.sh.

## 1a - coordinate-less row that names a target (Utgarde Keep step 1, talk Defender Mordun 24111)
- run 2: 2178 `Travel.transport.left why=no_coordinate step_map=-1 pre_route=false step=0 zygor_step=1`; `.bots position` then `transport: none`.
- run 3: 5559 `left why=no_coordinate ... takeoff_rule=model_box`.

## 1b - Elwynn Forest (1-70) step 0 on map 0
- run 2: 2235 `left why=other_map step_map=0 pre_route=true`, takeoff (7143.40, 1525.96, 681.17); 2236 `Travel.plan.planned from (7143.40, 1525.96, 681.17) to_map=0` (deck point was 7119.28, 1532.54, 671.17).
- run 3: 5592 `left why=other_map pre_route=true`, takeoff (7151.96, 1519.81, 651.11); 5600 `plan.planned from (7151.96, 1519.81, 651.11) to_map=0`; 5603 `flight.leg launched shape=open`.

## 1-control - Icecrown step 160 row 357 (`use 44476`, stand), 13346 in the log
- 3810 step 357 open 00:00:45.169, 3812 done 00:00:46.179; no `left` row for step 357. The next row (358, collect at 7555,1495) left with 3814 `why=target_not_aboard` (rule: located on the bot's map away from the boarded point).
- Without 13346 in the log the stage skips rows 357-360 (3326, 3796): staging 160 alone never runs the row.

## 2 - relog aboard
- run 2 (organic): 13386 not_takeable -> relog; login aboard, cursor dropped (`condition_valid_false`), new route The Azure Span; 2436 `Travel.transport.adopted why=login_aboard point_from=-1`, 2438 `left why=other_map step_map=2444 pre_route=true`.
- run 3 (`.bots logout` / `.bots login`): 5084 logout, 5094 login attached, `.bots position` = `transport: The Skybreaker ... local (-31.95, -6.21, -0.07)`; 5180 `adopted login_aboard point_from=-1`; 5187 stage 147; 5287 `left why=target_not_aboard step=325 zygor_step=147 takeoff_rule=model_box`; 5312 `flight.leg launched shape=open to (8170.61, 2027.40)`; 5386 `flight.leg result=landed to (8170.61, 2027.40, 550.60) from_target_yd=0`; `.bots position` (8175.9, 2027.1, 550.6).

## Take-off point (found here, fixed in aa47c9ee05)
From Chief Engineer Boltwrench's stern spot (local x -45..-48, y ~0, z -5) the old take-off went 25 yd out from the centre line = astern,
inside The Skybreaker's model box (GameObjectDisplayInfo 8254: x -110.4..63.8, y -49.9..49.9, z -31.6..45.6). The model is in the dynamic
tree, so `CoverGates` found every heading roofed: run 2 `flight.leg refused ... covered_exit: no heading has a clear level line out` 5 times
(3371/3381 -> hop_failed stop at 3388; 3818/3828 -> hop_failed stop 3835; 4116). Run 3: the 3 stern take-offs (`takeoff_rule=model_box`)
all launched (`refused` 0 in run 3).

## 4 - client view of the bot after the attach (client Mabel, grouped, hovering beside the deck, `.cheat god`, `.gm fly on`)
`UnitPosition("party1")` reads the party-member state (whole yards) while the bot is out of the client's sight (`UnitIsVisible` false,
sample set 1) and the client's unit object (0.1 yd) while it is visible. `UnitDistanceSquared` is the 2D distance to that same point.
Sample set 3 (boarded at Boltwrench 08:03:18.286 UTC, `.bots rest` hold, local offset fixed through the window):

| # | client t | server bot x, y | client party1 x, y | delta yd | ship x, y | bot local | visible | in 28 yd | client dist yd |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 43685.6 | 7135.9, 1583.0 | 7133.9, 1581.8 | 2.33 | 7175.3, 1604.9 | -45.10, -0.32, -4.63 | true | true | 19.7 |
| 2 | 43691.9 | 7125.5, 1576.1 | 7123.4, 1574.8 | 2.47 | 7164.4, 1598.8 | same | true | false | 32.3 |
| 3 | 43697.1 | 7112.7, 1568.6 | 7114.6, 1569.4 | 2.06 | 7151.6, 1591.3 | same | true | false | 42.6 |
| 4 | 43704.5 | 7102.5, 1564.1 | 7100.3, 1563.0 | 2.46 | 7142.0, 1585.9 | same | true | false | 58.1 |
| 5 | 43710.8 | 7090.1, 1558.3 | 7087.6, 1557.0 | 2.82 | 7129.9, 1579.5 | same | true | false | 72.1 |
| 6 | 43716.0 | 7074.8, 1550.5 | 7077.0, 1551.7 | 2.51 | 7114.6, 1571.6 | same | true | false | 83.9 |
| 7 | 43722.3 | 7062.2, 1543.5 | 7064.3, 1544.7 | 2.42 | 7101.9, 1564.9 | same | true | false | 98.4 |
| 8 | 43728.6 | 7050.2, 1535.9 | - | - | 7089.4, 1558.1 | | false | false | |

Samples 1-7: 36.7 s, ship moved 83.6 yd, max delta 2.82 yd. The delta alternates sign along the track (the console read and the client
eval are ~1 s apart at ~2.2 yd/s). Sample 8: the bot left the client's visibility (~107 yd).
Why it holds without new code: at the attach the client session got `SMSG_MOVE_UPDATE` (79 bytes) in the same millisecond as the
`boarded` row (attach-opcodes.txt). It is the dismount that `DriveTransportBoard` runs right after `AddPassenger`: `Unit::SetCanFly` /
`SetDisableGravity` send `MoveUpdate{&m_movementInfo}` to the set, and `m_movementInfo` already carries the transport guid and offset
(`Transport::AddPassenger`). No change-4 code was added.

## Not measured
- Change 3's per-minute StepTargetAboard count (optional; no temporary counter was added).
