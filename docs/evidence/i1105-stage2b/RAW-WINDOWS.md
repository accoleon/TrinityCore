# Raw windows (archived outside the tree)

- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage2b/bots-events-stage2b.sqlite - md5 01ddd20a59dd965bf3f9cd021bc93afd - the slice's event
  log (sqlite3 .backup). Table `run`: run_id 1 = the bots tip f1c50c657d4b (baseline: the burst of 01:19:14 UTC, walk i''
  restaged alone at 01:21:03), 2 = 97ac50959e (built before its commit, banner f1c50c657d4b+), 3 = b7a3265c6e (banner
  97ac50959e1d+), 4 = 010ff5d850 (banner b7a3265c6e0d+), 5 = 43766cda47 (banner 43766cda4771, clean: the final burst of
  01:41:25 UTC). Run labels are the last `bots eventlog label` of each run. Query with walks.sql; burst3.sh is the staging.
