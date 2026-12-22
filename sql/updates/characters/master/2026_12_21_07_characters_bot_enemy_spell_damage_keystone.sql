-- The learned enemy spell damage is stored without the keystone's damage factor (Challenger's Might and Xal'atath's Gift
-- on the caster), so one row serves every keystone level. `avg_scaled` and `avg_cast_scaled` are the parts of `avg_damage`
-- and `avg_cast_damage` that grow with that factor; a share of the target's health, an amount a script sets and a spell
-- that ignores its caster's modifiers are not in them.
-- The Mythic Keystone rows (difficulty 8) stored before these columns exist were learned at unknown levels: they are dropped
-- together with the columns' creation, so running the file again drops nothing. No other difficulty has a keystone factor,
-- and its rows stay as they are.
DROP PROCEDURE IF EXISTS `bot_enemy_spell_damage_keystone`;
DELIMITER //
CREATE PROCEDURE `bot_enemy_spell_damage_keystone`()
BEGIN
  IF NOT EXISTS (SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_enemy_spell_damage' AND COLUMN_NAME = 'avg_scaled') THEN
    DELETE FROM `bot_enemy_spell_damage` WHERE `difficulty` = 8;
    ALTER TABLE `bot_enemy_spell_damage`
      ADD COLUMN `avg_scaled` double NOT NULL DEFAULT 0 AFTER `casts`,
      ADD COLUMN `avg_cast_scaled` double NOT NULL DEFAULT 0 AFTER `avg_scaled`;
  END IF;
END //
DELIMITER ;
CALL `bot_enemy_spell_damage_keystone`();
DROP PROCEDURE `bot_enemy_spell_damage_keystone`;
