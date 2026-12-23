-- Sendrax's signal flare option, the dragons' arrival credit, and Majordomo Selistra's orders option.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 28739, 2), (15, 91100, 1), (22, 3, 193363));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28739, 2, 0, 0, 48, 0, 429418, 0, 0, '', 'Majordomo Selistra gossip: orders not received'),
(15, 91100, 1, 0, 0, 48, 0, 429414, 0, 0, '', 'Sendrax gossip: signal flare not sent'),
(22, 3, 193363, 0, 0, 48, 0, 429414, 0, 1, '', 'Sendrax arrival credit: signal flare sent'),
(22, 3, 193363, 0, 0, 48, 0, 429415, 0, 0, '', 'Sendrax arrival credit: arrival not credited');

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=193372;

DELETE FROM `gossip_menu_option` WHERE `MenuID`=91100 AND `OptionID`=1;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(91100, 55637, 1, 'Send the signal flare to alert the dragons of our arrival.');

DELETE FROM `smart_scripts` WHERE `entryorguid`=193372 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND (`entryorguid`, `id`, `link`) IN ((193362, 2, 3), (193362, 3, 0), (193363, 2, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(193362, 0, 2, 3, 62, 91100, 1, 0, 33, 193989, 7, 'Sendrax - On gossip option 1 selected - signal flare credit to the invoker'),
(193362, 0, 3, 0, 61, 0, 0, 0, 72, 0, 7, 'Sendrax - Linked - close gossip'),
(193363, 0, 2, 0, 10, 1, 20, 1, 33, 193990, 7, 'Sendrax - Player in line of sight out of combat - dragons arrival credit to the invoker'),
(193372, 0, 0, 1, 62, 28739, 2, 0, 33, 194042, 7, 'Majordomo Selistra - On gossip option 2 selected - orders credit to the invoker'),
(193372, 0, 1, 0, 61, 0, 0, 0, 72, 0, 7, 'Majordomo Selistra - Linked - close gossip');
