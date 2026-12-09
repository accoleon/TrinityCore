# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run13-health-all/`

| file | md5 | what |
|---|---|---|
| Server.health-readings.log | 0f2f6e3323ddcd0d8c819a899a0bbfe7 | code 1846b1596e (flex health + migration 2026_12_08_30), `Logger.entities.unit.health=2`, `GridUnload = 0`, `InstanceMapLoadAllGrids = 1`: the 25-warrior raid (flex-raid.stage) teleported into map 3004 at Normal (instance 1: 10 players, then one at a time to 25, then out), Heroic (instance 2: 15 players), Mythic (instance 3: 10), Raid Finder (instance 4: 10). Every spawn line and every rescale line of the four instances; compare.py reads it. |

## Files in the set

- `targets.py` -> `targets.tsv`: the retail target per (our entry, DifficultyID) from `docs/evidence/i1385/retail-health/` (Normal and Heroic: `flex-fit.tsv` `health_at_10`; Raid Finder and Mythic: the median of the fixed-size readings). Ula'tek 268956 takes 257758's readings, Vashnik 266403 takes 259181's.
- `migration.py` -> `sql/updates/world/master/2026_12_08_30_world_venomous_abyss_creature_health.sql`.
- `compare.py` -> `match-table.tsv` (entry, name, difficulty, size, retail, ours, diff_pct, the Warcraft Logs reading at that size) and `compare.out` (the per-difficulty summary).
- `flex-raid.stage`: the readings' raid. `lfr-wing.stage`: the Raid Finder wing run's 25 bots.
