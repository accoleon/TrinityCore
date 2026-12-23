# West Sanctum quests (Eversong Woods, Zygor steps 153-159)

Stage: `west_sanctum.stage` (three level-81 bots); check: `west_sanctum.check`, output `check.txt`.
Wave 1 (`wave1-events.txt`): two bots reach step 159; one stops at step 157 after a loot refusal
`out_of_interact_range` marks the only chest emptied. Wave 2 (`wave2-events.txt`, `wave2-step-times.txt`, names
suffixed B) runs the build that closes in until the bot is inside the chest's interact volume: all three reach 159.

## Spawn heights: reference z against the map's floor (`.bots floors 0 x y`)

Every point is within 0.2 yd of the terrain; none moved. All are reached by `.bots navpath` (wide search).

| entry | x | y | reference z | floor z |
|---|---|---|---|---|
| 240416 | 7717.97 | -3448.16 | 48.4538 | 48.46 |
| 242520 | 7744.7 | -3655.89 | 27.2169 | 27.22 |
| 242520 | 7754.19 | -3659.74 | 27.5986 | 27.60 |
| 242520 | 7666.31 | -3697.4 | 26.3344 | 26.34 |
| 242520 | 7757.38 | -3765.83 | 22.9605 | 22.96 |
| 242520 | 7729.08 | -3753.89 | 22.8473 | 22.85 |
| 242521 | 7729.08 | -3640.91 | 29.165 | 29.17 |
| 242521 | 7766.75 | -3659.74 | 31.4122 | 31.41 |
| 242521 | 7653.76 | -3697.4 | 28.9391 | 28.94 |
| 242521 | 7795.13 | -3721.27 | 23.4924 | 23.49 |
| 242521 | 7709.4 | -3735.19 | 24.2098 | 24.21 |
| 242604 | 7653.76 | -3640.91 | 30.1696 | 30.17 |
| 242604 | 7703.98 | -3659.74 | 31.613 | 31.61 |
| 242604 | 7703.98 | -3678.57 | 24.3399 | 24.34 |
| 242604 | 7678.87 | -3678.57 | 22.9697 | 22.97 |
| 242604 | 7816.96 | -3716.23 | 23.268 | 23.27 |
| 242604 | 7738.28 | -3775.7 | 25.0098 | 25.01 |
| 240421 | 7708.37 | -3586.31 | 37 | 37.20 |
| 526810 | 7703.98 | -3443.21 | 47.4068 | 47.41 |

## Wave 3: the close-in with a progress limit

`wave3-events.txt`: six bots staged around the chest (`chest_close_in.stage`, step 157) and three on the full path
(`west_sanctum.stage`, suffix c). All nine loot 526810, none is refused, and all nine turn in 88979. The later stop at
step 168 (quest 87392, `no_drop_source`) is outside these quests.

The waves applied the migration as `2026_12_23_16_world_west_sanctum_quest_spawns.sql`; it lands as `2026_12_23_22_world_west_sanctum_quest_spawns.sql` with the same content.
