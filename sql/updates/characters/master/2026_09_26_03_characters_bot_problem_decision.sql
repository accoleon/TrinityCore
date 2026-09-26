--
-- Player bots (local/out-of-tree): the triage ledger's `Decision` column.
--
-- `fixed` answers "did a shipped fix remove this defect?" and is deliberately
-- only set when that is true (the row then stays as history). Everything else an
-- operator concludes about an *open* row is a triage decision, and it used to
-- live nowhere: the only way to record "this row is correct behaviour" or "this
-- one needs world data" was a note outside the database, so the next pass
-- re-read the same rows and reached the same conclusions again.
--
-- `Decision` is that state. It is additive with the default 'undecided' (the
-- honest "not judged yet"), and `BotMgr::IsKnownProblemDecision` owns the
-- vocabulary (`BotMgr.cpp`), so adding a state is a one-line change there plus a
-- line here. The values as of this update:
--
--   undecided       not judged yet (the column default; what a fresh row is)
--   not_a_defect    the row records correct controller behaviour - e.g.
--                   `quest_declined` (a structural decline, by design) or a
--                   `not_takeable` condition/variant gate the guide lists for
--                   another class/race
--   bot_gap         our code is what blocks the quest (the controller cannot
--                   credit the objective, or the reward path picks the wrong
--                   source) - a fix belongs in the patch series
--   data_gap        the world database has no way to run it (no starter, no drop
--                   source, no spawn) - a fix belongs in world SQL
--   route_artifact  the guide reaches a step ahead of the content's own order (a
--                   successor is asked for before its prerequisite is rewarded,
--                   while that prerequisite is obtainable) - not a server defect
--   needs_recheck   seen but not judged this pass; re-verify against the live
--                   code before acting (a defect fixed since is only proven by a
--                   fresh sighting or its absence)
--   wont_fix        understood and deliberately not fixed in this dataset
--
-- `.bots problems decide <questId> <reason> <decision>` sets it for every
-- observed variant of a defect (the race/class column identifies the observing
-- bot, not a different defect), and `.bots problems` prints the column plus a
-- per-decision summary.
--
-- The ALTER is guarded so the file is safe to *re-apply*: the auto-updater
-- re-applies any update whose content hash changed, and a bare ADD COLUMN then
-- fails with "Duplicate column name" and takes the whole worldserver down with it.
--
SET @haveDecision := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'bot_problematic_quests' AND `COLUMN_NAME` = 'Decision');
SET @stmt := IF(@haveDecision = 0,
  'ALTER TABLE `bot_problematic_quests` ADD COLUMN `Decision` VARCHAR(32) NOT NULL DEFAULT ''undecided'' AFTER `fixed`',
  'SELECT 1');
PREPARE problemDecisionAlter FROM @stmt;
EXECUTE problemDecisionAlter;
DEALLOCATE PREPARE problemDecisionAlter;
