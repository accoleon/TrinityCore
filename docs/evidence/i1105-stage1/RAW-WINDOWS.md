# Raw windows (archived outside the tree)

- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage1/bots-events-fixed.sqlite - md5 91b74b68290528a949850efd2c05b8d2 - the slice's event log, runs on 824d9b5c39 and 425d2a6d23 (walks a, b, c on the last run_id); query with walks.sql.
- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-baseline/bots-events-baseline.sqlite - md5 f3095b934f98d592ac40bf6b637cd9d1 - the same log on the unchanged bots tip 838fc6d052 (baseline walk a: Tavrel trips 3 and 4).
- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage1/bots-events-run2.sqlite - md5 233e0f27c12c469841e784f38db623dc - the second run's event log (table `run`: run_id 4 = the bots tip 631fdb8f8f21, walk f baseline; run_id 6 = dcfd99d296, walks a-f); query with walks-run2.sql.
