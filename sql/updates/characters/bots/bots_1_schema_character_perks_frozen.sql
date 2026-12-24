CREATE TABLE IF NOT EXISTS `character_perks_frozen` (
  `guid` bigint unsigned NOT NULL COMMENT 'Character GUID',
  `vendor_item_id` int NOT NULL COMMENT 'Frozen VendorItemID',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program frozen vendor item per character';
