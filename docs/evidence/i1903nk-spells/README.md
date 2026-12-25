# Demonology and Enhancement excess over the logged player (+20, Den of Nalorakk)

Reference: Warcraft Logs runs 24460440 (Demonology) and 24953478 (Enhancement). Window: the first gather's last stand to 60 s after it. Before: set i1903ng.
The wave was dealt over all five parties of the stage file: Demonology played two keys, Enhancement and party 23351536 three each, not four.

| file | what it holds |
|---|---|
| `tables/before-i1903ng.txt`, `tables/after.txt` | per member and per spell: log, whole log, ours (`readers/verdict.py`) |
| `tables/point3.txt`, `tables/point3-i1903ng.txt` | Guardian, Brewmaster, Holy Paladin per spell, this wave and the one before |
| `tables/lightning-rod.txt` | each Lightning Rod burst as a percent of the strike before it, log and ours |
| `tables/fire-nova-log.txt` | the log's Voltaic Blazes and the Fire Nova bursts that follow them |
| `tables/keys-window.txt` | keys, wipes, burst window rows and Ascendance presses |
| `tables/unit-tests.txt`, `tables/sql-check.txt` | checks |
| `dummies.stage`, `affliction.stage` | the bots at training dummies |

Demons at rest on dummies: multiplier 1.6211 = mastery 1.3635 x 0.96 (specialization) x 1.04 (Flames of Xoroth) x 1.0531 (versatility) x 1.01 x 1.12 (Hellbent Commander, 12 demons). Nothing multiplies twice.
Raw files: `RAW-WINDOWS.md`.
