# Quaking Cavern dead end: far leg with a here-leg bearing

Slice i1418b, events `stacks/active/i1418b/logs/worldserver/bots-events.sqlite` (runtime, not in the tree).
Bot Cavepal staged at (3245.3, -1393.4, 78.4) map 2444, guide 'Intro & The Waking Shores (Full Zone)'
step_order 159, quest 66106 (task's Staging block).

## Baseline, run 3fd43281bb14 (run_id 1)
- event 2233 Travel.steer.blocked: `"legs":0,"tries":"path:4:no_gain:444.7 bearing:here"` (same every ~10 s)
- event 2263 Travel.executor.trip_close: trip 5 `hop_failed` "walk hop 1/1 'walk' to (3105, -1813, 18) made no progress for 45 s (446 yd left, path)"

## Fix, run c99472c47288 (run_id 3)
- event 4264 Travel.steer.leg at (3245.3, -1393.4, 78.4): far_plan `wide_path`, tries
  `path:4:no_gain:444.7 0:4:146.1:-[here] 30:8:... -30:8:... 60:8:... -60:4:28.7:-[no_gain:451.3] wide:ok:searched=9443`
- wide_path legs east out of the cavern to (3590, -1578, 59) (events 4351-5147), then flight.leg 5309
  landed at (3104.6, -1812.6, 18.0) `from_target_yd 0`; trip 6 closed `cleared` (event 6265, 201 s) while the bot
  fought Windyfin Windbringer 187432 at the step; trip 7 `arrived` (event 6300). No hop_failed.
- Other bots on run 3 (Vpdkrunf, Agdem): 6 trips `arrived`, 0 Travel.steer.blocked, 0 tries carrying `[here]`.
