--
-- Player bots (local/out-of-tree), roadmap item 487: stuck-at-level / stuck-on-step detection.
--
-- `bot_level_history`: one row per (bot, level), `played_s` = the bot's total played seconds
-- when it reached that level. Written by BotQuestMgr on each observed level change (REPLACE).
-- SEEDING: a bot that already exists has no row for its current level, so the first tick of a
-- session writes INSERT IGNORE (guid, current level, played now, reached_at = observation time):
-- the "level stall" clock of such a bot starts at its first observation, and a restart keeps it
-- because the existing row is never overwritten by a seed.
--
-- `character_bot_route.step_played_s`: played seconds when the cursor entered the current step,
-- so the step-dwell clock survives a relog / worldserver restart.
--
CREATE TABLE IF NOT EXISTS `bot_level_history` (
  `guid` bigint unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL,
  `played_s` int unsigned NOT NULL DEFAULT 0,
  `reached_at` datetime NOT NULL,
  `name` varchar(24) NOT NULL DEFAULT '',
  PRIMARY KEY (`guid`, `level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

SET @haveStepPlayed := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_bot_route' AND `COLUMN_NAME` = 'step_played_s');
SET @stmt := IF(@haveStepPlayed = 0,
  'ALTER TABLE `character_bot_route` ADD COLUMN `step_played_s` int unsigned NOT NULL DEFAULT 0 AFTER `giveups`',
  'SELECT 1');
PREPARE botRouteStepPlayedAlter FROM @stmt;
EXECUTE botRouteStepPlayedAlter;
DEALLOCATE PREPARE botRouteStepPlayedAlter;
