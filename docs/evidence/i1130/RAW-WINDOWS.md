# i1130 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1130/`:

| file | md5 |
|---|---|
| bots-events.sqlite | 6492dbc3a767edcffba01729420f09fc |
| Bots.log | f92649b324fe8f951b7a12b192bb3627 |
| Server.log | c6c77e9faba710c8e638193daa023c30 |

Run is `run_id = 2` (label `i1130-run1`), six all-bot Stockade parties (finder dungeon 12, map 34) entered at
t = 1795141560866 (2026-11-20 02:26:00 UTC): tank Ktwar (Protection 73) / Ktpal (Protection 66) / Ktdru (Guardian 104) /
Ktdek (Blood 250) / Ktmon (Brewmaster 268) / Ktdeh (Vengeance 581), healer Krdrua..Krdruf (Restoration 105), damage
Kdhun{a-f} (Beast Mastery 253), Kdmag{a-f} (Arcane 62), Kdrog{a-f} (Subtlety 261), all level 22.
`python3 -I analyze.py <sqlite> 2 600` produces `analysis.txt` (hall window = 600 s from each party's first map 34 entry).
Bots.log and Server.log start at the `reload config` that turned the all-bot queue on (02:26:00 UTC).
