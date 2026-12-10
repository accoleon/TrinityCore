# Raw windows (item 1698)

Kept outside the tree under `stacks/evidence-archive-2026-12-09/docs/evidence/i1698/`:

| file | md5 | what |
|---|---|---|
| `Server.log` | e1c373d00ce000223add76057c62d877 | the worldserver log of the first loader boot: `Applying update`, `Loaded 4 bot encounter policies`, the `.bots encounter dump` / `reload`, pull 1 (`DungeonEncounter 3470) IN_PROGRESS -> DONE`) |
| `bots-events.sqlite` | 1f72409af3e824e2707a5f2932b530ba | the bot event log after pull 1 (encounter 1) |
| `Server-final-boot.log` | a1db7a03fd1e04b894087b11a4ed572a | the worldserver log of the final binary 6a86a37400 (`Applying update "2026_12_09_28_characters_bot_encounter_guides.sql"`, `Loaded 4 bot encounter policies (23 rules, 0 dropped)`, pulls 6 and 7 closed) |
| `bots-events-final.sqlite` | 4a0224b2cd4dbd207921371cc5086cb3 | the bot event log after pull 7 (encounters 1-7; every `pull-*`, `tactic-counts-*`, `no-spot-*`, `amani-share-*` and `encounter-events-1.txt` file is read from it) |
