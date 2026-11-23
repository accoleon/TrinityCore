## per bot: sum(Combat.damage.done amount) vs Combat.metrics.bot dealt
| bot | group | role | rows | damage.done sum | of which pet/guardian | metrics dealt | sum vs dealt % | (sum - pet) vs dealt % |
|---|---|---|---|---|---|---|---|---|
| Sfkwara | 06 | tank | 225 | 56612 | 0 | 56612 | +0.00 | +0.00 |
| Sfkpria | 06 | healer | 206 | 21332 | 0 | 21332 | +0.00 | +0.00 |
| Sfkmaga | 06 | dps | 357 | 150447 | 0 | 150447 | +0.00 | +0.00 |
| Sfkroga | 06 | dps | 423 | 91963 | 0 | 91963 | +0.00 | +0.00 |
| Sfkhuna | 06 | dps | 474 | 241082 | 0 | 241082 | +0.00 | +0.00 |
| Sfkwarb | 07 | tank | 341 | 113343 | 0 | 106716 | +6.21 | +6.21 |
| Sfkprib | 07 | healer | 224 | 24675 | 0 | 24675 | +0.00 | +0.00 |
| Sfkmagb | 07 | dps | 243 | 110143 | 0 | 104437 | +5.46 | +5.46 |
| Sfkrogb | 07 | dps | 252 | 42342 | 0 | 38722 | +9.35 | +9.35 |
| Sfkhunb | 07 | dps | 141 | 69508 | 0 | 61753 | +12.56 | +12.56 |
| Sfkwarc | 03 | tank | 437 | 177014 | 0 | 177014 | +0.00 | +0.00 |
| Sfkpric | 03 | healer | 173 | 81463 | 0 | 81463 | +0.00 | +0.00 |
| Sfkmagc | 03 | dps | 90 | 133945 | 0 | 133945 | +0.00 | +0.00 |
| Sfkrogc | 03 | dps | 385 | 95587 | 0 | 95587 | +0.00 | +0.00 |
| Sfkhunc | 03 | dps | 502 | 260896 | 0 | 260896 | +0.00 | +0.00 |
| Sfkward | 04 | tank | 482 | 199154 | 0 | 199154 | +0.00 | +0.00 |
| Sfkprid | 04 | healer | 178 | 18173 | 0 | 18173 | +0.00 | +0.00 |
| Sfkmagd | 04 | dps | 99 | 56047 | 0 | 56047 | +0.00 | +0.00 |
| Sfkrogd | 04 | dps | 597 | 112437 | 0 | 112437 | +0.00 | +0.00 |
| Sfkhund | 04 | dps | 282 | 85432 | 0 | 85432 | +0.00 | +0.00 |
| Sfkware | 05 | tank | 507 | 236977 | 0 | None | n/a | n/a |
| Sfkprie | 05 | healer | 217 | 98506 | 0 | None | n/a | n/a |
| Sfkmage | 05 | dps | 93 | 142267 | 0 | 1453 | +9691.26 | +9691.26 |
| Sfkroge | 05 | dps | 411 | 54930 | 0 | 1071 | +5028.85 | +5028.85 |
| Sfkhune | 05 | dps | 176 | 90416 | 0 | 3552 | +2445.50 | +2445.50 |

## pull windows
windows: 49; per party:
  03: 11 pulls, 11 with a kill, median window 20.5s
  04: 7 pulls, 7 with a kill, median window 26.7s
  05: 14 pulls, 13 with a kill, median window 20.1s
  06: 8 pulls, 8 with a kill, median window 28.4s
  07: 9 pulls, 8 with a kill, median window 18.6s

| role | metric | n bot-pulls | median | mean | p90 |
|---|---|---|---|---|---|
| tank | dps | 49 | 438.7 | 521.5 | 939.3 |
| tank | hps | 49 | 0.0 | 9.5 | 39.7 |
| tank | dtps | 49 | 86.8 | 93.5 | 177.9 |
| healer | dps | 49 | 94.5 | 147.2 | 404.8 |
| healer | hps | 49 | 100.0 | 111.4 | 196.1 |
| healer | dtps | 49 | 0.0 | 4.2 | 0.0 |
| dps | dps | 147 | 297.8 | 367.5 | 638.4 |
| dps | hps | 147 | 0.0 | 1.1 | 0.0 |
| dps | dtps | 147 | 0.0 | 14.9 | 41.1 |

## Combat.damage.done rows per minute per role
| role | rows | bot-minutes | rows/min per bot | rows per party-minute (whole role of one party) |
|---|---|---|---|---|
| tank | 1992 | 37.5 | 53.1 | 53.1 |
| healer | 998 | 37.5 | 26.6 | 26.6 |
| dps | 4525 | 112.5 | 40.2 | 120.7 |
