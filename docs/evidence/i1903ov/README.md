# Own defensives by the damage they take off, on 11 full keys at +20

One wave on build `2bd91bd5e3f4`, telemetry run 2. The commit after it corrects the rule and has not run on a server.
Set i1903on (13 keys) and the logs of the stage library stand beside it.

| check | logs | i1903on | this wave | |
|---|---|---|---|---|
| tanks: largest hit of the damage under it, at most 20 % | 16 % | 25 % | 25 % | failed |
| tanks: health at the press, at most 90 | 78 | 98 | 98 | failed |
| tanks: damage rate, at least 1.0 | 1.3 | 1.0 | 1.0 | at the limit |
| others: presses with nothing under them, at most 18 % | 8.8 % | 17.4 % | 10.3 % | passed (i1903on is under the limit too) |
| Dark Pact a minute, at least 0.4 | 0.61 | 0.25 | 0.57 | passed |
| deaths with a fitting defensive ready and unused in the last 3 s | | 13 of 61 | 15 of 71 | failed |

| | i1903on | this wave |
|---|---|---|
| route `blood` | 7 of 8 timed, 15 deaths | 6 of 6 timed, 3 deaths (1600, 1644, 1715, 1768, 1802, 1851 s) |
| 24953478 | 1591 s, 0 deaths | not timed, 15 deaths |
| 23351536 | not timed, 4 deaths | not timed, 16 deaths |
| 23320902 | not timed, 8 deaths | not timed, 8 deaths |
| 24460440, two keys | not timed, 35 deaths | not timed, 29 deaths |

`mplus-run` stopped watching a key it could not time any more; i1903on was watched to 2000 s, so the deaths of the untimed keys are not over equal lengths.

## Faults of the rule in this wave, corrected in the commit after it
- It counted creatures on their way at a member in full: for a tank on the move 174 % of health predicted, 67 % arrived (`tables/choices-predicted.txt`).
- Casts under a kick order counted as damage.
- Avatar 107574 carries a small area reduction and was held as a defensive: about half as many went out as in i1903on.
- A held defensive was let go only when the member dies without it; in 4 of the 15 deaths a row asked for a held one.

The timeline without the arrivals, its streams carried on to 8 s, reads 74 and 64 % (others), 214 and 193 % (tanks) in its heaviest tenth (`tables/predictors-i1903on.txt`).

## Files
- `tables/acceptance.txt`: the checks, damage taken off a minute per specialization, each spell. `deaths.txt`, `deaths-unused.txt`, `deaths-i1903on.txt`.
- `tables/study-presses.txt`, `study-signs.txt`: how the logged members press. `replay-logs.txt`, `replay-on.txt`, `replay-sweep.txt`: the rule replayed before the build.
- `tables/checks.txt`, `play.txt`: SQL, revision, tests, the wave. `readers/`: usage on the first lines of each.
