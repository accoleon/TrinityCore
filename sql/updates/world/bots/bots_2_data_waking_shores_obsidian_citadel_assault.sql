-- Quest 65939, The Courage of One's Convictions: Wrathion 186681's option 55405 "I am ready to begin the assault." (id and
-- text from the guide) has the player cast 382295, the client's own spell: it credits 189679 (assault begun) and triggers
-- 382296, which credits 193788 (Obsidian Citadel entered). The scripted advance with Wrathion's forces is not reproduced.

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=186681;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(186681, 9876013);

DELETE FROM `gossip_menu` WHERE `MenuID`=9876013;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876013, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=9876013;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876013, 55405, 0, 'I am ready to begin the assault.');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=9876013;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876013, 0, 0, 0, 47, 0, 65939, 8, 0, '', 'Wrathion: option 55405 while quest 65939 is incomplete'),
(15, 9876013, 0, 0, 0, 48, 0, 423791, 0, 0, '', 'Wrathion: credit 193788 not given');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=186681;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=186681;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(186681, 0, 0, 1, 62, 9876013, 0, 33, 189679, 0, 0, 7, 0, 'On gossip option 55405 selected - credit 189679 to the invoker'),
(186681, 0, 1, 2, 61, 0, 0, 85, 382295, 2, 0, 7, 0, 'Linked - the invoker casts 382295 (its trigger 382296 credits 193788)'),
(186681, 0, 2, 4, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip'),
(186681, 0, 4, 0, 61, 0, 0, 33, 193788, 0, 0, 7, 0, 'Linked - credit 193788, which the triggered 382296 gives on the sequenced objective'),
(186681, 0, 3, 0, 37, 0, 0, 81, 3, 0, 0, 1, 0, 'On AI init - gossip flag beside the quest giver flag');
