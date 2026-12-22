# Raw windows read by this set

This run recorded none. It reads `$RUNTIME_ROOT/evidence/<set>/bots-events-final.sqlite.zst`:

- `i1903dd` md5 94ccc2f456850f23b9c026b0d0a95bf1
- `i1903df` md5 65f3236b434b040ed7662206484366c1
- `i1903dg` md5 bd2efeee6ed3c62da0942129ae4f6cfd
- `i1903dn` md5 f8315a0848e089bdc916fa69940de6c7

The readers run from a `readers/` directory beside a `scratch/` one with the archives decompressed as `dd|df|dg|dn.sqlite`: `ours.py`, `table.py`, `cause.py`, then the others;
the `ref_*.py` ones with `uv run --with click python` (`lib.py` reads the Warcraft Logs cache).
