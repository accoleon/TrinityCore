# The Brewmaster of route 24460440 in the first gather: 10 keys at +20 to 150 s, build `e93395d5641c`

Before: i1903oq and i1903or, 20 keys. The log is run 24460440.

| check | log | before | this wave | |
|---|---|---|---|---|
| tank alive at 130 s | yes | 10 of 20 | 7 of 10 | failed (8 asked); one-sided Fisher 0.26 |
| nobody else of the party dead by 130 s | yes | 12 of 20 | 8 of 10 | passed (7 asked) |
| Elixir of Determination's shield over the last Purifying Brew's clear | 0.48-0.49 | no fixed share | 0.53-0.55 in 11 of 11 | the rule is right, the shield about 12% too large |
| Celestial Infusion, median health at the cast | 83 | 95 | 76 | changed |
| Black Ox Brew, median health at the cast | | 93 | 64 | changed |
| Purifying Brew, median health at the cast | 64 | 98 | 99 | not changed: a full bank casts it at any health |
| Fortifying Brew, casts by the controller's order above 40% health | none cast | | 9 of 10 | not changed: the order does not come through the rotation's rows |

- `tables/keys.txt`: deaths, and each brew with second and health. `elixir.txt`: each shield. `ten-second-bins.txt`: log, before and after.
- `tables/fortifying-brew.txt`: the lowest health in the 4 s after each ordered Fortifying Brew with that brew taken out: 1 of 20 was needed.
- `readers/`: run in a directory with `oq.sqlite`, `or.sqlite` and `pc.sqlite`, the three unpacked archives. `fit.py`, `fit2.py`: the shield's rule from three logs.
  `mc4.py`, `grid.py`: the replay that chose the thresholds; it gave 0.11-0.19 deaths by 110 s, the wave has 3 of 10.
