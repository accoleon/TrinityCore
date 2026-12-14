-- A goober whose Zygor click step names a gossip option needs the menu, the option and a script that grants the credit.
DELETE FROM `gossip_menu` WHERE `MenuID` = 28149;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (28149, 518, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 28149;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `VerifiedBuild`) VALUES
(28149, 56253, 0, 0, '<Collect Boku\'s belongings.>', 0, 0);

-- The option shows while the quest is taken and the item is not held.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 28149 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 28149, 0, 0, 0, 9, 0, 66224, 0, 0, 0, 0, 0, '', 'Boku\'s Belongings option requires the quest taken'),
(15, 28149, 0, 0, 0, 2, 0, 198652, 1, 0, 1, 0, 0, '', 'Boku\'s Belongings option requires the item not held');

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 376461;
DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` = 376461;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(376461, 1, 0, 1, 62, 0, 100, 0, 28149, 0, 134, 384676, 0, 7, 'Boku''s Belongings - On Gossip Option 0 Selected - Invoker Cast ''Belongings Acquired'''),
(376461, 1, 1, 0, 61, 0, 100, 0, 0, 0, 72, 0, 0, 7, 'Boku''s Belongings - Linked - Close Gossip');
