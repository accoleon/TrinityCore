# item 859 - an unplanned teleport ends the routed trip; guide stage clears a stop

Slice `slice-i859`, binary `b27d46d52260`, `Bot.Questing.Debug = 1` in the slice conf (the `step N/M` line is
`DiagEnterStep`, debug-only). Guide `Leveling Guides\Classic (1-70)\Kalimdor\Dustwallow Marsh (15-70)` Alliance
step_order 6 = route index 16 (talk 23566), index 17 (accept 27210).

- `acceptance.check` - `tools/observe/observe slice-i859 check --since-boot`: 10 passed, 0 failed.
- `trip-rows.txt` - the bot-events `trip` rows of guids 22/23/24 (outcome `teleported` with the hop detail).
- `teleported-events.txt` - every `Travel/executor/teleported` event.

Case 1 (Berniy, guid 24): staged from Stormwind, trip 4 open (7 hops), `.bots teleport Berniy creature 23566` at
07:27:59Z; `route dropped: teleported mid-trip (hop 1/7 walk) to map 1 (-3819, -4564, 9)` 3 s later; step 16
done and 27210 accepted at 07:28:00Z (Guide events); no `hop_failed`. DiagEnterStep logs a step once, so the
`step 16/` line came at the stage (before the teleport); the step after it, `step 17/322 (accept) quest 27210`, came after.

Case 2 (Barthilas, guid 23): stopped by the framework itself (`bot_stopped` quest/objective_no_credit, same build),
loaded at boot as stopped, `.bots login`, teleported beside Calia, goal questing, then the stage reply:
`Bot 'Barthilas' staged at guide '...Dustwallow Marsh (15-70)' step_order 6 (index 16) (cleared stop)`; the row
is gone and `step 16/322 (talk)` logged at 07:29:29Z (the stage at 07:29:28Z).

The vplan script, run against the slice (`live` -> `slice-i859`, the slice's events DB):
`PASS bot=Berniy dropped=5 step_lines=383 hop_failed_new=0`, `teleported_trips=5`.

The corpse-recovery revive offset (`Bot.Dungeon.WipeReviveOffsetYards`) is also an unplanned teleport: trips 2
and 11 dropped on it at hop 3/9 and the bots replanned. The portal hop before it (edge 51, `map_changed`) was
planned and kept the trip.
