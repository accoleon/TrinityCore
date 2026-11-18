# Raw windows (archived outside the tree)

- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage3b/bots-events-stage3b.sqlite - md5 0ab5dfc3f160d0cd8190255ce72d570f - the slice's event log (sqlite3 .backup, 05:12 UTC).
  run_id 2 = worldserver 30cb9e4172af booted after import-routes.sh --compile (boss 849 z, compiled 279 z / 2794 NULL, entrance 165 z).
  windows.sql names the windows; walks.sql queries them. Slice config: Bot.Dungeon.PullRange = 5, QueueWithoutPlayer 1, DungeonId 8,
  GuideStepMaxDistanceYards 1; the party kept alive by .bots aura <bot> 642 add (Divine Shield, 8 s) re-applied every ~3 s.
