# i1126 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1126/`:

| file | md5 |
|---|---|
| bots-events.sqlite | 550cbc0520afb7792a0521bcd3fc8cd7 |
| Bots.log | 227a23956612d74ba5aaf30b24415feb |
| Server.log | 8f9c67013f85d3ab4670f435e7d2dd14 |

Run is `run_id = 2` (label `i1126-run1`), seven all-bot Stockade parties (finder dungeon 12, map 34), all entered at t = 1795152199728..740
(2026-11-20 05:23:19 UTC, 62 s after the `reload config` that set QueueWithoutPlayer = 1). Bots (guids 84-118, level 22): tanks Zbmta-Zbmtg (Brewmaster 268),
healers Zhpala (Holy Paladin 65), Zhpria (Holy Priest 257), Zdpria (Discipline 256), Zmwmka (Mistweaver 270), Zpevoa (Preservation Evoker 1468, Dracthyr),
Zrdrua (Restoration Druid 105), Zrsha (Restoration Shaman 264), damage Zmag{a-l,n-v} (Arcane 62). Gear: the finder role-set pass (item 1123), no GM gear command.
`python3 -I analyze.py <sqlite> 2 600` produces `analysis.txt`. Bots.log and Server.log are the files current at 05:34 PDT (from the reload that rolled them).
