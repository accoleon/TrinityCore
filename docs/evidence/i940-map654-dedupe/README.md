# i940 map 654 dedupe

- `generate.py rows.tsv excl.tsv out.txt` - the guid-list generator for
  `sql/updates/world/master/2026_11_05_03_world_worgen_starter_map654_dedupe.sql` (inputs: the two queries in the
  migration header, run against the slice world DB before the update); printed `TOTAL 885 step1 869`.
- `exclusions.sql` - the excluded-guid union.
- `data.check` / `data.check.out` - acceptance 1 (data invariants), `observe <slice> check --since-boot`.
- `stage.sh` - the staging script (from `hold/slice-i940`, unchanged).
- `run.check` / `run.check.out` - acceptance 2-3 (warrior 14382, druid 14222), after a map-654 respawn restock.
- `credits.txt` - the credit / step-failed / relog events (bots-events.sqlite, UTC).
- `stage-warr.txt`, `stage-druid.txt` - the staging console replies.
