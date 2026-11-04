-- Roadmap item 884: a `cast` step carries the spell it casts. Zygor names it as the `cast <spell>##<id>` verb or
-- as a `|cast <spell>##<id>` tag on a prose line (`Use the Runeforging ability near the Runeforge |cast
-- Runeforging##53428`); the guide compiler writes the id here (NULL on every other row).
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_step' AND COLUMN_NAME = 'spell_id');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_guide_step` ADD COLUMN `spell_id` INT UNSIGNED NULL DEFAULT NULL', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
