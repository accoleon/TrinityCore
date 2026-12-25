# From The Hoardmonger 241812 to the ridge's Avatar of Determination 241869, +20, 16 keys

Result: **fail**. One wave of 16 keys on one build (`6b74170936e`), telemetry run 6. `before` is the wave of set `i1903nt-ridge` (run 2, `445ccc27e8c`), same parties and stage.
Both columns come from `readers/passed.py`, whose window ends with the Avatar's death or at 607 s (1.4 of the longest log).

| pass condition | before | this wave |
|---|---|---|
| keys without a Pulverize 1240280 hit on a member other than the tank (14) | 7, 23 hits | 9, 13 hits |
| deaths in the window (at most 10) | 38 | 26 |
| the Avatar dead on the first try (16) | 13 | 13 |
| seconds at most 1.25 of the own log, median by route | blood 1.21, 23320902 1.50, 23351536 1.46, 24460440 1.84, 24953478 1.30 | blood 1.23, 23320902 1.94, 23351536 1.40, 24460440 1.66, 24953478 1.07 |

The branch's tip holds one more correction than the wave's build, which no wave has measured: a member strikes a prison however far the next gather's wait point lies.
Its cause is in `tables/waitpoint.txt` and `tables/before-waitpoint.txt`.

- `set.stage`: the 16 parties. `readers/`: `NAME.py DB RUN`; `logtombs.py`, `logtombdamage.py` and `rooteddmg.py` without arguments read the logs. They need `refs.pkl` and `casts.pkl`.
- `tables/`: this wave; `before-*` the same reader on the earlier wave; `log*` the logs. `cause.txt` lists each hit and death.
- `icecold.txt` holds the fastest walk alone; `icecasts.txt` the casts.
- `RAW-WINDOWS.md`: the raw files.
