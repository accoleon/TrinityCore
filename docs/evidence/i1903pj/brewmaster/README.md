# The Brewmaster of route 24460440 in the first gather: 12 keys at +20 to 150 s, build `f0c748268a7e`

Beside i1903pc (10 keys), i1903oq and i1903or (20 keys). The log is run 24460440. The older set in the directory above is another run's.

| check | log | i1903pc | this wave | |
|---|---|---|---|---|
| tank alive at 130 s | yes | 7 of 10 | 7 of 12 | failed (10 asked); against the 30 earlier keys (17) Fisher 0.60 |
| nobody else dead by 130 s | yes | 8 of 10 | 7 of 12 | failed (9 asked) |
| Fortifying Brew, health at the press | none cast | 49 to 100 | 57 to 100, 7 of 11 above 60 (`defensive_order.hp_pct`) | failed; the order was decided at 48 to 59 in all 11 |
| Purifying Brew, median health at the cast | 65 (three logs of +20 and more: 65, 78, 73) | 85 | 77 | failed (75 asked) |
| both Purifying Brew charges banked, share of the time (estimate) | 0.24, 0.08, 0.10 | 0.14 | 0.17 | not proven: the logs' estimate stands at the end of its search range |
| swings at the tank at 70 to 80 s, landed a second | 5.2, 1.9 | 5.9, 2.85 | 6.1, 2.51 | passed (2.53 allowed) |

The tank was alive at 95 s in 12 of 12 keys (20 of 30 before, Fisher 0.02) and at 102 s in 10 of 12 (19 of 30, 0.19). Both seconds were chosen after the wave.

- `tables/keys.txt`: every key's deaths, brews with second:health/pool, Fortifying Brew with the reason that let it out. The health there is the last sample, up to half a second old.
- `tables/fortifying-brew-reasons.txt`: the 77 moments the hold was open, with the lowest health after. "dies", 9 of the 11 casts: with no Fortifying Brew up 5 of 27 were dead within 4 s. "grave": 15 of 39.
- `tables/pack-deaths.txt`, `party-damage.txt`: of the 13 creatures of the pack the log has 11 dead at 105 s, these keys 0 to 7. The log's party has dealt 46M by 40 s, ours 4M; by 100 s 254M and 238M.
- `tables/swings.txt`, `avoidance.txt`: swings per ten seconds, attackers, share from behind. i1903pc's 2.85 is one key with 54% of the swings from behind, and a landed share of 48% against 40 to 41% in the other sets.
- `tables/relief-heal-cap.txt`: the relief's projection against the health 4 s later, 1609 seconds of 30 keys. `relief-other-tanks.txt`: the same for Blood and Guardian. `relief-runs.txt`: what a run saves.
- `tables/purifying-brew-*.txt`: casts of five logged Brewmasters, ours, and rules replayed on recorded health and pool (the health does not answer to the rule).
- `tables/last-seconds.txt`: the ten seconds before each death.
- The replay that chose i1903pc's thresholds (`mc4.py`) was not made to reproduce its keys and was not used.
- `readers/`: run in a directory with `oq.sqlite`, `or.sqlite`, `pc.sqlite`, `pj.sqlite` (the unpacked archives) and `oth.sqlite` (i1903oy's), under mplus-compare's Python.
