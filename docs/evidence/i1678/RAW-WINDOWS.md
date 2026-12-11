# Raw windows (not in the tree)

| file | path | md5 |
|---|---|---|
| worldserver Server.log of the slice boot that holds all three pulls (temporary `TRACE1678` lines with backtraces) | `stacks/evidence-archive-2026-12-11/docs/evidence/i1678/Server.log` | fd3cc01b2aec74306f79dfba04ce0d34 |
| bot event database of the same boot (`.bots cast` and `tank_swap` taunt times) | `stacks/evidence-archive-2026-12-11/docs/evidence/i1678/bots-events.sqlite` | bf3949c1e0aa2a6aec43581bd7f85e00 |

`server-log-barrage-lines.txt` is the grep of that Server.log (`<line>:<text>`): every 1284103 start, `TRACE1678`
cancel/finish, echo, the script's own "failed or was interrupted" line, stage changes, Essence Rend casts and the encounter closes.
