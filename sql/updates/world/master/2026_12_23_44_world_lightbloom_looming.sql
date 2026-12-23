-- The trail quest out of Fairbreeze: the quest giver's follow option, the two trail areatriggers, the defender
-- credit, the monstrosity and the arrival credit, so that its sequenced objectives are credited from the world.

/* Follow option: shown while the quest is taken and the talk objective is open. */
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 236743;

DELETE FROM `gossip_menu` WHERE `MenuID` = 912046737;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (912046737, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 912046737;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(912046737, 133725, 0, 0, 'Let''s follow the trail you found.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 236743 AND `MenuID` = 912046737;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (236743, 912046737, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 236743;
DELETE FROM `smart_scripts` WHERE `source_type` = 11 AND `entryorguid` = 36899;
DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` = 99880003;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(236743, 0, 0, 1, '', 62, 0, 100, 0, 912046737, 0, 0, 0, 0, '', 33, 240539, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - On follow option selected - talk credit to the invoker'),
(236743, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - Linked - close gossip'),
(36899, 11, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 244261, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lightbloom trail - On unit enter - Eversong Defender credit'),
(99880003, 12, 0, 0, '', 46, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 240555, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lightbloom trail end - On unit enter - arrival credit'),
(99880003, 12, 1, 0, '', 60, 0, 100, 0, 2000, 2000, 2000, 2000, 0, '', 33, 240555, 0, 0, 0, 0, 0, 0, NULL, 18, 10, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lightbloom trail end - Every 2 seconds - arrival credit to the players inside');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 912046737 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 912046737, 0, 0, 0, 47, 0, 86741, 8, 0, 0, 0, 0, '', 'Orweyna gossip: trail quest taken'),
(15, 912046737, 0, 0, 0, 48, 0, 461601, 0, 0, 0, 0, 0, '', 'Orweyna gossip: trail not yet followed');

/* Areatriggers: the two trail objectives are credited by entering the template of the objective's own id; the
   second also credits the defender through its script. The arrival trigger also credits the players
   standing in it on a timer: a fight with the monstrosity can end inside it, and the enter event does not repeat. */
DELETE FROM `areatrigger_template` WHERE (`Id` IN (36898, 36899) AND `IsCustom` = 0) OR (`Id` = 99880003 AND `IsCustom` = 1);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(36898, 0, 0, 0, 0, 0),
(36899, 0, 0, 0, 0, 0),
(99880003, 1, 0, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN 99880001 AND 99880003 AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `MaxSummons`, `MaxUnits`, `PositionalSoundKitId`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `Roll`, `Pitch`, `Yaw`, `TargetRoll`, `TargetPitch`, `TargetYaw`, `ScriptName`, `VerifiedBuild`) VALUES
(99880001, 1, 36898, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 50, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, '', 0),
(99880002, 1, 36899, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 40, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, '', 0),
(99880003, 1, 99880003, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, NULL, NULL, 0, 0, 1, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, '', 0);

DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99880001 AND 99880003;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99880001, 99880001, 1, 0, '0', 7172, -3760, 73.05, 0, 0, 0, 0, '', 'Lightbloom trail - out of Fairbreeze', 0),
(99880002, 99880002, 1, 0, '0', 7077, -3599, 63.91, 0, 0, 0, 0, 'SmartAreaTriggerAI', 'Lightbloom trail - followed', 0),
(99880003, 99880003, 1, 0, '0', 6929.4, -3590, 69.33, 0, 0, 0, 0, 'SmartAreaTriggerAI', 'Lightbloom trail - arrival', 0);

/* The monstrosity is hostile and scaled like the zone's other hostile creatures. Its short respawn time is an
   estimate, so that several players on the quest do not wait long for each other. */
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 244383;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthModifier` = 0.9, `DamageModifier` = 0.1 WHERE `Entry` = 244383 AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` BETWEEN 99880001 AND 99880002;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99880001, 244261, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7076.27, -3584.42, 64.2454, 5.22713, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99880002, 244383, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 6970.17, -3598, 70.3276, 0.0335362, 30, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);
