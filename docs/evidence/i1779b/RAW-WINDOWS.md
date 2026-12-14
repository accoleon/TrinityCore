# Raw windows (not in the tree)

Archive: `stacks/evidence-archive-2026-12-14/docs/evidence/i1779b/` (root repo runtime stacks directory).

| side | file | md5 | what |
|---|---|---|---|
| before | before/Server.log | aab20571eba1ef4e9f3740aaeb24b665 | bots tip e0744adb08 boot: five raid finder Nek'zali kills (encounters 1-5) |
| before | before/Bots.log | dad70f1d17fd285972fd127c83cc4824 | same boot |
| after | after/Server.log | ec873a9caa4bb2b3270796bb6407b43c | c438bf9ab8 boot: five kills (encounters 6-10) |
| after | after/Bots.log | 7f405cdc29fc1957951415d14a5ff6cd | same boot (current file; earlier rotations stay in the slice's logs) |
| both | after/bots-events.sqlite | bbb118640a16488f54d6509086bdeb84 | the slice's event store (encounters 1-10), `.backup` after the after side; `analysis.txt` reads it |
