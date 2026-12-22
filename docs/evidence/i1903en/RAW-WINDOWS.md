# Raw windows read by this set

This run recorded none. Read, under `$RUNTIME_ROOT/evidence/`:

| path | md5 |
|---|---|
| `i1903dd/bots-events-final.sqlite.zst` | 94ccc2f456850f23b9c026b0d0a95bf1 |
| `i1903df/bots-events-final.sqlite.zst` | 65f3236b434b040ed7662206484366c1 |
| `i1903dg/bots-events-final.sqlite.zst` | bd2efeee6ed3c62da0942129ae4f6cfd |
| `i1903dn/bots-events-final.sqlite.zst` | f8315a0848e089bdc916fa69940de6c7 |

The readers run in one directory with these decompressed as `dd|df|dg|dn.sqlite`, in this order: `load.py` per set, `sec.py`, `refs.py` and
`secref.py` (`uv run --with 'click>=8.5,<9' python`), then the others. `c62.py` and `feast.py` also read `state.pkl` of `../i1903ef/readers/state.py`.
