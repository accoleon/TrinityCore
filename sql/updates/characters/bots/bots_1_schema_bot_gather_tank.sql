CREATE TABLE IF NOT EXISTS `bot_gather_tank` (
  `spec` int unsigned NOT NULL COMMENT 'ChrSpecialization',
  `key_level` int unsigned NOT NULL,
  `source` varchar(64) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'measured: recorded gathers; spells: read from the class abilities; learned: written back by the server',
  `raw_share` float NOT NULL COMMENT 'damage after armor and avoidance, before absorbs, over bot_gather_incoming.tank_dps',
  `reach` float NOT NULL COMMENT 'health lost over bot_gather_incoming.tank_dps',
  `heal_taken` float NOT NULL COMMENT 'own healing over bot_gather_incoming.tank_dps',
  `heal_dealt` float NOT NULL COMMENT 'own healing over the damage of the party',
  `heal_health` float NOT NULL COMMENT 'own healing a second over the maximum health',
  `spread` float NOT NULL COMMENT 'deviation over 5 s of the loss by one creature less the healing, over its mean',
  `reach_slope` float NOT NULL DEFAULT '0' COMMENT 'growth of reach over the damage a second after armor, of the maximum health; 0: none',
  `weight_s` float NOT NULL COMMENT 'seconds of fighting behind the row',
  PRIMARY KEY (`spec`,`key_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_tank' AND COLUMN_NAME = 'reach_slope') = 0,
  'ALTER TABLE `bot_gather_tank` ADD COLUMN `reach_slope` float NOT NULL DEFAULT ''0'' COMMENT ''growth of reach over the damage a second after armor, of the maximum health; 0: none'' AFTER `spread`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
