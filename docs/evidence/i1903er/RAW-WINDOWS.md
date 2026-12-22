# Raw data outside the tree

| file | read by | md5 |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903ec/ev.pickle.zst` (cached Warcraft Logs events of 24 Den of Nalorakk reports) | `lengths.py` | 13f07807a2a5133d73d04787a71cd114 |
| `$RUNTIME_ROOT/evidence/i1903df/bots-events-final.sqlite.zst` | `ours.py`, `bladestorm-share.py` | 65f3236b434b040ed7662206484366c1 |
| `$RUNTIME_ROOT/evidence/i1903dg/bots-events-final.sqlite.zst` | same | bd2efeee6ed3c62da0942129ae4f6cfd |
| `$RUNTIME_ROOT/evidence/i1903dj/bots-events-final-w5.sqlite.zst` | same | 1a3342f6b3420aff285335a64fa8554f |

Decompress before use (`zstd -d`). `bots-events-final.sqlite.zst` of i1903dj was not read.
