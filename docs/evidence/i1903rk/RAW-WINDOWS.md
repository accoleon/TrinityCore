# Raw windows of i1903rk

No server run of its own. Read from the event databases of two earlier sets, run_id 2 of each:

| database | unpacked md5 |
|---|---|
| `/home/accoleon/wowmidnight-runtime/evidence/i1903qz/bots-events.sqlite.zst` (qz: build 177c887ccf2) | 9ced6564c3b5032d2ac840c0578d57ef |
| the set before it (qr) | d308311e15e7e81ae3e77ca247d115a5 |

`stairsplit.py`, `logpath.py` and `evenkill.py` read the pickle that `load.py` of `docs/evidence/i1903qz/readers/` (branch slice/i1903qz) writes, with that set's `lib.py` as `slib`.
