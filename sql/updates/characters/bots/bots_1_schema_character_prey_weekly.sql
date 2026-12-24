CREATE TABLE IF NOT EXISTS `character_prey_weekly` (
  `guid` bigint unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL,
  `hunts` int unsigned NOT NULL,
  `bonusChests` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_prey_weekly' AND COLUMN_NAME = 'bonusChests') = 0,
  'ALTER TABLE `character_prey_weekly` ADD COLUMN `bonusChests` int unsigned NOT NULL DEFAULT ''0'' AFTER `hunts`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
