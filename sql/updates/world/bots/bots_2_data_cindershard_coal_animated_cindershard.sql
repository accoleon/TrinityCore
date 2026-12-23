-- Cindershard Coal (gameobject 377012, quest 66056 'Forging A New Future'): a use of the coal may wake an
-- Animated Cindershard (189875) beside the player, which attacks the player and drops the coal (192548).
-- The use is the chest's open (Spell::EffectOpenLock -> GameObject::Use -> OnGossipHello); filter 1 skips
-- the report-use packet that follows it, so one open rolls the chance once.
-- Animated Cindershard: hostile, and its loot carries the coal while the objective is open.

DELETE FROM `creature_loot_template` WHERE `Entry`=189875;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(189875, 0, 192548, 1, 'Cindershard Coal');

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=189875;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=189875;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `CreatureDifficultyID`, `LootID`, `VerifiedBuild`) VALUES
(189875, 0, 2289, 9, 216561, 189875, 46658),
(189875, 1, 2289, 9, 216561, 189875, 47187);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=377012;

DELETE FROM `smart_scripts` WHERE `entryorguid`=377012 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `target_type`, `target_x`, `target_y`, `comment`) VALUES
(377012, 1, 0, 0, 64, 30, 1, 12, 189875, 2, 120000, 4, 7, 2, 2, 'Cindershard Coal - On Use - Summon Creature \'Animated Cindershard\' (attacks the invoker)');
