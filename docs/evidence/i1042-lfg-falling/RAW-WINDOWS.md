# Raw windows of i1042-lfg-falling

| name | archived path | md5 | size |
|---|---|---|---|
| Server.log of the fix run (binary 9fbbc3ab7d5b; starts at the `reload config` that turned `Bot.Dungeon.QueueWithoutPlayer` on, 2026-11-16 22:25:07 UTC) | `stacks/evidence-archive-2026-11-16/docs/evidence/i1042-lfg-falling/Server.log.fix-run-2026-11-16_22-25-07` | 30001c2a5fa247fc0a4cafb869d40d03 | 42578 bytes |
| bots-events-i1042.sqlite (the slice's structured bot events, `.backup` copy taken after the run started) | `stacks/evidence-archive-2026-11-16/docs/evidence/i1042-lfg-falling/bots-events-i1042.sqlite` | 4b60e506130564a5d5ce4a1579629794 | 18022400 bytes |

`rows.tsv` is `sqlite3 -readonly -header -separator $'\t' <archived sqlite> < rows.sql`. `acceptance.check` runs with
`tools/observe/observe slice-i1042 check docs/evidence/i1042-lfg-falling/acceptance.check` against the slice's live Server.log.
