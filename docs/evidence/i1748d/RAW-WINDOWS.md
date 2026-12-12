# i1748d raw windows

Archived under `stacks/evidence-archive-2026-12-11/docs/evidence/i1748d/` (not in the tree):

| file | what | md5 |
|---|---|---|
| bots-events.sqlite | the slice's event database (`sqlite3 .backup`), run_id 2 = before (bots ff65eb258189), run_id 4 = after (slice/i1748d c04dbf7276) | 4e9e140fbd331f090343d32e1fd327ed |
| Server.log.2026-12-12_00-45-36 | before boot, 16:30-16:45 PST | c37099f4cdc75a30e914d93271bcccc2 |
| Server.log.2026-12-12_01-05-09 | before boot, 16:45-17:05 PST (the 2 Winter's Shroud casts, instance 4) | 1e58c2fc300a5d0e7bf93b1158c15f09 |
| Server.log.2026-12-12_01-25-23 | before boot, 17:05-17:25 PST | bf224746063252f5d3dfa98414072a84 |
| Server.log.2026-12-12_02-00-12 | after boot (c04dbf7276), 17:32-18:00 PST | 8ac690092b6404eb2cb72411c91db3cf |

Instance ids restart at every boot: read a side's Server.log files only with its own run_id.
