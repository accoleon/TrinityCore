# i979 raw windows

Archived under `stacks/evidence-archive-2026-11-12/docs/evidence/i979/` (slice-i979, boot of rev 097045505c):

| file | md5 | what |
|---|---|---|
| bots-trigger-and-return-lines.log | c36f70da4ab76a77eeff492630064f46 | trigger 503 refusal/leave, Kevyn/Phillip map changes, the ZONE_IN_COMBAT refusal |
| bots-teleport-loop-head.log | 26f2defa49949c5b744540746871fe2e | first 200 'drops movement planned before its teleport' lines (the entrance repop loop) |
| group-guide-death-rows.tsv | 56a175227ec4edf12fd0705260a62f4a | Group run/stale/wipe rows, Guide gave_up rows, Combat death rows, moveto rows |
| bots-events-boot2.sqlite | a07ae48288dcae346b9f8f0813d8ee45 | copy of the event store (main file only, no WAL) |

`i979.check` was run with `--since-boot` on that boot: 3 passed, 0 failed.
