# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run11-altar/`

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | cd56492fc940ad0a1eba7fa2a5bd047d | `sqlite3 -readonly ... .backup` after the last pull; encounters 1-9 |
| Server.attempt1.log | 37bbf7a158e6c1ba119dabf3228a51ca | binary a8234d8d56: encounter 1 (The Coiled Altar kill 277.5 s), 2 (Ula'tek kill 399.0 s) |
| Server.attempt2.log | 3ca1d4d0be597af853ca19d2dade6982 | binary a8234d8d56: encounter 3 (The Coiled Altar kill 259.1 s), 4 (Ula'tek kill 441.2 s) |
| Server.attempt3.log | bb94066c6767cc2b8ecd158b2caeadb5 | binary a8234d8d56: encounter 5 (The Coiled Altar kill 308.0 s; Stage Two 131 s, threat hold on Manifestation of Dread); stopped during the walk to Ula'tek |
| Server.final1.log | 38d94e612d723bc09c467294f7c457ba | final binary 111b3005d1: encounter 6 (The Coiled Altar kill 259.3 s); stopped after the kill |
| Server.final2.log | 39a84908fe181c628a6b7b46fcacc102 | final binary 111b3005d1: encounter 7 (The Coiled Altar kill 262.3 s); stopped after the kill |
| Server.final3.log | 747063d0c91f3a74ce06257470be519c | final binary 111b3005d1: encounter 8 (The Coiled Altar kill 258.1 s), 9 (Ula'tek kill 537.2 s), done dungeon 3319 |

Read a pull: `tools/telemetry/telemetry stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run11-altar/bots-events.sqlite encounter <id> --wcl --offline`.

Staging deviations from run 10: this clone has no Layton, Elgar, Jesse; Kuthbert (rogue, Subtlety, `.bots gear Kuthbert provision dps mythic`, ilvl 292),
Alexios (paladin, Retribution, Elgar's gear lines) and Miccah (hunter, Marksmanship, Jesse's gear lines) stand in. Phillip is not staged
(`Bot.AutoLogin.Min = 0`, `Max = 25`, `./stack.sh party`). The raid finder seats put Korban (guid 13) in a healer seat as Discipline and Zenet in a
damage seat as Devastation (`lfg_role` spec switch); run 10 had Korban Shadow and Zenet Preservation. Item levels are 292-320 (the level-90 bots
auto-geared above the staged lines). Conjured Mana Bun 113509 x20 to Agdem, Fanley, Hrdruid, Zenet (Jayson's bags were full).
`restage.sql` was applied through `docker exec -i wow-i1385l-db mysql` with the worldserver container stopped, between attempts.
