# i1716s2 raw windows

- `stacks/evidence-archive-2026-12-11/docs/evidence/i1716s2/bots-events.sqlite` (md5 081852558fe65d591586c4f2c89265d0): the slice's bot event
  log over pulls 1-9 (encounter ids 1-9). Readers: `tools/idle.py <file> <encounter> [--json]`,
  `tools/sumidle.py`, `tools/pulls.py`; `tools/telemetry/telemetry <file> encounter N --ref --players --stage nekzali.stage`.
- Baseline: `stacks/evidence-archive-2026-12-11/docs/evidence/i1716a3/bots-events.sqlite` encounters 11-13 (slice/i1716a3,
  before this change), read by the same `tools/idle.py` into `baseline-a3-enc1{1,2,3}-idle.json`.

Pulls: 1 (caster cast-reach share + role stand give-back, 4 s ahead window), 2-3 (+ hunters, shielded boss's add
nearest), 4-5 (+ wide ring spot for a shield's add, 2 s window), 6 (final code: cast reach now, 1.5 yd hold slack),
7-9 (final code rebased on bots 7f5ab654e7, revision b4b8a8190e).
