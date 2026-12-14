-- bot_hazard_spell_area.area_yd: the radius of an area a script lands round its centre (a player list taken in a range)
-- when the area spell's own data carries none (the spell hits one target per cast). 0: the area spell's radius.
-- Idempotent: the column is added only when missing.
SET @c := (SELECT COUNT(*) FROM information_schema.COLUMNS
           WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_hazard_spell_area' AND COLUMN_NAME = 'area_yd');
SET @s := IF(@c = 0, 'ALTER TABLE `bot_hazard_spell_area` ADD COLUMN `area_yd` float NOT NULL DEFAULT 0 COMMENT ''the area radius when the area spell names none (a scripted area), 0: the spell''''s'' AFTER `gather_entry`', 'DO 0');
PREPARE stmt FROM @s;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- The Venomous Abyss, Sszorak: Raging Crosswinds (1285425, 1285453) expire into 1285616 on every player within 8 yd of the
-- bearer (spell_sszorak_raging_crosswinds); 1285616 is a single-target spell.
UPDATE `bot_hazard_spell_area` SET `area_yd` = 8 WHERE `trigger_spell_id` IN (1285425, 1285453) AND `trigger_kind` = 'aura';
