# item 2100: Demon Detainment turn-in rows, The Underking Comes talk row

Tree: `bots_2_data_guide_step_corrections.sql`. Stack i2100, `turnin.stage` (two level 30 Shadow Priests, `gear provision dps`, ilvl 14.9),
guide `RestedXP Midnight\bd) Highmountain Speedrun Midnight 1 (A) 2`. No GM credit after staging. Times are UTC, 2026-12-24.

| bot | quest | result |
|---|---|---|
| Jalewalk | 42104 | accepted 02:53:01 from 97662; ten `talk` credits 02:53:17 - 02:54:51, one per 10 s, all on one Rivermane Tauren (`...-100520-000000038F`); turned in to 93805 02:54:59 |
| Demdet | 39774 | accepted 02:53:01 from 97846; kill credits 02:54:45 (97746), 02:59:07 (97747), 03:00:24 (97156); turned in to 97846 03:03:00 by the new row (step_order 77) |

Demdet died four times (three to Mucksnout Collector 97103, one to Mucksnout Aggressor 97661) and revived each time.
Outside the window Jalewalk's step_order 115 (quest 38909, `cast` of spell 3365) failed at 03:03:03 with `cast_step_failed`, result 13.

- `events.psv`: the telemetry rows of both bots for the two quests (`payload` as stored).
- `end-state.txt`: rewarded quests and `character_bot_route` rows.
- `state.sql` -> `before.txt`, `after.txt`: the rows on the slice before and after the updater applied the file.
- `twice.sql` -> `twice.txt`: the file run twice on a scratch database holding copies of the three tables it writes, and the two
  guides with their own turn-in row compared with `characters` before the change.
- `RAW-WINDOWS.md`: telemetry database and `Bots.log`.
