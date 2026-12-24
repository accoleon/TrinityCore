# The patrolling Spirit of Hunger (spawn 11000565) on the walk back with pull 8

Den of Nalorakk +24, Blood, eight keys a wave, played to second 420 (`mplus-run play --until 420`).
Before: `i1903lq15`, `i1903lq17`. Both builds are ancestors of the branch's base 46381515331, not the base itself.
`i1903lq18` is the base plus one other change (ac25513c4f2) and is listed beside them.

| build | wave | 11000565 joins | on the walk back | 11000593 joins | wipes |
|---|---|---|---|---|---|
| 28f1f4b5f2e, b9b984b6fd3 | lq15, lq17 | 8/16 | 6/16 | 1/16 | 4/16 |
| ac25513c4f2 | lq18 | 2/8 | 1/8 | 0/8 | 0/8 |
| 45b74edd6f1 | w1 (the carried gather still on the old look) | 3/8 | 2/8 | 1/8 | 1/8 |
| d9a50cbb687 | w2 | 1/8 | 0/8 | 1/8 | 0/8 |
| 94febb78dc3 | w3 | 1/8 | 1/8 | 0/8 | 1/8 |

w2 and w3 against lq15 and lq17: joins p 0.054, on the walk back p 0.083, second gather to The Hoardmonger p 0.078
(means 134 s and 96 s). Against lq18: joins p 0.58, seconds p 0.74 (88 s and 96 s). No difference is shown.

- `keys.txt`: every key. `wait`: seconds held for a patrol; `*`: the hold has no end row, its end is where the tank moved.
  `g3`: seconds from the end of the second gather to the first damage on The Hoardmonger, `>`: not by second 420.
- `draws.txt`: pull 8's draw - what the wait answered, the way back and the yards it is planned outside the patrol's reach.
- `cmp_main.txt`, `cmp_lq18.txt`, `cmp_all.txt`: the tests (Fisher; permutation of the means) against each choice of "before".
- `phase_sim.py`: the wait by the patrol's place in its loop. `spirit593_logs.py`: the logs' distances to spawn 11000593.
