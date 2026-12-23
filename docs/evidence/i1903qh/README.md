# Storm's eye, first Onslaught, Anti-Magic Zone

Tables read from the recorded keys (po: run_id 2, no: run_id 3) and the staged fights (qa); no server run.

| file | content | made by |
|---|---|---|
| `storm-eye.txt` | every member that left Frozen Tempest's 10 yd eye: farthest yards, pushes, outside ticks, the walks before it | `readers/outs.py` |
| `nalorakk-windows.txt` | every Echoing Maul and Onslaught of each Nalorakk fight: raid cooldowns, health left, damage before absorbs | `readers/nalo.py` |
| `health-before-onslaught.txt` | the members' health before and after each Onslaught | `readers/before.py` |
| `plan-rows-o-p.txt` | the raid cooldown plan's rows of parties o and p | `readers/rows.py` |
| `anti-magic-zone.txt` | every Anti-Magic Zone: ordered or the rotation's own, the magic share of the damage while it stood | `readers/amz.py` |
| `offline-tests.txt` | the offline suite on the branch | `tests/run-offline-tests.sh` |
| `offline-tests-old-ranking.txt` | the cooldown tests with the former ranking and the former serve time: 3 cases fail | same |

`readers/storm.py` prints one member's positions, pushes and walks in a storm.
