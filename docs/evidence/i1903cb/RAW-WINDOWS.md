# i1903cb raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903cb/bots-events-final.sqlite.zst` | 0bc8cb1fad6cc2ee24a0e132b2bc0923 | the slice telemetry database, final copy: run_id 3 = parties da-di (stopped by the logger restart), 4 = wave 1 (ea-eh +24, ei +2; build 064799b1468), 5 = wave 2 (fa-fh, fi; 919f2b62a5b), 6 = wave 3 (ga-gh, gi; 01c991d9dcc) |
| `$RUNTIME_ROOT/evidence/i1903cb/smartai-diag-lines.log.zst` | dae84b337f79f56abb79a4c418615105 | every `SmartAI diag cast:` / `SmartAI diag state:` line of the three waves' Server.log files (each line prefixed with its file: 22-54-53 = wave 1, 23-08-21 = wave 2, Server.log = wave 3); `sai_cadence.py` reads it |
