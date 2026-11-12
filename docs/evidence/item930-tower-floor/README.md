# item 930 - Westfall (5-70) steps 53-55, quest 26290 Secrets of the Tower: the step point under the tower floor

Slice `slice-i930`. Arm A: Towera (guid 47), Human Warrior level 10, 26286/26289 rewarded, staged at
Agent Kearnen 7024, `.bots guide stage Towera 52`. Arm B: Towerb (guid 48), Human Monk level 30, 26290 added,
`.bots teleport Towerb -11052 555 30 0`, `.bots guide stage Towerb 53`. Baseline build 03938bddb6 (diag only),
fixed build c2bd907af0.

## Floors (`.bots walkprobe`, vmap answer per probe height)

| point | floors |
|---|---|
| step 54 (-11131.5, 551.968) | 88.63 (from 100), 82.68, 70.40, 50.88, 48.01, 35.96 (from 36-45), ADT 31.56 (from 34, vmap none) |
| steps 53/55 (-11128, 568.068) | 42.39 (from 100), 40.92, 35.96 (from 38), ADT 32.13 (from 34, vmap none) |
| single-floor control: step 49 (-11183.3, 837.568) | grid 40.75 = height 40.75 from 100 and 200, vmap none |

The diag (`guide floor:` line) lists every floor with `ui 13` - all of them, the terrain and each tower floor.

## Cause

`BotGuideMgr::ResolveCoordinate` rule 1 keeps the floors `DB2Manager::GetUiMapPosition` maps to the step's
`loc_uimap` 52 (Westfall). `FindNearestMapAssignment` ranks Eastern Kingdoms' area-less assignment 39325
(UiMap 13, AreaPriority -1) above Westfall's 39622 (UiMap 52, AreaID 40, AreaPriority 0/1), so every floor
answers 13 and rule 1 matched nothing. No target snap (objective steps), so the function fell to
`GetHeight(x, y, MAX_HEIGHT)` - default 50 yd search, the vmap ray from MAX_HEIGHT reaches no WMO - which is the
ADT terrain 32.13/31.56 under the 35.96 floor. The near-ground rule replaces it only when it is > 25 yd from the
bot, so a bot at 36-51 kept the terrain z (Phillip at 50.9: |31.56-50.9| = 19.3).

The walk validator's refusals are correct: every `below_ground` refusal is a leg ending at `end_z 32.13`
with `ground_z 35.96` at that (x, y) - a point under the WMO floor. Arm B's 77 yd `hop_failed` is the same pick:
`walk hop 1/1 'walk' to (-11128, 568, 32)`.

## Fix

After the exact-UiMap rule 1 and rule 2's target snap, floors the client maps to a parent of the step's UiMap
(`UiMapIsParentOf`: 13 is the parent of 52) take rule 1's walkable-floor choice (`ResolveWalkableFloor`)
when there are two or more. The terrain under the WMO is off the navmesh (`path 4`), the 35.96 floor is
`path 1`, so 35.96 is chosen. A single parent floor keeps the old path (the terrain it already read).

## Baseline vs fixed (steps 53-55)

Arm A (Towera, guid 47)

| | chosen z (53/55 point) | walk_reject by reason | hop_failed | 26290 rewarded |
|---|---|---|---|---|
| baseline | 32.13 (quest + router `dst_z`/`end_z`) | below_ground 9 (quest 1, router 8), head_hit 1 | 0 | no - `step_kills_bot` stop, 3 deaths to Mercenary 42656 |
| fixed | 35.96 (`walkable-parent z 35.96`) | 0 | 0 | no - `scene_ended_no_credit` x2, `objective_no_credit` at turn-in |

Arm B (Towerb, guid 48)

| | chosen z (53/55 point) | walk_reject by reason | hop_failed | 26290 rewarded |
|---|---|---|---|---|
| baseline | 32.13 | below_ground 46 (quest 1, router 45); steer.blocked 5 | 1 (77 yd left) | no |
| fixed | 35.96 (step 54: 35.96) | 0; steer.blocked 2 (at 22:10, legs to (-11006, 551, 12.8), off the tower) | 0 | no - `scene_ended_no_credit` x2, then `step_kills_bot` |

Steering destination z at the same point, every bot, baseline runs vs fixed run (`bots-events.sqlite`, `steer leg`):
(-11128.0, 568.1) quest 32.13 -> 35.96, router 32.13 -> 35.96; Kearnen (-11042.1, 625.1) router 36.9 -> 36.9
(target snap unchanged); Acherus (2460.5, -5593.5) quest 367.48 -> 367.48 (exact-UiMap rule 1 unchanged).

## Not credited: 26290's completion event has no content in the world DB

26290 has `QUEST_FLAGS_COMPLETION_EVENT`, no `quest_objectives` rows, no `areatrigger_involvedrelation`, no
script. The Potion of Shrouding 58112 casts 79528 (invisibility and invisibility detection type 10, screen
effect); the event creatures it should reveal - Helix Gearbreaker 42655, Helix's Lumbering Oaf 42654,
Glubtok 42492, Shadowy Figure 42515 - have no `creature` spawn. The tower holds only Mercenary 42656 spawns.
The ledger already had `objective_no_credit` for 26290 from Nov 4-6 runs (classes 2, 4, 10).

`acceptance.check` is the check file; raw windows: `RAW-WINDOWS.md`.
