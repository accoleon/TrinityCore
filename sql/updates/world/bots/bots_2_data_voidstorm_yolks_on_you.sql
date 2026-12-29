-- Yolks on You (88653): Blistercreep Eggs in the caves of the Bladeburrows, squished by walking on them.
-- Points: on the navmesh around the cave points of quest_poi and Zygor. Estimates: the number, the places, the reach of 4 yards,
-- the respawn.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=242888 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 242888, 0, 0, 47, 0, 88653, 8, 0, 0, '', 'Blistercreep Egg - squished only while Yolks on You is in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988119 AND 99988154;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988119, 242888, 2771, 1171.8, 576.3, -353.33, 0.3, 45, 0, 0),
(99988120, 242888, 2771, 1167, 602, -355.1, 2.0, 45, 0, 0),
(99988121, 242888, 2771, 1178, 568, -346.52, 3.7, 45, 0, 0),
(99988122, 242888, 2771, 1229, 580, -341.44, 5.4, 45, 0, 0),
(99988123, 242888, 2771, 1266, 523, -341.66, 0.82, 45, 0, 0),
(99988124, 242888, 2771, 1325, 622, -338.25, 2.52, 45, 0, 0),
(99988125, 242888, 2771, 1358, 501, -337.48, 4.22, 45, 0, 0),
(99988126, 242888, 2771, 1119, 675, -384.09, 5.92, 45, 0, 0),
(99988127, 242888, 2771, 1113, 669, -385.42, 1.34, 45, 0, 0),
(99988128, 242888, 2771, 1305, 529, -366.77, 3.04, 45, 0, 0),
(99988129, 242888, 2771, 1314, 619, -373.55, 4.74, 45, 0, 0),
(99988130, 242888, 2771, 1247, 733, -379.29, 0.16, 45, 0, 0),
(99988131, 242888, 2771, 1345.3, 482.9, -335.41, 1.86, 45, 0, 0),
(99988132, 242888, 2771, 1187.3, 556.8, -344.53, 3.56, 45, 0, 0),
(99988133, 242888, 2771, 1244.1, 725.3, -380.76, 5.26, 45, 0, 0),
(99988134, 242888, 2771, 1195.4, 566.0, -344.41, 0.68, 45, 0, 0),
(99988135, 242888, 2771, 1169.7, 548.5, -342.65, 2.38, 45, 0, 0),
(99988136, 242888, 2771, 1280.0, 513.5, -339.4, 4.08, 45, 0, 0),
(99988137, 242888, 2771, 1242.0, 522.7, -339.71, 5.78, 45, 0, 0),
(99988138, 242888, 2771, 1212.6, 569.3, -342.79, 1.2, 45, 0, 0),
(99988139, 242888, 2771, 1255.9, 501.6, -341.44, 2.9, 45, 0, 0),
(99988140, 242888, 2771, 1135.1, 676.0, -386.24, 4.6, 45, 0, 0),
(99988141, 242888, 2771, 1356.8, 485.8, -336.72, 0.02, 45, 0, 0),
(99988142, 242888, 2771, 1377.0, 499.9, -337.07, 1.72, 45, 0, 0),
(99988143, 242888, 2771, 1321.5, 628.2, -339.42, 3.42, 45, 0, 0),
(99988144, 242888, 2771, 1238.6, 599.3, -339.98, 5.12, 45, 0, 0),
(99988145, 242888, 2771, 1166.6, 593.5, -355.36, 0.54, 45, 0, 0),
(99988146, 242888, 2771, 1334.4, 499.1, -335.68, 2.24, 45, 0, 0),
(99988147, 242888, 2771, 1158.5, 569.4, -338.72, 3.94, 45, 0, 0),
(99988148, 242888, 2771, 1319.0, 639.1, -335.71, 5.64, 45, 0, 0),
(99988149, 242888, 2771, 1315.1, 540.3, -366.24, 1.06, 45, 0, 0),
(99988150, 242888, 2771, 1224.6, 563.8, -338.1, 2.76, 45, 0, 0),
(99988151, 242888, 2771, 1255.5, 530.4, -339.35, 4.46, 45, 0, 0),
(99988152, 242888, 2771, 1309.3, 611.3, -331.24, 6.16, 45, 0, 0),
(99988153, 242888, 2771, 1236.0, 588.7, -340.62, 1.58, 45, 0, 0),
(99988154, 242888, 2771, 1362.0, 491.4, -338.47, 3.28, 45, 0, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=242888;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (242888);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(242888, 0, 0, 1, 10, 2, 4, 0, 0, 1, 33, 242888, 0, 7, 0, 0, 0, 0, 'Blistercreep Egg - Player within 4 yd - Credit'),
(242888, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 1, 45, 1, 0, 0, 0, 0, 'Blistercreep Egg - Linked - Despawn and respawn');
