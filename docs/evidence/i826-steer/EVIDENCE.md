# i826-steer - every bot movement steers within an 80 yd horizon

Slice `slice-i826`, build `97df4409b2b9` (runs 5-6 of the rerun's `bots-events.sqlite`).
`acceptance.sh <sqlite> 5` prints `acceptance-output.txt` (run on the archived copy, RAW-WINDOWS.md).

## Changes measured

1. In-horizon ground probe: the floor near the bot's height (`GetHeight(x, y, bz + 5, vmap, 100)`) first,
   then the top-down ground; refused candidates are listed in `tries` as `floor:` / `ground:`.
2. `Walkable` accepts NOT_USING_PATH when the shortcut cause is `none` (TrinityCore's swim/fly/falling
   line), refuses NOPATH and the missing-data causes.
3. `Travel.steer.leg` carries `leg_cause`.

## Results (acceptance-output.txt)

- 119 legs; 0 with `path_type & 8`; 0 with a missing-data `leg_cause`; 6 deliberate lines
  (`path_type & 16`, `leg_cause = none`): Morlune 81 (swim), Furybot 81 (falling toward a lower target),
  Heldin 81 and 145 (can_fly). Longest leg 80.0 yd.
- Furybot staged hop to (-504.58, -1938.69, guide z 1291.41): `hop_done` 77 371 ms, 5 legs, path_len
  468.3 (baseline 438), last leg z 1255.79 (NPC at 1255.84): the floor probe picked the floor under the
  overhang. Logins 2-5 never travelled: guide step 360 (turn-in 65475, `npc_id` 0) fails `step_timeout`
  at the same millisecond the step opens (event rows 292-300, 454-472, 607-614).
- Heldin staged hop to (-10.62, -837.84): `hop_done` in 4 logins: 26 205, 26 110, 50 519, 50 502 ms,
  5 legs each.
- Morlune: 32 legs, first one the swim line (path_type 81, leg_cause none, turn 0); 0 blocked rows.
  Its logout is a combat stop (`step_kills_bot`, 3 deaths to Wrathtail Sorceress), not steering.
- Hadrian: still blocked. `.bots position Hadrian`: ground below the bot invalid with and without
  vmaps (-200000), top-down ground 291.52 at the bot's (x, y), bot z 244.1: it is 47 yd under the
  terrain surface. Nearest navmesh poly (map 1190 query) 19.3 yd away at (-6233.6, -3770.4, 254.7),
  outside PathGenerator's 3 yd poly search box, so `startPoly == 0` -> NOPATH on every path
  (`hadrian-mmaps-r4.log`: 187 `startPoly == 0 || endPoly == 0`). Tiles `0000_43_39.mmtile` and
  `0000_39_43.mmtile` exist on disk. Cause: a bad saved position (under the world), not the path code.
