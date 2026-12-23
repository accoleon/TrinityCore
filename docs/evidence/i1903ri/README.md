# Damage of the dealers and the tank against the logs

"Log" is Warcraft Logs 26968381 (+24) and 22980036 (+21); "keys" are the 16 Den of Nalorakk keys of the sets i1903qr and i1903qz
(four +20 and four +24 each). No key ran on this branch.

| table | holds |
|---|---|
| `tables/equal.txt`, `causes.txt` | creatures' health, creatures alive, party damage; loss a key by dead, far, idle, damage rate |
| `tables/eq_<spec>.txt`, `boss.txt` | per ability and situation: k/s, hits a minute, k per hit, critical share |
| `tables/first.txt`, `join.txt`, `errt.txt`, `osc.txt` | the first gather per dealer, joins of each stand, the incense errand and Sprint, the walk that undoes itself |
| `tables/empty.txt` | area casts that strike nothing |
| `tables/clones.txt`, `takes.txt` | Shadow Clones per attack, worth of the stored combo point |
| `tables/consecration.txt` | what starts a Consecration in the logs |
| `tables/reach.txt`, `gain.txt` | creatures struck per area cast, worth of the changes |

`readers/` read a scratch pickle in the current directory (`load.py` writes it); those that open a log need mplus-compare's packages
(`uv run --with click --with rich`). `RAW-WINDOWS.md` names the databases.
