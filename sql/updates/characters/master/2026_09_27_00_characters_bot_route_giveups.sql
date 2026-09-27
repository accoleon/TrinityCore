--
-- Player bots (local/out-of-tree): the route cursor carries the quests the route
-- already gave up on.
--
-- `State::GivenUpQuests` is what makes a successor whose prerequisite this route
-- abandoned get recorded *once* and skipped as a unit (patches 0067/0068/0071), and
-- it lives in the controller's per-session state. A bot that logs back in on the
-- same guide - the live fleet does, on every worldserver restart - therefore starts
-- with an empty set, re-walks the abandoned chain and re-records every one of its
-- rows: the ledger's `prereq_missing` success rows climb once per login while
-- nothing about the data changed (measured live 2026-09-27: 26775 race 1 class 1 at
-- 99 occurrences, 26776 at 92, both re-hit within seconds of each relog).
--
-- The cursor row already is the bot's per-guide memory that survives a restart
-- (guide_key + step + goal). `giveups` is the same kind of memory: the entries are
-- `quest=head:reason`, ';'-separated, where `head` is the quest the route actually
-- abandoned and `reason` its ledger reason key - the two fields every refusal line
-- and successor row already name. BotMgr restores it into the resumed state, and
-- only while the ledger still holds that row open (`fixed = 0`), so closing a
-- defect with `.bots problems fix` makes the quest attemptable again.
--
-- The ALTER is guarded so the file is safe to *re-apply*: the auto-updater
-- re-applies any update whose content hash changed, and a bare ADD COLUMN then
-- fails with "Duplicate column name" and takes the whole worldserver down with it.
--
SET @haveGiveUps := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_bot_route' AND `COLUMN_NAME` = 'giveups');
SET @stmt := IF(@haveGiveUps = 0,
  'ALTER TABLE `character_bot_route` ADD COLUMN `giveups` TEXT NULL DEFAULT NULL AFTER `goal`',
  'SELECT 1');
PREPARE botRouteGiveUpsAlter FROM @stmt;
EXECUTE botRouteGiveUpsAlter;
DEALLOCATE PREPARE botRouteGiveUpsAlter;
