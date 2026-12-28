-- The Stroke of Storms (92695): the Ancient Visionstone beside Orn'shan. Its use casts Vision Walk (1264438), which leaves
-- the player's body behind and credits the entry; the next use ends the walk and gives the credit of the return, which the
-- quest's objective order takes only once the painting is clean.
-- Sources: the point (Zygor, RestedXP, the quest's map point), the object (Zygor), the spell (its kill credit).
-- Estimate: the height (the navmesh floor beside the stone).

DELETE FROM `gameobject` WHERE `guid`=99862001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99862001, 542334, 2694, 15355, -284.1, -1895.3, 1080.6, 0, 1, 60, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=542334;
UPDATE `creature_template` SET `ScriptName`='npc_harandar_your_body' WHERE `entry`=240641;

-- The loot state keeps the template's door shut: without it the first use would leave it open for everyone.
DELETE FROM `smart_scripts` WHERE `entryorguid`=-99862001 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(-99862001, 1, 0, 0, 64, 99, 2, 1, 'Ancient Visionstone - On use - Keep the door shut'),
(-99862001, 1, 1, 0, 64, 134, 1264438, 7, 'Ancient Visionstone - On use, in the body - Vision Walk'),
(-99862001, 1, 2, 3, 64, 33, 255172, 7, 'Ancient Visionstone - On use, on the walk - Credit the return'),
(-99862001, 1, 3, 0, 61, 28, 1264438, 7, 'Ancient Visionstone - On link - End Vision Walk');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=-99862001 AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(22, 2, -99862001, 1, 47, 92695, 8, 0, 'Ancient Visionstone - Vision Walk while the quest is incomplete'),
(22, 2, -99862001, 1, 1, 1264438, 0, 1, 'Ancient Visionstone - Vision Walk only from the body'),
(22, 3, -99862001, 1, 1, 1264438, 0, 0, 'Ancient Visionstone - return only from the walk');
