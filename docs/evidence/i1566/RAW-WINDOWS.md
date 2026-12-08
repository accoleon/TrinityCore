# Item 1566 raw windows

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i1566/` (paths relative to the root repo).

| file | md5 | what |
|---|---|---|
| `Server.kill.log` | d81a0f82c018b6e6c8baae5e06d951fd | the evidence boot (ba745ef0bac7): raid finder group for 3316 formed (line 35722), encounter 1 opened (39487) and closed kill after 169.9 s (44948), Nek'zali IN_PROGRESS -> DONE (39488 / 44980) |
| `bots-events.kill.sqlite` | c7e68f202928ee48feed827227555fae | that boot's bot event log (schema v5); `encounter` id 1 is the kill; `acceptance.sql` here reads it (`acceptance.out`), `encounter-tables.sql` is its dump |

The encounter's Server.log lines, verbatim:

```
INFO LFG group Party-0-000000000001 made for dungeon 3316 (The Soulcoilers): 25 members, raid yes, raid difficulty 17, dungeon difficulty 1, 25 to teleport.
INFO BotEncounterReport: encounter 1 'Nek'zali the Soulcoiler' (DungeonEncounter 3470) map 3004 instance 1 difficulty 17 opened: 25 players, lfg dungeon 3316
INFO The Venomous Abyss: encounter 0 (DungeonEncounter 3470) NOT_STARTED -> IN_PROGRESS
INFO BotEncounterReport: encounter 1 'Nek'zali the Soulcoiler' (DungeonEncounter 3470) map 3004 instance 1 difficulty 17 closed kill after 169.9 s: 25 players, 691 spell rows, 12 targets, 0 deaths; hooks 29981 calls, mean 1346 ns
INFO The Venomous Abyss: encounter 0 (DungeonEncounter 3470) IN_PROGRESS -> DONE
```
