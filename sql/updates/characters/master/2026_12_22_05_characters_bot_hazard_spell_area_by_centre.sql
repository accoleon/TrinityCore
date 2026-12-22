-- bot_hazard_spell_area.by_centre: the area strikes the players whose centre lies within its radius (its script filters the target
-- list by centre), so a player's combat reach is not added to it.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_spell_area' AND COLUMN_NAME = 'by_centre');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_hazard_spell_area` ADD COLUMN `by_centre` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''1: strikes by the player centre, its combat reach not added'' AFTER `drop_edge`', 'DO 0');
PREPARE st FROM @s;
EXECUTE st;
DEALLOCATE PREPARE st;

-- Nalorakk's Echoing Maul: the mark on a player and the Echoes' own cast (spell_nalorakk_echoing_maul_damage).
UPDATE `bot_hazard_spell_area` SET `by_centre`=1 WHERE `trigger_spell_id` IN (1242869,1242976);
