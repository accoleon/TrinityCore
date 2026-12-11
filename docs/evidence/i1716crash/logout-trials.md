# Logout trials (Nek'zali raid finder roster, stage/nekzali.stage = docs/reference/wcl/3470-raid-finder-nekzali.stage without the raid line, defaults goal raiding)

Slice config: Bot.Raid.Enabled = 1, Bot.Raid.DungeonId = "3316", Bot.Raid.PartiesPerWing = 1,
Bot.Stage.SkipFinderItemLevel = 1, Bot.Debug.CombatMetrics = 1, Bot.Debug.SpellHits = 1.
Each roster in a fresh boot (`./dev-loop.sh --stack i1716crash --sql` between rosters).

| roster | binary | sequence (times PST) | result |
|---|---|---|---|
| a | bots 425b5e4fad (unfixed) | boss fight t=254 s: `bots logout Dunoubrela` (Discipline priest), crash inside the following 60 s hold | SIGSEGV 17:22:41, core 2688750, backtrace-repro.txt (same frames as the original crash) |
| b | 52e9819acb (fix) | `bots logout Dunoubrelb` at 17:31:50 mid-pull, 90 s soak, then the other 24 logged out, 60 s soak | worldserver up throughout; telemetry encounter 1: 41635 from Dunoubrelb on 24 players, 103 applications |
| c | 52e9819acb (fix) | whole roster logged out in stage order (priest 6th) at 17:40:17, in combat in the wing, 60 s soak | worldserver up throughout (no encounter row: the boss was not engaged) |
| d | 52e9819acb (fix) | boss engaged + 40 s: `bots logout Dunoubreld` at 17:46:09, 90 s soak, then the other 24, 60 s soak | worldserver up throughout; telemetry encounter 3: 41635 from Dunoubreld on 14 players, 26 applications |
