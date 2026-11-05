-- Roadmap item 934: Zygor's `|petaction N` (fire slot N of the pet bar of the unit the player controls). The
-- guide compiler (`compile_guides.py --pet-action-column`) writes N on the step; NULL = no pet action.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'pet_action');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `pet_action` TINYINT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
