-- Resource Denial (92659): the Void Condensers of the trench. A use casts the credit (1261964, the object's own spell) and
-- the condenser is gone for a minute.
-- Points: on the navmesh inside the quest_poi area. Estimates: the number, the places, the respawn.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry`=578154 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(32, 8, 578154, 0, 0, 47, 0, 92659, 8, 0, 0, '', 'Void Condenser - visible while Resource Denial is in progress');

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99988105 AND 99988120;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99988105, 578154, 2771, 1156, 1350, -302.98, 0, 0, 1, 60, 255, 1),
(99988106, 578154, 2771, 1222, 1388, -315.43, 0, 0, 1, 60, 255, 1),
(99988107, 578154, 2771, 1327.1, 1714.7, -322.25, 0, 0, 1, 60, 255, 1),
(99988108, 578154, 2771, 1416, 1729, -321.54, 0, 0, 1, 60, 255, 1),
(99988109, 578154, 2771, 1446, 1984, -315.2, 0, 0, 1, 60, 255, 1),
(99988110, 578154, 2771, 1365, 2038, -311.37, 0, 0, 1, 60, 255, 1),
(99988111, 578154, 2771, 1159, 1482, -334.66, 0, 0, 1, 60, 255, 1),
(99988112, 578154, 2771, 1330, 1800, -316.49, 0, 0, 1, 60, 255, 1),
(99988113, 578154, 2771, 1300, 1600, -330.35, 0, 0, 1, 60, 255, 1),
(99988114, 578154, 2771, 1400, 1880, -320.2, 0, 0, 1, 60, 255, 1),
(99988115, 578154, 2771, 1250, 1500, -326.13, 0, 0, 1, 60, 255, 1),
(99988116, 578154, 2771, 1420.5, 1969.4, -317.54, 0, 0, 1, 60, 255, 1),
(99988117, 578154, 2771, 1362.1, 1719.9, -324.0, 0, 0, 1, 60, 255, 1),
(99988118, 578154, 2771, 1405.7, 1850.1, -321.73, 0, 0, 1, 60, 255, 1),
(99988119, 578154, 2771, 1337.7, 1688.3, -321.74, 0, 0, 1, 60, 255, 1),
(99988120, 578154, 2771, 1334.2, 1618.8, -322.04, 0, 0, 1, 60, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=578154;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (578154);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(578154, 1, 0, 0, 64, 1, 0, 0, 0, 0, 41, 1000, 60, 1, 0, 0, 0, 0, 'Void Condenser - On use - Despawn and respawn');
