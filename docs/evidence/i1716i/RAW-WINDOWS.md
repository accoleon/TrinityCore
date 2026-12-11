# i1716i raw windows

- `stacks/evidence-archive-2026-12-11/docs/evidence/i1716i/bots-events.sqlite` (md5 202a2c348f4e01b98b071003abfc852d): the
  slice's bot event log over pulls 1-6 (encounter ids 1-6). Pull 1 ran revision 8f60212006 (role stand hold, pending
  impacts, idle_gap event), pull 2 cc5ffc5486 (+ threat hold), pulls 3-6 2ef70d3656 (+ soak healer rank, kept-target
  stand: the final code).
- Readers: `tools/idle.py <file> <encounter> [--json]` (the earlier run's reader, unchanged), `tools/gaps.py <file>
  <encounter> [--json]` (the server's idle_gap events by cause), `tools/summary.py <file> <idle dir> <label> <enc>:<n>...`;
  `tools/telemetry/telemetry <file> encounter N --ref --players --stage nekzali.stage`.
- Before: `stacks/evidence-archive-2026-12-11/docs/evidence/i1716s2/bots-events.sqlite` encounters 6-9 (slice/i1716s2's
  final code), read by the same `tools/summary.py` into `summary-before.txt`; its idle.py files are
  `docs/evidence/i1716s2/pull{6..9}-idle.json`.
