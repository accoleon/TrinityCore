-- Item 505 step 2b: the guide compiler resolves every step's place offline (map_id, area_id, loc_source)
-- and keeps Zygor's |only / |complete / |future conditions as typed rows. Every statement is idempotent
-- (information_schema guards): the guide import re-applies the guide schemas.

SET @c := (SELECT COUNT(*) FROM information_schema.columns WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'map_id');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `map_id` INT UNSIGNED NULL', 'DO 0');
PREPARE st FROM @s; EXECUTE st; DEALLOCATE PREPARE st;

SET @c := (SELECT COUNT(*) FROM information_schema.columns WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'area_id');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `area_id` INT UNSIGNED NULL', 'DO 0');
PREPARE st FROM @s; EXECUTE st; DEALLOCATE PREPARE st;

-- where the step's place came from; NULL or 'stand' = act where the bot stands, never walk to it
SET @c := (SELECT COUNT(*) FROM information_schema.columns WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'loc_source');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `loc_source` ENUM(''zone'',''manual'',''inherited'',''npc'',''poi'',''stand'',''unresolved'') NULL', 'DO 0');
PREPARE st FROM @s; EXECUTE st; DEALLOCATE PREPARE st;

-- Zygor |sticky: only loaded for now
SET @c := (SELECT COUNT(*) FROM information_schema.columns WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'sticky');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `sticky` TINYINT(1) NOT NULL DEFAULT 0', 'DO 0');
PREPARE st FROM @s; EXECUTE st; DEALLOCATE PREPARE st;

-- One row per atom of a step's |only / |complete / |future expression. Rows of one (step, role, alt) AND,
-- the alts OR, `negate` inverts one test. `kind` is a VARCHAR so a new typing needs no ALTER.
CREATE TABLE IF NOT EXISTS `bot_guide_step_condition` (
  `step_id` INT UNSIGNED NOT NULL,
  `role`    ENUM('only','complete','future') NOT NULL,
  `alt`     SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `kind`    VARCHAR(32) NOT NULL,
  `arg1`    INT NULL,
  `arg2`    INT NULL,
  `arg3`    INT NULL,
  `op`      VARCHAR(2) NULL,
  `negate`  TINYINT(1) NOT NULL DEFAULT 0,
  `raw`     VARCHAR(255) NULL,
  KEY `idx_bot_guide_step_condition_step` (`step_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
