# Item 1234 raw windows

- `stacks/evidence-archive-2026-11-26/docs/evidence/i1234/bots-events.i1234-7dca7da5cb.sqlite` md5 a33277882d40161b2da4f574d8018305: the slice's bot
  event log, build 7dca7da5cb, one wave of 9 finder parties from 1795723923087 (12:12:03 PST) to the
  QueueWithoutPlayer = 0 reload (about 12:55 PST). `soak-stacking.txt` (stacking.py) and `soak-tally.txt`
  (i1219-cohere/tally.py) are read from it; `baseline-233739f60b-stacking.txt` is stacking.py on the item 1219 soak.
- `stacks/evidence-archive-2026-11-26/docs/evidence/i1234/bots-events.i1234-fa1b35a15f.sqlite` md5 8a477316b4dc491504f28a1f19cc2d7a: wave 2, build
  fa1b35a15f, 9 finder parties from 1795725955368 (12:45:55 PST) to the QueueWithoutPlayer = 0 reload (13:13 PST), after
  the Den guides were imported into the slice database (`DB_CONTAINER=wow-slice-i1234-db tools/guide-compiler/import-routes.sh`;
  Den step path rows: step 17474 Sentinel of Winter 9, step 17482 Nalorakk 9). `wave2-tally.txt` and `wave2-stacking.txt`
  are read from it.
- `stacks/evidence-archive-2026-11-26/docs/evidence/i1234/bots-events.i1234-029fa7fba5.sqlite` md5 3a496f6b3f3cf4061a6890ea8cc213b5: wave 3, build
  029fa7fba5, 9 finder parties from 1795728020662 to the QueueWithoutPlayer = 0 reload. `wave3-tally.txt`,
  `wave3-stacking.txt`, `wave3-walk-rejects.txt`, `wave3-mouth.txt` are read from it; `verify2-*` and `wave2-*` are the
  same scripts on the item 1219 verify2 log (fad0bb5110, since 1795680402092) and on wave 2.
