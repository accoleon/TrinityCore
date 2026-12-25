# From The Hoardmonger 241812 to the ridge's Avatar of Determination 241869, +20, 16 keys

Result: **fail**. `tables/waves2.txt`, `tables/table.md`, `tables/dying2.txt` are the measured wave.

| | wave 1 (d9e256f3e8e) | wave 2 (cc2eb5da970) |
|---|---|---|
| role | diagnosis, ended early at 14 keys started | measured wave, all 16 keys |
| keys without a death | not comparable (cut) | 3 of 16 |
| Avatar dead without a reset | not comparable (cut) | 9 of 16 |

Two waves were played, on two builds, where the task allowed one. Wave 2 ran on a database cloned anew from the template, so no
gather data learned in wave 1 was in it. The keys start about 52 s apart, since the stage waits out each key's countdown.
All cooldowns were ready and Bloodlust was ready in every key.

Medians over the finished keys leave out the unfinished ones (three in wave 2), so they flatter the result.
`before` in `tables/table.md` is the full-dungeon set of slice i1903nm: another staging, so its parts are a reference, not a controlled comparison.

- `set.stage`: the 16 parties. `readers/`: `waves.py`, `parts.py`, `table.py`, `dying.py`, `board.py`, `hitstretch.py`, `tomblife.py`, `behind.py`,
  `prisonrate.py`, `nocarry.py` read the archived databases (`DB RUN`: wave 1 is run 4, wave 2 is run 9).
- `RAW-WINDOWS.md`: the raw files.
