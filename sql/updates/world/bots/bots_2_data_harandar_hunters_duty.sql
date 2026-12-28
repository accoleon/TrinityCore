-- A Hunter's Duty (92883): Ketan hunts beside the player, first among the chloroceros and then among the lashers. Talking
-- to him there finds him, once at each place, and he tells where he goes next. The tail spores lie at the quest's map points.

DELETE FROM `creature` WHERE `guid` IN (99861002, 99861003);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99861002, 254252, 2694, 15355, 324, -1679, 978.28, 0.6, 300, 0, 0),
(99861003, 255809, 2694, 15355, 510, -1843, 976.95, 0.6, 300, 0, 0);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (254252, 255809);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99861000 AND 99861007;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99861000, 584525, 2694, 15355, 422, -1926, 1005.79, 0, 0, 1, 60, 255, 1),
(99861001, 584525, 2694, 15355, 491, -1924, 1004.34, 0, 0, 1, 60, 255, 1),
(99861002, 584525, 2694, 15355, 532, -1869, 980.51, 0, 0, 1, 60, 255, 1),
(99861003, 584525, 2694, 15355, 465, -1642, 960.02, 0, 0, 1, 60, 255, 1),
(99861004, 584525, 2694, 15355, 412, -1640, 968.32, 0, 0, 1, 60, 255, 1),
(99861005, 584525, 2694, 15355, 275, -1681, 981.04, 0, 0, 1, 60, 255, 1),
(99861006, 584525, 2694, 15355, 253, -1716, 984.57, 0, 0, 1, 60, 255, 1),
(99861007, 584525, 2694, 15355, 371, -1887, 1000.56, 0, 0, 1, 60, 255, 1);

DELETE FROM `npc_text` WHERE `ID` IN (254252, 255809);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(254252, 1, 302741),
(255809, 1, 304422);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10254252, 10255809);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10254252, 254252),
(10255809, 255809);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (254252, 255809);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(254252, 10254252),
(255809, 10255809);

DELETE FROM `creature_text` WHERE `CreatureID` IN (254252, 255809);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(254252, 0, 0, 'My hunt at this location is done. There is one more area I wish to visit before I feel fulfilled.', 12, 100, 304428, 'Ketan'),
(255809, 0, 0, 'I am looking for a few more materials. I will meet you back in Har\'athir.', 12, 100, 304423, 'Ketan');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (254252, 255809) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(254252, 0, 0, 1, 64, 0, 0, 0, 33, 255814, 0, 0, 7, 0, 0, 'Ketan - On gossip hello - Credit Ketan found in the field'),
(254252, 0, 1, 2, 61, 0, 0, 0, 33, 254252, 0, 0, 7, 0, 0, 'Ketan - On link - Credit this meeting'),
(254252, 0, 2, 0, 61, 0, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Ketan - On link - Say where he goes'),
(255809, 0, 0, 1, 64, 0, 0, 0, 33, 255814, 0, 0, 7, 0, 0, 'Ketan - On gossip hello - Credit Ketan found in the field'),
(255809, 0, 1, 2, 61, 0, 0, 0, 33, 255809, 0, 0, 7, 0, 0, 'Ketan - On link - Credit this meeting'),
(255809, 0, 2, 0, 61, 0, 0, 0, 1, 0, 0, 0, 7, 0, 0, 'Ketan - On link - Say where he goes');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (254252, 255809) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 254252, 0, 0, 48, 0, 467099, 0, 0, 0, '', 'Ketan - not yet found among the chloroceros'),
(22, 1, 255809, 0, 0, 48, 0, 467098, 0, 0, 0, '', 'Ketan - not yet found among the lashers');
