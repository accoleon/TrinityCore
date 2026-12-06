-- The guide source (bot_guide_step.source: zygor | rxp) of the route a bot_route_history row records, so XP per
-- hour compares by source. Rows written before the column existed are Zygor routes. Idempotent: the column is
-- added only when it is missing.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_route_history' AND COLUMN_NAME = 'source');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_route_history` ADD COLUMN `source` varchar(16) NOT NULL DEFAULT ''zygor'' AFTER `route_key`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
