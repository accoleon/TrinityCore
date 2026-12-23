-- Quest chest: its personal loot id is its only loot id, so the loot row goes under that id and the template is unchanged.
-- Two quest objectives have no credit source: a custom sphere areatrigger (radius 10) at each credits its objective on
-- entry, gated on the quest being incomplete in the invoker's log and that objective still at 0.
-- The two quest givers stand at the quest's turn-in point, on the floor there.

DELETE FROM `gameobject` WHERE `guid` = 99871950;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99871950, 528310, 0, 0, 0, '0', 0, 0, 0, -1, 6466.92, -4484.19, 73.56, 2.27643, 0, 0, -0.907887, -0.419214, 300, 0, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 132668 AND `ItemType` = 0 AND `Item` = 239496;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`) VALUES
(132668, 0, 239496, 100, 1, 1, 0, 1, 1);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99460002, 99460003) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99460002, 1, 0, 0, 0, 0),
(99460003, 1, 0, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99460002, 99460003) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `MaxSummons`, `MaxUnits`, `PositionalSoundKitId`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `Roll`, `Pitch`, `Yaw`, `TargetRoll`, `TargetPitch`, `TargetYaw`, `ScriptName`, `VerifiedBuild`) VALUES
(99460002, 1, 99460002, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, '', 0),
(99460003, 1, 99460003, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, '', 0);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99460002, 99460003);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99460002, 99460002, 1, 0, '0', 6464.88, -4491.99, 72.08, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Eversong Woods - first meeting quest credit', 0),
(99460003, 99460003, 1, 0, '0', 5783.81, -4346.06, 92.19, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Eversong Woods - second meeting quest credit', 0);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (99460002, 99460003) AND `source_type` = 12;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(99460002, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 238613, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Areatrigger - On unit enter - Kill credit (first meeting)'),
(99460003, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 240048, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Areatrigger - On unit enter - Kill credit (second meeting)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` IN (99460002, 99460003) AND `SourceId` = 12;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 99460002, 12, 0, 47, 0, 86621, 8, 0, 0, 0, 0, '', 'First meeting areatrigger credit only while the quest is incomplete'),
(22, 1, 99460002, 12, 0, 48, 0, 459174, 0, 0, 0, 0, 0, '', 'First meeting areatrigger credit only while its objective is 0'),
(22, 1, 99460003, 12, 0, 47, 0, 86621, 8, 0, 0, 0, 0, '', 'Second meeting areatrigger credit only while the quest is incomplete'),
(22, 1, 99460003, 12, 0, 48, 0, 461573, 0, 0, 0, 0, 0, '', 'Second meeting areatrigger credit only while its objective is 0');

UPDATE `creature` SET `position_x` = 5783.81, `position_y` = -4346.06, `position_z` = 92.19, `orientation` = 0.2444 WHERE `guid` = 99482227 AND `id` = 236087;
UPDATE `creature` SET `position_x` = 5787.58, `position_y` = -4345.12, `position_z` = 92.11, `orientation` = 3.3859 WHERE `guid` = 99482230 AND `id` = 236100;
DELETE FROM `creature` WHERE `guid` = 99482231 AND `id` = 236100;
