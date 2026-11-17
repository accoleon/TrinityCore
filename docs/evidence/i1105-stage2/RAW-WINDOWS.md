# Raw windows (archived outside the tree)

- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage2/bots-events-stage2.sqlite - md5 5f5cdcc936c34fe4fe08514a1ef63e0c - the
  slice's event log. Table `run`: run_id 1 = the bots tip bfbfca70bbe5 (baseline; the burst of 22:13:44 UTC is the window
  walks.sql reads, the earlier bursts of that run were staging attempts), 2 = b7be5766d0a3, 3 = 9af414310fde (fixed: the
  burst of 22:23:24 UTC), 4 = 768d04a6f8e5 (walk j alone, a nav link probe), 5 = a9369b1fd12f (the branch tip: the burst
  of 22:30:52 UTC, d, e and h not online). Query with walks.sql; burst.sh is the staging (every walk in one burst).
