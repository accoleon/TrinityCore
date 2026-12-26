# Burst partners at +20 on Den of Nalorakk

Ten keys from the entrance to second 620 of the key: three of log 23320902, three of 24460440, two of 24953478, two of `blood` (`set.stage`).
The baseline is the set `i1903qx-keys` on the same routes (two keys per route), cut at the same second.

| file | what it holds |
|---|---|
| `tables/pairs-*.txt` (`pairs.py`) | each pair counted from the landed cast, the second Shadow Dance, lost Arcane Surge casts, damage per combat second per party |
| `tables/surge-landed-*.txt` (`surge.py`) | every Arcane Surge begun, landed or lost, and the Touch of the Magi after it |
| `tables/cd-*.txt`, `tables/audit-*.txt` | `mplus-compare cooldowns` and `audit`, seconds 0 to 620 |
| `tables/avatar-*.txt` | Avatar with Blood Fury, Colossus Smash and Bladestorm |
| `tables/deaths.txt` (`deaths` rows of the archive) | every death with what stood ready |
| `bv.py`, `barr.py`, `windows.py` | Burning Vehemence in the log; Arcane Salvo at each spender; the casts round a cooldown |

`mplus-compare cooldowns` times a cast of ours where it begins and one of the log where it ends, and counts a cast that is lost as a use: an
Arcane Surge of two seconds is then more than three seconds from the Touch of the Magi that follows it. `pairs.py` and `surge.py` count from the landing.
