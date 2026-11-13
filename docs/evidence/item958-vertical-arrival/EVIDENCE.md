# Item 958: vertical arrival (slice-i958, bot Halsey, goal none, map 654)
Clean build of the committed tip 452c8f72f8 (tree status empty). Server.log banner: `INFO TrinityCore rev. 452c8f72f80b 2026-11-12 20:59:18 -0800 (slice/slice-i958 branch) (Linux, x86_64, Release, Static) (worldserver-daemon)` (no `+`). Rows from `events.txt` (`events.sh`), events ids 12372-13239 (max id before the tests: 12296). The branch logs no
`[nav_link] ... hops link` line, so a hop is the events row `navlink cross` (link N).

| test | start | hop | result row (id / outcome / x,y,z) |
|---|---|---|---|
| T1 ship 2 -> 36399 (-2197.3 2595 1.8) walk | -2202.6 2582.7 18.6 | link 4 (12374, 12379) | 12531 arrived -2200.9 2591.5 1.7 |
| T2 same, steer | same | link 4 (12568, 12573) | 12717 arrived -2200.9 2591.5 1.7 |
| T3 (-2206.1 2585.1 2) walk | same | link 4 (12759, 12764) | 12889 arrived -2209.7 2581.7 1.3 |
| T4 (-2223.4 2572.2 1.4) walk | same | link 4 (12931, 12936) | 13016 arrived -2226.6 2568.5 1.3 |
| T5 ship 1 -> 36397 (-2100.52 2691.79 1.4) walk | -2102.6 2682.6 18.3 | link 3 (13056, 13061) | 13181 arrived -2104.0 2688.2 1.2 |
| T6 open ground (-1964.9 2560.8 1.5) -> (-1949.9 2560.8 11.5) walk | same as target start | none | 13239 arrived -1954.4 2562.8 1.4 |

`results_arrived_z_lt_5 = 6`. acceptance.check: 2 passed (6 arrived, 0 timeout/blocked).

Findings: with the spec'd gate alone T3 timed out (a NORMAL path to the deck above the target, then, after the NORMAL
rule was relaxed, an INCOMPLETE path whose points were (-2203.5,2586.6,19.0) -> (-2206.1,2585.1,1.3): a 17.7 yd vertical
step the mesh draws under the deck). The gate therefore also rejects a path with a near-vertical step.
