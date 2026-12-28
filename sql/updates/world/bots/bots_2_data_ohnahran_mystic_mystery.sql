-- Mystic Mystery (66224): the Unidentified Centaur holds Boku's Totem, which the player takes with the gossip option the guides name.
-- The option shows while the quest is taken and the totem is not held. The menu id is the option's own id, an estimate.

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=190486;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(190486, 55390);

DELETE FROM `gossip_menu` WHERE `MenuID`=55390;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(55390, 518);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=55390;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(55390, 55390, 0, '<Take the object.>');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=55390 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 55390, 0, 0, 0, 2, 0, 198655, 1, 0, '', 1, 'Unidentified Centaur option requires Boku\'s Totem not held'),
(15, 55390, 0, 0, 0, 9, 0, 66224, 0, 0, '', 0, 'Unidentified Centaur option requires the quest taken');

DELETE FROM `smart_scripts` WHERE `entryorguid`=190486 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(190486, 0, 0, 1, 62, 55390, 56, 198655, 1, 7, 'Unidentified Centaur - On Gossip Option 0 Selected - Add Item \'Boku\'s Totem\''),
(190486, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Unidentified Centaur - Linked - Close Gossip');
