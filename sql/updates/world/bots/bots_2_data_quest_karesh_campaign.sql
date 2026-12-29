-- K'aresh campaign: The Shadowguard Shattered (84967), The Reshii Ribbon (86495), Where the Void Gathers (84856), Void Alliance
-- (84862), Counter Measures (84863), the Ethereal Siphon (84864), To Purchase Safety (84866), Ve'nari's Reshii Ribbon (90517)
-- and That's a Wrap (85037).
-- 84862: a placed matrix is gone for 5 s, so that the four are placed one by one.
-- 84864: the server has no action button for the barrier; coming to the siphon opens it.
-- Kill targets take the scaling of their quests (ContentTuning 3008, level 80).
-- Estimates: number and places of the Shadowguard on the quest's map ring, their damage, the health of Al'zar and Lakheesh, and the
-- credit radii. Heights are the navmesh floor.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (230474, 230776, 230777, 230781, 230809, 230966, 231523, 232862, 233946, 235739, 235740);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry` IN (230809, 231523);
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (235739, 235740);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry`=233946;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=230966;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3008, `HealthModifier`=3, `DamageModifier`=0.5 WHERE `Entry`=230966;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=230777;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=230776;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=230474;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=230781;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3008, `HealthModifier`=8, `DamageModifier`=0.5 WHERE `Entry`=230781;

