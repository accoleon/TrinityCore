# i1434 raw windows

- `stacks/evidence-archive-2026-12-04/docs/evidence/i1434/reportpal-timeline.log` md5 7abd0b28afc7ed37fa5eaf6f21e29dd0 - `telemetry i1434 timeline Reportpal --limit 0`
- `stacks/evidence-archive-2026-12-04/docs/evidence/i1434/bots-events.sqlite` md5 85ac044a1867fa64588c47aa98404f52 - the slice events file (`stacks/active/i1434/logs/worldserver/bots-events.sqlite`)

`fix-events.txt`: events 3772 (66116 accepted from Majordomo Selistra 190293), 4521 (talk to Lethanak 187119 at the report point, objective_gossip credited 427111), 4523 (Guide.quest.objective 427111 0->1), 4528 (66116 turned in), 4535 (66118 accepted).
`check-after.txt`: `observe i1434 check lethanak.check` after the migration and the run; before the migration rows 1-4 read 0, 0, 0, 85.
