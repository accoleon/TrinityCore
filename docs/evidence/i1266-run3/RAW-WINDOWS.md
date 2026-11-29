# Item 1266 run 3: raw windows

Archived under `stacks/evidence-archive-2026-11-28/docs/evidence/i1266-run3/` (not in the tree). Windows are bot event
log `t` (ms); the script lines carry game time (ms since the boot).

| file | md5 | what |
|---|---|---|
| single-Server.log | d4e5b91b460cad31b6831b233ed1b894 | the single-party check, binary 6e52748b96, 1 finder party (instance 14), window 1795907571397-1795909150000 |
| round1-Server.log | 1af4cea8c0cdc8a9912817012a528cbc | round 1, binary 3d9619b318, 9 finder parties (instances 1-9; 10+ are the finder's next runs), window 1795909361230-1795911814660 |
| round2-Server.log | ec35d011ff104222fb84049aeceee0c6 | round 2 (the acceptance round), binary 8e143e0ba8, 9 finder parties (instances 1-9), window 1795912234735-1795915689824 |
| bots-events.round2.sqlite | f20cba363becf931125499c8702cbcb8 | the bot event log after round 2 (`VACUUM INTO`) |
| bots-events.round1.sqlite | 8dc17ecce2652471f9012c66f1d9dc46 | the slice's bot event log (`VACUUM INTO` after round 1; holds the single check and round 1) |

Tallies (this directory): `run3-tally.py <round>-Server.log --max-instance 9` -> `single-tally.txt`, `round1-tally.txt`;
`run3-events.py bots-events.round1.sqlite --since-ms 1795909361230 --until-ms 1795911814660` -> `round1-events.txt`;
`b-summary.py` (same window) -> `round1-runs.txt`; round 2 the same with its window -> `round2-tally.txt`,
`round2-events.txt`, `round2-runs.txt`.
