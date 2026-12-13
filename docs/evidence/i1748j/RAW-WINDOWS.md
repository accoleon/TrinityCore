# Raw windows of the i1748j set

Archived under `stacks/evidence-archive-2026-12-12/docs/evidence/i1748j/` (not in the tree). Slice i1748j, binary
2a37bcd224 (the `bots` tip), one boot; the five pulls are encounters 1-5 of the archived database.

| file | md5 |
|---|---|
| Server.log | 8e4e80f4594adca84e7e95eff8ced27d |
| server-3497-lines.log (the `[3497 t=.. iN]` lines of that Server.log) | a7bce6d36a89639ddb6293aa1d8e003f |
| bots-events.sqlite (`VACUUM INTO`) | b07c17add0aea06235504100de4ef97f |

`scripts/kicks.py <bots-events.sqlite> <Server.log> --encounters 1,2,3,4,5 --json kicks.json` writes `kicks.txt/json`.
