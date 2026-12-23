# Hazard escapes planned for the party, and Nalorakk's Echoes placed together

Data: run 3 of the i1903no telemetry (8 keys, four at +20 and four at +24; only the +20 keys recorded an Echoing Maul) and its Server.log. No
server run was made for this set: every "after" is an offline replay or a simulation.

| question | reader | table |
|---|---|---|
| 1 to 6 (sides, covered spots, repeats, late, healer, casts) | `readers/questions.py`, `uptime.py` | `tables/questions.txt` |
| members one Rotten Ground pool moves | `readers/pools.py` | `tables/pools.txt` |
| the same abilities and swing gaps in 26968381 and 22980036 | `readers/ref_compare.py` | `tables/ref-compare.txt` |
| recorded drops, and planned from the same marks | `readers/replay.py` over `replay.cpp.txt` (`BotDropPlan.h` itself) | `tables/drops-replay*.txt` |
| the marks moved to the guide's current tank spots | `readers/guide.py` | `tables/drops-guide-spots.txt` |
| Fury of the War God on both sets of drops, through `BotChargePlan::PlanCharges` | `readers/furies.py` over `charges.cpp.txt` | `tables/drops-furies.txt` |
| drops of the logged groups | `readers/ref_drops.py`, `ref_drops_table.py` | `tables/drops-logs.txt` |
| spots the world refuses, by rounds | - | `tables/refused-spots.txt` |

What the replay cannot show: the marks, the boss's place and the tank's walk stay as recorded, so later waves do not answer to the earlier plan;
walks are straight lines; the floor comes from the navmesh (`readers/floor.py`), the server reads heights. The walk cost and the keep weight were
chosen on the same 24 casts the replay reports.
