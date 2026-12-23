# Item 1992: the Lightbloom quest objective creatures that had no spawn

Migration `sql/updates/world/master/2026_12_23_96_world_eversong_lightbloom_creatures.sql` (98 spawns, guids
99881000-99881097; faction, BaseAttackTime and difficulty values of the reference export). Stage file
`lightbloom.stage` (two level 81 Retribution Paladins at Zygor step 217, not grouped), check file `i1992.check`,
event rows `events.tsv`, raw windows `RAW-WINDOWS.md`. Guids: Jacob 95, Eric 96. Times UTC, 2026-12-23.

## Run

| observable | Jacob | Eric |
|---|---|---|
| step 217 open | 13:35:01 | 13:35:01 |
| rest before the first pull (mana 10%, no water) | 13:35:11-13:36:33 | same window |
| objectives done, step 217 closed | 13:37:32 (151 s) | 13:37:16 (135 s) |
| 86743 turned in at 236903 | 13:37:34 (153 s after open) | 13:37:51 (170 s) |
| credited kills: 240644 / 237402 / 237414 / 237408 / 237395 / 246523 | 1 / 2 / 3 / 3 / 2 / 5 | 0 / 4 / 3 / 4 / 1 / 5 |
| progress bar (weights 15/8/8/2/2/8) | 105 of 100 | 106 of 100 |
| deaths | 0 | 0 |
| lowest health seen in the events | 97% | 99% |

No `mechanic_skip`, `step_timeout`, `objective_unhandled` or `bot_stopped` row; no `DBErrors.log` line naming the
entries or guids.

## Spawn heights

The reference heights equal the terrain grid height (`.bots floors`) except as below; every point has a navmesh
polygon connected to the stage point (`dev-tools/nav-links` mesh reader), so no spawn is dropped.

| guids | entry | exported z -> used z |
|---|---|---|
| 99881014-99881032 (19) | 237402 | terrain + 10 (hover height) -> terrain |
| 99881079 | 246523 | 37.52 (under a structure floor) -> 43.6 |

`unit_flags` 32768 of the export is written as NULL: the loader rejects it on a spawn.

## Seen, not changed

- The reference difficulty rows carry static flags (the hover flag `0x20000000` on 237402 among them) that the
  change does not set, so 237402 walks here.
- After the turn-in, the talk step of quest 86744 logs `talk_target_unusable` (`no_gossip_flag`) on 236903.
