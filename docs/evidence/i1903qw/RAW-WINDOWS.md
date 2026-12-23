# Raw windows

No raw window of this set. The readers read run_id 2 of two event databases, archived by the sets that recorded them:

| set | database | md5 of the unpacked file |
|---|---|---|
| i1903qr (`qr`) | `$RUNTIME_ROOT/evidence/i1903qr/bots-events.sqlite.zst` | `d308311e15e7e81ae3e77ca247d115a5` |
| i1903qf (`qf`, the set before) | `$RUNTIME_ROOT/evidence/i1903qf/` | `8b8dcd27557dd5b65a6a0a1d691a9295` |

They need `mj.py`, `keys.py` and `ref.py` of `docs/evidence/i1903qr/readers/` (branch slice/i1903qr) at `/tmp/qw/x/r` and the pickles these
write at `/tmp/qw/qr/p` and `/tmp/qw/qf/p`.

| table | reader |
|---|---|
| `tables/throw-waves.txt` | `readers/thr.py`: each wave of 1234734, who was struck and the healer's health |
| `tables/zone-casts.txt` | `readers/amz.py`: each Anti-Magic Zone, its order and who stood in it |
| `tables/guard-replay.txt` | `readers/replay_guard.py`: the guard plan at each burst with the rule before and after |
| `tables/rides.txt` | `readers/rides.py`: each ride of the tank |
| `tables/out-of-combat-*.txt` | `readers/ooc.py`: every second out of combat by what held the tank |
| `tables/wind-waits.txt` | `readers/windidle.py`: the winds waited out with nothing to fight, and how far the next pack stood |
| `tables/wind-margin.txt` | `readers/margin.py`: the pulls begun with under 9 s to spare and the wind each member then took |
| `tables/passages.txt` | `readers/passage_walk.py`: each member's arrival at the start and the end of a passage |
