CREATE TABLE IF NOT EXISTS `world_quest` (
  `QuestId` int unsigned NOT NULL,
  `VariableId` int NOT NULL COMMENT 'world state; its quests take turns by value',
  `Value` int NOT NULL,
  PRIMARY KEY (`QuestId`),
  KEY `idx_variable` (`VariableId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
