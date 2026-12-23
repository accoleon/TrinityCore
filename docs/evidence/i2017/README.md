# Item 2017: the quest objective creatures of Chip and Shatter (86685) that had no spawn

Migration `sql/updates/world/master/2026_12_24_42_world_zulaman_twilights_blade_creatures.sql` (134 spawns, guids
99897000-99897133; faction 14, BaseAttackTime 2000 and the difficulty-0 values of the reference export). Stage file
`chip-and-shatter.stage` (two level 83 Retribution Paladins at Zygor step 137, not grouped), check file `i2017.check`,
event rows `events.tsv`, raw windows `RAW-WINDOWS.md`. Guids: Curtis 95, Ethon 96. Times UTC, 2026-12-23.

## Run

| observable | Curtis | Ethon |
|---|---|---|
| step 137 open | 16:36:02 | 16:36:02 |
| rest before the first pull (mana 11%) | 16:36:12-16:37:34 | same window |
| bar full (`objectives_done`) | 16:43:41 (459 s) | 16:43:28 (446 s) |
| step 137 done | event 3047 | event 2885 |
| 86685 turned in at 245270 | 16:43:57 (event 3131) | 16:43:37 (event 2979) |
| credits 457239 / 459177 / 459178 | 0 / 18 / 4 | 1 / 20 / 3 |
| bar (weights 2 / 4 / 7.5) | 102 | 104.5 |
| lethal blows by the bot: entry x count | 239748 x2, 239751 x14, 239753 x1, 239755 x2, 239757 x1 | 239748 x1, 239749 x1, 239750 x3, 239751 x11, 239756 x1, 239757 x2, 239758 x1 |
| deaths | 0 | 0 |
| lowest health after a hit | 97.9% | 99.1% |

A bot holds more credits than lethal blows: a creature both bots damaged credits both.

No `bot_stopped` row, no `step_timeout` or `objective_unhandled`, no `DBErrors.log` line naming the entries or guids,
and no `mechanic_skip` from the open of step 137 to the turn-in of 86685.

## After the window

- Steps 138 and 139 pass the turn-ins of 86686 and 86687, which the bots do not hold, without a stop
  (`cursor skipped`); the talk steps run and 86685 is turned in.
- The bots went on into 91001 and 86692 before their goal was set to `none`. Both quests credit an objective
  with `mechanic_skip` (objectives 463990, creature 249415, and 463991, creature 249419: no spawn). Not changed here.

## Spawn heights

No height is corrected: every exported z equals the terrain height and is a surface in `.bots floors` at that point.

Spawns with no navmesh polygon at their own x, y and height (`dev-tools/nav-links` mesh reader, stage point as origin):

| guid | nearest connected polygon |
|---|---|
| 99897003, 99897008, 99897011, 99897013, 99897019, 99897128 | within 1 yd |
| 99897124 | within 3 yd |
| 99897005 | within 6 yd |
| 99897007 | within 15 yd; its own x, y lies on a disconnected piece of 38 polygons or fewer |
| 99897009 | none within 20 yd at this height; its own x, y lies on a disconnected piece |

Both bots logged `skip_unreachable` (held by `target_layer`) on 99897014 and 99897019 from about 100 yd.

## Seen, not changed

- The reference difficulty rows carry `StaticFlags1` 0x10000000, which the change does not set.
- `unit_flags` 32768 of the export is written as NULL: the loader rejects it on a spawn.

The slice run applied the migration as `2026_12_24_23`; it was renumbered after the rebase, SQL unchanged.
