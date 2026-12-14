# Raw windows (not in the tree)

Archive: `stacks/evidence-archive-2026-12-14/docs/evidence/i1807/` (root repo runtime stacks directory).

| side | file | md5 | what |
|---|---|---|---|
| after | after/Server.log | c3230755adde2eb628d1799970b3789d | 633ef65897 boot: five raid finder Nek'zali kills (encounters 1-5) |
| after | after/Bots.log | 5a262577761155cc226673b7c35af358 | same boot |
| after | after/bots-events.sqlite | bf9e219087e8e12069840d2b21766475 | the slice's event store after the after side (encounters 1-5), `.backup` |
| before | before/Server.log | 65c7ea490c5b137ba59c267a798db883 | `2c2a5cd3e4+` boot (the fix reverted in the working copy): five kills (encounters 6-10) |
| before | before/Bots.log | 602bcab9af1a23f449a47d43cf495af4 | same boot |
| both | before/bots-events.sqlite | d1a7de2ce85ddc8a108afb8a5269b349 | the event store after both sides (encounters 1-10), `.backup`; `scripts/tank_melee.py` reads it |
