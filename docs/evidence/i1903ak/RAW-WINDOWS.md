# i1903ak raw windows (outside the tree)

This set made no new raw window (offline run, one boot). Its inputs are the i1903ai archive and the i1903q reference:

| file | md5 | what |
|---|---|---|
| $RUNTIME_ROOT/evidence/i1903ai/i1903ai-bots-events.sqlite.zst | f297da94043748277d10fe63d11a722e | telemetry run_id 3 (brewmaster-melee-taken.txt, resto-heal-casts.txt) |
| $RUNTIME_ROOT/evidence/i1903ai/i1903ai-Server.log.zst | d9a4305843f4b3cd9af838f176a39587 | `Blade Flurry 13877:` and `Aspect of Harmony 450711:` debug lines (bf_offline.py input) |
| $RUNTIME_ROOT/evidence/i1903ai/i1903ai-Bots.log.tar.zst | fb5bcd6da99efc66c5cd6e2f55983452 | Bots.log of the run |
| $RUNTIME_ROOT/evidence/i1903q/i1903q-ref-hoard.json.zst | 40b4f49a0bd896780499af6eaa05fd94 | reference damage events (i1903ad/ref-bf-ratio.py, i1903ah/refmul.py) |
