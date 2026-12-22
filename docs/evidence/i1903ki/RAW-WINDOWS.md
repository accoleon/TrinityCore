# Raw windows of i1903ki

- `/home/accoleon/wowmidnight-runtime/evidence/i1903ki/bots-events-i1903ki.sqlite.zst` md5 be134f86e30a62b067f89486a2c77513
- `/home/accoleon/wowmidnight-runtime/evidence/i1903ki/logs-i1903ki.tar.zst` md5 3f424a28bfe927db58928b32560f6ee8
- `/home/accoleon/wowmidnight-runtime/evidence/i1903ki/wcl-i1903ki.tar.zst` md5 4764e6e3ec19e87fad1efc746b74fb62
- In the store: runs 5 and 6 staged Brewmasters (names ending in a, b), run 7 the +24 wave na to nf (d5d9e22993a), run 8 the base's wave oa to of (026c51b5bed),
  run 9 the wave pa to pf and staged Brewmasters ending in c (50421ce4174), run 10 the Chi Wave build Brweaved (a8872557861).
- Read as `STORE:8:o`, `STORE:7:n`, `STORE:9:p` by `tank_rows.py`, `deaths.py` and `shuffle_up.py`. The committed `waves.txt` was read from copies cut a few minutes
  after the boss pulls; a party without a pull (`od`, `nf`) has later fights in the final store only if they came before its run ended.
- `wcl-i1903ki.tar.zst`: the Warcraft Logs pages the `*_ref.py` readers parse, and the logged builds' profiles (`reports/`).
