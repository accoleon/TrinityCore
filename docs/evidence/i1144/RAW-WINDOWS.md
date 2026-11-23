# i1144 raw windows

Archived under `stacks/evidence-archive-2026-11-23/docs/evidence/i1144/` (slice-i1144):

| file | md5 |
|---|---|
| bots-events.sqlite | 3416a6bf88cb3fdeabaa4ffd426a5cd3 |

`bots-events.sqlite` is an `sqlite3 .backup` of the slice store. `run_id = 4` is binary 0ff69928ba3c (the sync on
every power-16 write, at login and on entering a map); `run_id = 3` is binary 39db155f98 (the sync without the map
hook). Three all-bot Stormwind Stockade parties (finder dungeon 12, map 34): Brewmaster Monk tank (Kbmta-c), Restoration
Shaman healer (Krsha-c), three Arcane Mages (Kmaga-i), level 22, created by `.bots create`, `.bots goal <bot> none`,
`character level <bot> 22`, `.bots spec` 268 / 264 / 62, `./stack.sh party`; slice conf Bot.AutoLogin.Min = 0,
Max = 15, Bot.Dungeon.DungeonId = 12, PartiesPerDungeon = 3, QueueWithoutPlayer = 1, Bot.Debug.SpellHits = 1.

Staged cases in run 4 (`python3 -I analyze.py <bots-events.sqlite> 4` -> `analysis.txt`):
- relog: `.bots logout Kmaga` at t 1795457535469 (saved power 2), `.bots login Kmaga`.
- map change: `.bots teleport Kmagd Stormwind` (t 1795457569320, charges 3) and `.bots teleport Kmagd 68.5 0.7 -23.7 34`.
- decay: `stage-decay.sh 40` (Kmagb / Kmagg / Kmagd to Stormwind at t 1795458131423, back next to their tank at
  1795458178405); also `.bots teleport Kmaga|Kmagb|Kmagf|Kmagi Stormwind` at 1795457999163-1795458002418.
