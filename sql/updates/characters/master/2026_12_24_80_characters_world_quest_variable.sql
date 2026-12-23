-- The active world quests: the value of each world state of `world_quest` and when it changes (WorldQuestMgr).
CREATE TABLE IF NOT EXISTS `world_quest_variable` (
  `variableId` int NOT NULL,
  `value` int DEFAULT NULL COMMENT 'NULL: no quest is active',
  `startTime` bigint NOT NULL,
  `endTime` bigint NOT NULL,
  PRIMARY KEY (`variableId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
