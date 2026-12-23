-- The trail quest out of Fairbreeze: the quest giver's follow option, the two trail areatriggers, the defender
-- credit, the monstrosity and the arrival credit, so that its sequenced objectives are credited from the world.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99880001, 99880002, 99880003);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880001, 99880001, 1, 0, 7172, -3760, 73.05, 0, '', 'Lightbloom trail - out of Fairbreeze'),
(99880002, 99880002, 1, 0, 7077, -3599, 63.91, 0, 'SmartAreaTriggerAI', 'Lightbloom trail - followed'),
(99880003, 99880003, 1, 0, 6929.4, -3590, 69.33, 0, 'SmartAreaTriggerAI', 'Lightbloom trail - arrival');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99880001, 99880002, 99880003);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99880001, 1, 36898, 0, 50, 50),
(99880002, 1, 36899, 0, 40, 40),
(99880003, 1, 99880003, 1, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id` IN (36898, 36899, 99880003);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(36898, 0),
(36899, 0),
(99880003, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=912046737 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 912046737, 0, 0, 0, 47, 0, 86741, 8, 0, '', 'Orweyna gossip: trail quest taken'),
(15, 912046737, 0, 0, 0, 48, 0, 461601, 0, 0, '', 'Orweyna gossip: trail not yet followed');

DELETE FROM `creature` WHERE `guid` IN (99880001, 99880002);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99880001, 244261, 1, 7076.27, -3584.42, 64.2454, 5.22713, 300),
(99880002, 244383, 0, 6970.17, -3598, 70.3276, 0.0335362, 30);

UPDATE `creature_template` SET `KillCredit1`=240539, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=236743;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=244383;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=244383;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(244383, 0, 6413, 11, 0.9, 0.1, 323742, 2147483976, 244383);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=236743;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(236743, 912046737);

DELETE FROM `gossip_menu` WHERE `MenuID`=912046737;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(912046737, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=912046737;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(912046737, 133725, 0, 'Let\'s follow the trail you found.');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((36899, 11), (236743, 0), (99880003, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(36899, 11, 0, 0, 46, 0, 0, 0, 0, 33, 244261, 7, 0, 'Lightbloom trail - On unit enter - Eversong Defender credit'),
(236743, 0, 0, 1, 62, 912046737, 0, 0, 0, 33, 240539, 7, 0, 'Orweyna - On follow option selected - talk credit to the invoker'),
(236743, 0, 1, 0, 61, 0, 0, 0, 0, 72, 0, 7, 0, 'Orweyna - Linked - close gossip'),
(99880003, 12, 0, 0, 46, 0, 0, 0, 0, 33, 240555, 7, 0, 'Lightbloom trail end - On unit enter - arrival credit'),
(99880003, 12, 1, 0, 60, 2000, 2000, 2000, 2000, 33, 240555, 18, 10, 'Lightbloom trail end - Every 2 seconds - arrival credit to the players inside');
