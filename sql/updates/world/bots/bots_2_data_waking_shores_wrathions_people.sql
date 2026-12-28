-- Quest 66780, talks with Talonstalker Kavia 190899 and Left 190563 / Right 191711 at the Obsidian Citadel overlook:
-- both guides record GossipOptionID 55354 for Kavia (credit 190846) and 55355 for Left (credit 190847). Right is offered 55356,
-- the next id, with the same text and credit (a reconstruction). Kavia's option is in menu 28215, Left's in 91401 beside
-- the options those menus already have; the SmartAI rows are in the files that own each creature.

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=191711;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(191711, 9876011);

DELETE FROM `gossip_menu` WHERE `MenuID`=9876011;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876011, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=9876011;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876011, 55356, 0, 'What can you tell me about Wrathion?');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=9876011;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876011, 0, 0, 0, 47, 0, 66780, 8, 0, '', 'Right: option 55356 while quest 66780 is incomplete'),
(15, 9876011, 0, 0, 0, 48, 0, 428080, 0, 0, '', 'Right: credit 190847 not given');

UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=191711;
