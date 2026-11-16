-- Roadmap item 1021: Zygor's leading `collect|loot|buy N` count of a step. The guide compiler
-- (`compile_guides.py --item-count-column`) writes N on the step; NULL = no count (one item).
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'item_count');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `item_count` INT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
