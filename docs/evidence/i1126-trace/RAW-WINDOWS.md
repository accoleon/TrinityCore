# i1126-trace raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1126-trace/` (the slice-i1126b worldserver boot of 05:47 UTC; the log files
keep their roll names, `Bots.log` / `Server.log` are the files current at the archive):

| file | md5 |
|---|---|
| bots-events.sqlite (`sqlite3 .backup`) | 1d1832ae897fad1d4b822cc68e52f99b |
| Bots.log | 41f7b47309a88daad89362fdcad4b3de |
| Bots.log.2026-11-20_05-45-12 | c55c0332e337a634d6f1b139afc7d730 |
| Bots.log.2026-11-20_05-47-20 | c694f979b2faca4add876cb1c4cd1589 |
| Bots.log.2026-11-20_05-49-49 | a59c158ed5ddaa946d403ea21727110e |
| Bots.log.2026-11-20_06-00-03 | 0fc8be98b6ea51aa1b51cb191108a5de |
| Bots.log.2026-11-20_06-02-43 | d662b70de10a2766a0ba58973799f07e |
| Bots.log.2026-11-20_06-06-45 | 3722c1e86806f322d08c2b09803a7ec4 |
| Server.log | 2b7b592d9b3b3b4c150598b9c41569df |
| Server.log.2026-11-20_05-45-12 | a5ddad5fed1f911b865d24d6fc6b10a5 |
| Server.log.2026-11-20_05-47-20 | 3fcacafb3aee41f111fe1c768ef6d610 |
| Server.log.2026-11-20_05-49-49 | 80f6328af314dd30cd03cc9d0c8a1959 |
| Server.log.2026-11-20_06-00-03 | 8b728d6bfada510cf91ab462bf08d96b |
| Server.log.2026-11-20_06-02-43 | 3c842b2d186e0094c2a1f5990062d3ad |
| Server.log.2026-11-20_06-06-45 | 9fc2ca9f13316ad2d51d91f9b39acfcf |

Run is `run_id = 2`. Five all-bot Stockade parties (finder dungeon 12, map 34) entered at t = 1795153790047..055 (05:49:50 UTC); bots guids
74-98, level 22: tanks Ybmta-Ybmte (Brewmaster 268, Human), healers Yrsha-Yrshe (Restoration Shaman 264, Draenei), damage
Ymag{a-l,n-p} (Arcane 62). Slice conf `Bot.Debug.CombatMetrics = 1`, `Bot.Debug.SpellHits = 1` (read at startup, set before the boot).
The five runs were ended at 614 s by `.tele name <bot> Stormwind` for all 25 members (the run's end writes the combatmetrics rows).
Control party 6 (instance 8): Ybmtf (Brewmaster 268, guid 99) + Yhpala (Holy Paladin 65, guid 100) + Ymaga-c, queued after the five ended,
run ended at 242 s the same way. `python3 -I analyze.py <sqlite> 2 600` produces `analysis.txt`; `aura-reads.txt` holds the console reads.
