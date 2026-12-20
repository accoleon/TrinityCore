# i1903r raw windows (outside the tree)

| file | md5 | what |
|---|---|---|
| $RUNTIME_ROOT/evidence/i1903r/bots-events-i1903r.sqlite.zst | 293143927d42b5167fc74a0c22f76247 | the run's bot event log, final copy (run_id 1; encounters 1-4: The Hoardmonger before 1-2, after 3-4) |
| $RUNTIME_ROOT/evidence/i1903r/Server-final-boot.log.zst | c2b16033f36cfc0643b0e3d2c9f5397d | Server.log of the tip's boot (no Feral Validate() or effect-mismatch line) |
| $RUNTIME_ROOT/evidence/i1903r/i1903r-ref-feral.json | 88172ac8747c3eaceab4101151693385 | `wcl-ref events 12825 --difficulty m+ --ability <Feral ids> --type damage,cast --limit 0 --json`, the reference input of `feral_compare.py` |
