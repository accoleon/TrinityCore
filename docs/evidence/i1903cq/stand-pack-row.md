# `Group.pull.stand_pack` (slice i1903cq)

Written by the instance controller's tick for the run's tank (`BotPullApproachOrders::StandPackRow`, from
`BotPullApproachOrders::Plan`), every 0.5 s of a chained gather's walk and the first 60 s of its stand (build 621fd63ed89 on;
run 5 has the earlier 1 s, stand-only form written from `TankHoldsSpotLocked` without the position fields; run 10 has the
current fields but was written from `TankHoldsSpotLocked`, which the stand reached in a few ticks only, so its rows are sparse).

The creatures are the run's pack and every creature holding the tank on its threat list (a summon such as Starvation Effigy
245567 is no pack creature), alive, fighting the party (`BotDungeonMgr::FightsParty`), within 60 yd of the tank.

| field | meaning |
|---|---|
| `chain` | the chain id |
| `s` | seconds from the stand's start (`Chain.StandAtMs`); negative in the walk: seconds since the chain began |
| `stand` | the stand has started |
| `fighting` | the creatures above |
| `near` | of them, within 8 yd of the tank (2D) |
| `on_tank` | of them, with the tank as victim |
| `spread_yd` | mean 2D distance to their centroid, the immobile ones (kind `i`) left out |
| `far_yd` | the farthest one's distance to the tank |
| `far` | up to five creatures beyond 8 yd, farthest first: `entry:yd:casting spell (0 none):victim (tank, a name, none):held/moving/still:motion generator type (5 chase, 0 idle):kind`, joined by `;` |
| `tank_moving`, `tank_hp_pct` | the tank's movement flag and health |
| `tank_x`, `tank_y`, `tank_o` | the tank's position and facing (radians) |
| `units` | every creature: `entry:x:y:health pct:kind`, joined by `;` |
| `step` | the stand lane's last decision: `compact` (a compaction step), `stack` (a step toward the stack point), `loose` (the pack is loose but no step this tick: the step gap, a cast, past the stand's first 25 s, or no safe spot), `hold` (compacted, the tank holds), empty (the lane does not own the tank) |
| `anchor` | the stack point's kind: `immobile`, `caster`, or empty |
| `stack_x`, `stack_y` | the stack point (0 when none) |

Kinds (`StandUnits`): `c` coming (walks to the party), `o` standing off (still for 2 s beyond 8 yd), `i` immobile (a totem,
or a kill-first creature of the guide standing still), `h` held (stunned, confused, fleeing or rooted).

The lane's own rows are `Group.pull.stand` (`result` `stack_immobile`, `stack_caster`, `stack_end`, `stack_blocked`,
`compact_none` with the refusal counts `ground`, `hazard`, `healer`, `unengaged`, `drift`), beside the ground stepper's
`ground_step` rows.

`stand.py DB RUN [--chain N] [--skip SFX,...]` reads them in the shape of `mplus-compare tank-position`, with its definitions.
