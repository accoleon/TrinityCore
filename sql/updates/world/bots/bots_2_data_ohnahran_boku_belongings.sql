-- A goober whose Zygor click step names a gossip option needs the menu, the option and a script that grants the credit.
-- The option shows while the quest is taken and the item is not held.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28149 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 28149, 0, 0, 0, 2, 0, 198652, 1, 0, '', 1, 'Boku\'s Belongings option requires the item not held'),
(15, 28149, 0, 0, 0, 9, 0, 66224, 0, 0, '', 0, 'Boku\'s Belongings option requires the quest taken');

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=376461;

DELETE FROM `gossip_menu` WHERE `MenuID`=28149;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(28149, 518);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=28149;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(28149, 56253, 0, '<Collect Boku\'s belongings.>');

DELETE FROM `smart_scripts` WHERE `entryorguid`=376461 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(376461, 1, 0, 1, 62, 28149, 134, 384676, 7, 'Boku\'s Belongings - On Gossip Option 0 Selected - Invoker Cast \'Belongings Acquired\''),
(376461, 1, 1, 0, 61, 0, 72, 0, 7, 'Boku\'s Belongings - Linked - Close Gossip');
