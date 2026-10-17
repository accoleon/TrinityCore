--
-- Player bots (local/out-of-tree), roadmap item 513: the self-tuning daring learner.
-- bot_daring: one row per bot and pressure bucket (1..5) holding the learned retreat line (hp %)
-- and the outcome counters. bot_fight.daring_line: the line used for the fight's peak bucket.
--
CREATE TABLE IF NOT EXISTS `bot_daring` (
  `guid` bigint unsigned NOT NULL,
  `bucket` tinyint unsigned NOT NULL,
  `line` float NOT NULL DEFAULT 0,
  `wins` int unsigned NOT NULL DEFAULT 0,
  `deaths` int unsigned NOT NULL DEFAULT 0,
  `retreats` int unsigned NOT NULL DEFAULT 0,
  `updated_at` datetime NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`,`bucket`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

ALTER TABLE `bot_fight` ADD COLUMN `daring_line` float DEFAULT NULL;
