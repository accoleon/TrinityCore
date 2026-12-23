# Eversong Woods smuggler chain (87393, 87395, 87396, 87397, 87398)

Slice `i1985`, level 81 Retribution Paladins staged with `chain.stage` (four bots, one wave) and `diver.stage`
(the dive stretch alone on a fresh bot). No GM quest credit and no kill by command. Times are UTC.

## Results

| bot (guid) | stretch staged | quest | staged | turned in |
|---|---|---|---|---|
| Wsailor (95) | step 195 | 87393 | 12:46:16 | 12:48:44 (then walked the whole chain: 87398 at 12:58:27) |
| Wnaga (97) | step 200 | 87397, 87396 | 12:46:16 | 12:48:11 |
| Wcaptain (98) | step 203 | 87398 | 12:46:16 | 12:46:39 |
| Wdiverthree (100) | step 197, final build | 87395 | 12:56:16 | 12:58:25 |

The rows for guids 95, 97 and 98 ran on the build with the world data only; neither fix below is on their stretches
(95 reached the dive stretch later, across both fixes).

`credits.txt` holds every credit line with its event id; `check.txt` the database assertions. No bot died.

## Defects found by the run and fixed

- The quest elixir (water breathing and swim speed) on the guide's `use` row was taken for the source of the
  objective item and drunk every ten seconds at the row's point, without any hunt
  (`objective_no_credit`, events 2879, 3059).
- The kill row took the item from droppers only: with all of them dead it waited for their respawn although
  the chests lay beside (events 4569, 4576, 4690).

## Seen, not changed

- The chest (520354) has `Data3` (consumable) 0 and `chestRestockTime` 1: one bot loots the same spawn several
  times (Wdiverthree, spawn guid 17, events 7240, 7249, 7264).
- `DBErrors.log` notes that spell 1258855 is a kill-credit spell for 253377; the areatrigger rows use action 33
  and load.
- Terrain under spawns was compared with the `.map` heights: the estimated points are within 1 yd. The captain
  stands on the ship deck (the sea bed is 40 yd below) and was killed there.
