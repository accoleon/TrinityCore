# Item 705 run 12: 14382 Two By Sea, the Forsaken ship deck -> hold

Slice `slice-i705` (branch `slice/slice-i705`). Bots Wsone (guid 42) / Wstwo (guid 43), Worgen mages, staged by
`stage.sh` (chain rewarded through 14367 + 14375, `.character level 8`, 14382 added, 14368/14369 completed,
`.bots place` on map 654, `.bots guide stage`). Acceptance: `acceptance.sh` (10 PASS / 3 FAIL, below).

## Causes

1. **Navmesh seam.** `dev-tools/nav-links` over `data/mmaps` (map 654): each ship's raised deck is a 20-polygon
   island (`start and end are on the mesh but disconnected (20 polygons in the reachable component)`), split from
   the component holding the stair, main deck, hold and captain by a one-voxel seam at the stair head:
   ship 2 `GAP 0.27 (-2202.9,2582.1,18.7) (-2203.2,2582.1,18.7)`, ship 1 `GAP 1.10 (-2102.1,2681.3,18.3) (-2103.2,2681.1,18.3)`.
   The stair itself is continuous collision: `.bots walkprobe` vmap 18.54 / 18.42 / 16.68 / 14.71 along ship 2's
   stair, and `.bots walkcheck` of each crossing is `verdict=ok`. So PathGenerator answers INCOMPLETE toward every
   point below the deck and the walk validator (rightly) refuses the straight tail (`fall` over the rail,
   `below_ground` through the main deck).
2. **Arrive radius dropped.** Zygor `Launch Yourself Onto the Deck ... |goto ... < 30`; the leveling `ZYP_GOTO_RE`
   did not capture `< N`.

## Fix

- `BotSteer::MoveTo` (`PlanNavLink`, `crossNavLink`): the open-world consumer of verified `bot_nav_link` rows
  (item 367's table; its crossing was dungeon-run only). Asked before the walked candidates when the mesh path to
  the target is not NORMAL and its navmesh end is no closer than the bot, and again when every candidate was
  refused. A mouth within 40 yd whose far side's path ends >= 2 yd closer: walk the mesh to the near mouth; in the
  mouth (link radius), a straight spline to the far mouth the walk validator accepts. 10 s per-link cooldown.
  `BotDungeonMgr::CopyNavLinks` (locked copy; the reload swap now takes the nav lock).
- `sql/updates/characters/master/2026_11_05_04_characters_bot_nav_link_forsaken_ships.sql`: link 3 (ship 1) and
  link 4 (ship 2), `walk`, radius 3, bidirectional; written by `nav-links --write` (both `NEEDED`, `NOPATH`), each
  mouth leg `FOLLOWABLE NORMAL` offline, crossed in-game (below).
- `DoHint` + `StartStepTravel`: an arrival step (`objective`, no objective index, no npc/gameobject/item) is
  reached within its `arrive_radius` in 2D (`WithinStepArriveRadius`).
- Guide compiler (root `tools/`, not in this tree): `compile_guides.patch` - `ZYP_GOTO_RE` captures `< N`;
  `assign_arrive_radius` stores it on arrival rows only and prints the per-guide count; `tests/test_item705.py`.
  All 23 selftest files pass. Count: 8867 rows in 431 guides (`arrive-radius-per-guide.txt`), Worgen Starter 12
  (step_order 26, 32, 38, 63, 66, 98, 103, 144, 169, 171, 182, 188).
  Review flags (proximity may not be Zygor's completion): 1065 rows carry `|c`, 687 `|noway`, 82 are `Click`
  lines whose object did not resolve (Stormheim hooks, `|only if walking`); the runtime rule only fires in
  DoHint's last branch (after every credit path) and in the trip start.

## Results (acceptance.sh)

```
== counterfactual, unchanged build (run 3), Wstwo staged on the ship-2 deck at 22:09:20Z, 5 min
PASS Wstwo walk_reject reason fall on map 654 in the window                         303 >= 1
PASS Wstwo step 164 done in the window                                              0 == 0
PASS Wstwo hop_failed stop at step 164 (22:03:07Z staging)                          1 >= 1
PASS nav_link events on the unchanged build                                         0 == 0
== fixed build 27b1dd0665 (run 7)
PASS Wstwo step 164 open->done ms (staged 22:29:49Z)                                7052 <= 30000
PASS Wstwo hops link 4 (ship 2 deck -> stair)                                       1 >= 1
PASS Wstwo trip to Morris 36399 arrives in the hold (z < 10)                        1 >= 1
PASS Wsone takes link 3 (ship 1 deck edge) and step 159 done                        2 >= 2
PASS max walk_reject per bot-minute on map 654                                      2 <= 20
FAIL Guide.quest.objective 14382 object 36399 0->1 (Morris)                         0 >= 1
FAIL Wstwo step 165 done                                                            0 >= 1
FAIL 14382 turned_in                                                                0 >= 1
== fixed build 10ebccaefe (run 5): ship 1
PASS Wsone 36397 0->1 (Anson), after a Travel leg into the hold                     1 >= 1
```

The three FAILs are one cause: both copies of each captain (36397 spawns 255724/255771, 36399 255728/255782,
`spawntimesecs` 7200, two rows per captain at one point) were killed during this run (Morris by Wstwo in the first
counterfactual window, Anson by Wsone on 10ebccaefe), and `characters.respawn` holds them until 00:00:45Z
(Morris) / 00:19:17Z (Anson). `.respawn` is `Console::No` and the respawn rows are characters-DB.

## Counterfactual note

The first unchanged-build window (`counterfactual-14369-open-events.txt`, staged with 14369 open) did not
reproduce the live stop: both bots chased Forsaken Sailors for 14369 and fell into the hold in combat (Wstwo
reached the step-164 point at z 1.3 and killed Morris at 22:00:45Z). Live Wgmage stood on the deck, so its 14369
was complete; `stage.sh` completes 14368/14369, and the second window reproduces the live baseline (`walk_reject`
`fall` at 60/min, `hop_failed ... made no progress for 45 s (29 yd left)`).

## Files

`stage.sh`, `acceptance.sh`, `counterfactual-events.txt`, `counterfactual-14369-open-events.txt`,
`fixed-10ebccaefe-93574aba49-events.txt` (runs 5-6), `fixed-27b1dd0665-events.txt` (run 7),
`compile_guides.patch`, `arrive-radius-per-guide.txt`, `RAW-WINDOWS.md`.
