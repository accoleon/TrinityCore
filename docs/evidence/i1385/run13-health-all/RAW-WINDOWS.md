# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run13-health-all/`

| file | md5 | what |
|---|---|---|
| Server.health-readings.log | 0f2f6e3323ddcd0d8c819a899a0bbfe7 | code 1846b1596e (flex health + migration 2026_12_08_30), `Logger.entities.unit.health=2`, `GridUnload = 0`, `InstanceMapLoadAllGrids = 1`: the 25-warrior raid (flex-raid.stage) teleported into map 3004 at Normal (instance 1: 10 players, then one at a time to 25, then out), Heroic (instance 2: 15 players), Mythic (instance 3: 10), Raid Finder (instance 4: 10). Every spawn line and every rescale line of the four instances; compare.py reads it. |
| Server.lfr-wing.log | c24b724b3dd3be5ebcf52462f9474cce | code 3ee76ab19b (adds the player-summon exemption), grid preload off again, `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`: set A (lfr-wing.stage) finder raid instance 1, Nek'zali wipes (pulls 1-3); set B (lfr-wing-b.stage) finder raid instance 2, Nek'zali kill 5:33 (pull 4), The Twin Fangs kill 7:14 (pull 5). |
| bots-events.lfr-wing.sqlite | 70b177b8a6e79f7a3e9f1f93b39d1962 | `sqlite3 -readonly ... .backup` after pull 5 (pulls 1-5; telemetry's encounter reports). |

## Files in the set

- `targets.py` -> `targets.tsv`: the retail target per (our entry, DifficultyID) from `docs/evidence/i1385/retail-health/` (Normal and Heroic: `flex-fit.tsv` `health_at_10`; Raid Finder and Mythic: the median of the fixed-size readings). Ula'tek 268956 takes 257758's readings, Vashnik 266403 takes 259181's.
- `migration.py` -> `sql/updates/world/master/2026_12_08_30_world_venomous_abyss_creature_health.sql`.
- `compare.py` -> `match-table.tsv` (entry, name, difficulty, size, retail, ours, diff_pct, the Warcraft Logs reading at that size) and `compare.out` (the per-difficulty summary).
- `flex-raid.stage`: the readings' raid. `lfr-wing.stage` (set A) and `lfr-wing-b.stage` (set B): the Raid Finder wing runs' 25 bots each.
- `lfr-encounters.txt`, `lfr-encounter-<n>.txt` / `.json`: telemetry's encounter list and per-pull reports (`--wcl`, `--json`) of the wing 1 (The Soulcoilers, LFGDungeons 3316) runs.
- `acceptance.check` -> `acceptance.out`: the migration's updates row and rows, the binary, the wing 1 kills, no Raid Finder creature on the group-size factor.
