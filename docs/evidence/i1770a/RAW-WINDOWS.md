# Raw windows (not in the tree)

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1770a/bots-events.sqlite.zst` | a0e1908591fd5f11063496e3392790a3 | the slice's event log, final copy (run_id 2: five raid finder Nek'zali kills, encounters 1-5) |
| `$RUNTIME_ROOT/evidence/i1770a/before-Server.log.zst` | b23ec9627076f6fc310f5a29326fc5a4 | the boot's Server.log (the `[3470 t=... iN]` encounter lines the per-hit table reads) |
| `$RUNTIME_ROOT/evidence/i1770a/refs/<code>.json` | see `md5sum` in the run report | `wcl-ref events 3470 --difficulty raid-finder --ref <code>#<fight> --ability 1288554 --type damage --limit 0 --json`, one per stored reference kill |
