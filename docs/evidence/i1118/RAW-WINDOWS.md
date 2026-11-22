# i1118 raw windows

Archived under `stacks/evidence-archive-2026-11-21/docs/evidence/i1118/`:

| file | md5 |
|---|---|
| Server.log | a885a3b2f41c31ea208e0fd995b13bb9 |
| Bots.log | c7c4c1cd875a81faf95b0af2a7d77c57 |
| bots-events.sqlite | 4180f2dee29822627ee14deb24169334 |

Pull windows (`pulls.txt`): Server.log lines 16813-18197 (p-3), 18197-18818 (p-4), 18818-19276 (p-5), 19276-19800 (p-6);
`python3 -I temp_lines.py Server.log <from> <to> <label>` gives `temp-lines.txt`; `busy.py` (melee-healer-1073) over
bots-events.sqlite with `--since/--until` the pull's start/end ms gives `busy.txt`. `debugtemp-p4-p6.txt` is the
DEBUGTEMP1118 lines of p-4..p-6 (Judgment, Hammer of Wrath, Flash of Light, Holy Light, Shield of the Righteous,
Avenging Wrath, Holy Shock casts; every 387812 / 54149 / 356717 / 1270617 energize; every Infusion of Light consumption
and Holy Shock reading).