DELETE FROM `creature` WHERE `guid` BETWEEN 99640500 AND 99640543;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99640500, 230966, 2738, 0, 0, '0', 0, -1417, -27, 502.0, 5.0, 90, 0, 0),
(99640501, 230809, 2738, 0, 0, '0', 0, 1194.6, 1244.7, -94.0, 1.2, 30, 0, 0),
(99640503, 235740, 2738, 0, 0, '0', 0, 2113, 1492, -305.4, 0, 60, 0, 0),
(99640504, 235739, 2738, 0, 0, '0', 0, 1967, 1708, -277.0, 0, 60, 0, 0),
(99640509, 230777, 2738, 0, 0, '0', 0, 505.0, 822.0, 177.6, 0.0, 60, 5, 1),
(99640510, 230776, 2738, 0, 0, '0', 0, 470.0, 894.0, 182.2, 2.4, 60, 5, 1),
(99640511, 230474, 2738, 0, 0, '0', 0, 520.0, 780.0, 176.3, 4.8, 60, 5, 1),
(99640512, 230777, 2738, 0, 0, '0', 0, 460.0, 760.0, 178.6, 0.92, 60, 5, 1),
(99640513, 230776, 2738, 0, 0, '0', 0, 480.0, 840.0, 182.9, 3.32, 60, 5, 1),
(99640514, 230474, 2738, 0, 0, '0', 0, 540.0, 860.0, 173.4, 5.72, 60, 5, 1),
(99640515, 230777, 2738, 0, 0, '0', 0, 500.0, 800.0, 177.3, 1.84, 60, 5, 1),
(99640516, 230776, 2738, 0, 0, '0', 0, 515.0, 845.0, 175.3, 4.24, 60, 5, 1),
(99640517, 230474, 2738, 0, 0, '0', 0, 485.0, 790.0, 176.7, 0.36, 60, 5, 1),
(99640518, 230777, 2738, 0, 0, '0', 0, 550.0, 830.0, 173.7, 2.76, 60, 5, 1),
(99640519, 230776, 2738, 0, 0, '0', 0, 565.0, 800.0, 176.1, 5.16, 60, 5, 1),
(99640520, 230474, 2738, 0, 0, '0', 0, 450.0, 800.0, 179.3, 1.28, 60, 5, 1),
(99640521, 230777, 2738, 0, 0, '0', 0, 470.0, 820.0, 182.4, 3.68, 60, 5, 1),
(99640522, 230776, 2738, 0, 0, '0', 0, 580.0, 840.0, 172.6, 6.08, 60, 5, 1),
(99640523, 230474, 2738, 0, 0, '0', 0, 510.0, 870.0, 176.1, 2.2, 60, 5, 1),
(99640524, 230777, 2738, 0, 0, '0', 0, 440.0, 780.0, 178.0, 4.6, 60, 5, 1),
(99640525, 230776, 2738, 0, 0, '0', 0, 511.1, 827.2, 176.1, 0.72, 60, 5, 1),
(99640526, 230474, 2738, 0, 0, '0', 0, 462.0, 894.3, 183.7, 3.12, 60, 5, 1),
(99640527, 230777, 2738, 0, 0, '0', 0, 525.7, 774.4, 176.7, 5.52, 60, 5, 1),
(99640528, 230776, 2738, 0, 0, '0', 0, 459.6, 768.0, 177.1, 1.64, 60, 5, 1),
(99640529, 230474, 2738, 0, 0, '0', 0, 474.9, 833.9, 182.4, 4.04, 60, 5, 1),
(99640530, 230777, 2738, 0, 0, '0', 0, 547.9, 861.1, 172.7, 0.16, 60, 5, 1),
(99640531, 230776, 2738, 0, 0, '0', 0, 493.4, 804.6, 178.0, 2.56, 60, 5, 1),
(99640532, 230474, 2738, 0, 0, '0', 0, 516.8, 837.2, 175.3, 4.96, 60, 5, 1),
(99640533, 230777, 2738, 0, 0, '0', 0, 489.0, 796.9, 177.6, 1.08, 60, 5, 1),
(99640534, 230776, 2738, 0, 0, '0', 0, 542.4, 827.6, 174.0, 3.48, 60, 5, 1),
(99640535, 230474, 2738, 0, 0, '0', 0, 572.3, 796.7, 176.7, 5.88, 60, 5, 1),
(99640536, 230777, 2738, 0, 0, '0', 0, 446.9, 807.4, 182.9, 2.0, 60, 5, 1),
(99640537, 230776, 2738, 0, 0, '0', 0, 467.3, 812.5, 163.1, 4.4, 60, 5, 1),
(99640538, 230474, 2738, 0, 0, '0', 0, 587.1, 843.7, 174.7, 0.52, 60, 5, 1),
(99640539, 232862, 2738, 0, 0, '0', 0, 560, 764, 184.1, 0, 60, 0, 0),
(99640541, 230781, 2738, 0, 0, '0', 0, 644, 732, 185.5, 0.3, 90, 0, 0),
(99640543, 231523, 2738, 0, 0, '0', 0, 2025.6, 1693.4, -277.0, 4.7, 30, 0, 0);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (495513, 529049);
DELETE FROM `gameobject` WHERE `guid` IN (99640502, 99640505, 99640506, 99640507, 99640508, 99640540, 99640542, 99640544);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99640502, 529049, 2738, 1197.3, 1248.9, -94.5, 0, 0.0, 1.0, 10, 255, 1),
(99640505, 495513, 2738, 227.9, 1062.8, 263.1, 0, 0.0, 1.0, 5, 255, 1),
(99640506, 495513, 2738, 107.1, 1018.2, 272.2, 0, 0.0, 1.0, 5, 255, 1),
(99640507, 495513, 2738, -29.6, 1076.1, 263.1, 0, 0.0, 1.0, 5, 255, 1),
(99640508, 495513, 2738, -123.9, 1158.8, 266.1, 0, 0.0, 1.0, 5, 255, 1),
(99640540, 476972, 2738, 559, 766, 183.9, 0, 0.0, 1.0, 10, 255, 1),
(99640542, 529644, 2738, 208, 1339, 257.1, 0, 0.0, 1.0, 10, 255, 1),
(99640544, 502991, 2738, 2029, 1692, -277.0, 0, 0.0, 1.0, 10, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (230809, 231523, 233946);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(230809, 10230809),
(233946, 10233946),
(231523, 10231523);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10230809, 10230810, 10231523, 10233946);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10230809, 16777215, 0),
(10230810, 16777215, 0),
(10233946, 16777215, 0),
(10231523, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10230809, 10230810, 10231523, 10233946);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10230809, 132007, 0, 'What if it is the only way?', 1, 10230810),
(10230810, 131486, 0, 'I understand the risk.', 1, 0),
(10233946, 135350, 0, 'I''m watching you, Xal''atath. Perform your ritual, but nothing else.', 1, 0),
(10231523, 131307, 0, 'You have promises to keep, Xal''atath.', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (230474, 230776, 230777, 230781, 230966, 235739) AND `id` BETWEEN 0 AND 0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (230809, 231523, 232862, 233946, 235740) AND `id` BETWEEN 0 AND 1;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (495513, 529049) AND `id` BETWEEN 0 AND 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(230966, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(230809, 0, 0, 1, 62, 10230810, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Alleria Windrunner - On option selected - Close Gossip'),
(230809, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 235569, 0, 7, 0, 0, 0, 0, 'Alleria Windrunner - On option selected - Quest Credit'),
(529049, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 242248, 0, 7, 0, 0, 0, 0, 'Locus-Walker''s Reshii Ribbon - On use - Quest Credit'),
(233946, 0, 0, 1, 62, 10233946, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Xal''atath - On option selected - Close Gossip'),
(233946, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 233946, 0, 7, 0, 0, 0, 0, 'Xal''atath - On option selected - Quest Credit'),
(235740, 0, 0, 1, 10, 2, 20, 0, 0, 1, 33, 235740, 0, 7, 0, 0, 0, 0, 'Shadowguard Receiver - OOC LOS player 20 yd - Quest Credit'),
(235740, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 235736, 0, 7, 0, 0, 0, 0, 'Shadowguard Receiver - OOC LOS player 20 yd - Quest Credit'),
(235739, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 235739, 0, 7, 0, 0, 0, 0, 'Manaforge entrance - OOC LOS player 20 yd - Quest Credit'),
(495513, 1, 0, 0, 64, 0, 0, 0, 0, 0, 41, 1, 5, 1, 0, 0, 0, 0, 'Defense Matrix - On use - Despawn'),
(230777, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(230776, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(230474, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(232862, 0, 0, 1, 10, 2, 12, 0, 0, 1, 33, 232862, 0, 7, 0, 0, 0, 0, 'Ethereal Siphon Barrier - OOC LOS player 12 yd - Quest Credit'),
(232862, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 232798, 0, 7, 0, 0, 0, 0, 'Ethereal Siphon Barrier - OOC LOS player 12 yd - Quest Credit'),
(230781, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(231523, 0, 0, 1, 62, 10231523, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Xal''atath - On option selected - Close Gossip'),
(231523, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 234653, 0, 7, 0, 0, 0, 0, 'Xal''atath - On option selected - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10230809 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10230810 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10231523 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10233946 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (232862, 235739, 235740);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 10230809, 0, 0, 0, 9, 0, 86495, 0, 0, '', 0, 'Alleria Windrunner - only while the quest is taken'),
(15, 10230810, 0, 0, 0, 9, 0, 86495, 0, 0, '', 0, 'Alleria Windrunner - only while the quest is taken'),
(15, 10233946, 0, 0, 0, 9, 0, 84856, 0, 0, '', 0, 'Xal''atath - only while the quest is taken'),
(22, 1, 235740, 0, 0, 9, 0, 84856, 0, 0, '', 0, 'Shadowguard Receiver - only while the quest is taken'),
(22, 1, 235739, 0, 0, 9, 0, 84856, 0, 0, '', 0, 'Manaforge entrance - only while the quest is taken'),
(22, 1, 232862, 0, 0, 9, 0, 84864, 0, 0, '', 0, 'Ethereal Siphon Barrier - only while the quest is taken'),
(15, 10231523, 0, 0, 0, 9, 0, 85037, 0, 0, '', 0, 'Xal''atath - only while the quest is taken');
