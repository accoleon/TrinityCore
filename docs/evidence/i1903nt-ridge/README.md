# From The Hoardmonger 241812 to the ridge's Avatar of Determination 241869, +20, 16 keys

Result: **fail**. One wave of 16 keys on one build (`445ccc27e8c`), telemetry run 2. `before` is the wave of set `i1903np-ridge` (run 9, `cc2eb5da970`), same parties.

| pass condition | before | this wave |
|---|---|---|
| seconds at most 1.25 of the own log, median by route | blood 1.36, 23320902 1.56, 23351536 1.94, 24460440 2.11, 24953478 1.23 | blood 1.21, 23320902 1.50, 23351536 1.46, 24460440 1.84, 24953478 1.30 |
| keys without a death (14) | 3 | 1 |
| the Avatar dead on the first try (16) | 11 | 13 |
| ridge gathers whose best 20 s reach 0.8 of the log (19) | 5 | 4 |

The `before` medians count its three unfinished keys as the slowest.

- `set.stage`: the 16 parties. Every cooldown and Bloodlust was ready at the start: a stage file has no line that sets a cooldown. `readers/cdleft.py` says what the logs had left.
- `readers/`: `NAME.py DB RUN`. `parts.py` reads the `blood` pulls from the route `blood` alone; the copy in `i1903np-ridge` mixes in the unnamed route and shows no ridge for that route.
  They read `refs.pkl` and `casts.pkl`, which lie beside the raw windows' work files.
- `tables/`: this wave; `before-*` the same reader on the earlier wave. `deaths.md` lists the deaths up to the Avatar's end.
- `RAW-WINDOWS.md`: the raw files.
