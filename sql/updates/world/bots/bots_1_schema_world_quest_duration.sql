CREATE TABLE IF NOT EXISTS `world_quest_duration` (
  `QuestInfoId` int unsigned NOT NULL DEFAULT '0' COMMENT 'quest type, 0 in a row for one world state',
  `VariableId` int NOT NULL DEFAULT '0' COMMENT 'the row for one world state is used before the row for the type',
  `Duration` int unsigned NOT NULL COMMENT 'seconds; whole weeks end at the weekly reset',
  `DownTime` int unsigned NOT NULL DEFAULT '0' COMMENT 'seconds without an active quest before the next one',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  PRIMARY KEY (`QuestInfoId`,`VariableId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
