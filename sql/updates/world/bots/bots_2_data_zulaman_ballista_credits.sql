-- Zul'Aman: the ballistae of Break the Blade and their credits.
-- The creature the guide names for the second objective has no known position, so using a ballista stands in for it
-- and credits both objectives, in their order (the second is sequenced after the first).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=241695 AND `SourceGroup` IN (1, 2, 3);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 241695, 0, 0, 47, 0, 86720, 8, 0, '', 'Lightwood Ballista - credits only on Break the Blade'),
(22, 2, 241695, 0, 0, 47, 0, 86720, 8, 0, '', 'Lightwood Ballista - credits only on Break the Blade'),
(22, 3, 241695, 0, 0, 47, 0, 86720, 8, 0, '', 'Lightwood Ballista - credits only on Break the Blade');

DELETE FROM `creature` WHERE `guid` IN (99899500, 99899501, 99899502, 99899503, 99899504, 99899505, 99899506);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99899500, 241695, 5051.51, -6612.6, 219.689, 4.71787, 300),
(99899501, 241695, 5043.02, -6610.93, 219.69, 5.08, 300),
(99899502, 241695, 5051.77, -6596.82, 218.59, 4.68489, 300),
(99899503, 241695, 5068.46, -6591.94, 218.646, 4.58008, 300),
(99899504, 241695, 5075.67, -6592.88, 218.65, 4.39823, 300),
(99899505, 241695, 5036.17, -6599.56, 218.647, 4.9468, 300),
(99899506, 241695, 5019.09, -6601.22, 218.65, 4.88215, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=241695;

DELETE FROM `smart_scripts` WHERE `entryorguid`=241695 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(241695, 0, 0, 1, 64, 72, 0, 7, 'Lightwood Ballista - On gossip hello - Close gossip'),
(241695, 0, 1, 2, 61, 33, 241695, 7, 'Lightwood Ballista - On link - Credit for the ballista used'),
(241695, 0, 2, 0, 61, 33, 240271, 7, 'Lightwood Ballista - On link - Credit for the second objective');
