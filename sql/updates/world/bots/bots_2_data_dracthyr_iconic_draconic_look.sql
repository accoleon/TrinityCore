-- An Iconic, Draconic Look (Dracthyr only): 65101 with Wrathion 189569 in Stormwind, 65613 with Ebyssian 184215 in Orgrimmar.
-- * Their option "<Ask about choosing a visage.>" (55882 / 55863, id and text from the guides) credits 194028 (asked) and
--   194027 (learned about visage form) and gives the player the client's extra action button (aura 379037, override spell 382916).
-- * The button's own spell forces 379034 on the caster, which credits 192288 and changes the player to the visage form.
-- * The turn-in takes the button away again. The option stays until the quest is done, so a lost button can be had again.
-- * The conversation and Wrathion's walk to the next room are not reproduced.

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=184215;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(184215, 9876015);

DELETE FROM `gossip_menu` WHERE `MenuID`=9876015;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876015, 68);

DELETE FROM `gossip_menu_option` WHERE (`MenuID`=9876015 AND `OptionID`=0) OR (`MenuID`=28666 AND `OptionID`=2);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876015, 55863, 0, '<Ask about choosing a visage.>'),
(28666, 55882, 2, '<Ask about choosing a visage.>');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND ((`SourceGroup`=9876015 AND `SourceEntry`=0) OR (`SourceGroup`=28666 AND `SourceEntry`=2));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876015, 0, 0, 0, 47, 0, 65613, 8, 0, '', 'Ebyssian: option 55863 while quest 65613 is incomplete'),
(15, 28666, 2, 0, 0, 47, 0, 65101, 8, 0, '', 'Wrathion: option 55882 while quest 65101 is incomplete');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=184215;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=184215 AND `id` BETWEEN 0 AND 5) OR (`entryorguid`=189569 AND `id` BETWEEN 10 AND 14));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(184215, 0, 0, 1, 62, 9876015, 0, 33, 194028, 0, 0, 7, 0, 'On gossip option 55863 selected - credit 194028 to the invoker'),
(184215, 0, 1, 2, 61, 0, 0, 33, 194027, 0, 0, 7, 0, 'Linked - credit 194027'),
(184215, 0, 2, 3, 61, 0, 0, 85, 379037, 2, 0, 7, 0, 'Linked - the invoker gets the extra action button of 379037'),
(184215, 0, 3, 0, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip'),
(184215, 0, 4, 0, 37, 0, 0, 81, 3, 0, 0, 1, 0, 'On AI init - gossip flag beside the quest giver flag'),
(184215, 0, 5, 0, 20, 65613, 0, 28, 379037, 0, 0, 7, 0, 'On 65613 rewarded - remove the extra action button'),
(189569, 0, 10, 11, 62, 28666, 2, 33, 194028, 0, 0, 7, 0, 'On gossip option 55882 selected - credit 194028 to the invoker'),
(189569, 0, 11, 12, 61, 0, 0, 33, 194027, 0, 0, 7, 0, 'Linked - credit 194027'),
(189569, 0, 12, 13, 61, 0, 0, 85, 379037, 2, 0, 7, 0, 'Linked - the invoker gets the extra action button of 379037'),
(189569, 0, 13, 0, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip'),
(189569, 0, 14, 0, 20, 65101, 0, 28, 379037, 0, 0, 7, 0, 'On 65101 rewarded - remove the extra action button');
