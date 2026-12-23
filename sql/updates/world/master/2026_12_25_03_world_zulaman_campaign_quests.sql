-- Zul'Aman campaign quests: the event credits and places no generator derives.

-- Isolation is turned in at the meeting in the Zari Lodge: Zul'jarra stands in the lodge, not on the way outside it.
SET @CGUID := 99889000;
DELETE FROM `creature` WHERE `guid` = 99482274 AND `id` = 236659;
DELETE FROM `creature` WHERE `guid` IN (@CGUID+0, @CGUID+1);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID+0, 236659, 0, '0', 0, 0, -1, 0, 1, 4392.56, -7737.73, 195.64, 2.34826, 300, 0, 0, 0, 0);

-- The temple of Jan'alai has a level under its floor: Zul'jarra and the Coalesced Fire stand on the floor.
UPDATE `creature` SET `position_z` = 144.38 WHERE `guid` = 99482239 AND `id` = 236162;
UPDATE `gameobject` SET `position_z` = 144.52 WHERE `guid` = 99475566 AND `id` = 526964;

-- Embers to a Flame: the Coal of Jan'alai is taken from its pedestal and put back there when it is empowered. The
-- objectives are sequenced, so a click credits only the one that is open.
SET @COAL := 252208;
SET @EMBERS := 86663;
SET @CREDIT_TAKEN := 252204;
SET @CREDIT_PLACED := 245872;
SET @SPELL_EMPOWERED := 1239453;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID+1, @COAL, 0, '0', 0, 0, -1, 0, 0, 7211.7, -8572.2, 144.52, 0, 300, 0, 0, 0, 0);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = @COAL;
DELETE FROM `smart_scripts` WHERE `entryorguid` = @COAL AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@COAL, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Coal of Jan''alai - On gossip hello - Close gossip'),
(@COAL, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CREDIT_PLACED, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Coal of Jan''alai - On link - Credit for the empowered coal placed'),
(@COAL, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CREDIT_TAKEN, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Coal of Jan''alai - On link - Credit for the coal taken');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` = @COAL;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, @COAL, 0, 0, 47, 0, @EMBERS, 8, 0, '', 0, 0, 0, '', 'Coal of Jan''alai - credits only on Embers to a Flame');

-- The kill that fills the progress bar empowers the coal: the bar's parts complete with it.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (461887, 461888);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `GameEventID`, `SpellID`, `ConversationID`, `UpdatePhaseShift`, `UpdateZoneAuras`) VALUES
(461887, NULL, @SPELL_EMPOWERED, NULL, 0, 0),
(461888, NULL, @SPELL_EMPOWERED, NULL, 0, 0);

-- Goodwill Tour, "Go to the Altar of Malacrass": the area trigger at the altar, where the quest is turned in.
SET @ATID := 37619;
SET @ATSPAWN := 99462001;
DELETE FROM `areatrigger` WHERE `SpawnId` = @ATSPAWN;
DELETE FROM `areatrigger_create_properties` WHERE `Id` = @ATSPAWN AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` = @ATID AND `IsCustom` = 0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(@ATID, 0, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(@ATSPAWN, 1, @ATID, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, '', 0);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(@ATSPAWN, @ATSPAWN, 1, 0, '0', 5040.2, -6565.2, 218.67, 0, 1, 0, 0, '', 'Goodwill Tour (86868) - Go to the Altar of Malacrass (turn-in point)', 0);
