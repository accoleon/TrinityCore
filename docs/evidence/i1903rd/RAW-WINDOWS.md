# Raw windows of i1903rd

No raw window of this set. The readers read event databases recorded by other sets:

| set | database | md5 of the unpacked file |
|---|---|---|
| `qz` (run_id 2, build 177c887ccf2) | `$RUNTIME_ROOT/evidence/i1903qz/bots-events.sqlite.zst` | `9ced6564c3b5032d2ac840c0578d57ef` |
| `qr` (run_id 2, build 98d8d7120cb6) | `$RUNTIME_ROOT/evidence/i1903qr/bots-events.sqlite.zst` | `d308311e15e7e81ae3e77ca247d115a5` |

The pickles come from `docs/evidence/i1903qz/readers/` (branch slice/i1903qz); `readers/has.py` prints the rows of one key that match an expression.

| table | reader |
|---|---|
| `tables/ground-replay.txt` | `replay2.cpp` with `nav.h`: 600 walks a scene past the pools of qz ac and qz aa over the navmesh, with `BotGroundWalk` and `BotPullChainRules` of the tree |
| `tables/healer-distance.txt` | `lag.py`: the healer's distance from the tank in the first gather |
| `tables/too-heavy.txt` | `has.py`: each boss not taken beside a fight |
| `tables/ridge-states.txt`, `tables/draws.txt`, `tables/jail-waits.txt` | `st.py`, `draws.py`, `jail.py` |
| `tables/escape-holds.txt` | `hz.py`: escapes from Rotten Ground that keep a member 5 s and more |
| `tables/offline-tests.txt`, `tables/tidy.txt` | the offline suite, `tools/tidy/tidy gate` |
