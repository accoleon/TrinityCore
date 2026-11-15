-- Roadmap item 1059: Zygor's `|walk` on a step line. The guide compiler writes force_walk = 1 on such a row
-- ('Enter the tower |walk'): the bot reaches the row's point on foot, on the ground, never from the air, and a bot
-- resumed or staged past it inside the building it leads into walks through it first.
-- Idempotent: the column is added only when it is missing.
SET @has := (SELECT COUNT(*) FROM information_schema.COLUMNS
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'force_walk');
SET @sql := IF(@has = 0,
    'ALTER TABLE `bot_guide_step` ADD COLUMN `force_walk` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `no_walk`',
    'SELECT 1');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
