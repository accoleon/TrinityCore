# Engorged Silk Wyrm spawns (quest 91388)

World SQL: `sql/updates/world/master/2026_12_23_15_world_engorged_silk_wyrm_spawns.sql`.

Stage: `wyrms.stage` (three level 81 bots at Zygor step 141, quest held, goal questing).
Check: `silk-wyrm.check`, output `silk-wyrm.check.txt` (second wave, 8 pass). Guide events: `quest-events.tsv` (UTC).
Raw logs and telemetry: `RAW-WINDOWS.md`.

## First wave: the giver at the terrain height

| bot | step 141 open | first 464497 credit | 464497 8/8 | turned in (creature 250888) |
|---|---|---|---|---|
| Wyrmcor (hunter) | 08:37:06 | 08:37:14 | 08:41:37 | 08:41:41 |
| Wyrmbel (mage) | 08:37:06 | 08:37:37 | 08:43:48 | 08:43:53 |
| Wyrmada (paladin) | 08:37:06 | 08:39:20 | 08:44:51 | not turned in: route stop `hop_failed` 08:46:28 |

No bot death, no `skip_unreachable`, no `objective_no_credit`. One `fight_end` with result `evade`
(Wyrmbel 08:43:48, at the last credit). Walk legs toward the spawns are all judged `ok`; their destination z is
within 0.7 yd of the spawn z (within 0.42 yd for destinations inside 1.5 yd of the spawn point).

## Spawn points moved from the documented points

| guid | documented x, y | spawned x, y, z | reason |
|---|---|---|---|
| 99856003 | 7917.40 -4224.62 | 7919.40 -4224.62 31.86 | no navmesh polygon at the documented point |
| 99856006 | 7929.95 -4262.27 | 7934.95 -4259.27 29.75 | the quest giver stands on the documented point |

## The failed turn-in

The quest giver spawn (guid 99482760, from `2026_12_07_07_world_lw_quest_giver_spawns.sql`) is at z 29.14,
the terrain height. The only navmesh polygon at its x, y is a floor at z 33.15. Wyrmada came from the north
(last credit at 7928.9 -4231.5), the walk ended on that floor at z 33.11, 3.97 yd above the destination; the
ground check refused the last leg (`below_ground`) and the hop closed `hop_failed` after 97 s. Wyrmcor and
Wyrmbel came from the east and finished the talk step on the way up (z 31.3 - 31.6). The migration therefore
raises the giver to that floor (z 33.15); the client's quest POI for the turn-in is at z 34.

## Second wave: the giver on the floor

`wyrms.stage` with `--suffix b`, and `giver-north.stage`: three bots north of the giver, at the approach that
failed, with the objective filled by the stage so that only the turn-in is tested. Same build, one wave.

| bot | staged | 464497 8/8 | turned in | bot z at the turn-in |
|---|---|---|---|---|
| Giverada | 08:53:36 | staged | 08:53:40 | 32.89 |
| Giverbel | 08:53:36 | staged | 08:53:43 | 32.39 |
| Givercor | 08:53:36 | staged | 08:53:40 | 32.92 |
| Wyrmbelb | 08:53:44 | 08:58:23 | 08:58:27 | 33.15 |
| Wyrmcorb | 08:53:44 | 08:58:23 | 08:58:28 | 33.11 |
| Wyrmadab | 08:53:44 | 09:00:30 | 09:00:36 | 33.11 |

No `hop_failed` and no `below_ground`. Two `fight_end` events with result `evade` (Wyrmbelb).

## Difference from retail

The item comes from killing the wyrm. In the Zygor guide the weakened wyrm turns friendly and is clicked; that
step is not scripted.
