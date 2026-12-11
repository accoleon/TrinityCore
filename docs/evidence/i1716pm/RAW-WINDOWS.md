# i1716pm raw windows

- `stacks/evidence-archive-2026-12-11/docs/evidence/i1716pm/bots-events.sqlite` (md5 c51bf71ad608355bd833e73b38cc943a): the slice's bot event log,
  encounters 1-5 (pull N = encounter N). Encounter 1 is the baseline on f1c7a5daf7 (the reference Discipline talents,
  roster suffix a, Mistweaver restaged alone as suffix am); encounter 2 is 6fdd8febda (movement and defensive rows,
  Leap of Faith script, adjusted talents); encounters 3-5 are the final code (df62031077: Shadow Word: Death at 20
  percent, aura and moving_cast events), suffixes c, d, e, all on nekzali.stage.
- Readers: `tools/priest.py <file> <enc> pullN-players.txt pullN-gaps.json [--json]`, i1716i's `tools/gaps.py <file>
  <enc> [--json]`, `tools/summary.py` (summary.txt), `telemetry <file|slice> encounter N --ref --players --stage
  nekzali.stage` (pullN-players.*).
- `acceptance-check.txt` is `observe check --since-boot acceptance.check` over the final code's boot, which holds
  exactly encounters 3-5.
