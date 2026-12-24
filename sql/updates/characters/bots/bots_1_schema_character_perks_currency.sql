CREATE TABLE IF NOT EXISTS `character_perks_currency` (
  `guid` bigint unsigned NOT NULL COMMENT 'Character GUID',
  `currency` int NOT NULL DEFAULT '0' COMMENT 'Current Traders Tender balance',
  `total_earned` int NOT NULL DEFAULT '0' COMMENT 'Total Tender ever earned',
  `purchased_count` int NOT NULL DEFAULT '0' COMMENT 'Total items purchased',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program player currency';
