# Item 942 results: 24438 Exodus stagecoach port

Builds: run 19 = 8514b96bd6 (bot batch), run 21 = 26900886b8 (final: run 19 + node diagnostics).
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
