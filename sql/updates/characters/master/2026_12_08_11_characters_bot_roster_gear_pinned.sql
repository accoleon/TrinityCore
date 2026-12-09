-- Player bots (local/out-of-tree): `character_bot_roster.gear_pinned` - 1 while a stage file's exact `gear` set pins the
-- bot's equipment, so the automatic gear pass leaves it alone across restarts. Cleared with the row by `.bots delete`
-- and by an operator's `.bots gear <bot> provision`.
-- Idempotent: the column is added only when missing.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_bot_roster' AND COLUMN_NAME = 'gear_pinned');
SET @s := IF(@c = 0, 'ALTER TABLE `character_bot_roster` ADD COLUMN `gear_pinned` TINYINT UNSIGNED NOT NULL DEFAULT 0', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
