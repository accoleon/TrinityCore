# Tanks and Holy Paladin of Den of Nalorakk +20 against their logs

One wave of 16 keys (`four-parties-20.stage`), timer start to second 130, on build dacdd935be98. The two changes of 12c39f76766a (Gorestained Claws,
Purifying Brew) came after it and have been in no key: only the dummies, the unit tests and offline calculations cover them.

| file | content |
|---|---|
| `tables/specs-and-spells.txt` | every specialization and spell beside the log, i1903nf-window and i1903nk; deaths |
| `tables/deaths.txt`, `tank2.txt`, `heal2.txt`, `pool.txt`, `last.txt`, `posn.txt` | why the Brewmaster dies: damage, healing, Stagger pool, way |
| `tables/purstag.txt`, `replay.txt` | the pool at each Purifying Brew; both rules replayed over the recorded hits |
| `tables/mb.txt`, `gc.txt`, `dummy-mangle.txt`, `adj.txt`, `cast-phase-procs.txt` | Gorestained Claws: defect, log, dummies, estimate, other auras of the kind |
| `tables/point3.txt`, `low.txt`, `demo.txt`, `pcmp.txt` | Subtlety and Arms key by key, damage dealers below the log, Demonology, the paladin's casts |
| `tables/unit-tests.txt`, `sql-check.txt`, `verify.txt` | checks |

The Brewmaster's deaths: its health lost a second equals the log's (282-333 against 272 thousand) and so does its healing (270-316 against 235).
The logged monk moves 48 yd at 39-45 s of the stand and takes no swing for four seconds; ours stands, and its tick reaches 14-17 percent of maximum
health. The later Purifying Brew does not change that: the replayed peak stays (25.6 to 25.5, 30.4 to 32.3, 25.7 to 25.2, 27.6 to 27.8 percent).
