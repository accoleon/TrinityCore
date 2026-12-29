-- The Ransacked Lab (86626): searching Rumpled Papers (536656) turns up a Void Sample (credit 241487).
-- Papers lie at the points of the quest's search area as well as beside Magister Umbric.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=536656;

DELETE FROM `smart_scripts` WHERE `entryorguid`=536656 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(536656, 1, 0, 0, 64, 1, 33, 241487, 7, 'Rumpled Papers - On use - Credit a Void Sample');

DELETE FROM `gameobject` WHERE `guid` IN (99936003, 99936004, 99936005);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936003, 536656, 0, 5776, -4347, 92.63, 1, 10, 255, 1),
(99936004, 536656, 0, 5790, -4343, 92, 1, 10, 255, 1),
(99936005, 536656, 0, 5782, -4337, 91.98, 1, 10, 255, 1);
