# Item 958: vertical arrival (slice-i958, bot Halsey, goal none, map 654)
Final build: commits on slice/slice-i958. Rows from `events.txt` (`events.sh`), events ids 11154-12086. The branch logs no
`[nav_link] ... hops link` line, so a hop is the events row `navlink cross` (link N).

| test | start | hop | result row (id / outcome / x,y,z) |
|---|---|---|---|
| T1 ship 2 -> 36399 (-2197.3 2595 1.8) walk | -2202.6 2582.7 18.6 | link 4 (11156, 11166) | 11303 arrived -2200.9 2591.5 1.7 |
| T2 same, steer | same | link 4 (11375, 11385) | 11503 arrived -2200.9 2591.5 1.7 |
| T3 (-2206.1 2585.1 2) walk | same | link 4 (11567, 11572) | 11689 arrived -2209.7 2581.7 1.3 |
| T4 (-2223.4 2572.2 1.4) walk | same | link 4 (11752, 11757) | 11834 arrived -2226.7 2568.4 1.3 |
| T5 ship 1 -> 36397 (-2100.52 2691.79 1.4) walk | -2102.6 2682.6 18.3 | link 3 (11902, 11906) | 12022 arrived -2103.9 2688.2 1.2 |
| T6 open ground (-1964.9 2560.8 1.5) -> (-1949.9 2560.8 11.5) walk | same as target start | none | 12086 arrived -1954.5 2562.8 1.4 |

`results_arrived_z_lt_5 = 6`. acceptance.check: 2 passed (6 arrived, 0 timeout/blocked).

Findings: with the spec'd gate alone T3 timed out (a NORMAL path to the deck above the target, then, after the NORMAL
rule was relaxed, an INCOMPLETE path whose points were (-2203.5,2586.6,19.0) -> (-2206.1,2585.1,1.3): a 17.7 yd vertical
step the mesh draws under the deck). The gate therefore also rejects a path with a near-vertical step.
