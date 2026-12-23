-- Nek'zali the Soulcoiler (The Venomous Abyss, DungeonEncounter 3470).
-- Uncoiling (1307890): the overflowing well's raid damage every 850 ms through Stage Two.
-- Possession Barrage (1292034) strikes every player, less the farther its echo flew.
-- Raid finder melee: a landed swing on her tank is the retail raid finder swing (89.6 k taken, amount plus absorbed).

DELETE FROM `creature_template_difficulty` WHERE `Entry`=259927 AND `DifficultyID`=17;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`) VALUES
(259927, 17, 7360, 1203.8108, 23.5, 343119, 2097260, 65665, 259927);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1292034, 1307890);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1292034, 'spell_nekzali_possession_barrage_bolt'),
(1307890, 'spell_nekzali_uncoiling_overflow');
