-- Truth of the Past (92505), The Soul Price (92506) and A More Potent Foe (92507): the Illidari Gateways between Voidstorm and Eredath
-- on Argus, the spirits of Eredath and the vision of Illidan and Xe'ra. The objects, their spells, the credits, the models and the dialogue
-- are the client's; the places are those of the quests' points of interest and of the leveling guides, on the floor of the map.
-- A conversation id is the id of its first spoken line + 900000; 987738 starts with a pause.

-- The gateways. 1257564 credits "Enter the Illidari Gateway" and teleports; the trigger at its end credits the arrival. The gateway
-- to Argus stays until A More Potent Foe is rewarded, so a player who leaves Argus early can return. The gateway to Voidstorm stays from Truth of the Past on, so a player who dies or logs in on
-- Argus has a way back. Its spell 1258057 carries the credit as effect 340, which the core does not handle: the object's script gives it.
-- Estimates: the orientation of both objects (turned to the landing) and both landings, a few yards in front of the other gateway in the
-- direction of the teleport effect's facing.
DELETE FROM `gameobject` WHERE `guid` IN (99402300, 99402301);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99402300, 579120, 2771, '0', 878.86, -605.79, -131.45, 5.4234, 0, 0, 0.416773, -0.909010, 120, 255, 1),
(99402301, 580116, 1669, '0', 6331.53, 9810.75, -26.62, 2.2845, 0, 0, 0.909571, 0.415549, 120, 255, 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` IN (579120, 580116);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(32, 8, 579120, 0, 47, 92505, 74, 0, 'Illidari Gateway to Argus visible if Truth of the Past is taken, complete or rewarded'),
(32, 8, 579120, 0, 47, 92507, 64, 1, 'Illidari Gateway to Argus visible if A More Potent Foe is not rewarded'),
(32, 8, 580116, 0, 47, 92505, 74, 0, 'Illidari Gateway to Voidstorm visible if Truth of the Past is taken, complete or rewarded');
DELETE FROM `spell_target_position` WHERE `ID` IN (1257564, 1258057);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1257564, 0, 0, 1669, 6326, 9817, -26.62, 2.2845),
(1258057, 1, 0, 2771, 882.5, -610, -131.37, 5.4234);
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 580116;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 580116 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(580116, 1, 0, 0, 64, 0, 100, 0, 33, 253147, 7, 'Illidari Gateway to Voidstorm - On use - Credit the portal of A More Potent Foe');

-- The graveyards of Eredath: without a link a player who dies there is sent to the default graveyard of the faction, on another map.
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 8701 AND `ID` IN (6103, 6211, 6212, 6213, 6214, 6215, 6216);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(6103, 8701, 'Eredath - Exodus Point GY'),
(6211, 8701, 'Eredath - Azurelight Square GY'),
(6212, 8701, 'Eredath - Conservatory of the Arcane GY'),
(6213, 8701, 'Eredath - Kil''jaeden''s Terrace GY'),
(6214, 8701, 'Eredath - Isolon GY'),
(6215, 8701, 'Eredath - Arinor Gardens GY'),
(6216, 8701, 'Eredath - Shadowguard Incursion GY');

-- The spirits. All six kinds give "Spirits released" by their KillCredit1. Estimates: the hostile faction, the number, places and kinds of
-- the spawns (30 inside the quest's area, on the navmesh, 20 yd or more apart), the respawn of 90 s, the wander distance, and Voidstorm's
-- level band (80-90) in place of the missing one. They have melee attacks only: no source names their abilities.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (252210, 252212, 252213, 252214, 252215, 252216);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3321 WHERE `Entry` IN (252210, 252212, 252213, 252214, 252215, 252216) AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` BETWEEN 99402300 AND 99402329;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99402300, 252212, 1669, '0', 6246.3, 9861.2, -26.22, 0.0, 90, 4, 1),
(99402301, 252210, 1669, '0', 6227.0, 9877.7, -25.27, 2.4, 90, 4, 1),
(99402302, 252213, 1669, '0', 6249.9, 9896.5, -25.28, 4.8, 90, 4, 1),
(99402303, 252216, 1669, '0', 6220.1, 9903.5, -25.29, 0.92, 90, 4, 1),
(99402304, 252214, 1669, '0', 6243.0, 9919.5, -25.27, 3.32, 90, 4, 1),
(99402305, 252212, 1669, '0', 6268.7, 9925.4, -25.28, 5.72, 90, 4, 1),
(99402306, 252215, 1669, '0', 6229.7, 9942.8, -25.63, 1.84, 90, 4, 1),
(99402307, 252213, 1669, '0', 6270.7, 9878.7, -25.24, 4.24, 90, 4, 1),
(99402308, 252210, 1669, '0', 6198.7, 9878.2, -26.62, 0.36, 90, 4, 1),
(99402309, 252216, 1669, '0', 6174.3, 9927.4, -23.08, 2.76, 90, 4, 1),
(99402310, 252212, 1669, '0', 6205.8, 9858.9, -26.63, 5.16, 90, 4, 1),
(99402311, 252210, 1669, '0', 6175.0, 9851.2, -26.63, 1.28, 90, 4, 1),
(99402312, 252213, 1669, '0', 6183.9, 9895.9, -26.26, 3.68, 90, 4, 1),
(99402313, 252216, 1669, '0', 6207.5, 9965.4, -23.08, 6.08, 90, 4, 1),
(99402314, 252214, 1669, '0', 6180.5, 9960.3, -23.08, 2.2, 90, 4, 1),
(99402315, 252212, 1669, '0', 6136.6, 9860.6, -25.46, 4.6, 90, 4, 1),
(99402316, 252215, 1669, '0', 6116.3, 9857.1, -21.45, 0.72, 90, 4, 1),
(99402317, 252213, 1669, '0', 6133.3, 9899.0, -15.67, 3.12, 90, 4, 1),
(99402318, 252210, 1669, '0', 6091.4, 9919.6, -15.69, 5.52, 90, 4, 1),
(99402319, 252216, 1669, '0', 6134.3, 9926.6, -15.69, 1.64, 90, 4, 1),
(99402320, 252212, 1669, '0', 6115.8, 9971.9, -15.69, 4.04, 90, 4, 1),
(99402321, 252210, 1669, '0', 6152.0, 9983.8, -17.7, 0.16, 90, 4, 1),
(99402322, 252213, 1669, '0', 6153.2, 10008.4, -15.73, 2.56, 90, 4, 1),
(99402323, 252216, 1669, '0', 6184.4, 10012.4, -15.62, 4.96, 90, 4, 1),
(99402324, 252214, 1669, '0', 6219.5, 10005.8, -15.68, 1.08, 90, 4, 1),
(99402325, 252212, 1669, '0', 6265.0, 9963.3, -26.62, 3.48, 90, 4, 1),
(99402326, 252215, 1669, '0', 6284.9, 9940.9, -26.62, 5.88, 90, 4, 1),
(99402327, 252213, 1669, '0', 6293.4, 9992.8, -23.81, 2.0, 90, 4, 1),
(99402328, 252210, 1669, '0', 6294.1, 9895.6, -26.61, 4.4, 90, 4, 1),
(99402329, 252216, 1669, '0', 6247.0, 10036.9, -14.53, 0.52, 90, 4, 1);

