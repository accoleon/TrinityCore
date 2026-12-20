# i1903ab raw windows (outside the tree)

| file | md5 | what |
|---|---|---|
| $RUNTIME_ROOT/evidence/i1903ab/i1903ab-bots-events.sqlite.zst | 4b5c3369b2f74182cba58d955fe93c6e | the slice's telemetry, final copy (runs 1-6; run_id 6 = parties e +2 and f +24 on 981911f9af4, encounter 1 The Hoardmonger) |
| $RUNTIME_ROOT/evidence/i1903ab/i1903ab-dmgcalc-ef.log.zst | a3995fdf8e8d1087cfd8c7f5d27a2ea6 | the spells.dmgcalc DmgDone lines of parties e and f (input of prehit_compare.py) |
| $RUNTIME_ROOT/evidence/i1903ab/i1903ab-Server.log.zst | f15e66b16ac50cef51c9f625b251eef8 | Server.log of the run_id 6 boot (debug lines, Den of Nalorakk script lines) |
| $RUNTIME_ROOT/evidence/i1903ab/i1903ab-Bots.log.zst | c956bbb3b4da86f45473ff66785ad228 | Bots.log files of the slice (all boots) |

Reference inputs: `$RUNTIME_ROOT/evidence/i1903q/i1903q-ref-hoard.json.zst` (md5 40b4f49a0bd896780499af6eaa05fd94) and
`i1903q-ref-casts.json.zst` (b92cb584b96dd7c6120651f1689ba5f0), named in slice/i1903q's RAW-WINDOWS.md. The crash core dump was not kept
(its binary 00ec60b23b63 was replaced); the backtrace is `crash-backtrace.txt`.
