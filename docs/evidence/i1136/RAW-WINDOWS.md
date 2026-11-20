# i1136 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1136/`:

| file | md5 |
|---|---|
| bots-events.sqlite | cda34b20b2e1b3b5bf055db55f027f8e |
| Bots.log | 28f028545bd0381c3ab0b6da3c6adf3c |
| Server.log | b6c11e43bfcde92ad1ffcc9b45f8b2d0 |

Run is `run_id = 3` (label `i1136-run1`, build abe6f60112c1+ = slice commits abe6f60112 + 85d81f945b: spell_evoker.cpp fixes and the
native/1468 rotation), six all-bot Stockade parties (finder dungeon 12, map 34) entered at t = 1795158591028..032 (2026-11-20 07:09:51 UTC),
0.2 s after the `reload config` that set Bot.Dungeon.QueueWithoutPlayer = 1 (DungeonId 12, PartiesPerDungeon 6). Bots (guids 79-108, level 22,
created with `.bots create`, `.character level`, `.bots spec`): tanks Qtwar 96 (Protection 73), Qtpal 97 (Protection 66), Qtdru 98 (Guardian 104),
Qtdek 99 (Blood 250), Qtmon 100 (Brewmaster 268), Qtdeh 101 (Vengeance 581); healers Qpevoa..Qpevof 102-107 (Preservation 1468, Dracthyr);
damage Qmag{a-l,n-s} 79-95 and 108 (Arcane 62). Gear: the finder role-set pass, no GM gear command.
`python3 -I analyze.py <sqlite> 3 600` produces `analysis.txt` (hall window = 600 s from each party's first map 34 entry).
Bots.log and Server.log start at the `reload config` (07:09:50 UTC) and end after the window (saveall at 07:20 UTC).
The cast samples (`cast-samples.txt`) are run 3 rows before the queue (t 1795158426634..1795158546000), from the same file.
