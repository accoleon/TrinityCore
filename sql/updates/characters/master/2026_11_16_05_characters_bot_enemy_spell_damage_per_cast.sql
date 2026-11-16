-- Item 1033: the learned enemy spell damage per cast instance. `avg_damage` / `hits` stay the moving
-- average of one direct spell hit (item 995). The new columns are the moving average over the last 20
-- cast instances of (creature entry, spell, difficulty): the total damage one cast did one victim
-- (periodic ticks and triggered-spell hits credited to the cast spell, a melee swing to spell id 0),
-- the hits per cast, the cast's duration in ms, and the cast count. Idempotent: each column is added
-- only when it is missing.
DROP PROCEDURE IF EXISTS `bot_enemy_spell_damage_per_cast`;
DELIMITER //
CREATE PROCEDURE `bot_enemy_spell_damage_per_cast`()
BEGIN
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'avg_cast_damage') THEN
    ALTER TABLE `bot_enemy_spell_damage` ADD COLUMN `avg_cast_damage` double NOT NULL DEFAULT 0 AFTER `hits`;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'avg_cast_hits') THEN
    ALTER TABLE `bot_enemy_spell_damage` ADD COLUMN `avg_cast_hits` double NOT NULL DEFAULT 0 AFTER `avg_cast_damage`;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'avg_cast_ms') THEN
    ALTER TABLE `bot_enemy_spell_damage` ADD COLUMN `avg_cast_ms` double NOT NULL DEFAULT 0 AFTER `avg_cast_hits`;
  END IF;
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'casts') THEN
    ALTER TABLE `bot_enemy_spell_damage` ADD COLUMN `casts` int unsigned NOT NULL DEFAULT 0 AFTER `avg_cast_ms`;
  END IF;
END //
DELIMITER ;
CALL `bot_enemy_spell_damage_per_cast`();
DROP PROCEDURE `bot_enemy_spell_damage_per_cast`;
