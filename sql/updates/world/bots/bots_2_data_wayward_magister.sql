-- Quest chest: its personal loot id is its only loot id, so the loot row goes under that id and the template is unchanged.
-- Two quest objectives have no credit source: a custom sphere areatrigger (radius 10) at each credits its objective on
-- entry, gated on the quest being incomplete in the invoker's log and that objective still at 0.
-- The two quest givers stand at the quest's turn-in point, on the floor there.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99460002, 99460003);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99460002, 99460002, 1, 0, 6464.88, -4491.99, 72.08, 0, 1, 'SmartAreaTriggerAI', 'Eversong Woods - first meeting quest credit'),
(99460003, 99460003, 1, 0, 5783.81, -4346.06, 92.19, 0, 1, 'SmartAreaTriggerAI', 'Eversong Woods - second meeting quest credit');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99460002, 99460003);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99460002, 1, 99460002, 1, 10, 10),
(99460003, 1, 99460003, 1, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99460002, 99460003);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99460002, 1),
(99460003, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (99460002, 99460003);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99460002, 12, 0, 47, 0, 86621, 8, 0, '', 'First meeting areatrigger credit only while the quest is incomplete'),
(22, 1, 99460002, 12, 0, 48, 0, 459174, 0, 0, '', 'First meeting areatrigger credit only while its objective is 0'),
(22, 1, 99460003, 12, 0, 47, 0, 86621, 8, 0, '', 'Second meeting areatrigger credit only while the quest is incomplete'),
(22, 1, 99460003, 12, 0, 48, 0, 461573, 0, 0, '', 'Second meeting areatrigger credit only while its objective is 0');

DELETE FROM `creature` WHERE `guid` IN (99482227, 99482230);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482227, 236087, 1, 5783.81, -4346.06, 92.19, 0.2444, 300),
(99482230, 236100, 1, 5787.58, -4345.12, 92.11, 3.3859, 300);

DELETE FROM `gameobject` WHERE `guid`=99871950;
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `state`) VALUES
(99871950, 528310, 6466.92, -4484.19, 73.56, 2.27643, -0.907887, -0.419214, 300, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=132668;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(132668, 0, 239496, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99460002, 99460003);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99460002, 12, 0, 0, 46, 33, 238613, 7, 'Areatrigger - On unit enter - Kill credit (first meeting)'),
(99460003, 12, 0, 0, 46, 33, 240048, 7, 'Areatrigger - On unit enter - Kill credit (second meeting)');
