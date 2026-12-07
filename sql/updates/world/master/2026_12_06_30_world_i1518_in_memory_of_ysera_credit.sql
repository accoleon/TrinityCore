-- In Memory of Ysera (66011), Ohn'ahran Plains: its three objectives are credited in order at the shrine of Ysera.
--   423695 "Follow Celina and Felina" (188916): the walk ends at the shrine; a custom sphere areatrigger (radius 10,
--          on the shrine top, 40 yd above the plain) credits 188916 on entry while the objective is open.
--   427042 "Speak to Theramus" (189019): Theramus 187270's option "I understand." (menu 229177) credits 189019.
--   427055 "Shrine restored" (189020): the same pick credits 189020 right after (the objective is SEQUENCED behind
--          427042). One event per invoker: a timed action list on Theramus holds one invoker at a time and refuses a
--          second player's call while it runs.
-- Every credit is gated on 66011 incomplete in the invoker's log and that objective still at 0.
-- The areatrigger id is outside the generated LoreWalker range (99451001-99459999) that file re-creates wholesale.

SET @AT := 99460001;

DELETE FROM `areatrigger_template` WHERE `Id` = @AT AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(@AT, 1, 0, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` = @AT AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `MaxSummons`, `MaxUnits`, `PositionalSoundKitId`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `Roll`, `Pitch`, `Yaw`, `TargetRoll`, `TargetPitch`, `TargetYaw`, `ScriptName`, `VerifiedBuild`) VALUES
(@AT, 1, @AT, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, '', 0);

DELETE FROM `areatrigger` WHERE `SpawnId` = @AT;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(@AT, @AT, 1, 2444, '0', -1904.5, 4932.0, 103.0, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Shrine of Ysera - Follow Celina and Felina (66011) credit 188916', 0);

DELETE FROM `smart_scripts` WHERE `entryorguid` = @AT AND `source_type` = 12;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 187270 AND `source_type` = 0 AND `id` IN (106, 107);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@AT, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 188916, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Shrine of Ysera - On unit enter - Kill credit 188916 (In Memory of Ysera: Follow Celina and Felina)'),
(187270, 0, 106, 0, '', 62, 0, 100, 0, 229177, 0, 0, 0, 0, '', 33, 189019, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Theramus - On gossip option 0 menu 229177 selected - Kill credit 189019 (In Memory of Ysera: Speak to Theramus)'),
(187270, 0, 107, 0, '', 62, 0, 100, 0, 229177, 0, 0, 0, 0, '', 33, 189020, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Theramus - On gossip option 0 menu 229177 selected - Kill credit 189020 (In Memory of Ysera: Shrine restored)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = @AT AND `SourceId` = 12;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` IN (107, 108) AND `SourceEntry` = 187270 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, @AT, 12, 0, 47, 0, 66011, 8, 0, 0, 0, 0, '', 'Shrine of Ysera areatrigger credit only while In Memory of Ysera is incomplete'),
(22, 1, @AT, 12, 0, 48, 0, 423695, 0, 0, 0, 0, 0, '', 'Shrine of Ysera areatrigger credit only while objective 423695 is 0'),
(22, 107, 187270, 0, 0, 47, 0, 66011, 8, 0, 0, 0, 0, '', 'Theramus gossip credit 189019 only while In Memory of Ysera is incomplete'),
(22, 107, 187270, 0, 0, 48, 0, 427042, 0, 0, 0, 0, 0, '', 'Theramus gossip credit 189019 only while objective 427042 is 0'),
(22, 108, 187270, 0, 0, 47, 0, 66011, 8, 0, 0, 0, 0, '', 'Theramus gossip credit 189020 only while In Memory of Ysera is incomplete'),
(22, 108, 187270, 0, 0, 48, 0, 427055, 0, 0, 0, 0, 0, '', 'Theramus gossip credit 189020 only while objective 427055 is 0');
