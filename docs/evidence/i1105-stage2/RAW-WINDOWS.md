# Raw windows (archived outside the tree)

- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage2/bots-events-stage2.sqlite - md5 5f5cdcc936c34fe4fe08514a1ef63e0c - the
  slice's event log. Table `run`: run_id 1 = the bots tip bfbfca70bbe5 (baseline; the burst of 22:13:44 UTC is the window
  walks.sql reads, the earlier bursts of that run were staging attempts), 2 = b7be5766d0a3, 3 = 9af414310fde (fixed: the
  burst of 22:23:24 UTC), 4 = 768d04a6f8e5 (walk j alone, a nav link probe), 5 = a9369b1fd12f (the branch tip: the burst
  of 22:30:52 UTC, d, e and h not online). Query with walks.sql; burst.sh is the staging (every walk in one burst).
- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage2/bots-events-stage2-rerun.sqlite - md5 6cb548485019a915bb80efe15a7dad8c - the
  slice's event log after the re-run (runs 1-5 as above, plus): run_id 7 = 77ee6a9430d2 (the review fixes: TryFlyTo's
  planned-end test, DoGoto's cached walk floor, the nav link rule reverted; walk i' from 23:04:00 UTC, cut by the next
  restart), 8 = bfbfca70bbe5 (baseline of walk i', 23:08:24 UTC), 9 = 4633944f9d7e (the same code plus burst2.sh: every
  burst2.sh walk from 23:10:40 UTC, d and h staged at 23:11:24). Run labels are the last `bots eventlog label` of each run.
  Query with walks.sql (windows rerun-base-i, rerun-fixed-i, rerun-fixed; query 10 is walk i'); burst2.sh is the staging.
