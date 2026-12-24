-- Harandar campaign: Into the Lightbloom. The ride on the Haranir Petalwing, the shields and the dialogue.
-- The Lightbloom's forces and their kill credits are rows of the Harandar creatures file and the creature templates.
DELETE FROM `quest_template_addon` WHERE `ID` IN (86867, 86882);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(86882, 86866, 0),
(86867, 86882, 0);

-- 241799 is the Petalwing beside Orweyna, 241806 the one that flies.
UPDATE `creature_template` SET `npcflag` = 16777216 WHERE `entry` = 241799;
UPDATE `creature_template` SET `VehicleId` = 221, `ScriptName` = 'npc_harandar_haranir_petalwing' WHERE `entry` = 241806;
UPDATE `creature_template` SET `faction` = 14, `AIName` = 'NullCreatureAI' WHERE `entry` = 241824;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 237356;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3087 WHERE `Entry` = 241824 AND `DifficultyID` = 0;
DELETE FROM `creature_template_addon` WHERE `entry` = 241824;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(241824, '1277404');

-- The shields stand over the Lightbloom Spreaders.
DELETE FROM `creature` WHERE `guid` BETWEEN 99910601 AND 99910608;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99910601, 241799, 2694, '0', 0, 0, -1303.3, 1059.7, 1154.8, 2.23, 60, 0, 0),
(99910602, 241824, 2694, '0', 0, 0, -1450.68, 1360.3, 1109.53, 0, 60, 0, 0),
(99910603, 241824, 2694, '0', 0, 0, -1465.82, 1269.43, 1111.49, 0, 60, 0, 0),
(99910604, 241824, 2694, '0', 0, 0, -1647.54, 1102.82, 1097.34, 0, 60, 0, 0),
(99910605, 241824, 2694, '0', 0, 0, -1561.73, 1057.39, 1097.98, 0, 60, 0, 0),
(99910606, 241824, 2694, '0', 0, 0, -1690.89, 1224.89, 1148.92, 0, 60, 0, 0),
(99910607, 241824, 2694, '0', 0, 0, -1854.08, 1253.2, 1089.87, 0, 60, 0, 0),
(99910608, 241824, 2694, '0', 0, 0, -1526.16, 1040.76, 1096.56, 0, 60, 0, 0);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 241799;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(241799, 1227957, 1, 0);

DELETE FROM `spell_target_position` WHERE `ID` = 1227960;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1227960, 0, 0, 2694, -1306.3, 1064.2, 1155, 2.23);

-- The summon's effect value is the spell that seats the summoner.
DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId` = 6267;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES
(6267, 4);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1227964, 1227965);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1227964, 'spell_harandar_return_home'),
(1227965, 'spell_harandar_alndust_toss');

-- The ride is not saved: a player who logs in again calls the Petalwing anew.
DELETE FROM `spell_custom_attr` WHERE `entry` IN (1227957, 1227966);
INSERT INTO `spell_custom_attr` (`entry`, `attributes`) VALUES
(1227957, 16777216),
(1227966, 16777216);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 237356;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(237356, 0, 0, 0, 19, 86867, 143, 985650, 7, 'Orweyna - On quest 86867 accepted - conversation');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 241799;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (241799, 241824);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 241799, 1227957, 0, 0, 47, 0, 86867, 8, 0, '', 'Haranir Petalwing spell click: quest 86867 incomplete'),
(32, 5, 241799, 0, 0, 47, 0, 86867, 8, 0, '', 'The Haranir Petalwing is seen while quest 86867 is incomplete'),
(32, 5, 241824, 0, 0, 47, 0, 86867, 8, 0, '', 'The Lightbloom Shields are seen while quest 86867 is incomplete');

DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` = 460260;
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`) VALUES
(460260, 980572);

-- The texts are the client's ConversationLine rows; a conversation id is the id of its first line + 900000.
DELETE FROM `conversation_template` WHERE `Id` IN (985650, 980572);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(985650, 85650, 0, 0, 'conversation_harandar_foundation_of_aln', 0),
(980572, 80572, 0, 0, 'conversation_harandar_foundation_of_aln', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (85650, 80572);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(85650, 0, 0, 0, 0, 0),
(80572, 0, 0, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (985650, 980572);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(985650, 0, 0, 0, 237356, 117116, 0, 0, 0),
(980572, 0, 0, 0, 237356, 117116, 0, 0, 0);
