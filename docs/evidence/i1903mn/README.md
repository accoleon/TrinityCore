# Subtlety, Arms and Elemental: logged damage our bots lack, per ability

Reference: nMqTCFLx9XH31vG6#14 (run 26968381, +24); the other cached +24 logs of the same specializations beside it. Ours: a copy of the i1903mj archive's run 3,
build 4e9c0cc22f7, six to eight parties at +20 and +24, taken while its keys still ran (a player's damage does not depend on the key level).
The corrections of this branch ran at training dummies only, in no party.

| file | what it shows | reader |
|---|---|---|
| `abil-*.txt` | casts, hits, noncritical median, critical share and damage a combat second per ability; ranked by the damage missing | `readers/abil.py` |
| `states.txt` | Subtlety hits by Shadow Dance and Shadow Blades, logs against ours | `readers/states.py` |
| `danse.txt`, `danse_time.txt` | Danse Macabre 393969: starts and ends with Shadow Dance 185313, one stack, what it raises | `readers/danse.py`, `danse_time.py`, `stacks.py` |
| `conc.txt` to `conc4.txt` | Concussive Slam 1300660: half its hits come 355 ms after a Heroic Strike | `readers/trigger.py`, `beside.py`, `delay.py`, `heroic.py` |
| `goremaw.txt`, `goremaw_seq.txt` | Goremaw's Bite 426591 against Shadow Dance | `readers/goremaw.py`, `goremaw_seq.py` |
| `stormfury.txt` | Stormfury 269005, tick by tick | `readers/stormfury.py` |
| `ready.txt` | uses and waits of Avatar, Shadow Blades and Bladestorm, with dead and out of combat seconds split off | `readers/ready.py` |
| `dummies.txt` | the corrections at training dummies: log lines and hits | |

The readers import `tools/mplus-compare/mplus-compare` and need `click` and `rich`. `RAW-WINDOWS.md` lists the archives.
In `abil-*.txt` our casts of Stormkeeper, Ascendance, Avatar and Bladestorm are counted twice; `ready.txt` counts them once.
