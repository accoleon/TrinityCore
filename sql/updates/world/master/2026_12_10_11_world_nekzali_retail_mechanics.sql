-- Nek'zali the Soulcoiler (The Venomous Abyss, DungeonEncounter 3470).
-- Uncoiling (1307890): the overflowing well's raid damage every 850 ms through Stage Two.
DELETE FROM `spell_script_names` WHERE `spell_id` = 1307890 AND `ScriptName` = 'spell_nekzali_uncoiling_overflow';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1307890, 'spell_nekzali_uncoiling_overflow');

-- Possession Barrage (1292034) strikes every player, less the farther its echo flew.
DELETE FROM `spell_script_names` WHERE `spell_id` = 1292034 AND `ScriptName` = 'spell_nekzali_possession_barrage_bolt';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1292034, 'spell_nekzali_possession_barrage_bolt');

-- Raid finder melee: a landed swing on her tank is the retail raid finder swing (89.6 k taken, amount plus absorbed).
UPDATE `creature_template_difficulty` SET `DamageModifier` = 23.5 WHERE `Entry` = 259927 AND `DifficultyID` = 17;
