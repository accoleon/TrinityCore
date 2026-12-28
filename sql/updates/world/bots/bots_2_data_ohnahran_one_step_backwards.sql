-- One Step Backwards (66719): Adenedal's Tidy Purse, handed out at accept, holds the Ancient Mana Gem whose use gives the second objective.

DELETE FROM `item_loot_template` WHERE `Entry`=193376;
INSERT INTO `item_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(193376, 0, 198351, 100, 1, 1, 0, 1, 1, 'Adenedal\'s Tidy Purse - Ancient Mana Gem');
