CREATE TABLE IF NOT EXISTS `prey_reward_hunt` (
  `QuestID` int unsigned NOT NULL,
  `Difficulty` tinyint unsigned NOT NULL,
  PRIMARY KEY (`QuestID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
