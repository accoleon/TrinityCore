# Raw windows (archived outside the tree)

| path | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-12/docs/evidence/i1763-enh/bots-events.sqlite | 74d5efd32c035ccb95d09f84f52b9431 | slice i1763enh event log (sqlite `.backup`): bot Brebroularx guid 91; solo before window t 1797137183680-1797137244176, solo after window t 1797137477625-1797137538230 (Rak'tul 248605 from `.bots summon Brebroularx 248605 1 0.01`); encounter 1 = raid finder Nek'zali kill with the fix |
| stacks/evidence-archive-2026-12-12/docs/evidence/i1763-enh/wcl-ref-events-60103-458101-470057-444995.txt | f80e3788477e5d2424eac8ebf9001ba4 | `tools/wcl-ref/wcl-ref events 3470 --difficulty raid-finder --kills 7 --ability 60103,458101,470057,444995 --limit 0`, cast and summon lines of kills YrXcwT3CxzbGtPQg#1 and 4XywCMHbAdz9fcKr#15 |

`solo-before-after.txt` is the per-spell query over the two solo windows; `encounter-1-ref.txt` / `.json` is
`tools/telemetry/telemetry i1763enh encounter 1 --ref [--json]`; `lively-totems.check` is the migration's read-back.
