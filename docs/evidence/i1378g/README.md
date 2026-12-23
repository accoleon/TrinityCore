# The thirty Normal targets in all four zones

Data: `sql/updates/world/master/2026_12_23_01_world_prey_hunt_targets.sql`, 120 rows of `prey_hunt_target`.

## Checks

- Points: `check_points.py`, result `points.tsv` (120 points, 115 pass as the data has them, 5 moved). `drive_zones.py`
  and `../i1378a/drive_hunt.py` play the hunts; `preytargets-zones-1378.stage` and `fullharandar.stage` stage them.
- Full hunts with real progress: `Fullhara` (Harandar, 91102) and `Fullvoid` (Voidstorm, 91120), `full-hunts-lines.txt`.
- Three or more targets per zone to the turn-in: `hunt-lines.txt`. The `Chk*` hunters needed one progress event.
- Offers: `offers.py`, `offers.txt` (ten days, four different targets each).

The hunt checks ran on a build with two temporary, uncommitted changes in `PreyHuntMgr.cpp`: the offers rotated once a
minute, and hunters named `Chk*` had a maximum progress of 1. The slice was rebuilt without them afterwards.

## Estimates

- The trap of each target (no name or DB2 pairing found; paired by the theme of the names).
- The five moved points (`points.tsv`, column `corrected_estimate`). 91109 (47 yd) and 91111 (21 yd) in Harandar are
  farther than 20 yd from the retail point: no walkable spot with a path was found closer among the spots tried, and
  the terrain under the retail point is steep and lies 117 and 52 yd below it.

The final creatures other than 246510 and 246516 have no `ContentTuningID` on this branch.
