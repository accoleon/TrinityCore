# i1903do: the damage dealers' target order per gather, from the log

Den of Nalorakk +24, seconds 0 to 130, three copies of each of four logged parties per wave. w0 = 8698ec0ca47 (base), w1 = be412e40d83 (strike
orders), w2 = 6b648baeaf0 (and: the next of the order after a death, the creature with the most health, steps to the death, no guard beside a
member's creature). w1 played while another slice's wave did.

| file | what |
|---|---|
| `check.md` | the check: pair table, lives, target changes, damage per 30 s, deaths; log, w0, w1, w2 (median, lowest-highest of the copies) |
| `target-changes-mplus-run.md` | target changes a minute per specialization, of `mplus-run report --against` |
| `selected.md` | target changes a minute: all changes of the swung-at creature, and those with a target selection behind them |
| `follow_w1.txt`, `follow_w2.txt` | the share of each member's swings on the creature its order names |
| `check.py`, `selected.py`, `follow.py`, `turns.py` | the readers; `turns.py` is the log's side: which creature of a kind a player turns to, and whether the one it left was dead |
