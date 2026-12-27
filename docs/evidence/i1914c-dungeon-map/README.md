# Processor time of a dungeon map (item 1914)

Base 1f72efd8ec3, final candidate 31ae06d43dc. Each set: 14 parties at +21 of `log-22980036`, first two gathers, 250 s, `MapUpdate.Threads = 8`, `Bot.Perf.Enable = 1` (`set.stage`).
Both builds have frame pointers (the release build has none), so a preloaded sampler (`tools/sampler.c`, 2 ms of each thread's processor time) can read stacks.

## Sets

| set | build | interval | updates a second and map | processors of the dungeon maps | without bot code |
|---|---|---|---|---|---|
| base1 | base | 10 | 95.9 | 2.585 | 1.567 |
| p1-base | base | 10 | 75.8 (beside p1-cand, host load 64) | 2.564 | 1.610 |
| p1-cand | first six commits | 10 | 80.5 (beside p1-base) | 2.406 | 1.432 |
| c2 | final | 10 | 96.8 | 2.121 | 1.176 |
| b50 | base | 50 | 19.5 | 1.229 | 0.781 |
| cnt | counting build | 50 | - | - | - |

base1 against c2 is the pair at the same update rate: -18.0 % in total, -24.9 % without `BotAI::UpdateAI`; a second and an update alike. The goal of 40 % is not reached.
The sets did not play at the same time, except p1-base with p1-cand. Tables: `persec-*.txt`, `profile-*.txt`, `behave-*.txt`, `per-update.txt`.

## Where the time is (processors: share of `InstanceMap::Update` times the total)

| part | base1 | c2 | why the rest stays |
|---|---|---|---|
| `BotAI::UpdateAI` | 1.02 | 0.95 | item 1916 |
| creatures | 0.61 | 0.33 | fighting, walking and scripted ones need every update |
| players without bot code | 0.45 | 0.42 | mostly timers of auras (`Unit::_UpdateSpells` is a walk over each owned aura) |
| `BotInstanceController::Update` | 0.22 | 0.21 | bot code |
| walk over the cells | 0.06 | 0.11 | now holds the decision whether a creature is due |
| `Map::Update` itself | 0.07 | 0.02 | |
| relocation notifies | 0.06 | 0.06 | |

`BotAI::UpdateAI` and `BotInstanceController` are 47.5 % of the base: 40 % less in total would need 76 % less of everything else.

## Distance

- Creatures not yet fought, by their spawn point to the nearest player (`reach.txt`, p1-cand, all of the dungeon): 17 of 301 within 40 yd, 40 within 80, 55 within 100, 110 within 170.
- Visited in an update (`rules-in-one-set.txt`, counting build): 150; 24 within 40 yd, 46 within 80, 58 within 100. Of the 104 further than 80 yd, 30 still get every update (script, walking, events, ...).
- Line of sight: 38 of the 46 within 80 yd see the nearest player, 0.2 are more than 15 yd above or below. Walls would hold back at most 8 creatures, which mostly need every update or are idle and already held
  to 50 ms, at the cost of a ray each. Not worth it.
- `cnt` ran one rule per instance: every update, distance only, distance and idle period. At an interval of 50 ms: 67.7, 69.3 and 66.4 ms a second, no saving beyond the spread of the keys (62 to 75).
  The set was meant for 10 ms; its slice was set to 50. **The saving of the distance rule alone at 10 ms is not measured.**
- Patrols walk in every update, at any distance. At the same second of the key their position differs from rule 0 by 0.0 yd median, 1.1 at 90 %, 5.0 at most; rule 0 against itself 0.0, 1.0, 3.6.

## Interval 50

The base at 50 ms uses 52 % less than p1-base. The first creature is woken 0.6 s later (p < 0.001), the median creature 9.6 s later (p 0.007), damage done is 3.4 % lower (p 0.028). The final candidate at 50 ms was not run.

## Not proved

- The saving of each commit alone. `BotEncounter::ActivePolicy` did not get cheaper (2.24 % and 2.60 % of the map).
- Respawn, regeneration and random movement of an idle pack on a server. By the code: respawns are the map's, a creature that regenerates gets every update, held time is handed over whole (`tests/game/SimulationReach.cpp`).
- A raid, a world boss, an open-world map; the distance rule is for dungeon maps only.
