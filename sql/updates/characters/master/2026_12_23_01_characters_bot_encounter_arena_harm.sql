-- The encounters whose floor (bot_encounter_arena) hurts every player outside it from the pull on, and the periodic damage that does: the
-- members are on that floor before the puller begins the boss beside a pack (BotBossFloorOrders). A table of its own, since the
-- compiled guide file rewrites bot_encounter_arena.
CREATE TABLE IF NOT EXISTS `bot_encounter_arena_harm` (
  `dungeon_encounter_id` int unsigned NOT NULL COMMENT 'DungeonEncounter.db2 ID, a row of bot_encounter_arena',
  `spell_id` int unsigned NOT NULL COMMENT 'the periodic damage of a player outside the floor; its period is the time to the first strike',
  `comment` varchar(255) DEFAULT NULL,
  PRIMARY KEY (`dungeon_encounter_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `bot_encounter_arena_harm` WHERE `dungeon_encounter_id` = 3208;
INSERT INTO `bot_encounter_arena_harm` (`dungeon_encounter_id`,`spell_id`,`comment`) VALUES
(3208,1236289,'Sentinel of Winter: Blizzard''s Wrath on every player in its fight past the blizzard''s edge');
