# i1903ms: what the gather projection expects too much of

Code work, no party ran. Input: the eight full keys of i1903mj and the older stored gathers of i1903ly (i1903ks, i1903kt, i1903ky, i1903jx, two logs). The rows were fitted and replayed on the same gathers: the tables show consistency, not a prediction.

## Error by term (`decompose.txt`)
51 judged gathers of the Blood keys, over the seconds each had; sum of the chances' exponents. Projected 9.69; the measured loss under the same constants 5.73; with all new rows 6.81. One term at a time:

| term | sum | off |
|---|---|---|
| scatter of the others' loss 1.59 to 1.22 | 6.30 | 3.39 |
| share of the rows that reaches the others .64 to .56 (not applied: the row moves with the striker's) | 8.05 | 1.64 |
| Keen-Eyed Striker's row 104k to 80k | 8.78 | 0.91 |
| kill 10 percent sooner (not supported: fought / projected .90 to 1.00) | 8.96 | 0.73 |
| healing twice | 9.69 | 0 |
| the tank's kit | 9.87 | -0.18 |

The terms overlap and do not add up. In the five reproduced +24 decisions of pulls 2 and 3 the mean chance is .42, without the patrol .25, with the scatter alone .29.
The pull 2 refusal is the patrolling Spirit of Hunger, counted as certain to come: the projection asked for the patrol without the running fight's place, the plan of the same tick had that place and logged it clear.

## Replay
`replay.txt` (all), `groups.txt` (by the tank's specialization and key, without the logs), `changed.txt` (the calls that change), `decided.txt` (the server's own decisions), `route.txt` (the reference's route), `visited.txt`.

| gathers with a death that are refused | base | tree |
|---|---|---|
| Blood +20 | 28 of 35 | **24 of 35** |
| Blood +24 | 23 of 27 | 23 of 27 |
| Brewmaster +20 | 0 of 6 | 1 of 6 |
| Brewmaster +24 | 13 of 36 | 17 of 36 |

**Blood at +20 refuses fewer of them.** Two are whole first gathers of i1903kt (17 to 18 creatures, .50 to .30 and .48 to .31; five of its six lost a member; its own scatter was 1.60). `OTHER_DEATHS` from 13 to 18 gives 24 to 26, so no constant in the fitted range brings the 28 back. The constant stays 12, though every subset fits 14.6 to 18.4 (`fit.txt`, `fit-base.txt`).

## Not shown by this set
- That the patrol correction gives the chances of `decided.txt`'s column without the patrol: that column assumes the place is found clear.
- The effect of counting hits the shields took whole: no recorded key has it.

`replay.py --set` changes the base's constants too (the two libraries share the symbols); only its tree columns hold. `groups.py` prints the base before it sets any.
`unit-tests.txt`: the gather and patrol files with a stand-in for Catch2's macros.
