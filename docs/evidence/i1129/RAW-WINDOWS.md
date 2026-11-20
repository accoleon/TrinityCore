# i1129 raw windows

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1129/`:

| file | md5 |
|---|---|
| bots-events.sqlite | aa0ede4625ea46f404de288179ec7cab |
| Bots.log | 01e60ff4a20934336d06ec1ab4cd0d9c |
| Server.log | 39f5a22c1c85a1a47a782dfd667569c1 |

Run is `run_id = 3`, eight all-bot Stockade parties (Qmon{a-h} Brewmaster tank, Qpal{a-h} Holy healer, Qhun/Qwlk/Qmag damage); `python3 -I analyze.py <sqlite> 3 600` produces `analysis.txt` (hall window = 600 s from each party's first map 34 entry).

## Run 2 (Shield of the Righteous mana return 1270617 and the revised rotation; run_id 6)

Archived under `stacks/evidence-archive-2026-11-19/docs/evidence/i1129/run2/`:

| file | md5 |
|---|---|
| bots-events.sqlite | a7109ec597f23b9416b34371d53ef775 |
| Server.log | 8d251f699e89c24200145b2378630829 |

`analyze.py <sqlite> 6 600` gives `analysis-run2.txt` (its wipe lines repeat the first death of the party for each wipe); `sotr_mana.py Server.log` gives `sotr_mana.txt`.
