-- The bonus chests an Afflicted or Tormented Soul gave since the weekly reset, beside the hunts of the difficulty.
SET @haveBonusChests := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_prey_weekly' AND `COLUMN_NAME` = 'bonusChests');
SET @ddl := IF(@haveBonusChests = 0, 'ALTER TABLE `character_prey_weekly` ADD COLUMN `bonusChests` int unsigned NOT NULL DEFAULT 0', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- The items a character got from Nebulous Voidcores after its Prey hunts, by difficulty (1 Normal, 2 Hard, 3 Nightmare).
CREATE TABLE IF NOT EXISTS `character_prey_transmuted` (
  `guid` bigint unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL,
  `itemId` int unsigned NOT NULL,
  PRIMARY KEY (`guid`,`difficulty`,`itemId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
