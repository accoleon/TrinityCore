# i1903eb raw windows

No fight was run. `$RUNTIME_ROOT/evidence/i1903eb/`:

| file | md5 | what |
|---|---|---|
| ref-events.json.zst | 8a2655c791a5730c52e11c6c1b8d4b7a | damage taken, healing and combatant info of the ten +24 kills, first 100 s (`ref_hit.py`) |
| ci.json | b5767b253d3b15c4a7304c85b682fb68 | combatant info of Rq8vjW6TXLaMwYPA#1 at the key start (`gear.py`) |
| rb.json | 5d3f7dccb7e7ea33e3e44fe57fb3e531 | 1234681 and 1234734 events of the ten kills (`wcl-ref events --json`) |

Ours: `i1903dj/bots-events-final-w5.sqlite.zst` (1a3342f6b3420aff285335a64fa8554f, run_id 8, 9) and `i1903dh/bots-events-final.sqlite.zst`
(fdb3c48fdd64b8686e5db7f79f4ef854, run_id 3, 6). The scripts read them unpacked from `scratch/`.
