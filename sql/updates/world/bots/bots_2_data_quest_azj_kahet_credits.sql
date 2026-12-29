-- Azj-Kahet: A Most Intriguing Invitation (78226), Friends in Low Places (78348) and the Ascendance Day speech (78244).
-- 78226: the pheromones are applied at the dispenser's point; the Tome of History (252982) and the Vizier's Personal Swarmite
-- (219239) in the camp both carry a player to the Burrows, which no walk reaches, and stay usable until the quest is done.
-- 78244: Anduin (217386) offers the speech; the server has no scenario for it, so the option credits the speech and brings the
-- player to the landing where the escape ends. It is offered until the escape is credited.
-- Estimates: the arrival points and the credit radii. The points are the quests' map points and the guides' coordinates.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (215584, 215721, 215952, 216548, 219239, 220128, 221724, 252982);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry` IN (219239, 252982);
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (215584, 215721, 215952, 216548, 220128, 221724);

DELETE FROM `creature` WHERE `guid` BETWEEN 99640100 AND 99640107;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99640100, 221724, 2601, 0, 0, '0', 0, -446.9, -1378.5, -1096.5, 0, 60, 0, 0),
(99640101, 252982, 2601, 0, 0, '0', 0, -484.6, -1362.7, -1096.7, 0.5, 10, 0, 0),
(99640102, 219239, 2601, 0, 0, '0', 0, -478, -1358, -1096.6, 0.5, 10, 0, 0),
(99640103, 215584, 2601, 0, 0, '0', 0, -1833, -1296, -1277.1, 0, 60, 0, 0),
(99640104, 220128, 2601, 0, 0, '0', 0, -1940, -1297, -1273.8, 0, 60, 0, 0),
(99640105, 216548, 2601, 0, 0, '0', 0, -1613, -1694, -1500.6, 0, 60, 0, 0),
(99640106, 215952, 2601, 0, 0, '0', 0, -1034, 203, -1296.1, 0, 60, 0, 0),
(99640107, 215721, 2601, 0, 0, '0', 0, -1017, 178, -1174, 0, 60, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (217386);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(217386, 10217386);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10217386);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10217386, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10217386);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10217386, 120665, 0, 'Yes. I''m ready to observe the Ascendance Day speech.', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (215584, 215721, 215952, 216548, 220128, 221724) AND `id` BETWEEN 0 AND 0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (219239, 252982) AND `id` BETWEEN 0 AND 3;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (217386) AND `id` BETWEEN 100 AND 203;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(217386, 0, 100, 0, 64, 0, 0, 0, 0, 0, 33, 217386, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On gossip hello - Quest Credit'),
(217386, 0, 101, 0, 64, 0, 0, 0, 0, 0, 33, 217384, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On gossip hello - Quest Credit'),
(221724, 0, 0, 0, 10, 2, 8, 0, 0, 1, 33, 221724, 0, 7, 0, 0, 0, 0, 'Pheromone Dispenser - OOC LOS player 8 yd - Quest Credit'),
(252982, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Tome of History - On gossip hello - Close Gossip'),
(252982, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 220086, 0, 7, 0, 0, 0, 0, 'Tome of History - On gossip hello - Quest Credit'),
(252982, 0, 2, 3, 61, 0, 0, 0, 0, 0, 33, 252982, 0, 7, 0, 0, 0, 0, 'Tome of History - On gossip hello - Quest Credit'),
(252982, 0, 3, 0, 61, 0, 0, 0, 0, 0, 62, 2601, 0, 7, -1845, -1290, -1277.0, 3.2, 'Tome of History - On gossip hello - Carry The Player'),
(219239, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Vizier''s Personal Swarmite - On gossip hello - Close Gossip'),
(219239, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 220086, 0, 7, 0, 0, 0, 0, 'Vizier''s Personal Swarmite - On gossip hello - Quest Credit'),
(219239, 0, 2, 3, 61, 0, 0, 0, 0, 0, 33, 252982, 0, 7, 0, 0, 0, 0, 'Vizier''s Personal Swarmite - On gossip hello - Quest Credit'),
(219239, 0, 3, 0, 61, 0, 0, 0, 0, 0, 62, 2601, 0, 7, -1845, -1290, -1277.0, 3.2, 'Vizier''s Personal Swarmite - On gossip hello - Carry The Player'),
(215584, 0, 0, 0, 10, 2, 30, 0, 0, 1, 33, 215584, 0, 7, 0, 0, 0, 0, 'The Burrows - OOC LOS player 30 yd - Quest Credit'),
(220128, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 220128, 0, 7, 0, 0, 0, 0, 'The Vizier - OOC LOS player 20 yd - Quest Credit'),
(217386, 0, 200, 201, 62, 10217386, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Close Gossip'),
(217386, 0, 201, 202, 61, 0, 0, 0, 0, 0, 33, 217384, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Quest Credit'),
(217386, 0, 202, 203, 61, 0, 0, 0, 0, 0, 33, 216547, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Quest Credit'),
(217386, 0, 203, 0, 61, 0, 0, 0, 0, 0, 62, 2601, 0, 7, -1613, -1690, -1500.6, 4.7, 'Anduin Wrynn - On option selected - Carry The Player'),
(216548, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 216548, 0, 7, 0, 0, 0, 0, 'Escape from the Burrows - OOC LOS player 20 yd - Quest Credit'),
(215952, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 215952, 0, 7, 0, 0, 0, 0, 'Mysterious Protector - OOC LOS player 20 yd - Quest Credit'),
(215721, 0, 0, 0, 10, 2, 40, 0, 0, 1, 33, 215721, 0, 7, 0, 0, 0, 0, 'Breathing Pit - OOC LOS player 40 yd - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10217386 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (215584, 215721, 215952, 216548, 219239, 220128, 221724, 252982);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 221724, 0, 0, 9, 0, 78226, 0, 0, '', 0, 'Pheromone Dispenser - only while the quest is taken'),
(22, 1, 252982, 0, 0, 9, 0, 78226, 0, 0, '', 0, 'Tome of History - only while A Most Intriguing Invitation is taken'),
(22, 1, 252982, 0, 0, 48, 0, 448937, 0, 1, '', 0, 'Tome of History - only once the pheromones are applied'),
(22, 1, 219239, 0, 0, 9, 0, 78226, 0, 0, '', 0, 'Vizier''s Personal Swarmite - only while A Most Intriguing Invitation is taken'),
(22, 1, 219239, 0, 0, 48, 0, 448937, 0, 1, '', 0, 'Vizier''s Personal Swarmite - only once the pheromones are applied'),
(22, 1, 215584, 0, 0, 9, 0, 78226, 0, 0, '', 0, 'The Burrows - only while the quest is taken'),
(22, 1, 220128, 0, 0, 9, 0, 78226, 0, 0, '', 0, 'The Vizier - only while the quest is taken'),
(15, 10217386, 0, 0, 0, 9, 0, 78244, 0, 0, '', 0, 'Anduin Wrynn - the speech - only while the quest is taken'),
(15, 10217386, 0, 0, 0, 48, 0, 446186, 0, 0, '', 0, 'Anduin Wrynn - the speech - until the escape is credited'),
(22, 1, 216548, 0, 0, 9, 0, 78244, 0, 0, '', 0, 'Escape from the Burrows - only while the quest is taken'),
(22, 1, 215952, 0, 0, 9, 0, 78348, 0, 0, '', 0, 'Mysterious Protector - only while the quest is taken'),
(22, 1, 215721, 0, 0, 9, 0, 78348, 0, 0, '', 0, 'Breathing Pit - only while the quest is taken');
