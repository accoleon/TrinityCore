# i1903cw raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903cw/bots-events-final.sqlite.zst` | ee8a3458127c07c30646bf4af892a9f1 | the slice telemetry database, final copy (`VACUUM INTO` at 08:09 UTC): run_id 3 = wave w (wa-wi +24, wj +2, staged 07:13-07:16 UTC) and wave x (xa-xi +24, xj +2, staged 07:43 UTC) |
| `$RUNTIME_ROOT/evidence/i1903cw/Ppm.log.zst` | 26424a43890a5b4022007c41ed01955e | the `spells.ppm` debug log with timestamps (`Appender.Ppm`, from 07:16:14 UTC after `reload config`): every PPM proc, each Tendril proc with its rolls, and each first strike with its target and verdict |
| `$RUNTIME_ROOT/evidence/i1903cw/ref-1310414-events.json.zst` | 4603fee6291abe610c69ffc341fd4f88 | `wcl-ref events 12825 --difficulty m+ --ability 1310414 --limit 0 --json` (Rq8vjW6TXLaMwYPA#1), the input of `tendril_ref.py` |
| `$RUNTIME_ROOT/evidence/i1903cw/stage-out/` | - | `./stack.sh stage` output per party |
