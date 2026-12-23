# Raw windows

No raw window of this set. The readers read run_id 2 of two event databases, archived by the sets that recorded them:

| set | database | md5 of the unpacked file |
|---|---|---|
| i1903qr (`qr`) | `$RUNTIME_ROOT/evidence/i1903qr/bots-events.sqlite.zst` | `d308311e15e7e81ae3e77ca247d115a5` |
| i1903qf (`qf`, the set before) | `$RUNTIME_ROOT/evidence/i1903qf/` | `8b8dcd27557dd5b65a6a0a1d691a9295` |

They need `mj.py`, `keys.py` and `ref.py` of `docs/evidence/i1903qr/readers/` (branch slice/i1903qr) at `/tmp/qw/x/r`, the pickles these
write at `/tmp/qw/qr/p` and `/tmp/qw/qf/p`, and `ref21.py`'s dump of the +21 log 22980036 at `/tmp/qy/ref21.json`. Each reader names its
table in its first line.
