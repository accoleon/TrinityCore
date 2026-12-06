-- Wind Totem (377129-377131), quest 65901 "Sneaking Out": one spawn per entry in Ohn'ahran Plains.
-- Each use credits its own gameobject objective through the goober quest id and credits
-- Wind totems placed (190651) to the user.
DELETE FROM `gameobject` WHERE `guid` IN (99471511, 99471512, 99471513);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99471511, 377129, 2444, 0, 0, '0', 0, 0, 0, -1, -2432.4, 2527.19, 622.883, 4.99972, 0, 0, -0.598583, 0.801061, 30, 255, 1, '', NULL, 0),
(99471512, 377130, 2444, 0, 0, '0', 0, 0, 0, -1, -2432.91, 2478.43, 626.208, 4.87406, 0, 0, -0.647701, 0.761895, 30, 255, 1, '', NULL, 0),
(99471513, 377131, 2444, 0, 0, '0', 0, 0, 0, -1, -2388.25, 2505.63, 622.333, 0.0396387, 0, 0, -0.0198185, -0.999804, 30, 255, 1, '', NULL, 0);

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (377129, 377130, 377131);

DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN (377129, 377130, 377131);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(377129, 1, 0, 0, 64, 0, 100, 0, 2, 0, 0, 0, 0, 33, 190651, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wind Totem - On Report Use - Invoker Kill Credit Wind totems placed'),
(377130, 1, 0, 0, 64, 0, 100, 0, 2, 0, 0, 0, 0, 33, 190651, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wind Totem - On Report Use - Invoker Kill Credit Wind totems placed'),
(377131, 1, 0, 0, 64, 0, 100, 0, 2, 0, 0, 0, 0, 33, 190651, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wind Totem - On Report Use - Invoker Kill Credit Wind totems placed');
