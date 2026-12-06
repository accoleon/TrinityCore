-- Ohn'ir Totem (377190-377192), quest 66848 "Omens on the Wind": three spawns in Ohn'ahran Plains.
-- Each use credits its gameobject objective through the goober quest id and has the user cast the
-- Totem Placed kill-credit spell 374919 (190982); the third totem also has the user cast
-- the ritual spell 374996, whose kill-credit effect credits Ritual Complete (190999).
DELETE FROM `gameobject` WHERE `guid` IN (99470180, 99470181, 99470182);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99470180, 377190, 2444, 0, 0, '0', 0, 0, 0, -1, -479.697, 1520.47, 338.1, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0),
(99470181, 377191, 2444, 0, 0, '0', 0, 0, 0, -1, -473.635, 1524.26, 338.1, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0),
(99470182, 377192, 2444, 0, 0, '0', 0, 0, 0, -1, -478.182, 1528.81, 338.1, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0);

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (377190, 377191, 377192);

DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` IN (377190, 377191, 377192);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(377190, 1, 0, 0, 64, 0, 100, 0, 2, 0, 0, 0, 0, 85, 374919, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ohn''ir Totem - On Report Use - Invoker Cast Totem Placed Kill Credit'),
(377191, 1, 0, 0, 64, 0, 100, 0, 2, 0, 0, 0, 0, 85, 374919, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ohn''ir Totem - On Report Use - Invoker Cast Totem Placed Kill Credit'),
(377192, 1, 0, 1, 64, 0, 100, 0, 2, 0, 0, 0, 0, 85, 374919, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ohn''ir Totem - On Report Use - Invoker Cast Totem Placed Kill Credit'),
(377192, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 85, 374996, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Ohn''ir Totem - Linked - Invoker Cast Ohn''ahra Ritual');
