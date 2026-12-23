-- Quests a bot takes from a creature at an instance's entrance while the run's party gathers for its first pull:
-- the bot walks to the questgiver, accepts the quest and turns it in, like a player. A bot that has the quest
-- rewarded skips the row.

DELETE FROM `bot_instance_entry_quest` WHERE `map_id`=3004;
INSERT INTO `bot_instance_entry_quest` (`map_id`, `quest_id`, `giver_entry`, `comment`) VALUES
(3004, 96794, 265781, 'The Venomous Abyss - Fury of the Dead from Strongblood Jak\'mo');
