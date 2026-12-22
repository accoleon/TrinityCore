# A member freed from Glacial Tomb and Pulverize (Den of Nalorakk, map 2825)

Glacial Tomb 1241464 (tomb creature 246591) and Pulverize 1240280 (4 s cast, 12 yd) belong to the Avatar of Determination 241869, spawns
12195065 and 12195086 on route pulls 20 and 21, between The Hoardmonger and the Sentinel of Winter. They are not the Sentinel's own: a
stage with that trash dead shows no tomb.

## What was measured, and what was not
No corrected build has been measured in the dungeon. A base wave of four parties was stopped before its first tomb when the plan changed
to one later party run. The party side below is read from the stored archive i1903kl; the logs' side from the seven +24 logs.

| | logs | ours, +24 (runs 4, 5, 6 of the archive) |
|---|---|---|
| tombs broken by damage, median s | 5.27 | 5.56, 5.80, 5.26 |
| 90th percentile s | 7.7 (all tombs) | 9.39, 11.01, 11.44 (broken ones) |
| damage on a broken tomb | 1.36M | 1.36M |
| dealers, median | 5 | 5 |
| first hit s | 0.05 | 0.18, 0.21, 0.16 |

`tables/tombs-logs.txt`, `tables/tombs-ours-stored.txt`. Ours start at the member's first tomb damage less 2 s, an estimate of the landing.
The median is within 1.33 times the logs'; the slow tail is longer.

`tables/hits-stored.txt`: the archive's 54 Pulverize hits. 45 took no step in the 6 s before, 8 took the first step less than 1.5 s before
and 1 (a tank, 2.2 s) earlier. The archive has no row for the root's end, so how many of the 45 were free cannot be read from it; the tank
rows still say `point_held` in the last ticks, which is a bot that cannot move. Most hits are therefore members held or freed too late,
not freed members that stand.

## Why a freed member is hit
1. The escape was steered to the bot's own height, not the floor of the chosen spot. On a slope the target's height changed every tick
   (82.6 to 86.7 yd), each change planned a new leg, and the tank free for 2.2 s went to and fro inside the area.
2. A creature's cast area had no time budget. A spot chosen under the root was kept after it: one healer freed 1.8 s before walked for a
   shelter goal 19 yd away across the area. The late fallback took the best ranked spot, not the nearest way out.
3. The movement ability was not used on such a walk, and never by the tank.
4. The open-world stage of i1903ku has no escape at all: `UpdateCombatHazardAvoidance` runs from the instance party update, and a solo
   bot in the open world never reaches it. Its eight hits say nothing about the dungeon.

## What shows each correction in a party run
Rows of `event`, feature `avoid`, type `hazard` unless named.
- `root_ended` (`held_ms`) and `strike_landed` (`edge_yd`, negative inside; `free_ms`; `held`): no row with `free_ms` >= 1500 and
  `edge_yd` < 0. `readers/tombs.py DB WAVE.txt -v` prints them per tomb.
- Floor: `steer`/`leg` rows of caller `hazard` keep one `dst_z` per spot.
- Budget: a `ground` row carries `rooted`, `late`, `cast_left_ms`, `path_yd`, `budget_yd`.
- Movement ability: `encounter`/`move_ability` with `why` = `area_escape`.
- Kept root breaker: the `encounter`/`walk` row's `unused_why` holds `kept_for_root` for Spirit Walk and Tiger's Lust.
- Tomb order: focus orders go to the tomb of a member inside the cast's area first.
