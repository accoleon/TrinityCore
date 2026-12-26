# First two bosses of Den of Nalorakk at +20

The wave ran on commit 76a4b7d08d1 (`run_id` 3 of the archive). `set.stage` is its stage file; groups of route log-24460440 before
the Sentinel of Winter walked route log-23320902.

| file | content |
|---|---|
| `tables/staged-verdict.txt` | each of the 14 staged parties: its boss, every death with second, killer, seconds under 40 percent and what stood ready |
| `tables/sentinel-verdict.txt` | the same for every Sentinel fight, also of the parties staged before The Hoardmonger that walked on |
| `tables/ours-*.txt`, `tables/logs-*.txt` | each ability's hits, waves, players struck and damage, ours and the logs' |
| `tables/squall-cycles.txt`, `-before.txt` | second at which the boss leaves the Raging Squalls in each cycle, this wave and the earlier archives |
| `tables/cores.txt` | each Fractured Shivercore: life, kicks, Winter's Shroud landed, damage by member |
| `tables/banish-orders.txt` | each Banish order on the second core and what the Warlock cast |
| `guide.patch` | the change to the guide source that the encounter SQL is compiled from |
| `followup-unbuilt.patch` | proposed, never compiled or run: the boss stays beside a living core before its next cast; Spell Lock for the staged Felhunter |
| `readers/` | the scripts that made the tables |

`original` in our archive is the hit after armor and reductions, the logs' `raw` is before them: only `taken%max` compares.
