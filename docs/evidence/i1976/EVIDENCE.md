# Signal flare, dragons' arrival and orders credits

Stage: `flare.stage`. Event rows: `events.tsv`. Checks: `flare.check`, result `check.txt`. Raw windows: `RAW-WINDOWS.md`.
Flarea is guid 95, Flareb 96, Flarec 97. Flarea and Flareb were staged on step_order 30 after the arrival credit.

| bot | credit | event id |
|---|---|---|
| Flarea, Flareb | flare option 55637 picked on the kill row, objective 429414 0 to 1 | 1434/1436, 1608/1619 |
| Flarea, Flareb | arrival objective 429415 0 to 1 on their own walk past the spawn | 1505, 1707 |
| Flarea, Flareb, Flarec | 69912 turned in, 69914 accepted | 1833/1894, 1821/1882, 1491/1535 |
| Flarea, Flareb, Flarec | orders option 55872 picked, objective 429418 0 to 1 | 1949/1951, 1931/1933, 1643/1644 |
| Flarec | 69914 turned in | 1694 |

The one failed check: the loader logs one advisory line for each of the two action 33 rows whose credit entry also has a
kill credit spell. The rows load and give their credit.
