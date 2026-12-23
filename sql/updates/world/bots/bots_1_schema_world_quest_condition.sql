CREATE TABLE IF NOT EXISTS `world_quest_condition` (
  `QuestId` int unsigned NOT NULL,
  `PlayerConditionId` int unsigned NOT NULL,
  PRIMARY KEY (`QuestId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
