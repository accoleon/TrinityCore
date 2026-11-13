# Raw windows (item 967)

Archived under `stacks/evidence-archive-2026-11-12/docs/evidence/item-967-stormwind-landing/`:

| file | md5 | what |
|---|---|---|
| stormwarr-steer-3494-3800.psv | 0e5406830ee5cbc4aa9c1dcd9f9d7441 | slice telemetry, bot Stormwarr, Travel.steer/executor rows: baseline stage B 3494-3591 (rev 27abd29), after-fix stage B 3635-3658 (rev 22d7a79), corridor experiment 3690-3748, moveto probes 3756-3796 |
| routes.jsonl, routes2.jsonl | e0d4574334aeebd93a106880684f40d0, 1f20d737346192438dd1bd7cc653fc4d | dev-tools/nav-links --routes inputs (landing, flight master, street, target) |
| bfs.py, bfs2.py | 0ffd34f3b23035daad163d135565c2cc, a7693dcfecaddc774229069c6d3275c5 | uncapped polygon BFS over data/mmaps map 0 (nav-links mesh reader) |
