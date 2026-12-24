# Den of Nalorakk +24: the Guardian parties on their logs' first gather

Four parties (logs 26976463, 27177711, 27217303, 27263458), each twice a wave, played to 240 s. `base-lq26-check.txt` is the build before.
The healers of 26976463 and 27177711 are Orcs in all three waves, those of the other two Dwarves; the base had Draenei for the first two.

| | base (4 keys) | w1 | w2 | w3 |
|---|---|---|---|---|
| first gather ordered whole (17 of 17) | 0 | 8 of 8 | 8 of 8 | 8 of 8 |
| tank alive at the end of the first gather | 4 of 4, on 4-6 creatures | 1 of 8 | 4 of 8 | 6 of 8 |
| tank dead by 240 s | 0 | 7 | 5 | 3 |
| keys with Cat Form in a fight and no press of 768 by its own row | 2 (Skull Bash) | 0 | 3 (ordered as a wall) | 0 |
| Thornclaw Gatherer swings avoided, 40-80 s (logs 33-38 %) | - | 19-23 % | 33-46 % | 29-47 % |

- `wN-check.txt`, `wN-casts.txt`, `wN-line.txt`: `readers/bear.py ARCHIVE check|casts|line`, each key beside its own log.
- `w3-fit.txt`: the ratios of the Guardian row of `bot_gather_tank`; `w3-hits.txt`, `w3-casts-damage.txt`: the readers of that name.
- `RAW-WINDOWS.md`: the archives.
