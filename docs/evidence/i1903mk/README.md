# Why the next pull comes late over the trash of a +24 key

Code work: no party ran on the corrections. Before: the parties of Blood, Holy Paladin, Subtlety, Arms, Elemental in the archives of i1903ks (run_id 4) and i1903ky (run_id 3), 14 at +24
and 10 at +20, builds older than this branch. The log: nMqTCFLx9XH31vG6#14, its creatures from i1903mh's `log.json`.

- `waves-log.txt`, `waves-24.txt`, `waves-20.txt`: a line a trash wave (`readers/wavetable.py`): creatures alive before it, their health left, creatures drawn; ours also when the puller left,
  the seconds to the first hit, the rule that refused last and the seconds each rule stood. The log gives first hits, not departures: its health left is by time.
- `causes.txt`: creature-seconds short of 5.0 a combat second, by the rule in force, before and after a member's death (`readers/causes.py`).
- `replay.txt`: the departures asked again (`readers/depart.py`), `base` with the projection of the base commit, `after` with the corrections. Recorded lives, stretched as damage n^0.45
  stretches them. It shows the order, not the result.
- `unit-tests.txt`: `BotDungeonPrepRules.cpp` and `BotPullerRules.cpp` with a small stand-in for Catch2's macros; the full suite was not run.

Only creatures of the instance count: parties that left the dungeon fight on elsewhere (map 2858) in the same archives, and counting those lowers creatures per second and overlap.
An overlap here is a wave that begins while a creature of any earlier wave lives. Parties are compared up to the first death of a stretch of fighting where it says so.

`readers/party.py` writes the input from the unpacked archives (LOGCDS: the directory of i1903mh's `logcds.py`; needs click). Raw and work files:
`/home/accoleon/wowmidnight-runtime/evidence/i1903mk/work/` (`party.json`, `build1.log`, `boot.log`, `depart.txt`).
