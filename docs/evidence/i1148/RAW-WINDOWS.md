# i1148 raw windows

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1148/`:

| file | md5 |
|---|---|
| bots-events.sqlite | 4b32f3180e0a50eb999f4685e88e98a7 |
| Server.log | 9bbea79bc2af57f7c10d88ef8aad7f73 |
| Server.log.prev | a3381360a58c7078d527b10317020443 |
| Bots.log.prev | 35036c528036ad2a1f43fef28db9af4f |
| end-samples.txt | 4dabd0c458c85ed777c7e79c344bc67d |
| Server-boot.log | faf2d6bba083ee4930f161f34da1b553 |

run_id = 2. Two all-bot Stockade parties entered map 34 at t = 1795230201684 (Zitkbrewa's party) and 1795230211686 (Zitkmista's party).
Zitkbrewa and Zitkmista are the two Brewmasters (guid order seats the first two monks as tanks; Zitkbrewb and Zitkmistb are the Mistweavers).
`python3 -I analyze.py bots-events.sqlite 2 600 --pool Zitkbrewa:486.44:1795230795684 --pool Zitkmista:582.12:1795230799297` produces
`analysis.txt` (`--acceptance`: `acceptance.out`). Check 1 fails there only because the parties were still running (no Combat.metrics rows).
Server-boot.log (the slice's Server.log.2026-11-21_03-01-28, the boot of rev 1c1ed2f7dd5f) holds `Applying update "2026_11_20_04_world_monk_stagger_i1148.sql"` and
`Loaded 142 spell custom attributes from DB` (141 on the boot before the update).
