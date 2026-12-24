CREATE TABLE IF NOT EXISTS `bot_gather_incoming` (
  `entry` int unsigned NOT NULL,
  `key_level` tinyint unsigned NOT NULL,
  `source` varchar(32) COLLATE utf8mb4_unicode_ci NOT NULL,
  `tank_dps` double NOT NULL DEFAULT '0',
  `other_dps` double NOT NULL DEFAULT '0',
  `other_scatter` double NOT NULL DEFAULT '1',
  `other_spike` double NOT NULL DEFAULT '0',
  `spike_from_s` double NOT NULL DEFAULT '0',
  `spike_fights` double NOT NULL DEFAULT '0',
  `spike_stack` double NOT NULL DEFAULT '0.18',
  `other_drop` double NOT NULL DEFAULT '-1',
  `weight_s` double NOT NULL DEFAULT '0',
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`entry`,`key_level`,`source`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'other_scatter') = 0,
  'ALTER TABLE `bot_gather_incoming` ADD COLUMN `other_scatter` double NOT NULL DEFAULT ''1'' AFTER `other_dps`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'other_spike') = 0,
  'ALTER TABLE `bot_gather_incoming` ADD COLUMN `other_spike` double NOT NULL DEFAULT ''0'' AFTER `other_scatter`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'spike_from_s') = 0,
  'ALTER TABLE `bot_gather_incoming` ADD COLUMN `spike_from_s` double NOT NULL DEFAULT ''0'' AFTER `other_spike`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'spike_fights') = 0,
  'ALTER TABLE `bot_gather_incoming` ADD COLUMN `spike_fights` double NOT NULL DEFAULT ''0'' AFTER `spike_from_s`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'spike_stack') = 0,
  'ALTER TABLE `bot_gather_incoming` ADD COLUMN `spike_stack` double NOT NULL DEFAULT ''0.18'' AFTER `spike_fights`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
SET @ddl := IF((SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_gather_incoming' AND COLUMN_NAME = 'other_drop') = 0,
  'ALTER TABLE `bot_gather_incoming` ADD COLUMN `other_drop` double NOT NULL DEFAULT ''-1'' AFTER `spike_stack`', 'DO 0');
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
