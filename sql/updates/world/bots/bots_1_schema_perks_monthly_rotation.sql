CREATE TABLE IF NOT EXISTS `perks_monthly_rotation` (
  `rotation_id` int unsigned NOT NULL AUTO_INCREMENT COMMENT 'Primary key',
  `month_start` int unsigned NOT NULL COMMENT 'Unix timestamp: rotation start',
  `month_end` int unsigned NOT NULL COMMENT 'Unix timestamp: rotation end',
  `vendor_item_id` int NOT NULL COMMENT 'FK to perks_vendor_items.VendorItemID',
  `comment` varchar(255) DEFAULT NULL COMMENT 'Human-readable label (e.g. March 2026)',
  PRIMARY KEY (`rotation_id`),
  KEY `idx_rotation_dates` (`month_start`,`month_end`),
  KEY `idx_vendor_item` (`vendor_item_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program monthly item rotation schedule';
