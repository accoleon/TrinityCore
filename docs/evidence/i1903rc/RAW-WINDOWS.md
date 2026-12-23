# Raw windows

No raw window of this set. The readers read the +24 pulls of run_id 2 of two event databases, archived by the sets that recorded them:

| set | file | md5 |
|---|---|---|
| i1903qz (`qz`, on 177c887ccf2) | `$RUNTIME_ROOT/evidence/i1903qz/bots-events.sqlite.zst` | `2397844cb396f169a3255e9702b4afb8` |
| i1903qz | `$RUNTIME_ROOT/evidence/i1903qz/Server.log.zst` | `1a617930b854b1b23fbd501df8aee9fc` |
| i1903qr (`qr`, on 98d8d7120cb6) | `$RUNTIME_ROOT/evidence/i1903qr/bots-events.sqlite.zst` | `51995b3c5fa43c752986ca16cd79b144` |
| i1903qr | `$RUNTIME_ROOT/evidence/i1903qr/Server.log.zst` | `0798e654c93605f0abe7b7ab77d9fe82` |

They need `docs/evidence/i1903qz/readers/` (branch slice/i1903qz) at `/tmp/rc/ev/i1903qz/readers` and the pickles its `mj.py` writes at `/tmp/rc/pz` and
`/tmp/rc/pr`. The `log*.py` readers read the Warcraft Logs cache through `tools/mplus-compare` (`uv run --with click`).

| table | reader |
|---|---|
| `tables/waves.tsv` | `readers/waves.py`: every hit of 1242887, with health, absorbs, auras, the 5 s before and who else was hit |
| `tables/healer_marks.tsv` | the script's line for each mark on the healer in `Server.log`: its place, the nearest other player, the players within 8 yd |
| `tables/sets.txt`, `tables/order_rates.txt` | `readers/sets.py`, `readers/perrate.py`: the two sets side by side |
| `tables/remaining-deaths.txt`, `tables/sacrifice.txt` | `readers/five.py`, `readers/sac.py`: the 18 s before five deaths, every Blessing of Sacrifice |
| `tables/bulwark-recorded.txt`, `tables/bulwark-logged.txt` | `readers/bul4.py`, `readers/logtick.py`: what Holy Bulwark absorbs, ours and logged |
| `tables/onslaught_rule.txt`, `tables/onslaught_orders.txt`, `tables/replay_ons2.txt` | `readers/onsrule.py`, `readers/replay_ons.py`, `readers/replay_ons2.py`: Overwhelming Onslaught projected with the healing between its hits |
| `tables/replay_bulwark.txt` | `readers/replay_bulwark.py`: the waves with the shield corrected alone |
| `tables/replay_waves.txt`, `tables/replay_waves_trinket.txt`, `tables/replay_placements.txt` | `readers/replay_waves.py [trinket waves] [Divine Shield waves]`: the waves with every rule |
| `tables/forceful-slam.txt` | `readers/slam.py`: whom Forceful Slam hits, and what was projected and ordered for it |
| `tables/after_death.txt` | `readers/q4.py`: deaths, battle resurrection and Echo hits of each pull |
| `tables/positions-logged.txt`, `tables/logged-healer-hits.txt`, `tables/logged-healer-absorbs.txt` | `readers/logpos.py`, `readers/loghit2.py`, `readers/logabs.py` |
| `tables/healer-raise.txt` | each healer death: the reason its raise was held with, the charges then, and the tank's first raise after it |
| `tables/offline-suite.txt` | the last lines of `tests/run-offline-tests.sh` in a fresh work directory |
| `tables/tidy.txt` | `tools/tidy/tidy gate --base 2d4801f63a9 --tip 883e599a2aa` |
