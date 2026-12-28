-- Flare Up (91874): the Smoldering Fires on the roots of Teldrassil above Har'mara. A player on the quest who comes near one
-- douses it, on a mount too, and it burns again after its respawn time.
-- Sources: the points (RestedXP 17, Zygor 1), the way they are doused (the quest's log text, both guides, the Completion addon's note).
-- Estimates: the distance of 15 yards, the respawn time, the heights (the navmesh floor of the root that runs down through
-- the points), and two points moved up to 10 yards onto that root.

DELETE FROM `creature` WHERE `guid` BETWEEN 99862030 AND 99862047;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99862030, 247499, 2694, 15355, 588.2, 659.0, 1373.72, 0, 30),
(99862031, 247499, 2694, 15355, 559.4, 687.1, 1437.14, 0, 30),
(99862032, 247499, 2694, 15355, 536.7, 631.0, 1438.68, 0, 30),
(99862033, 247499, 2694, 15355, 485.2, 736.3, 1470.42, 0, 30),
(99862034, 247499, 2694, 15355, 467.5, 799.9, 1493.96, 0, 30),
(99862035, 247499, 2694, 15355, 441.3, 996.8, 1524.64, 0, 30),
(99862036, 247499, 2694, 15355, 304.0, 1013.4, 1470.19, 0, 30),
(99862037, 247499, 2694, 15355, 231.3, 921.1, 1405.17, 0, 30),
(99862038, 247499, 2694, 15355, 237.0, 892.0, 1383.38, 0, 30),
(99862039, 247499, 2694, 15355, 297.9, 828.7, 1320.13, 0, 30),
(99862040, 247499, 2694, 15355, 227.0, 875.0, 1310.20, 0, 30),
(99862041, 247499, 2694, 15355, 229.8, 831.7, 1288.20, 0, 30),
(99862042, 247499, 2694, 15355, 154.6, 789.3, 1247.96, 0, 30),
(99862043, 247499, 2694, 15355, 122.2, 780.2, 1219.11, 0, 30),
(99862044, 247499, 2694, 15355, 184.3, 724.9, 1231.67, 0, 30),
(99862045, 247499, 2694, 15355, 208.6, 779.4, 1238.17, 0, 30),
(99862046, 247499, 2694, 15355, 270.7, 756.7, 1253.16, 0, 30),
(99862047, 247499, 2694, 15355, 663.4, 874.9, 1612.39, 0, 30);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=247499;

DELETE FROM `smart_scripts` WHERE `entryorguid`=247499 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(247499, 0, 0, 1, 10, 1, 1, 15, 0, 0, 1, 33, 247499, 0, 7, 'Smoldering Fire - A player on Flare Up within 15 yards - Credit the player, once per spawn'),
(247499, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 1000, 30, 1, 'Smoldering Fire - On link - Despawn and respawn');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=247499 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(22, 1, 247499, 0, 47, 91874, 8, 'Smoldering Fire - doused only by a player with Flare Up incomplete');
