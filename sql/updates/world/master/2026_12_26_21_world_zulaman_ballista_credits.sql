-- Zul'Aman: the ballistae of Break the Blade and their credits.

SET @CGUID := 99899500;
SET @BALLISTA := 241695;
SET @QUEST := 86720;
SET @CREDIT_USED := 241695;
SET @CREDIT_FIRED := 240271;

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+6;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID+0, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5051.51, -6612.6, 219.689, 4.71787, 300, 0, 0, 0, 0),
(@CGUID+1, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5043.02, -6610.93, 219.69, 5.08, 300, 0, 0, 0, 0),
(@CGUID+2, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5051.77, -6596.82, 218.59, 4.68489, 300, 0, 0, 0, 0),
(@CGUID+3, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5068.46, -6591.94, 218.646, 4.58008, 300, 0, 0, 0, 0),
(@CGUID+4, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5075.67, -6592.88, 218.65, 4.39823, 300, 0, 0, 0, 0),
(@CGUID+5, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5036.17, -6599.56, 218.647, 4.9468, 300, 0, 0, 0, 0),
(@CGUID+6, @BALLISTA, 0, '0', 0, 0, -1, 0, 0, 5019.09, -6601.22, 218.65, 4.88215, 300, 0, 0, 0, 0);

-- The creature the guide names for the second objective has no known position, so using a ballista stands in for it
-- and credits both objectives, in their order (the second is sequenced after the first).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = @BALLISTA;
DELETE FROM `smart_scripts` WHERE `entryorguid` = @BALLISTA AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@BALLISTA, 0, 0, 1, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lightwood Ballista - On gossip hello - Close gossip'),
(@BALLISTA, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CREDIT_USED, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lightwood Ballista - On link - Credit for the ballista used'),
(@BALLISTA, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CREDIT_FIRED, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Lightwood Ballista - On link - Credit for the second objective');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` = @BALLISTA;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, @BALLISTA, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Lightwood Ballista - credits only on Break the Blade'),
(22, 2, @BALLISTA, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Lightwood Ballista - credits only on Break the Blade'),
(22, 3, @BALLISTA, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Lightwood Ballista - credits only on Break the Blade');
