# From The Hoardmonger 241812 to the ridge's Avatar of Determination 241869, +20, 16 keys

Result: **fail**. One wave of 16 keys on one build (`9d11d58d1059`), telemetry run 2. `before` is the wave of set `i1903nv-ridge` (run 6, `6b74170936e`), same parties and stage.

| pass condition | before | this wave |
|---|---|---|
| keys without a Pulverize 1240280 hit on a member other than the tank (14) | 9, 13 hits | 10, 10 hits |
| deaths in the window (at most 10) | 26 | 34: ridge 6 in finished keys, snow field 22, valley 6 |
| the Avatar dead on the first try (16) | 13 | 15 |
| seconds at most 1.25 of the own log, median by route | blood 1.23, 23320902 1.94, 23351536 1.40, 24460440 1.66, 24953478 1.07 | blood 1.10, 23320902 2.01, 23351536 1.40, 24460440 1.68, 24953478 0.96 |

- `set.stage`: the 16 parties. `readers/NAME.py DB RUN`; `logpulls.py` reads the logs. They need `refs.pkl`, `casts.pkl` and `avatar.pkl` of the archive; `ridgespells.py` also needs `click`.
- `tables/`: this wave; `before-*` the same reader on the earlier wave; `logpulls.txt` when creatures join each logged Avatar. `cause.txt` lists each hit and death.
- `RAW-WINDOWS.md`: the raw files.
