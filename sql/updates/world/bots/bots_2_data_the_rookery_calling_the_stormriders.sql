-- Calling the Stormriders (80022). Baelgrim (222177) waits outside the Stormperch at the quest's point and brings a player on the
-- quest into The Rookery (map 2648). Inside, no walk joins the Stormperch, the platform of Kyrioss and Stormguard Gorren and
-- the floor below: a Stormrook (209538) flies up, the Stormrook Feather (217339) leads down to the Voidstone Monstrosity
-- (207207), whose death is the credit "Corruption purged from the Stormperch", and the Stormrook (222818) below flies back out.
-- A player without a group enters the follower difficulty (205; npc_baelgrim_calling_the_stormriders sets it). The server has no
-- followers, so only the rides and the Monstrosity stand there, its health and damage lowered for one player.
-- The rides are instant. Estimates: the landing points and the Feather's place on the platform (floor heights are the
-- navmesh's), and the Monstrosity's follower health and damage; it stands on the ring around the quest's map point. Its scaling is that of Kyrioss (209230).

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (209538, 217339, 222177, 222818);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry` IN (222177);
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry` IN (209538, 217339, 222818);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (209538, 217339, 222818);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(209538, 434625, 1),
(217339, 434625, 1),
(222818, 434625, 1);

DELETE FROM `creature` WHERE `guid` BETWEEN 99640000 AND 99640004;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99640000, 222177, 2552, 0, 0, '0', 0, 2800, -2209, 266.9, 4.7, 30, 0, 0),
(99640001, 217339, 2648, 14938, 15328, '1,2,8,23,205', 0, 2806, -1668, 331.8, 1.57, 5, 0, 0),
(99640002, 222818, 2648, 14938, 15328, '1,2,8,23,205', 0, 2847.73, -1601.84, 9.1, 3.1, 5, 0, 0),
(99640003, 207207, 2648, 14938, 15328, '1,2,8,23,205', 0, 2775, -1613, 9.5, 5.5, 604800, 0, 0),
(99640004, 209538, 2648, 14938, 15328, '205', 0, 2799.48, -2066.84, 249.741, 4.7, 5, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (222177);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(222177, 10222177);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10222177);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10222177, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10222177);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10222177, 122130, 0, 'Let''s go. <Queue for follower dungeon.>', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (209538, 217339, 222818) AND `id` BETWEEN 0 AND 0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (222177) AND `id` BETWEEN 0 AND 3;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(222177, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 218514, 0, 7, 0, 0, 0, 0, 'Baelgrim - OOC LOS player 20 yd - Quest Credit'),
(222177, 0, 1, 2, 62, 10222177, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Baelgrim - On option selected - Close Gossip'),
(222177, 0, 2, 3, 61, 0, 0, 0, 0, 0, 33, 218516, 0, 7, 0, 0, 0, 0, 'Baelgrim - On option selected - Quest Credit'),
(222177, 0, 3, 0, 61, 0, 0, 0, 0, 0, 62, 2648, 0, 7, 2799.96, -2174.89, 266.837, 1.586, 'Baelgrim - On option selected - Carry The Player'),
(209538, 0, 0, 0, 73, 0, 0, 0, 0, 0, 62, 2648, 0, 7, 2800, -1655, 331.0, 1.57, 'Stormrook - On spellclick - Carry The Player'),
(217339, 0, 0, 0, 73, 0, 0, 0, 0, 0, 62, 2648, 0, 7, 2800, -1652, 8.8, 1.57, 'Stormrook Feather - On spellclick - Carry The Player'),
(222818, 0, 0, 0, 73, 0, 0, 0, 0, 0, 62, 2552, 0, 7, 2800, -2206, 266.9, 1.57, 'Stormrook - On spellclick - Carry The Player');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10222177 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (222177);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 222177, 0, 0, 9, 0, 80022, 0, 0, '', 0, 'Baelgrim - only while the quest is taken'),
(15, 10222177, 0, 0, 0, 9, 0, 80022, 0, 0, '', 0, 'Baelgrim - only while Calling the Stormriders is taken'),
(15, 10222177, 0, 0, 1, 28, 0, 80022, 0, 0, '', 0, 'Baelgrim - or while Calling the Stormriders is complete: a player sent out of the instance goes back in');

UPDATE `creature_template` SET `ScriptName`='npc_baelgrim_calling_the_stormriders' WHERE `entry`=222177;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=207207 AND `DifficultyID`=205;
UPDATE `creature_template_difficulty` SET `LevelScalingDeltaMin`=2, `LevelScalingDeltaMax`=2, `ContentTuningID`=2973 WHERE `Entry`=207207 AND `DifficultyID` IN (0, 2);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`)
SELECT `Entry`, 205, 2973, `HealthScalingExpansion`, 6, `ManaModifier`, `ArmorModifier`, 0.5, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2` FROM `creature_template_difficulty` WHERE `Entry`=207207 AND `DifficultyID`=0;

-- A player who dies inside is sent to the entrance on the Isle of Dorn.
DELETE FROM `graveyard_zone` WHERE `ID`=100066 AND `GhostZone`=14938;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(100066, 14938, 'The Rookery - Exit');
