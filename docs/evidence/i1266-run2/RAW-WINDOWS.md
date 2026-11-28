# Item 1266 run 2: raw windows

Archived under `stacks/evidence-archive-2026-11-28/docs/evidence/i1266-run2/` (not in the tree). Windows are bot event
log `t` (ms); each round is one boot of the slice worldserver (its Server.log is that boot's).

| file | md5 | what |
|---|---|---|
| round-a-Server.log | 8bb682bbd1bb48cac32804eee164f396 | round a, binary 3bad339b9b, 9 finder parties (instances 1-9), stopped after the first Nalorakk fights |
| bots-events.round-a.sqlite | c96ceb34d1bf05ecac8b9bc11a91c8d5 | the slice's bot event log (`.backup`), round a window 1795895709030-1795897342443 |
| round-b-Server.log | 93871a89837bfa1d59f19207f398a43f | round b, binary 5dd541d72a (Fury end fix, one blocker per Echo), 11 Nalorakk fights |
| bots-events.round-b.sqlite | 36c21982d568c866519d2062156a2a89 | round b window 1795897378276-1795899098562 |
| round-c-Server.log | 9de188aec73a2ef6f90a1267873e7e8b | round c, binary cd2b56c52e (cover pass), 9 Nalorakk fights |
| bots-events.round-c.sqlite | c5fbc381670823fad87909dea7dabef5 | round c window 1795899140980-1795900718046 |
| round-d-Server.log | fb7c7edf0271ec9edf9ee775af1a56ad | round d (the acceptance round), binary 8a28bd7ffc (prepare_power_pct 80), 13 Nalorakk fights in instances 1-9 |
| bots-events.round-d.sqlite | cc3ae02090ee9e0e36fd49b7635b7cf7 | round d window 1795900765651-1795903309155 (instances 10-12 are the finder's next round, not runs) |

Tallies (this directory): `maul-tally.py <round>-Server.log` -> `<round>-maul-tally.txt`; `slash-origin.py` ->
`<round>-slash-origin.txt`; `run2-events.py <sqlite> --since-ms A --until-ms B` -> `<round>-events.txt`; `b-summary.py <sqlite> --since-ms A --until-ms B` -> `<round>-runs.txt`;
`reach-seen.py bots-events.round-b.sqlite round-b-Server.log --since-ms 1795897378276 --until-ms 1795899098562` -> `reach-seen.txt`.
