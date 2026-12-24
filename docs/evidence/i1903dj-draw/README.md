# The first gather of the logged Den of Nalorakk parties, seconds 0-130 at +24

Seven parties per wave, one per logged run. Result: not met. No build brings all seven parties through without a death.

| build | change | deaths in the seven parties | parties without a death | party wipes |
|---|---|---|---|---|
| e7635cb2248 (base, `lq34`) | - | 14 | 5 | 26019547, 26582959 (9 deaths over the window) |
| 107ee139be98 (`w1`) | the stand's own pack is struck in the log's order; tags wait for the tank | 3 | 4 | none |
| 8fbd5b9200d (`w2`) | held-spot strikes, the tank walks up to a creature on a member, swing retry 500 ms | 20 | 3 | 26019547, 26976463, 27263458 |
| 0950198bfaa (`w3`) | swing retry removed, an interrupt whose proc spills is held during the draw | 14 | 4 | 26019547, 26582959 |

Each build was played once, so the difference between two waves is not separated from chance. `w1` does not show a fix: `w3` carries
its change and both Brewmaster parties wipe there. A test build and a tidy run shared the host during `w2`; the worldserver's
tick stayed near 10 ms or below at the time, as in `w1`.

- `summary-*.txt`: per party beside its log (deaths, melee on members, the tank's strikes, the stand, the Spirit's life).
- `stand-against-log.txt`: creatures in melee and the Keen-Eyed Strikers' 1238439 on members. The logs hold as many creatures at 90 s
  as ours do, so the number of living creatures does not explain the late wipes.
- `pack-life.txt`: damage done, the tank's swings taken and the puller's stops per window.
- `readers/`: the scripts that print these files; their paths are this machine's.
