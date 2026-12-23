# Item 2009: the Ransacked Lab quest giver (quest 86626)

Change: `sql/updates/world/master/2026_12_24_06_world_ransacked_lab_giver.sql` (data only). Creature guid 99482494
(242143) stands at (5785.07, -4347.95, 92.23). Its previous point, (5922.8, -4324.75, 109.236), is a navmesh pocket.

The orientation 0.8453 (towards 236100 at 5787.58, -4345.12) is an estimate. The floor z is the `walkprobe.txt`
reading; the probes read terrain only there (no vmap or gameobject floor above it).

Run: `ransacked_lab.stage`, two ungrouped bots (Lumenhald guid 92 on Zygor step 242, Aldreth guid 95 on step 272),
one wave. Events are in `check-events.txt`; times are UTC.

| check | events |
|---|---|
| Aldreth walks to (5785.07, -4347.95) and accepts 86626 from 242143 at step 272 | 1356, 1567, 1571 (15:30:56 to 15:31:27) |
| Lumenhald accepts 86623 from 236087 (step 242), then 86624 from 236100 (step 243) | 1365, 1479, 1481, 1486 (15:30:56 to 15:31:18) |
| no `hop_failed` or `off_island` event for guid 92 or 95 from event 1307 on | count 0 |
| teleports: only the stage file's `at` line | 1307, 1337 |

- `db-reads.txt`: the `updates` row, the creature row, and the three quests in the log after `saveall`.
- `DBErrors.log` has no line naming 99482494 or 242143.
- After the accepts Lumenhald stops at Zygor step 244 (`kill_no_target`, event 1528): the kill objective has no
  spawned creature.
