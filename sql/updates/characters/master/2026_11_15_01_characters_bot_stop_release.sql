-- Item 1055: one build-change release per step for a step_kills_bot stop (see BotQuestMgr::LoadStoppedBots).
CREATE TABLE IF NOT EXISTS `bot_stop_release` (
  `guid` BIGINT UNSIGNED NOT NULL,
  `guide_key` VARCHAR(255) NOT NULL DEFAULT '',
  `step` INT UNSIGNED NOT NULL DEFAULT 0,
  `quest_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `reason` VARCHAR(64) NOT NULL DEFAULT '',
  `stop_build` VARCHAR(64) NOT NULL DEFAULT '',
  `release_build` VARCHAR(64) NOT NULL DEFAULT '',
  `released_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
