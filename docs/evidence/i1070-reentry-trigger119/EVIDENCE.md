# Item 1070: Deadmines re-entry from Sentinel Hill and the exit through trigger 119

Slice `slice-i1070`, binary 0ebc035221 (RewindToWalkInChain re-check after 30 yd, 3 rewinds per chain start).
Bot Halsey (guid 9), level 17, 26297 and 26319 rewarded.

## Staging (console, once)
```
bots quest Halsey remove 26320     -> status 0
bots quest Halsey add 26320        -> status 3 (incomplete), no character_queststatus_objectives row
bots teleport Halsey -10508 1045   -> (-10508.0, 1045.0, 55.6) map 0
bots guide stage Halsey 72         -> step_order 72 (index 170)
```

## Point (2): re-entry from Sentinel Hill
- event 5105: `Guide.cursor.rewound result=rewound reason=walk_in_chain to_step=156 from_order=72 step_map=36
  nearest_row_yd=712.4 rewinds=1` (01:17:08Z).
- Guide.step.done for steps 156..168 (chain rows 26166..26178) and 169 (26179, the instance point).
- event 5997 areatrigger enter 78; event 5998 map_change 0 -> 36 at (-11207.3, 1680.9, 23.9), 01:21:10Z.
- No Travel.flight event for Halsey; no flight leg landed with to_z > 40 within 30 yd of (-11208, 1676) for any bot;
  no travel_timeout, no Pool.park.
- Before the walk: the staged point (-10508, 1045, 55.6) is on a navmesh island (path_type 4, incomplete). Halsey stood at
  (-10524.8, 1052.5) for 45 s, then `Travel.executor.island_recovery method=hearth moved=true` (event 5419) to the
  Sentinel Hill inn, and walked from there.

## Point (3): inside map 36, exit through 119
- events 6005..6008: Incense Burner 204039 needs_focus, item 58147 used (spell 79586), seated on 42693.
- event 6202 objectives_done 26320; 6204 step 170 (order 72) done; 6205 cursor skipped to 172 (order 73, step 26181,
  is skipped: its quest's objectives are done); 6206 step 172 (order 74, map 0) open.
- event 6221: router walk leg (-19.56,-377.19) -> (-14.63,-385.56), end 7.82 yd from trigger 119's centre (radius 6).
- event 6226: the portal hop leg to 119's centre (-14.36,-393.38) (edge 207, the target is in the trigger: allowed).
- event 6228 areatrigger enter 119; 6229 map_change 36 -> 0 at 01:23:01Z, to (-11208, 1676.41, 24.57).
- `Travel.steer.trigger_avoid`: 0 rows in the whole file. No walk leg came within 6 yd of 119 before the exit hop (closest
  bot position 7.91 yd, the arrival point): the avoidance was not needed in this run, so it is not exercised.

## Not run
- Optional death in the mine tunnel: no console command kills a bot (`bots hurt` stops at 1 health) and the slice has no client.

Numbers: `queries.sql` against the slice's bots-events.sqlite; output in `key-events.txt`.
