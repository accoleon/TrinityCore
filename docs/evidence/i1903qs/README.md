# Den of Nalorakk: the boss ability table against the reference

Set read: `i1903qf` run 2 (four parties at +20, four at +24), reference mplus-ref 26968381 (+24). No server run of its own.

- `accept-reader.patch`: the corrected `tools/mplus-compare` (reader, README, tests), for `git apply` in the root repo.
- `kills.json`: the boss pulls of 13 logged kills of the reference's group (Blood, Holy, Subtlety, Elemental, Arms; +21 to +25), for
  `accept --kills`. Written by `readers/kills.py` from `readers/runs.json`; the eleven new logs were fetched by `readers/fetch.py`.
- `tables/failed-rows-20-before.txt`: the 45 failed points of the uncorrected table. `failed-rows-20-after.txt`, `failed-rows-24-after.txt`:
  what is left with the patch and `kills.json`.
- `tables/accept-{20,24}-{before,one-reference,with-kills}.txt`: the whole tables.
- `tables/logged-kills-against-each-other.txt`: the reference and WCL VqtQ1w4mBkYLD68A#29 held against each other both ways, every hit scaled
  by 1.5 and 0.6, and the rows logged kills fail against the reference.
- `tables/pile-choice-*.txt`: which supply pile The Hoardmonger takes. In the 50 logged choices between two or three piles the distance to
  the pile creature (the script's rule) and to the point he casts from name the same pile, so the logs do not tell the rules apart. On our
  sets the two rules differ in 5 leaps. The script is unchanged.
- `tables/divine-shield-first-bellow.txt`: the Holy Paladin's Divine Shield ordered for the first Ravenous Bellow in two of four keys.
- `tables/offline-tests.txt`, `tables/reader-tests.txt`: the test runs.
- `readers/`: the scripts, with their work directory `/tmp/qs` written into some of them.
