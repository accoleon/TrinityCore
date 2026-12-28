CREATE TABLE IF NOT EXISTS `quest_treasure_picker_item` (
  `QuestID` int unsigned NOT NULL COMMENT 'quest_template.ID',
  `ItemID` int unsigned NOT NULL COMMENT 'an item the treasure picker of the quest holds',
  `Quantity` int unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`QuestID`,`ItemID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Items behind the treasure picker of a quest: one usable piece of equipment and every other item is given';
