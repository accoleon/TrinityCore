-- Take Up Your Gift (92606): three ritual patterns to walk on, the Void Rift they open and the Shadow Chisel.
-- The three hidden credits of the quest (252697, 255865, 255866) stand on one pattern each and count it once per player.
-- Points: quest_poi_points and Zygor for the patterns, the rift and the chisel. Ground z: the navmesh floor.
-- Estimates: the two objects (no data names their entries; they carry their own), the place of each pattern around the
-- point, the reach of 12 yards, which counts all three from the guide's point, the size of the circles, and the chisel's height: quest_poi places it at -115, above the walkable floor below it (-210),
-- in a space whose floor no data shows, so the rift opens the way to the chisel instead of carrying the player.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=252697 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=255865 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=255866 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry`=616344 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry`=8392606 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry`=8392607 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 252697, 0, 0, 47, 0, 92606, 8, 0, 0, '', '252697 credits by approach - quest 92606 in progress'),
(22, 1, 252697, 0, 0, 48, 0, 467140, 0, 0, 0, '', '252697 credits by approach - quest 92606 in progress'),
(22, 1, 255865, 0, 0, 47, 0, 92606, 8, 0, 0, '', '255865 credits by approach - quest 92606 in progress'),
(22, 1, 255865, 0, 0, 48, 0, 467141, 0, 0, 0, '', '255865 credits by approach - quest 92606 in progress'),
(22, 1, 255866, 0, 0, 47, 0, 92606, 8, 0, 0, '', '255866 credits by approach - quest 92606 in progress'),
(22, 1, 255866, 0, 0, 48, 0, 467142, 0, 0, 0, '', '255866 credits by approach - quest 92606 in progress'),
(32, 8, 616344, 0, 0, 47, 0, 92606, 8, 0, 0, '', 'Ritual Circle - visible while Take Up Your Gift is in progress'),
(32, 8, 8392606, 0, 0, 47, 0, 92606, 8, 0, 0, '', 'Void Rift - visible once the ritual circles are drawn'),
(32, 8, 8392606, 0, 0, 48, 0, 465304, 0, 3, 0, '', 'Void Rift - visible once the ritual circles are drawn'),
(32, 8, 8392607, 0, 0, 47, 0, 92606, 8, 0, 0, '', 'Shadow Chisel - visible once the rift is entered'),
(32, 8, 8392607, 0, 0, 48, 0, 465305, 0, 1, 0, '', 'Shadow Chisel - visible once the rift is entered');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988115 AND 99988117;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988115, 252697, 2771, 4300, 488.5, -219.8, 0, 30, 0, 0),
(99988116, 255865, 2771, 4290.5, 488.5, -219.4, 0, 30, 0, 0),
(99988117, 255866, 2771, 4295, 479, -219.5, 0, 30, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99988100 AND 99988104;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99988100, 616344, 2771, 4300, 488.5, -219.8, 0, 0, 1, 10, 255, 1),
(99988101, 616344, 2771, 4290.5, 488.5, -219.4, 0, 0, 1, 10, 255, 1),
(99988102, 616344, 2771, 4295, 479, -219.5, 0, 0, 1, 10, 255, 1),
(99988103, 8392606, 2771, 4297.5, 486.5, -219.5, 0, 0, 1, 10, 255, 1),
(99988104, 8392607, 2771, 4246, 494, -210.2, 0, 0, 1, 10, 255, 1);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=252697;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=252697;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=255865;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=255865;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=255866;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=255866;
DELETE FROM `gameobject_template` WHERE `entry` IN (8392606, 8392607);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `size`, `Data20`, `Data23`, `AIName`) VALUES
(8392606, 10, 42710, 'Void Rift', 'questinteract', 0.15, 1, 1, 'SmartGameObjectAI'),
(8392607, 10, 88019, 'Shadow Chisel', 'questinteract', 1, 1, 1, 'SmartGameObjectAI');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (252697, 255865, 255866);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (8392606, 8392607);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(252697, 0, 0, 1, 10, 2, 12, 0, 0, 1, 33, 255869, 0, 7, 0, 0, 0, 0, 'Player within 12 yd - Credit'),
(252697, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 252697, 0, 7, 0, 0, 0, 0, 'Linked - Hidden credit'),
(255865, 0, 0, 1, 10, 2, 12, 0, 0, 1, 33, 255869, 0, 7, 0, 0, 0, 0, 'Player within 12 yd - Credit'),
(255865, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 255865, 0, 7, 0, 0, 0, 0, 'Linked - Hidden credit'),
(255866, 0, 0, 1, 10, 2, 12, 0, 0, 1, 33, 255869, 0, 7, 0, 0, 0, 0, 'Player within 12 yd - Credit'),
(255866, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 255866, 0, 7, 0, 0, 0, 0, 'Linked - Hidden credit'),
(8392606, 1, 0, 0, 64, 1, 0, 0, 0, 0, 33, 252698, 0, 7, 0, 0, 0, 0, 'Void Rift - On use - Credit the step through the rift'),
(8392607, 1, 0, 0, 64, 1, 0, 0, 0, 0, 56, 256549, 1, 7, 0, 0, 0, 0, 'Shadow Chisel - On use - Give the Shadow Chisel');
