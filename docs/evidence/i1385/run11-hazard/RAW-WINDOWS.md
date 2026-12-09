# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run11-hazard/`

| file | md5 | what |
|---|---|---|
| Server.attempt1.log | cf89fbf6183f86d9a220bfd6d058314e | code c4f749f6d5: pulls 1 (The Coiled Altar 290.3 s) and 2 (Ula'tek 283.5 s) |
| Server.attempt2.log | f13ba91999da69b1be1383511dd40cd0 | code 6236f198f4 (c4f749f6d5 plus evidence files only): pulls 3 (The Coiled Altar 289.7 s) and 4 (Ula'tek 288.4 s); the file holds this boot only |
| bots-events.attempt1.sqlite | 3da1a80cbd6446280c7ce3d4bf1513b6 | `sqlite3 -readonly ... .backup` after attempt 1 (pulls 1-2) |
| bots-events.attempt2.sqlite | 157a2c432218864cd7bea261fa48a08c | the same after attempt 2 (pulls 1-4) |

Staging deviations: run 10's set; guid 91 and 92 (run 10's Curtis, Yani) are Carl (Retribution) and Dyrius (Marksmanship)
in this clone (`gear-staging.lines` names them). Waylen had no gear lines in run 10's list and the raid finder refused
him as item-level locked: `.bots gear Waylen provision mythic` (gear-provision.out), as run 10 did. 64 `.bots give`
lines failed with inventory result 40 on the first pass and equipped on the retry (gear-retry.lines/out); Agdem's slot 16
item stays unequipped (inventory result 20). Before attempt 2 `./stack.sh up` started the worldserver for ~20 s on the
restaged DB before `./dev-loop.sh --stack i1385n --force` rebuilt the evidence commit and restarted it.
