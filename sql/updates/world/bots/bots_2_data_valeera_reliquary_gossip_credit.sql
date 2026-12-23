-- A second spawn of the Reliquary envoy (default phase: the client data has no quest phase for the area), her gossip menu, and the SmartAI row that credits the quest's check-in objective on the option

DELETE FROM `creature` WHERE `guid`=99816701;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99816701, 242381, 8306.79, -4811.52, 73.5588, 0.792148, 300);

UPDATE `creature_template` SET `KillCredit1`=242435, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=242381;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=242381;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(242381, 38820, 66263);

DELETE FROM `gossip_menu` WHERE `MenuID`=38820;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(38820, 237865, 66709);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=38820;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `VerifiedBuild`) VALUES
(38820, 133099, 0, 'Lor\'themar will need the services of the Reliquary.', 1, 66263),
(38820, 136352, 1, 'Remind me who you are.', 0, 66263);

DELETE FROM `smart_scripts` WHERE `entryorguid`=242381 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(242381, 0, 0, 1, 62, 38820, 33, 242435, 7, 'On gossip option select - Give kill credit to the invoker'),
(242381, 0, 1, 0, 61, 0, 72, 0, 7, 'Linked - Close gossip');
