# i1181-run1 raw windows

Archived under `stacks/evidence-archive-2026-11-23/docs/evidence/i1181-run1/` (repo root). Each sqlite holds tables `bot` and `event`
copied from the slice's `logs/worldserver/bots-events.sqlite`; the BotPerf windows are its `Debug/perf/window` rows.

| name | what | md5 | size |
|---|---|---|---|
| bots-events-i1181-phaseA-window.sqlite | rows 1795499150000..1795500700000 ms: Phase A (timers only, f5d419d48d), entry 1795499339492 ms, window [1795499339492, 1795500539492) | b5f7b6b6744680e26efb925363f788d4 | 39526400 |
| bots-events-i1181-phaseB-window.sqlite | rows 1795500723000..1795502000000 ms: Phase B (fix, 83c7b74a77), entry 1795500745895 ms, window [1795500745895, 1795501945895) | eca3b66e135fa4730451179ae96cf1da | 33730560 |
| bots-events-i1181-windowC.sqlite | rows 1795502300000..1795503000000 ms: diagnostic window C (0efd4b3e12, out-of-nodes acted = replaced), window [1795502355082, 1795502955082) | df49fe944070621351740270fad6ff0c | 18591744 |
| sample-phaseA.jsonl | tools/observe/observe slice-i1181 sample --interval 10 --count 120, Phase A | faf48855246c7e5e4ad540bcc735e5c8 | 70956 |
| sample-phaseB.jsonl | the same, Phase B | f12db7a0ffc2e81eac3be39a356b67e4 | 71783 |
| sample-windowC.jsonl | the same, --count 60, window C | bf727c90918b1f7e21f9e8103a6b6a7f | 35602 |
