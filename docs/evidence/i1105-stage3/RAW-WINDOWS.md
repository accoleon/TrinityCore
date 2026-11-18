# Raw windows (archived outside the tree)

- stacks/evidence-archive-2026-11-17/docs/evidence/i1105-stage3/bots-events-stage3.sqlite - md5 bdd3dc81f0d758837ab25aa519fe705d - the slice's
  event log (sqlite3 .backup at 03:39 UTC). Table `run`: run_id 1 = the bots tip e00243ad982c with bot_instance_route.world_z
  imported into the slice DB (import-routes.sh --compile: boss 849 z / 0 NULL, compiled 279 z / 2794 NULL, entrance 165 z / 0 NULL),
  2 = 118dc94955 (banner 118dc94955ef, clean), 3 = 62a2e3941e (banner 62a2e3941e38, clean; adds the chase_floor_split row).
  windows.sql names the windows; walks.sql (`.read windows.sql`) queries them; walks.out is its output on this file.
  burst4.sh is the regression and face-hold staging; the Shadowfang Keep party is the finder's all-bot queue
  (Bot.Dungeon.QueueWithoutPlayer = 1, DungeonId = 8, GuideStepMaxDistanceYards = 1 in the slice's bots.conf, the party
  Halsey/Fanley/Kevyn/Phillip/Waylen staged with ./stack.sh party).
