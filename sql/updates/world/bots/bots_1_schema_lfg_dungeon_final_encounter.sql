CREATE TABLE IF NOT EXISTS `lfg_dungeon_final_encounter` (
  `dungeonId` int unsigned NOT NULL COMMENT 'LFGDungeons.ID',
  `dungeonEncounterId` int unsigned NOT NULL COMMENT 'DungeonEncounter.ID whose kill finishes the dungeon',
  `comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`dungeonId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
