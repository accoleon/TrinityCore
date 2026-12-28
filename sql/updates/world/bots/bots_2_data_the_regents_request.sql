-- The Regent's Request (91822): Lor'themar Theron at the harbor north of Silvermoon City, whose gossip option gives the credit.
-- Point: the quest's own map point and Wowhead; menu and option: the sniffed gossip of build 66562.

DELETE FROM `creature` WHERE `guid` IN (99412004);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412004, 250181, 0, 9098.8, -4277, 14.86, 4.7, 300);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=250181;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (250181);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(250181, 40333);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (40333);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(40333, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (40333);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(40333, 135475, 0, 'I\'m here.', 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=40333;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 40333, 0, 0, 0, 47, 0, 91822, 8, 0, '', 'Lor\'themar Theron - option while 91822 is in progress'),
(15, 40333, 0, 0, 0, 48, 0, 464332, 0, 0, '', 'Lor\'themar Theron - option until its objective is done');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (250181);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(250181, 0, 0, 1, 62, 40333, 0, 72, 0, 0, 7, 0, 0, 'Lor\'themar Theron - On Gossip Select - Close Gossip'),
(250181, 0, 1, 0, 61, 0, 0, 33, 250179, 0, 7, 0, 0, 'Lor\'themar Theron - Linked - Credit Lor\'themar Found');
