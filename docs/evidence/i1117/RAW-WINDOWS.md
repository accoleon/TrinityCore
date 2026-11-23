# i1117 raw windows

Archived under `stacks/evidence-archive-2026-11-23/docs/evidence/i1117/`:

| file | md5 |
|---|---|
| Server.log | 403456cca1ae0ac39ad1c0ef8a5a81ee |
| Bots.log | 9bf917bc2e3edb06bc1d8f692cbd2985 |
| bots-events.sqlite | a3853ff2dfbe62f3062a768c225958cf |

Pull windows (`pulls.txt`): p-1 1795423298440..1795423392714 (Server.log lines 16163-16198), p-2
1795423392717..1795423486963 (16198-16211), p-3 1795423495417..1795423589715 (16211-16222). `busy.txt` is
`docs/evidence/melee-healer-1073/busy.py` over bots-events.sqlite with `--since/--until` each pull's start/end ms;
`casts.txt` is sqlite3 over the same file (resolved rotation casts per healer, `death.died`, `spacing.posture`, the
Lightsmith armament sequence and every talent event). Relog at 1795423621544, clear at 1795423660016.
