-- Item 1021: quest 14193 / 14360 "Nothing a Couple of Melons Won't Fix". Melonfruit (48106) casts 67402, which needs
-- the spell focus 1624 (gameobject_template 195441 "Cup of Elune", no spawn), has a DUMMY effect on a nearby entry
-- (no condition) and nothing reacting on Cup of Elune Bunny 35381.

-- the spell focus object, at the quest giver font (195438 guid 201683)
DELETE FROM `gameobject` WHERE `guid` = 1021001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(1021001, 195441, 1, 0, 0, '0', 0, 0, 0, -1, -90.0278, 771.561, 132.892, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0);

-- the spell's target is the bunny
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` = 67402;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 67402, 0, 0, 31, 0, 3, 35381, 0, '', 0, 0, 0, '', 'Melonfruit - target Cup of Elune Bunny');

-- the bunny credits the quest objective on the hit
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 35381;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 35381 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(35381, 0, 0, 0, '', 8, 0, 100, 0, 67402, 0, 0, 0, 0, '', 33, 35381, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Cup of Elune Bunny - On Spell Hit Melonfruit - Quest Credit');
