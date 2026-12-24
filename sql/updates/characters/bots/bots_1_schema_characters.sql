SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'characters' AND COLUMN_NAME = 'chromieTimeExpansionId') = 0,
  'ALTER TABLE `characters` ADD COLUMN `chromieTimeExpansionId` smallint unsigned NOT NULL DEFAULT ''0'' AFTER `transmogOutfitLocked`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