-- Allari in Voidstorm also takes The Soul Price; her row that gives A More Potent Foe is in bots_2_data_lw_quest_relations.sql. RestedXP
-- names both places for both, and a player who has left Argus with the spirits released goes on from there.
DELETE FROM `creature_questender` WHERE `id` = 252109 AND `quest` = 92506;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (252109, 92506);

-- The chain. The Mark of Sacrifice and One Cruel Implement both follow A More Potent Foe.
INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (92505), (92506), (92507), (92508), (92509);
UPDATE `quest_template_addon` SET `ScriptName` = 'SmartQuest' WHERE `ID` = 92505;
UPDATE `quest_template_addon` SET `PrevQuestID` = 92505 WHERE `ID` = 92506;
UPDATE `quest_template_addon` SET `PrevQuestID` = 92506 WHERE `ID` = 92507;
UPDATE `quest_template_addon` SET `PrevQuestID` = 92507 WHERE `ID` IN (92508, 92509);

-- Credits by place. 99402301: the landing on Argus. 99402302: the terrace beside Allari, where the vision plays; it does not reach the
-- place where a player accepts the quest from her, so the player always walks into it. 99402303: the landing and the gateway, so
-- the vision also plays for a player who returns to Argus or walks to the gateway first. 99402304: the landing in Voidstorm, dialogue only.
-- The centres and radii are estimates.
DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99402301 AND 99402304;
DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN 99402301 AND 99402304 AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` BETWEEN 99402301 AND 99402304 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99402301, 1, 0, 0, 0, 0),
(99402302, 1, 0, 0, 0, 0),
(99402303, 1, 0, 0, 0, 0),
(99402304, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99402301, 1, 99402301, 1, 0, -1, 0, 8, 8, 'SmartAreaTriggerAI'),
(99402302, 1, 99402302, 1, 0, -1, 0, 7, 7, 'SmartAreaTriggerAI'),
(99402303, 1, 99402303, 1, 0, -1, 0, 8, 8, 'SmartAreaTriggerAI'),
(99402304, 1, 99402304, 1, 0, -1, 0, 8, 8, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99402301, 99402301, 1, 1669, '0', 6328.5, 9814, -26.62, 0, 1, 'SmartAreaTriggerAI', 'Truth of the Past - arrival on Argus'),
(99402302, 99402302, 1, 1669, '0', 6301.1, 9827.2, -24.6, 0, 1, 'SmartAreaTriggerAI', 'A More Potent Foe - vision beside Allari'),
(99402303, 99402303, 1, 1669, '0', 6328.5, 9814, -26.62, 0, 1, 'SmartAreaTriggerAI', 'A More Potent Foe - vision at the gateway'),
(99402304, 99402304, 1, 2771, '0', 882.5, -610, -131.37, 0, 1, 'SmartAreaTriggerAI', 'A More Potent Foe - return to Voidstorm');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` BETWEEN 99402301 AND 99402304 AND `SourceId` = 12;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 99402301, 12, 0, 47, 92505, 8, 0, 0, 'Arrival credit if Truth of the Past is in progress'),
(22, 1, 99402302, 12, 0, 47, 92507, 8, 0, 0, 'Vision if A More Potent Foe is in progress'),
(22, 1, 99402302, 12, 0, 48, 465537, 0, 0, 0, 'Vision if it has not been beheld'),
(22, 1, 99402303, 12, 0, 47, 92507, 8, 0, 0, 'Vision if A More Potent Foe is in progress'),
(22, 1, 99402303, 12, 0, 48, 465537, 0, 0, 0, 'Vision if it has not been beheld'),
(22, 1, 99402304, 12, 0, 47, 92507, 2, 0, 0, 'Dialogue if A More Potent Foe is complete');
DELETE FROM `smart_scripts` WHERE `entryorguid` BETWEEN 99402301 AND 99402304 AND `source_type` = 12;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 92505 AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(92505, 5, 0, 1, 47, 0, 100, 0, 143, 987019, 7, 'Truth of the Past - On accepted - Create conversation'),
(92505, 5, 1, 0, 61, 0, 100, 0, 134, 1257550, 7, 'Truth of the Past - Linked - Invoker casts the credit of the summoned portal'),
(99402301, 12, 0, 0, 46, 0, 100, 0, 33, 252963, 7, 'Truth of the Past, landing on Argus - On unit enter - Credit'),
(99402302, 12, 0, 1, 46, 0, 100, 0, 33, 253091, 7, 'A More Potent Foe, beside Allari - On unit enter - Credit the vision'),
(99402302, 12, 1, 0, 61, 0, 100, 0, 143, 987738, 7, 'A More Potent Foe, beside Allari - Linked - Create conversation'),
(99402303, 12, 0, 1, 46, 0, 100, 0, 33, 253091, 7, 'A More Potent Foe, gateway - On unit enter - Credit the vision'),
(99402303, 12, 1, 0, 61, 0, 100, 0, 143, 987738, 7, 'A More Potent Foe, gateway - Linked - Create conversation'),
(99402304, 12, 0, 0, 46, 0, 100, 0, 143, 987745, 7, 'A More Potent Foe, landing in Voidstorm - On unit enter - Create conversation');

