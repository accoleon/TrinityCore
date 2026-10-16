# Item 487 - stuck-at-level / step-dwell detection

## Schema
- `bot_level_history(guid, level, played_s, reached_at, name)` PK(guid,level). Level-ups REPLACE; the first observation per session INSERT IGNOREs a seed (restart keeps the stored row).
- `character_bot_route.step_played_s` int unsigned - played seconds when the cursor entered the step.
- Migration: sql/updates/characters/master/2026_10_16_01_characters_bot_stuck_detection.sql

## Code
- `BotQuestMgr::TrackProgress` (called from UpdateBot after EnsureStarted, 5 s throttle) detects level/step change by comparing State fields (covers Advance, rewinds, guide transitions without touching each site), writes level rows, WARNs once per crossing (latches reset on level/step change), publishes a `StuckInfo` snapshot under `_stuckMutex`.
- `.bots stuck [all]` (BotCommands.cpp) reads only snapshots (fresh < 60 s; offline/non-Quest/parked/max-level bots drop out: `ForgetProgress`).
- Cursor: BotMgr::SaveBotRoute(.., stepPlayedS), LoadBotRoute reads it; 0 keeps the stored value while the cursor has not moved.
- Config: `Bot.Problems.LevelStallMinutes` (60) / `StepDwellMinutes` (20) in configs/bots.d/bots.conf (slice copy has 3/2 for the test; orchestrator ports the keys with defaults 60/20 to the root conf).
- Turn-ins since level: omitted (no counter exists); WARN line omits it.

## Offline query
```sql
SELECT c.name, c.level, (c.totaltime - h.played_s) DIV 60 AS min_at_level
FROM characters c JOIN bot_level_history h ON h.guid=c.guid AND h.level=c.level
WHERE c.level < 80 AND c.totaltime - h.played_s > 3600 ORDER BY min_at_level DESC;
```

## Results (slice, limits 3/2 min, 5 bots)
1. `SELECT COUNT(*) FROM bot_level_history` -> 5
2. `.character level Trailbot 41` -> `SELECT level FROM bot_level_history WHERE name='Trailbot' ORDER BY level DESC LIMIT 1` -> 41
3. `.bots stuck` -> `Stuck bots (level>3 min step>2 min): 5 flagged` + `[stuck] Trailbot level 40, 6 min at level, guide Leveling Guides\Classic (1-70)\Kalimdor\Feralas (15-70) step 4, step dwell 6 min` ...
4. Bots.log: 11 `[stuck]` lines = 5 level + 6 step, one per bot per crossing (Hadrian's step changed 199 -> Felwood step 1, so a second step line).
5. `character_bot_route WHERE step_played_s>0` -> 5 rows (e.g. guid 7 step 559 step_played_s 1649241). Restart: Furybot step dwell 7 min before -> 9 min after (not reset).
6. check clean; 0 DBErrors lines matching the new tables; no crash in Server.log (the two "crash" hits are spell-script names).
