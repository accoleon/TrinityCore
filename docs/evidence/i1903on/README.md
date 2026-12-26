# The six causes of set i1903oj on 13 full keys at +20

One wave on build `40d3d6973ca3`, telemetry run 4: 8 keys of route `blood`, 1 each of 23320902, 23351536, 24953478, 2 of 24460440, from the entrance.
Every key was read to its end or to 2000 s. Limit 1920 s.

| route `blood` | bf | bj | ba | bl | bk | bi | bg | bm |
|---|---|---|---|---|---|---|---|---|
| finished, s | 1602 | 1658 | 1679 | 1698 | 1786 | 1815 | 1847 | 1935 |
| deaths | 0 | 0 | 2 | 1 | 2 | 0 | 4 | 6 |

Timed: 7 of 8. No death: 3 of 8 (bf, bj, bi).

| other routes | this set | i1903oj |
|---|---|---|
| 24953478 | be 1591 s, 0 deaths | ae 1619 s, 0; aj 1657 s, 1 |
| 23351536 | bc not timed, 4 deaths | ah 1891 s, 1; ac 2095 s, 7 |
| 23320902 | bb not timed, 8 deaths | ab, ag not timed, 10 and 2 |
| 24460440 | bd, bh not timed, 19 and 16 deaths | ad, ai not timed, 13 and 5 |

`tables/deaths.txt` holds each death once; `damage_taken` marks a Brewmaster's twice where the Stagger and the blow fall together.

| check | read | |
|---|---|---|
| blood: 8 of 8 timed with no death | 7 timed, 3 with no death | failed |
| Spectral Slash at most 3 hits a key | touches: ba 5, bm 2, bi 1, others 0 (i1903oj: aa 35, af 1) | failed on ba |
| unsoaked Rimeshatter circles at most 1 | 3 of 65 (i1903oj: 6 of 83) | failed |
| no death over 40 yd from the tank on the way to an offering | none | passed |
| no Pulverize on a tank in its tomb | 3 (bb 1077 s, 1136 s; bd 1147 s) and one absorbed (bg 887 s) | failed |

A touch of an Echo deals Spectral Slash every 2 s for 12 s: `damage_taken` rows are ticks, the server log's lines are touches.

## The wave was not staged cleanly
`mplus-run play` stopped at its check of the bots: 8 blood Rogues had none of the two oils (item 243734) of the stage in the bags. Both weapons carried the oil's enchantment.
The keys had begun, so the wave was kept and followed with the tool's own watch and save (`readers/watch.py`). About 3 min of tick and perf samples are missing.

## Files
- `tables/deaths.txt`, `times.txt`, `keys.md`: every death with its cause; each gather and boss beside the own log; `mplus-run report`.
- `tables/checks-by-key.txt`, `checks-i1903oj.txt`: slashes, circles, shields, Pulverizes and offerings of each key. `echo-touches.txt`, `circles.txt`, `tank-tombs.txt`, `natures-swiftness.txt`.
- What the logged members do: `tables/logsoak.txt`, `logtombs.txt`, `logoffer.txt`, `logcarry.txt`, `logs-natures-swiftness.txt`.
- `tables/checks.txt`, `staging-check.txt`, `fed.txt`, `play.txt`: SQL, revision, tests, bots against the logged players, Well Fed, the wave.
- `readers/`: usage on the first lines of each.
