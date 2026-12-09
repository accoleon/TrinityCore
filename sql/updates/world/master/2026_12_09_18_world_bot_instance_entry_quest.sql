-- Quests a bot takes from a creature at an instance's entrance while the run's party gathers for its first pull:
-- the bot walks to the questgiver, accepts the quest and turns it in, like a player. A bot that has the quest
-- rewarded skips the row.
CREATE TABLE IF NOT EXISTS `bot_instance_entry_quest` (
  `map_id` smallint unsigned NOT NULL COMMENT 'the instance map',
  `quest_id` int unsigned NOT NULL COMMENT 'the quest taken and turned in',
  `giver_entry` int unsigned NOT NULL COMMENT 'the creature entry that gives and takes the quest',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`map_id`,`quest_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Instance-entry quests a bot takes before the first pull';

DELETE FROM `bot_instance_entry_quest` WHERE `map_id`=3004 AND `quest_id`=96794;
INSERT INTO `bot_instance_entry_quest` (`map_id`,`quest_id`,`giver_entry`,`comment`) VALUES
(3004,96794,265781,'The Venomous Abyss - Fury of the Dead from Strongblood Jak''mo');
