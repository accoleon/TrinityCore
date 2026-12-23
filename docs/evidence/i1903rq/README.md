# The incense, the burst and Arms' Cleave against the logs

Set i1903rg (run 2, build c8a120ff9d75: `rgaa`-`rgad` +20, `rgba`-`rgbd` +24) beside Warcraft Logs 26968381 (+24) and 22980036 (+21). No key ran on this branch.

| table | holds |
|---|---|
| `walks.txt` | position and damage of each member every 4 s: the first gather, the way on after The Hoardmonger |
| `boons.txt`, `sprint.txt` | the incense orders of our keys; the Rogue's Sprint and Shadowstep round the second incense |
| `logjoin.txt` | five logs: who burns each incense, when the 8th creature is struck, when each member joins after it |
| `burst_waves.txt`, `burst.txt` | Shadow Blades, Avatar, Colossus Smash in stands of 8+: after the 8th creature; after the tank's stand and the member's join, with the cooldown left |
| `cleave.txt` | share of the stand one Cleave strikes, by the distance to the tank; where Arms is |

`readers/` read the pickle that `docs/evidence/i1903ri/readers/load.py` (branch slice/i1903ri) writes as `rg.pkl`, beside its `lib.py`. `RAW-WINDOWS.md` names the database.
