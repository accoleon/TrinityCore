# Long path searches of bots

Base 41b2e27a4c1. Times are thread CPU time, measured in the slice's worldserver at a host load average of 34 to 45
(best of three for a path and a floor search, one run for a spot). Raw files: [RAW-WINDOWS.md](RAW-WINDOWS.md).

## Cause

A single `findPath` of the production query stops at 1024 nodes and takes about 0.1 ms. The updates of 150 to 278 ms are
many of them: `BotAI::UpdateCombatHazardAvoidance` asks up to 6 + 12 + 12 spots per hazard, `EscapeSpotUsable` searched each spot at two
heights, and a path that stops short was searched up to eight times: with the closed doors' cost and without it, each for the first
filter, the shallow liquid, the magma and the refused crossing. The stacks of `docs/evidence/i1903jy/stacks.txt` name each of these steps.
Nothing was kept, so a hazard with no way out asked the same spots on every update.

Open world: one bot on map 2444 at (136.5, -1070.4, 887.8) asked for (312.1, -1043.6, 1435.4) about every ten seconds, 1530 rows in the
live telemetry, all `wide:unreached`. The goal's part of the navmesh has 356 polygons and nothing joins it to the bot; the 65535-node
search visited 50566 nodes to say so.

## Before and after

`summary.txt` is `stat.py` over the rows. Start and goal come from stored refusals, chosen escape spots and walks of party runs on map 2825.

| caller | n | before median / longest ms | after median / longest ms | same answer |
|---|---|---|---|---|
| `CalculatePath`, refused spots and far walks | 895 | 0.075 / 1.479 | 0.073 / 0.552 | 895 |
| `CalculatePath`, spots at their floor | 995 | 0.006 / 0.999 | 0.006 / 0.381 | 995 |
| `EscapeSpotUsable`, one spot | 995 | 0.021 / 3.721 | 0.019 / 0.760 | 995 |
| `EscapeSpotUsable`, 40 spots round one start | 92 | 8.934 / 18.179 | 1.426 / 2.780 | 92 (3680 spots) |
| floor search (`FloorRound`) | 500 | - | 0.133 / 2.241 (first of three runs: 2.690) | see below |
| `WideWay`, the goal on map 2444 | 1 | 1.88 + 17.83 | 1.88 + 0.10 + 1.06 | 1 |

"Same" is type, polygon count, actual end and every point for a path; the answer, floor height and path length for a spot. The before
and after columns of the floor search in `summary.txt` are the first and the best run of the same code.

The wide search as the log line `SearchLongPath cost` gives it, wall time, the same bot at the same place: 12 or 13 calls a minute, the longest
42.5 and 44.1 ms on the slice's first binary (352d0ddc1cca); 6.8 and 5.2 ms on the final one. Live: 34 windows, median of the longest
20.7 ms, largest 66.5 ms.

Floor search, offline on the map's tiles (`bench.cpp`, host load 60 to 70): 2555 stored walks 0.09 ms median, 2.06 ms longest; 2193 made-up
pairs of spawns up to 716 yd apart 3.9 to 4.7 ms longest, with and without the limit of 90 cells a leg. The search was under 5 ms before; the
limit only bounds the test of longer legs. The 500 farthest stored walks have the same waypoints with it (479 ways without creatures, 6 with
every creature of the floor at 22 yd); of 1088 ways between the made-up pairs 153 get another waypoint. The rows of `floor` in `summary.txt`
were measured with a limit of 40 cells, which changed 17 of the 500 and was given up.

## Not shown

- No party fought on the final build. That the 150 to 278 ms updates are gone is inferred from the cost per spot (a sixth), not seen.
- A far goal that is joined to the bot, or lies on a large part of its own, still takes the full 65535-node search (17.8 ms for 50566 nodes here).
- A refused spot with no way within its limit counts as `rejected_path`, also where the full search would have found a way that is too long.

## To read in the next party run

`Bot.Perf.Enable 1`, then `.bots perf`: `hazard_avoid` max_us (one member's update), `escape_spot` (acted = refused without a search), `path_search`,
`path_wide`, `floor_round` max_us (under 5000).
