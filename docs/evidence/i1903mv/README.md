# The seconds between two pulls in the three fastest +20 keys

Code work: no party ran on the corrections. Before: the keys of i1903mj (finishes 2177 s `aa`, 2033 s `ca`, 2163 s `cb`; limit 1921 s). The log: nMqTCFLx9XH31vG6#14.

- `gapcause.txt`: the seconds without a fight by cause, per key (`readers/gapcause.py`); `gaps.txt`: each such stretch, its way and its straight line (`readers/gaps.py`).
- `farpulls.txt`: for each stretch the rule that refused the next pull beside the fight before it, and the seconds another `Bot.Dungeon.OverlapPullYards` would free (`readers/farpulls.py`).
  The whole stretch is counted, its waits too: an upper bound.
- `replay.txt`: the seconds the corrections save (`readers/replay.py`). The healer, draw and wind lines come from the recorded events; the gate line is read by hand from three timelines.
  Nothing after a saved second is played again, and a healer that begins a pull with less mana is not modelled: an estimate.
- `unit-tests.txt`: `BotGateRules.cpp` (without its BotTravelMgr case), `BotDungeonPrepRules.cpp` and the two leave and walk-on cases of `BotShelterPlan.cpp`, with a small stand-in for
  Catch2's macros; the full suite was not run. The way's goal, the member's own leap and the far draw are bound to the game objects and have no unit case.

The readers take the pickles of i1903mj's `readers/mj.py`. Raw and work files: `RAW-WINDOWS.md`.
