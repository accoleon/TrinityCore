SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'guild' AND COLUMN_NAME = 'flags') = 0,
  'ALTER TABLE `guild` ADD COLUMN `flags` int NOT NULL DEFAULT ''0'' AFTER `leaderguid`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
