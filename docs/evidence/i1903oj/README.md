# The merged branch on 12 full keys at +20

One wave on build `827b1e442de0`, telemetry run 2: 4 keys of route `blood`, 2 each of 23320902, 23351536, 24460440, 24953478, from the entrance.
Every key was read to its end or to 2000 s. Limit 1920 s.

| | keys |
|---|---|
| timed | 6 of 12: ae 1619, aj 1657, ak 1700, af 1714, al 1738, ah 1891 s |
| timed with no death | 4 of 12: ae, af, ak, al |
| with no death at all | 4 of 12 |

47 deaths, 20 of which start a group (no other death of the key in the 30 s before).

| place | deaths | that start a group | keys |
|---|---|---|---|
| Sentinel of Winter | 10 | 4 | ab, ad |
| second gather | 9 | 4 | aa, ac, ah |
| snow field | 7 | 2 | ad |
| Nalorakk | 7 | 3 | aa |
| stairs and causeway | 6 | 2 | ab, aj |
| first gather | 4 | 1 | ai |
| Loa Speaker Nanea | 2 | 2 | ag |
| ridge | 1 | 1 | ad |
| The Hoardmonger | 1 | 1 | ai |

## Files
- `tables/deaths.txt`: every death with its place, killing blow and health lost in the last 5 s by source; the counts. `tables/times.txt`: each gather and boss beside the own log.
- `tables/keys.md`, `tables/timeline.md`: `mplus-run report`, `mplus-compare timeline`. The blood keys are beside log 24953478, whose party shares 3 of their 5 specializations.
- Sentinel of Winter: `tables/circles.txt`, `circles-yards.txt`, `logs-bosses.txt`. Second gather: `tables/second-gather-mage.txt`, `spells-taken.txt`. Snow field: `tables/snow-field-tomb.txt`.
- Earlier sets: `tables/ridge.txt` and `ridge-seconds.txt` (set i1903og), `first-gather.txt` (set i1903oh).
- `tables/checks.txt`, `staging-check.txt`, `fed.txt`, `play.txt`: SQL, revision, tests, bots against the logged players, Well Fed, the wave.
- `readers/`: usage on the first lines of each. A place counts from the moment every earlier place has begun, because on 24460440 a creature of the third gather joins the first fight.