-- The dialogue. A line without a broadcast text is a pause. Estimates: who speaks each line, and that the last conversation plays on the return.
DELETE FROM `conversation_template` WHERE `Id` IN (987019, 987738, 987745);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (987019, 987738, 987745);
DELETE FROM `conversation_line_template` WHERE `Id` IN (88960, 87019, 87020, 87021, 87643, 87738, 87734, 87735, 87736, 87737, 87739, 87745, 87746, 87747, 87748);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(987019, 88960, 0, 0, '', 0),
(987738, 87738, 0, 0, '', 0),
(987745, 87745, 0, 0, '', 0);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(88960, 0, 0, 0, 0, 0),
(87019, 0, 0, 0, 0, 0),
(87020, 0, 1, 0, 0, 0),
(87021, 0, 0, 0, 0, 0),
(87643, 0, 0, 0, 0, 0),
(87738, 0, 0, 0, 0, 0),
(87734, 0, 0, 0, 0, 0),
(87735, 0, 1, 0, 0, 0),
(87736, 0, 0, 0, 0, 0),
(87737, 0, 1, 0, 0, 0),
(87739, 0, 0, 0, 0, 0),
(87745, 0, 1, 0, 0, 0),
(87746, 0, 0, 0, 0, 0),
(87747, 0, 0, 0, 0, 0),
(87748, 0, 1, 0, 0, 0);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(987019, 0, 0, 0, 252109, 60079, 0, 0, 0),
(987019, 0, 0, 1, 252110, 141322, 0, 0, 0),
(987738, 0, 0, 0, 253090, 72940, 0, 0, 0),
(987738, 0, 0, 1, 253089, 74146, 0, 0, 0),
(987745, 0, 0, 0, 252109, 60079, 0, 0, 0),
(987745, 0, 0, 1, 252110, 141322, 0, 0, 0);
