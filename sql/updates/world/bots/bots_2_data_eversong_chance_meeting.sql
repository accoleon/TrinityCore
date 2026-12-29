-- Eversong Woods, Chance Meeting: an invisible trigger at the meeting point credits the arrival of each player on the
-- quest and summons an ambusher for them. The ambusher is the player's own: nobody without the quest is attacked.
-- The kill fills the ambusher's loot before it gives the kill credit, and the item's objective opens only with that
-- credit: a row that requires the quest drops nothing. Only the player on the quest can fight the ambusher.
-- Summon: despawns 60 seconds out of combat (4), a corpse included; flags 7: personal, owned by the player, attacks the player.
-- The events have no cooldown, so each player of a group that arrives together gets the credit and an ambusher.
-- The meeting is credited once. A player whose ambusher or its corpse is gone with the quest still open gets another.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=244433 AND `SourceGroup` IN (1, 3);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 244433, 0, 0, 47, 0, 86622, 8, 0, '', 0, 'Scout Area Trigger - meeting while Chance Meeting is in progress'),
(22, 1, 244433, 0, 0, 48, 0, 461630, 0, 0, '', 0, 'Scout Area Trigger - meeting until it is credited'),
(22, 3, 244433, 0, 0, 29, 0, 244434, 50, 0, '', 1, 'Scout Area Trigger - another ambusher while none is alive'),
(22, 3, 244433, 0, 0, 29, 0, 244434, 50, 1, '', 1, 'Scout Area Trigger - another ambusher while no corpse lies there'),
(22, 3, 244433, 0, 0, 47, 0, 86622, 8, 0, '', 0, 'Scout Area Trigger - another ambusher while Chance Meeting is in progress'),
(22, 3, 244433, 0, 0, 48, 0, 461630, 0, 1, '', 0, 'Scout Area Trigger - another ambusher after the meeting is credited');

DELETE FROM `creature` WHERE `guid`=99899402;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `spawntimesecs`) VALUES
(99899402, 244433, 6152.9, -4256.62, 27.85, 300);

DELETE FROM `creature_loot_template` WHERE `Entry`=244434;
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Comment`) VALUES
(244434, 0, 243221, 'LoreWalker quest item drop (gen_lw_quest_item_creature_loot.py)');

UPDATE `creature_template` SET `faction`=35, `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry`=244433;
UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry`=244434;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=244434;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `GoldMax`, `GoldMin`) VALUES
(244434, 0, 6413, 11, 0.3, 0.1, 323779, 2147483720, 244434, 23113, 15408);

DELETE FROM `smart_scripts` WHERE `entryorguid`=244433 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(244433, 0, 0, 1, 10, 1, 40, 1, 33, 244433, 0, 0, 0, 7, 0, 0, 0, 0, 'Scout Area Trigger - Player Within 40 Yards - Credit The Meeting'),
(244433, 0, 1, 0, 61, 0, 0, 0, 12, 244434, 4, 60000, 7, 8, 6158.05, -4256.06, 27.9548, 0.582841, 'Scout Area Trigger - Linked - Summon Cultist Ambusher'),
(244433, 0, 2, 0, 10, 1, 40, 1, 12, 244434, 4, 60000, 7, 8, 6158.05, -4256.06, 27.9548, 0.582841, 'Scout Area Trigger - Player Within 40 Yards - Summon Cultist Ambusher Again');
