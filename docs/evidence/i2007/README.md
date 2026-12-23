# Item 2007: the Wayward Magister (quest 86621)

Change: `sql/updates/world/master/2026_12_24_05_world_wayward_magister.sql` (data only).

Run: `magister.stage`, two ungrouped bots (Lumenhald guid 92, Aldreth guid 95) on Zygor step 238, one wave.
Events are in `check-events.txt`; times are UTC.

| check | Lumenhald | Aldreth |
|---|---|---|
| 459174 credited at the first areatrigger, step 238 | 1300 | 1403 |
| gameobject 528310 looted for 239496; 461571 credited, step 239 | 1313, 1314 | 1413, 1414 |
| 461573 credited at step 241, reached on the bot's own flying mount | 1368 | 1486 |
| 86621 turned in to 236087; 86623 and 86624 accepted, steps 242-243 | 1378, 1381, 1386 | 1495, 1498, 1503 |

- `hop_failed` events for guids 92 and 95: 0. Each bot's only teleport is the stage file's `at` line (1255, 1262).
- Step 240 (Skymaster Sunwing 238480, unspawned) does not stop either bot.
- After the measured window both bots stop at Zygor step 244 (quest 86623, `kill_no_target`: no spawned creature
  credits its kill objective): events 1434, 1518.
- `updates` holds the row `2026_12_24_05_world_wayward_magister.sql`; `DBErrors.log` has no line naming an id the
  migration writes.
- Characters DB after `saveall`: 86621 rewarded and 86623, 86624 in the log for both.

## Floor heights (`walkprobe.txt`, `.bots walkprobe`, map 0)

| point | floor z | used for |
|---|---|---|
| (6464.88, -4491.99) | 72.08 | first areatrigger |
| (6466.92, -4484.19) | 73.56 | gameobject (equals the reference z) |
| (5783.81, -4346.06) | 92.19 | second areatrigger, 236087 |
| (5787.58, -4345.12) | 92.11 | 236100 |

The probes read terrain only at these points (no vmap or gameobject floor above it). The two quest givers'
orientations (0.2444 and 3.3859, facing each other) are estimates.

`2026_12_07_07_world_lw_quest_giver_spawns.sql` deletes and re-inserts guids 99480000-99499999: if its hash
changes, the updater re-applies it and puts the two quest givers back at their earlier position.
