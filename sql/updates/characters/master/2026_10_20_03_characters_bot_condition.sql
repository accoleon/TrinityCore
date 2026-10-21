-- Item 745: one condition table for both compilers (tools/guide-compiler, tools/travel-compiler) and one
-- evaluator on the server (BotGuideCondition.cpp). A travel gate_id (bot_travel_edge / _greenborder / _wall)
-- is a cond_id of owner 'travel'; a leveling step names its |only / |complete conditions by only_cond /
-- complete_cond (owner 'guide') and |future by the column. Replaces bot_travel_gate and bot_guide_step_condition.
CREATE TABLE IF NOT EXISTS `bot_condition` (
  `owner`   VARCHAR(8) NOT NULL,
  `cond_id` INT UNSIGNED NOT NULL,
  `alt`     SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `kind`    VARCHAR(32) NOT NULL,
  `arg1`    INT NULL,
  `arg2`    INT NULL,
  `arg3`    INT NULL,
  `op`      VARCHAR(2) NULL,
  `negate`  TINYINT(1) NOT NULL DEFAULT 0,
  `raw`     VARCHAR(1024) NULL,
  KEY `idx_bot_condition_id` (`owner`, `cond_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

ALTER TABLE `bot_guide_step`
  ADD COLUMN `only_cond` INT UNSIGNED NULL,
  ADD COLUMN `complete_cond` INT UNSIGNED NULL,
  ADD COLUMN `future` TINYINT(1) NOT NULL DEFAULT 0;

DROP TABLE IF EXISTS `bot_travel_gate`;
DROP TABLE IF EXISTS `bot_guide_step_condition`;
