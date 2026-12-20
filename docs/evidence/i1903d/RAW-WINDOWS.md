# i1903d raw windows

- `$RUNTIME_ROOT/evidence/i1903d/bots-events-i1903d.sqlite.zst` (md5 5beea5a418c226dba9068814f1645b99): the slice's
  bots-events database after the check, runs 2 (stopped a/b start), 3 (the check, instances 3 and 4) and 4 (the restart
  of the last build, no run).
- `$RUNTIME_ROOT/evidence/i1903d/bots-events-i1903d-round2.sqlite.zst` (md5 db6dcae6a2067a4b7ab97e3acb440fae): the
  slice's bots-events database after round 2 (rebased onto bots da2c14a9b78), run_id 6 = the check (suffixes e/f,
  instances 3 and 4); runs 5 and below are boots without a run.
