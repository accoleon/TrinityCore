# `Group.pull.stand_pack` (slice i1903cq)

Written by the run's tank (`BotDungeonMgr::StandPackRow`, BotDungeonMgrTankSpot.cpp) from `TankHoldsSpotLocked`, every
0.5 s of a chained gather's walk and the first 60 s of its stand (build 84846211e89; run 5 has the earlier 1 s, stand-only
form without the last five fields).

| field | meaning |
|---|---|
| `chain` | the chain id |
| `s` | seconds from the stand's start (`Chain.StandAtMs`); negative in the walk: seconds since the chain began |
| `stand` | the stand has started |
| `fighting` | living creatures of the run's pack fighting the party |
| `near` | of them, within 8 yd of the tank (2D) |
| `on_tank` | of them, with the tank as victim |
| `spread_yd` | mean 2D distance of the fighting creatures to their centroid |
| `far_yd` | the farthest one's distance to the tank |
| `far` | up to five creatures beyond 8 yd, farthest first, `entry:yd:casting spell (0 none):victim (tank, a name, none):held/moving/still` joined by `;` |
| `tank_moving`, `tank_hp_pct` | the tank's movement flag and health |
| `tank_x`, `tank_y`, `tank_o` | the tank's position and facing (radians) |
| `units` | every fighting creature: `entry:x:y:health pct`, joined by `;` |
