-- Gear Enchanting (83275), Isle of Dorn: the quest hands out the scroll Enchant Ring - Glimmering Haste (225652), whose use is what its
-- objective counts, and Ellerdin (226287) gives the Hollow Ring (226245) to use it on. A player who holds the quest without the scroll
-- (item level 385, bound, one at most: the only item whose use casts the counted spell) gets both from her by a gossip option.
-- Estimates: the ring coming with the accept, and the option and its text.

UPDATE `quest_template` SET `StartItem`=225652 WHERE `ID`=83275;
INSERT INTO `quest_template_addon` (`ID`, `ProvidedItemCount`) VALUES
(83275, 1)
ON DUPLICATE KEY UPDATE `ProvidedItemCount`=VALUES(`ProvidedItemCount`);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=35232 AND `OptionID`=2;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(35232, 983275002, 2, 'I need an enchantment to practice with.');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=35232 AND `SourceEntry`=2;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 35232, 2, 0, 0, 47, 0, 83275, 8, 0, '', 0, 'Ellerdin: the enchantment while Gear Enchanting is in progress'),
(15, 35232, 2, 0, 0, 2, 0, 225652, 1, 1, '', 1, 'Ellerdin: the enchantment while the player has none');

DELETE FROM `smart_scripts` WHERE `entryorguid`=226287 AND `source_type`=0 AND `id` IN (10, 11, 12, 13);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(226287, 0, 10, 0, 19, 83275, 0, 56, 226245, 1, 7, 'Ellerdin - Gear Enchanting Accepted - Give The Hollow Ring'),
(226287, 0, 11, 12, 62, 35232, 2, 56, 225652, 1, 7, 'Ellerdin - Option 2 Selected - Give The Enchantment'),
(226287, 0, 12, 13, 61, 0, 0, 56, 226245, 1, 7, 'Ellerdin - Linked - Give The Hollow Ring'),
(226287, 0, 13, 0, 61, 0, 0, 72, 0, 0, 7, 'Ellerdin - Linked - Close The Gossip');
