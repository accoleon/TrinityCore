-- Grassroots (42884): Grizzleback's item and a click on a Snarled Bramble (251434) both cast 217165, which reaches the
-- bramble's credit creature (109182) within 5 yd; its script gives the credit and clears the bramble for 30 s.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (109182);

DELETE FROM `gameobject` WHERE `guid` IN (99572010, 99572011, 99572012, 99572013, 99572014);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99572010, 251434, 1220, '0', 2306.8, 5886.8, 165.5, 0, 0.0, 1.0, 30, 255, 1),
(99572011, 251434, 1220, '0', 2296.4, 5822.8, 168.7, 0, 0.0, 1.0, 30, 255, 1),
(99572012, 251434, 1220, '0', 2268.2, 5822.5, 160.3, 0, 0.0, 1.0, 30, 255, 1),
(99572013, 251434, 1220, '0', 2229.9, 5846.8, 162.3, 0, 0.0, 1.0, 30, 255, 1),
(99572014, 251434, 1220, '0', 2251.5, 5819.5, 160.2, 0, 0.0, 1.0, 30, 255, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=217165;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(13, 1, 217165, 0, 0, 31, 0, 3, 109182, 0, 'Grassroots bramble spell targets Snarled Bramble');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (109182);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(109182, 0, 0, 1, 8, 217165, 0, 0, 0, 0, 33, 109182, 0, 7, 0, 0, 'Snarled Bramble - On hit by the bramble spell - Quest credit \'Grassroots\''),
(109182, 0, 1, 2, 61, 0, 0, 0, 0, 0, 41, 500, 30, 20, 251434, 5, 'Snarled Bramble - Linked - Despawn the bramble object for 30 s'),
(109182, 0, 2, 0, 61, 0, 0, 0, 0, 0, 41, 500, 30, 1, 0, 0, 'Snarled Bramble - Linked - Despawn for 30 s');
