# Raw windows (not in the tree)

Archive: `stacks/evidence-archive-2026-12-14/docs/evidence/i1810/`

| file | md5 | what |
|---|---|---|
| before-tip-rejoin-boot-Server.log | ff79f19a91c18e4f85ca3fdaa685a5c1 | bots tip abf546c76e + diagnostic logs, boot that re-logged the staged raid into instance 2 of map 3004 (22 rejoins, 1 "owner not in world") |
| before-tip-diag-boot-Server.log | a9552a14b5ceffefe6be4d206c3e1498 | same build with the diagnostics at ERROR: the proc chain (equip spell 1251905 -> summon 250373) and the SetMinion lines |
| after-77fe1375e3-Server.log | 96ab6ff1cb834a905e2bb855923e9980 | the fix: 112 rejoins into the five raid finder instances, 6 dropped summons, 0 SetMinion errors, then the five Nek'zali kills (encounters 2-6) |
