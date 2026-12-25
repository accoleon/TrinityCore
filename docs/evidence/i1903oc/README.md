# The snow field of Den of Nalorakk, +20, 16 keys

Result: **fail**. One wave of 16 keys on one build (`e33cc06c69b`), telemetry run 3. `before` is set `i1903nz-ridge` (run 2, `9d11d58d105`), which came to the snow field from The Hoardmonger; this set starts there with full health and the logged cooldowns.

| pass condition | before | this wave |
|---|---|---|
| deaths from the snow field's first blow to its last creature's death (at most 1); this wave cut at 330 s after the key's start | 22, in 3 of 16 keys | 10, in 5 of 16 keys |
| seconds beside the own log, median by route (at most 1.4) | 23320902 1.81, 24460440 1.91, 23351536 1.43, blood 1.16, 24953478 0.98 | 23320902 1.16, 24460440 1.65, 23351536 1.50, blood 1.31 (1 key), 24953478 0.88 (1 key) |
| 23351536: longest idle stretch in the snow field (log 22 s, at most 32) | 64 in key 3 | 79, 45, 66 |

Three of the ten deaths (23320902 key 6, 298 to 300 s) fall after the ridge's first pull, while snow field creatures still lived. The seconds end at the ridge's first blow, so they do not contain such an overlap. In 24460440 key 15 the ridge joined at 118 s, which is no short snow field.

- `set.stage`: the 16 parties, written by `readers/mkstage.py`.
- `tables/`: `snow.txt` (seconds and deaths), `deaths.txt`, `joins*.txt` (who enters the fight, who still lives; `joins-log.txt` the logs), `capacity.txt`, `draws.txt`, `winds.txt`, `parts.txt`; `before-*` the same reader on the earlier wave.
- `readers/`: run beside `parts.py` of `i1903nz-ridge/readers`; they need its `refs.pkl` and `casts.pkl`. `reach.py` fits the wind's edge from struck and unstruck members.
- `RAW-WINDOWS.md`: the raw files. Telemetry run 2 there is an earlier staging in which The Hoardmonger still lived; it is not part of the result.
