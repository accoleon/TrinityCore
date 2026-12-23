# Sentinel of Winter at +24: long wipes, Raging Squall and the second Frozen Tempest

Readers over the recorded keys (`RAW-WINDOWS.md`), no server run. `TMPDIR` is the directory of the four databases.

| table | reader |
|---|---|
| `tables/pulls.txt` | `readers/pulls.py TMPDIR`: every +24 pull, each death with its last 10 s |
| `tables/ref-fight.txt` | `readers/ref_fight.py TMPDIR` (with `click`): the logged +24 kill beside ours |
| `tables/joined.txt` | `readers/joined.py`: the creatures beside the boss by 30 s |
| `tables/squall.txt`, `tables/squall-owner.txt` | `readers/squall.py`, `readers/squall_owner.py`: Raging Squall touches and what owned the member's feet |
| `tables/soak-touch.txt` | `readers/soak_touch.py TMPDIR`: the walk before each touch under a soak order or a kick step-in |
| `tables/squall-drop.txt` | `readers/squall_drop.py TMPDIR`: where each member stood as Raging Squall began |
| `tables/ref-drop.txt` | `readers/ref_drop.py` (with `click`): the same in the logged kills |
| `tables/storm-ground.txt` | `readers/storm_ground.py DB RUN SERVERLOGS`: boss, Snowdrifts, tornadoes and pushes at each Frozen Tempest |
| `tables/offline-tests.txt` | `tests/run-offline-tests.sh` in a fresh work directory |
| `tables/tidy.txt` | the clang-tidy gate over the nine changed .cpp files and two that include the changed headers |
