CREATE TABLE IF NOT EXISTS `bot_instance_entry_quest` (
  `map_id` smallint unsigned NOT NULL COMMENT 'the instance map',
  `quest_id` int unsigned NOT NULL COMMENT 'the quest taken and turned in',
  `giver_entry` int unsigned NOT NULL COMMENT 'the creature entry that gives and takes the quest',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`,`quest_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Instance-entry quests a bot takes before the first pull';
