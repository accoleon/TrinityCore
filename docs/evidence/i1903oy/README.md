# The value rule keeps no defensive from a member in danger: 11 full keys at +20

One wave on build `735749ac63ca`, telemetry run 2, every key watched to its end or 2000 s. Beside it: i1903on (13 keys) and i1903ov (11 keys).

| check | logs | i1903on | i1903ov | this wave | |
|---|---|---|---|---|---|
| deaths with a decided defensive ready and held in the last 5 s | | | | 1 of 17 | failed |
| Blood, presses of the rule: damage in the 8 s after | | 47 (all rows) | 79 | 77 | passed |
| Guardian, presses of the rule: damage in the 8 s after | | 45 (all rows) | 91 | 47 | passed, barely |
| tanks, all presses: health | 78 | 98 | 98 | 91 | passed |
| tanks, all presses: share of the largest hit | 16 % | 25 % | 25 % | 21 % | passed |
| tanks, damage taken off a minute | 43.3 | 53.9 | 52.5 | 54.8 | |
| others, damage taken off a minute | 16.4 | 8.6 | 10.2 | 10.9 | passed; no specialization below i1903on |
| Dark Pact a minute | 0.61 | 0.25 | 0.57 | 0.72 | passed |
| others, nothing under a press | 8.8 % | 17.4 % | 10.3 % | 15.3 % | passed |
| Avatar a minute | | 0.64 | 0.36 | 0.33 | corrected after the wave, not played |

- `tables/keys.txt`: each key's time and deaths in the three sets. `deaths.txt`: each death, its hits and what was held. `deaths-unused.txt`: what was ready, by the casts.
- `tables/bear-form.txt`: Bear Form refused by the guard plan in i1903ov, and the hits taken outside it.
- `tables/hold-replay.txt`: the release conditions on both archives before the build; `danger-presses.txt`: the presses the danger adds.
- `tables/barkskin-replay.txt`: which condition keeps the tanks' defensives, with the recorded damage in place of the prediction.
- `tables/predicted.txt`: the loss the rule expected beside what arrived. `presses.txt`: the tanks' presses by source.
- `readers/`: usage on the first lines; `presses.py` runs in a directory with the three archives and `cdids.pkl`. `acceptance.txt` comes from the readers of i1903ov.
